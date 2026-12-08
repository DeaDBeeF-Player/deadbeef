#include <cstdio>
#include <cstdlib>
#include <cstring>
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

    void SetUp () override {
        _vfs = (DB_vfs_t *)vfs_zip_load (nullptr);
        ASSERT_NE (_vfs, nullptr);

        _stored_data.resize (kPayloadSize);
        _deflated_data.resize (kPayloadSize);
        for (size_t i = 0; i < kPayloadSize; i++) {
            _stored_data[i] = (uint8_t)((i * 131 + 17) & 0xff);
            _deflated_data[i] = (uint8_t)((i * 73 + 53) & 0xff);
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

        ASSERT_EQ (zip_close (za), 0);

        _stored_uri = "zip://" + _zip_path + ":stored.bin";
        _deflated_uri = "zip://" + _zip_path + ":deflated.bin";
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
    std::vector<uint8_t> _stored_data;
    std::vector<uint8_t> _deflated_data;
};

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

    // Backward seek outside cache (triggers legacy reopen + skip)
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
