#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <string>
#include <unistd.h>
#include <vector>
#include <zip.h>
#include <deadbeef/deadbeef.h>
#include <gtest/gtest.h>

extern "C" DB_plugin_t *vfs_zip_load (DB_functions_t *api);

class VfsZipTests : public ::testing::Test {
protected:
    static constexpr size_t kPayloadSize = 65536; // 64 KiB (> 8 KiB ZIP_BUFFER_SIZE)
    static constexpr size_t kSmallPayloadSize = 4096; // 4 KiB (<= ZRAN_MIN_SIZE)

    void SetUp () override {
        _vfs = (DB_vfs_t *)vfs_zip_load (nullptr);
        ASSERT_NE (_vfs, nullptr);

        _stored_data.resize (kPayloadSize);
        _deflated_data.resize (kPayloadSize);
        for (size_t i = 0; i < kPayloadSize; i++) {
            _stored_data[i] = (uint8_t)((i * 131 + 17) & 0xff);
            _deflated_data[i] = (uint8_t)((i * 73 + 53) & 0xff);
        }

        _small_deflated_data.resize (kSmallPayloadSize);
        for (size_t i = 0; i < kSmallPayloadSize; i++) {
            _small_deflated_data[i] = (uint8_t)((i * 29 + 7) & 0xff);
        }

        char tmpl[] = "/tmp/ddb_vfs_zip_test_XXXXXX";
        int fd = mkstemp (tmpl);
        ASSERT_GE (fd, 0);
        close (fd);
        _tmp_stub = tmpl;
        _zip_path = _tmp_stub + ".zip";

        int err = 0;
        zip_t *za = zip_open (_zip_path.c_str (), ZIP_CREATE | ZIP_TRUNCATE, &err);
        ASSERT_NE (za, nullptr);

        zip_source_t *src_stored = zip_source_buffer (za, _stored_data.data (), _stored_data.size (), 0);
        ASSERT_NE (src_stored, nullptr);
        zip_int64_t idx_stored = zip_file_add (za, "stored.bin", src_stored, ZIP_FL_OVERWRITE);
        ASSERT_GE (idx_stored, 0);
        ASSERT_EQ (zip_set_file_compression (za, (zip_uint64_t)idx_stored, ZIP_CM_STORE, 0), 0);

        zip_source_t *src_deflated = zip_source_buffer (za, _deflated_data.data (), _deflated_data.size (), 0);
        ASSERT_NE (src_deflated, nullptr);
        zip_int64_t idx_deflated = zip_file_add (za, "deflated.bin", src_deflated, ZIP_FL_OVERWRITE);
        ASSERT_GE (idx_deflated, 0);
        ASSERT_EQ (zip_set_file_compression (za, (zip_uint64_t)idx_deflated, ZIP_CM_DEFLATE, 0), 0);

        zip_source_t *src_small = zip_source_buffer (za, _small_deflated_data.data (), _small_deflated_data.size (), 0);
        ASSERT_NE (src_small, nullptr);
        zip_int64_t idx_small = zip_file_add (za, "deflated_small.bin", src_small, ZIP_FL_OVERWRITE);
        ASSERT_GE (idx_small, 0);
        ASSERT_EQ (zip_set_file_compression (za, (zip_uint64_t)idx_small, ZIP_CM_DEFLATE, 0), 0);

        ASSERT_EQ (zip_close (za), 0);

        _stored_uri = "zip://" + _zip_path + ":stored.bin";
        _deflated_uri = "zip://" + _zip_path + ":deflated.bin";
        _small_deflated_uri = "zip://" + _zip_path + ":deflated_small.bin";
    }

    void TearDown () override {
        if (!_zip_path.empty ()) {
            unlink (_zip_path.c_str ());
        }
        if (!_tmp_stub.empty ()) {
            unlink (_tmp_stub.c_str ());
        }
    }

    void ExpectReadMatches (DB_FILE *fp, const std::vector<uint8_t> &expected, size_t offset, size_t len) {
        std::vector<uint8_t> buf (len);
        size_t got = _vfs->read (buf.data (), 1, len, fp);
        ASSERT_EQ (got, len);
        EXPECT_EQ (memcmp (buf.data (), expected.data () + offset, len), 0);
        EXPECT_EQ (_vfs->tell (fp), (int64_t)(offset + len));
    }

    DB_vfs_t *_vfs = nullptr;
    std::string _tmp_stub;
    std::string _zip_path;
    std::string _stored_uri;
    std::string _deflated_uri;
    std::string _small_deflated_uri;
    std::vector<uint8_t> _stored_data;
    std::vector<uint8_t> _deflated_data;
    std::vector<uint8_t> _small_deflated_data;
};

static int
zip_entry_selector (const struct dirent *entry) {
    return !strstr (entry->d_name, "deflated");
}

TEST_F (VfsZipTests, test_Scandir_NameLongerThanDirent_NameIsWholeAndFileOpens) {
    // longer than d_name on all systems
    std::string name = "folder";
    for (int i = 0; i < 500; i++) {
        name += "\xe6\x97\xa5";
    }
    name += ".bin";
    zip_t *za = zip_open (_zip_path.c_str (), 0, nullptr);
    ASSERT_NE (za, nullptr);
    zip_source_t *source = zip_source_buffer (za, _small_deflated_data.data (), _small_deflated_data.size (), 0);
    ASSERT_GE (zip_file_add (za, name.c_str (), source, ZIP_FL_ENC_UTF_8), 0);
    ASSERT_EQ (zip_close (za), 0);

    struct dirent **namelist = nullptr;
    int n = _vfs->scandir (_zip_path.c_str (), &namelist, zip_entry_selector, nullptr);
    ASSERT_EQ (n, 2);
    EXPECT_STREQ (namelist[0]->d_name, "stored.bin");
    EXPECT_STREQ (namelist[1]->d_name, name.c_str ());

    const std::string uri = "zip://" + _zip_path + ":" + namelist[1]->d_name;
    DB_FILE *fp = _vfs->open (uri.c_str ());
    ASSERT_NE (fp, nullptr);
    ExpectReadMatches (fp, _small_deflated_data, 0, kSmallPayloadSize);
    _vfs->close (fp);

    for (int i = 0; i < n; i++) {
        free (namelist[i]);
    }
    free (namelist);
}

TEST_F (VfsZipTests, test_Seek_StoredForwardAndBackwardOutsideCache_ReadsExpectedData) {
    DB_FILE *fp = _vfs->open (_stored_uri.c_str ());
    ASSERT_NE (fp, nullptr);
    EXPECT_EQ (_vfs->getlength (fp), (int64_t)kPayloadSize);

    // Seek forward well past the 8 KiB buffer
    ASSERT_EQ (_vfs->seek (fp, 40000, SEEK_SET), 0);
    EXPECT_EQ (_vfs->tell (fp), 40000);
    ExpectReadMatches (fp, _stored_data, 40000, 512);

    // Seek backward outside the 8 KiB buffer
    ASSERT_EQ (_vfs->seek (fp, 10000, SEEK_SET), 0);
    EXPECT_EQ (_vfs->tell (fp), 10000);
    ExpectReadMatches (fp, _stored_data, 10000, 1024);

    // Seek forward again with SEEK_CUR
    ASSERT_EQ (_vfs->seek (fp, 30000, SEEK_CUR), 0);
    EXPECT_EQ (_vfs->tell (fp), 41024);
    ExpectReadMatches (fp, _stored_data, 41024, 256);

    // Seek backward with SEEK_CUR
    ASSERT_EQ (_vfs->seek (fp, -20000, SEEK_CUR), 0);
    EXPECT_EQ (_vfs->tell (fp), 21280);
    ExpectReadMatches (fp, _stored_data, 21280, 256);

    // Seek relative to SEEK_END
    ASSERT_EQ (_vfs->seek (fp, -1024, SEEK_END), 0);
    EXPECT_EQ (_vfs->tell (fp), (int64_t)(kPayloadSize - 1024));
    ExpectReadMatches (fp, _stored_data, kPayloadSize - 1024, 1024);

    _vfs->close (fp);
}

TEST_F (VfsZipTests, test_Seek_StoredWithinCacheBuffer_ReadsExpectedData) {
    DB_FILE *fp = _vfs->open (_stored_uri.c_str ());
    ASSERT_NE (fp, nullptr);

    // Populate the 8 KiB buffer by reading from start
    ExpectReadMatches (fp, _stored_data, 0, 2048);

    // Backward seek within cached window
    ASSERT_EQ (_vfs->seek (fp, 512, SEEK_SET), 0);
    EXPECT_EQ (_vfs->tell (fp), 512);
    ExpectReadMatches (fp, _stored_data, 512, 1024);

    // Forward seek within remaining cached window
    ASSERT_EQ (_vfs->seek (fp, 4096, SEEK_SET), 0);
    EXPECT_EQ (_vfs->tell (fp), 4096);
    ExpectReadMatches (fp, _stored_data, 4096, 512);

    _vfs->close (fp);
}

TEST_F (VfsZipTests, test_Seek_StoredToExactEOFAndBack_ReadsZeroThenRecovers) {
    DB_FILE *fp = _vfs->open (_stored_uri.c_str ());
    ASSERT_NE (fp, nullptr);

    ASSERT_EQ (_vfs->seek (fp, 0, SEEK_END), 0);
    EXPECT_EQ (_vfs->tell (fp), (int64_t)kPayloadSize);

    uint8_t tmp[16];
    EXPECT_EQ (_vfs->read (tmp, 1, sizeof (tmp), fp), (size_t)0);

    // Seek back after hitting EOF
    ASSERT_EQ (_vfs->seek (fp, 32768, SEEK_SET), 0);
    EXPECT_EQ (_vfs->tell (fp), 32768);
    ExpectReadMatches (fp, _stored_data, 32768, 512);

    _vfs->close (fp);
}

TEST_F (VfsZipTests, test_Seek_OutOfBounds_ReturnsError) {
    DB_FILE *fp = _vfs->open (_stored_uri.c_str ());
    ASSERT_NE (fp, nullptr);

    ASSERT_EQ (_vfs->seek (fp, 1234, SEEK_SET), 0);
    EXPECT_EQ (_vfs->seek (fp, -1, SEEK_SET), -1);
    EXPECT_EQ (_vfs->seek (fp, (int64_t)kPayloadSize + 1, SEEK_SET), -1);
    EXPECT_EQ (_vfs->tell (fp), 1234);
    ExpectReadMatches (fp, _stored_data, 1234, 256);

    _vfs->close (fp);
}

TEST_F (VfsZipTests, test_Seek_SameOffsetNoOp_PreservesStream) {
    DB_FILE *fp = _vfs->open (_stored_uri.c_str ());
    ASSERT_NE (fp, nullptr);

    // No-op seek before any read (empty buffer)
    ASSERT_EQ (_vfs->seek (fp, 0, SEEK_SET), 0);
    ExpectReadMatches (fp, _stored_data, 0, 128);

    // No-op seek mid-buffer
    ASSERT_EQ (_vfs->seek (fp, 128, SEEK_SET), 0);
    ExpectReadMatches (fp, _stored_data, 128, 128);

    _vfs->close (fp);
}

TEST_F (VfsZipTests, test_Rewind_StoredAfterMidFileRead_ResetsToStart) {
    DB_FILE *fp = _vfs->open (_stored_uri.c_str ());
    ASSERT_NE (fp, nullptr);

    ASSERT_EQ (_vfs->seek (fp, 20000, SEEK_SET), 0);
    ExpectReadMatches (fp, _stored_data, 20000, 1024);

    _vfs->rewind (fp);
    EXPECT_EQ (_vfs->tell (fp), 0);
    ExpectReadMatches (fp, _stored_data, 0, 512);

    _vfs->close (fp);
}

TEST_F (VfsZipTests, test_SeekAndRewind_DeflatedFallback_ReadsExpectedData) {
    DB_FILE *fp = _vfs->open (_deflated_uri.c_str ());
    ASSERT_NE (fp, nullptr);
    EXPECT_EQ (_vfs->getlength (fp), (int64_t)kPayloadSize);

    // Forward seek outside cache
    ASSERT_EQ (_vfs->seek (fp, 30000, SEEK_SET), 0);
    ExpectReadMatches (fp, _deflated_data, 30000, 512);

    // Backward seek outside cache
    ASSERT_EQ (_vfs->seek (fp, 5000, SEEK_SET), 0);
    ExpectReadMatches (fp, _deflated_data, 5000, 512);

    // Seek relative to SEEK_END
    ASSERT_EQ (_vfs->seek (fp, -512, SEEK_END), 0);
    ExpectReadMatches (fp, _deflated_data, kPayloadSize - 512, 512);

    // Rewind and verify from byte 0
    _vfs->rewind (fp);
    EXPECT_EQ (_vfs->tell (fp), 0);
    ExpectReadMatches (fp, _deflated_data, 0, 512);

    _vfs->close (fp);
}

TEST_F (VfsZipTests, test_Seek_DeflatedSmallEntryBelowZranThreshold_ReadsExpectedData) {
    DB_FILE *fp = _vfs->open (_small_deflated_uri.c_str ());
    ASSERT_NE (fp, nullptr);
    EXPECT_EQ (_vfs->getlength (fp), (int64_t)kSmallPayloadSize);

    ASSERT_EQ (_vfs->seek (fp, 2000, SEEK_SET), 0);
    ExpectReadMatches (fp, _small_deflated_data, 2000, 512);

    ASSERT_EQ (_vfs->seek (fp, 100, SEEK_SET), 0);
    ExpectReadMatches (fp, _small_deflated_data, 100, 512);

    _vfs->rewind (fp);
    EXPECT_EQ (_vfs->tell (fp), 0);
    ExpectReadMatches (fp, _small_deflated_data, 0, 256);

    _vfs->close (fp);
}

TEST_F (VfsZipTests, test_Seek_DeflatedLargeMultiCheckpointRandomAccess_ReadsExpectedData) {
    const size_t kLargeSize = 12 * 1024 * 1024; // 12 MiB (> 2 * 4 MiB zran span)
    std::vector<uint8_t> large_data (kLargeSize);
    uint32_t rng = 0x12345678u;
    for (size_t i = 0; i < kLargeSize; i++) {
        if (i >= 16384 && ((i / 256) % 3 == 0)) {
            large_data[i] = large_data[i - 16384];
        }
        else {
            rng ^= rng << 13;
            rng ^= rng >> 17;
            rng ^= rng << 5;
            large_data[i] = (uint8_t)(rng & 0xff);
        }
    }

    char tmpl[] = "/tmp/ddb_vfs_zip_large_XXXXXX";
    int fd = mkstemp (tmpl);
    ASSERT_GE (fd, 0);
    close (fd);
    std::string large_stub = tmpl;
    std::string large_zip = large_stub + ".zip";

    int err = 0;
    zip_t *za = zip_open (large_zip.c_str (), ZIP_CREATE | ZIP_TRUNCATE, &err);
    ASSERT_NE (za, nullptr);
    zip_source_t *src = zip_source_buffer (za, large_data.data (), large_data.size (), 0);
    ASSERT_NE (src, nullptr);
    zip_int64_t idx = zip_file_add (za, "deflated_large.bin", src, ZIP_FL_OVERWRITE);
    ASSERT_GE (idx, 0);
    ASSERT_EQ (zip_set_file_compression (za, (zip_uint64_t)idx, ZIP_CM_DEFLATE, 1), 0);
    ASSERT_EQ (zip_close (za), 0);

    std::string uri = "zip://" + large_zip + ":deflated_large.bin";
    DB_FILE *fp = _vfs->open (uri.c_str ());
    ASSERT_NE (fp, nullptr);
    EXPECT_EQ (_vfs->getlength (fp), (int64_t)kLargeSize);

    // Cold forward seek past two 4 MiB checkpoints (builds lazy index along the way)
    const size_t offsets[] = {
        11 * 1024 * 1024 + 123,
        9 * 1024 * 1024 + 456,
        5 * 1024 * 1024 + 789,
        1 * 1024 * 1024 + 321,
        4 * 1024 * 1024 + 17,
        8 * 1024 * 1024 - 77,
        0,
        11 * 1024 * 1024 + 512 * 1024, // forward jump into already-indexed region
        4 * 1024 * 1024 - 1024,
        kLargeSize - 4096,
    };
    for (size_t off : offsets) {
        ASSERT_EQ (_vfs->seek (fp, (int64_t)off, SEEK_SET), 0);
        EXPECT_EQ (_vfs->tell (fp), (int64_t)off);
        ExpectReadMatches (fp, large_data, off, 4096);
    }

    // Repeated short backward steps simulating libFLAC seek convergence (exercises hot_point)
    size_t step_base = 11 * 1024 * 1024;
    for (int k = 0; k < 12; k++) {
        size_t off = step_base - (size_t)k * 16384;
        ASSERT_EQ (_vfs->seek (fp, (int64_t)off, SEEK_SET), 0);
        ExpectReadMatches (fp, large_data, off, 16384);
    }

    // Relative SEEK_CUR backward across checkpoint, then forward
    ASSERT_EQ (_vfs->seek (fp, -5 * 1024 * 1024, SEEK_CUR), 0);
    size_t cur = (step_base - 11 * 16384 + 16384) - 5 * 1024 * 1024;
    EXPECT_EQ (_vfs->tell (fp), (int64_t)cur);
    ExpectReadMatches (fp, large_data, cur, 2048);

    // Seek to exact EOF, read 0, then seek back and recover
    ASSERT_EQ (_vfs->seek (fp, 0, SEEK_END), 0);
    EXPECT_EQ (_vfs->tell (fp), (int64_t)kLargeSize);
    uint8_t tmp[16];
    EXPECT_EQ (_vfs->read (tmp, 1, sizeof (tmp), fp), (size_t)0);

    ASSERT_EQ (_vfs->seek (fp, 8 * 1024 * 1024 + 500, SEEK_SET), 0);
    ExpectReadMatches (fp, large_data, 8 * 1024 * 1024 + 500, 1024);

    // Rewind and read from byte 0
    _vfs->rewind (fp);
    EXPECT_EQ (_vfs->tell (fp), 0);
    ExpectReadMatches (fp, large_data, 0, 1024);

    _vfs->close (fp);
    unlink (large_zip.c_str ());
    unlink (large_stub.c_str ());
}

TEST_F (VfsZipTests, test_Seek_DeflatedPastRealStreamEnd_FailsAndKeepsPositionConsistent) {
    const size_t kReal = 1024 * 1024;
    std::vector<uint8_t> data (kReal);
    uint32_t rng = 0x9e3779b9u;
    for (size_t i = 0; i < kReal; i++) {
        if (i >= 4096 && (i / 128) % 2 == 0) {
            data[i] = data[i - 4096];
        }
        else {
            rng ^= rng << 13;
            rng ^= rng >> 17;
            rng ^= rng << 5;
            data[i] = (uint8_t)rng;
        }
    }

    char tmpl[] = "/tmp/ddb_vfs_zip_trunc_XXXXXX";
    int fd = mkstemp (tmpl);
    ASSERT_GE (fd, 0);
    close (fd);
    std::string stub = tmpl;
    std::string path = stub + ".zip";

    int err = 0;
    zip_t *za = zip_open (path.c_str (), ZIP_CREATE | ZIP_TRUNCATE, &err);
    ASSERT_NE (za, nullptr);
    zip_source_t *src = zip_source_buffer (za, data.data (), data.size (), 0);
    ASSERT_NE (src, nullptr);
    zip_int64_t idx = zip_file_add (za, "a.bin", src, ZIP_FL_OVERWRITE);
    ASSERT_GE (idx, 0);
    ASSERT_EQ (zip_set_file_compression (za, (zip_uint64_t)idx, ZIP_CM_DEFLATE, 0), 0);
    ASSERT_EQ (zip_close (za), 0);

    // Patch central directory uncompressed size to 2 MiB while real stream ends at 1 MiB.
    FILE *raw = fopen (path.c_str (), "r+b");
    ASSERT_NE (raw, nullptr);
    fseek (raw, 0, SEEK_END);
    long len = ftell (raw);
    std::vector<uint8_t> zbuf ((size_t)len);
    fseek (raw, 0, SEEK_SET);
    ASSERT_EQ (fread (zbuf.data (), 1, zbuf.size (), raw), zbuf.size ());
    long cd = -1;
    for (long i = len - 4; i >= 0; i--) {
        if (zbuf[i] == 'P' && zbuf[i + 1] == 'K' && zbuf[i + 2] == 1 && zbuf[i + 3] == 2) {
            cd = i;
            break;
        }
    }
    ASSERT_GE (cd, 0);
    uint32_t fake_size = (uint32_t)(2 * kReal);
    uint8_t le[4] = {
        (uint8_t)fake_size,
        (uint8_t)(fake_size >> 8),
        (uint8_t)(fake_size >> 16),
        (uint8_t)(fake_size >> 24),
    };
    fseek (raw, cd + 24, SEEK_SET);
    ASSERT_EQ (fwrite (le, 1, 4, raw), 4u);
    fclose (raw);

    std::string uri = "zip://" + path + ":a.bin";
    DB_FILE *fp = _vfs->open (uri.c_str ());
    ASSERT_NE (fp, nullptr);
    ASSERT_EQ (_vfs->getlength (fp), (int64_t)fake_size);

    uint8_t head[100];
    ASSERT_EQ (_vfs->read (head, 1, sizeof (head), fp), sizeof (head));

    EXPECT_NE (_vfs->seek (fp, (int64_t)(kReal + kReal / 2), SEEK_SET), 0);

    int64_t pos = _vfs->tell (fp);
    ASSERT_GE (pos, 0);
    std::vector<uint8_t> out (256);
    size_t rb = _vfs->read (out.data (), 1, out.size (), fp);
    if (pos < (int64_t)kReal) {
        ASSERT_EQ (rb, out.size ());
        EXPECT_EQ (memcmp (out.data (), data.data () + pos, out.size ()), 0);
    }
    else {
        EXPECT_EQ (rb, 0u);
    }

    // Must recover with a valid seek afterwards
    ASSERT_EQ (_vfs->seek (fp, 5000, SEEK_SET), 0);
    ExpectReadMatches (fp, data, 5000, out.size ());

    _vfs->close (fp);
    unlink (path.c_str ());
    unlink (stub.c_str ());
}

TEST_F (VfsZipTests, test_Seek_DeflatedAfterIOError_RecoversOnTheSameHandle) {
    const size_t kSize = 1024 * 1024;
    std::vector<uint8_t> data (kSize);
    uint32_t rng = 0x2545f491u;
    for (size_t i = 0; i < kSize; i++) {
        rng ^= rng << 13;
        rng ^= rng >> 17;
        rng ^= rng << 5;
        data[i] = (uint8_t)rng;
    }

    zip_t *za = zip_open (_zip_path.c_str (), ZIP_CREATE | ZIP_TRUNCATE, nullptr);
    ASSERT_NE (za, nullptr);
    zip_source_t *src = zip_source_buffer (za, data.data (), data.size (), 0);
    ASSERT_NE (src, nullptr);
    zip_int64_t idx = zip_file_add (za, "a.bin", src, ZIP_FL_OVERWRITE);
    ASSERT_GE (idx, 0);
    ASSERT_EQ (zip_set_file_compression (za, (zip_uint64_t)idx, ZIP_CM_DEFLATE, 0), 0);
    ASSERT_EQ (zip_close (za), 0);

    FILE *raw = fopen (_zip_path.c_str (), "rb");
    ASSERT_NE (raw, nullptr);
    fseek (raw, 0, SEEK_END);
    std::vector<uint8_t> archive ((size_t)ftell (raw));
    fseek (raw, 0, SEEK_SET);
    ASSERT_EQ (fread (archive.data (), 1, archive.size (), raw), archive.size ());
    fclose (raw);

    std::string uri = "zip://" + _zip_path + ":a.bin";
    DB_FILE *fp = _vfs->open (uri.c_str ());
    ASSERT_NE (fp, nullptr);
    ExpectReadMatches (fp, data, 0, 512);

    // Make reads fail by truncating the archive under the open handle
    ASSERT_EQ (truncate (_zip_path.c_str (), (off_t)(archive.size () / 4)), 0);
    EXPECT_NE (_vfs->seek (fp, (int64_t)(kSize * 3 / 4), SEEK_SET), 0);

    // Restore the contents in place, so that the open handle sees them again
    raw = fopen (_zip_path.c_str (), "r+b");
    ASSERT_NE (raw, nullptr);
    ASSERT_EQ (fwrite (archive.data (), 1, archive.size (), raw), archive.size ());
    ASSERT_EQ (fclose (raw), 0);

    // Forward seek
    EXPECT_EQ (_vfs->seek (fp, (int64_t)(kSize / 2), SEEK_SET), 0);
    ExpectReadMatches (fp, data, kSize / 2, 512);

    // Backward seek
    EXPECT_EQ (_vfs->seek (fp, 1000, SEEK_SET), 0);
    ExpectReadMatches (fp, data, 1000, 512);

    _vfs->close (fp);
}
