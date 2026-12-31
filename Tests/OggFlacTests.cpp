/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors

    This software is provided 'as-is', without any express or implied
    warranty.  In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.

    2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

// FLAC in Ogg files whose header has no sample count, as encoders which can't go back in the file write them. The files
// are made by the tests, from generated noise.

// (the headers of the player define macros "min" and "max", so they come last)
#include <FLAC/metadata.h>
#include <FLAC/stream_encoder.h>
#include <cstring>
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <ogg/ogg.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include "conf.h"
#include "playlist.h"
#include "plmeta.h"
#include "plugins.h"
#include <deadbeef/common.h>

extern "C" DB_plugin_t *
flac_load (DB_functions_t *api);

static const int samplerate = 44100;

class OggFlacTests: public ::testing::Test {
protected:
    void SetUp() override {
        conf_init ();
        conf_enable_saving (0);
        plugin = (DB_decoder_t *)flac_load (plug_get_api ());
        ASSERT_NE(mkdtemp (folder), nullptr);
        path = std::string (folder) + "/test.oga";
        plt = plt_alloc ("test");
    }

    void TearDown() override {
        plt_unref (plt);
        unlink (path.c_str ());
        rmdir (folder);
        conf_free ();
    }

    // Left and right are the halves of the number
    static uint32_t noise (int64_t sample) {
        uint32_t x = (uint32_t)sample * 2654435761u;
        x ^= x >> 15;
        return x * 2246822519u;
    }

    static FLAC__StreamEncoderWriteStatus writeEncoded (const FLAC__StreamEncoder *encoder, const FLAC__byte buffer[], size_t bytes, uint32_t samples, uint32_t frame, void *ctx) {
        ((std::string *)ctx)->append ((const char *)buffer, bytes);
        return FLAC__STREAM_ENCODER_WRITE_STATUS_OK;
    }

    // Returns a stream of noise. The count is written to the header; with 0 it's unknown.
    static std::string stream (int serial, int samples, int count = 0, const char *comment = nullptr) {
        std::string res;
        FLAC__StreamEncoder *encoder = FLAC__stream_encoder_new ();
        FLAC__stream_encoder_set_channels (encoder, 2);
        FLAC__stream_encoder_set_bits_per_sample (encoder, 16);
        FLAC__stream_encoder_set_sample_rate (encoder, samplerate);
        FLAC__stream_encoder_set_total_samples_estimate (encoder, count);
        FLAC__stream_encoder_set_ogg_serial_number (encoder, serial);
        FLAC__StreamMetadata *metadata = FLAC__metadata_object_new (FLAC__METADATA_TYPE_VORBIS_COMMENT);
        if (comment) {
            FLAC__StreamMetadata_VorbisComment_Entry entry = { (FLAC__uint32)strlen (comment), (FLAC__byte *)comment };
            FLAC__metadata_object_vorbiscomment_append_comment (metadata, entry, true);
        }
        FLAC__stream_encoder_set_metadata (encoder, &metadata, 1);
        EXPECT_EQ(FLAC__stream_encoder_init_ogg_stream (encoder, nullptr, writeEncoded, nullptr, nullptr, nullptr, &res), FLAC__STREAM_ENCODER_INIT_STATUS_OK);
        std::vector<FLAC__int32> data;
        for (int i = 0; i < samples; i++) {
            data.push_back ((int16_t)(noise (i) >> 16));
            data.push_back ((int16_t)noise (i));
        }
        EXPECT_TRUE(FLAC__stream_encoder_process_interleaved (encoder, data.data (), samples));
        FLAC__stream_encoder_finish (encoder);
        FLAC__stream_encoder_delete (encoder);
        FLAC__metadata_object_delete (metadata);
        return res;
    }

    // Returns pages of a stream with something else
    static std::string otherPages (int serial, size_t size) {
        std::string res;
        std::string data (1000, 'x');
        ogg_stream_state os;
        ogg_stream_init (&os, serial);
        os.b_o_s = 1; // not the first page
        for (int i = 0; res.size () < size; i++) {
            ogg_packet packet = {};
            packet.packet = (unsigned char *)data.data ();
            packet.bytes = (long)data.size ();
            packet.granulepos = 1000000000 + i;
            packet.packetno = i;
            ogg_stream_packetin (&os, &packet);
            ogg_page page;
            while (ogg_stream_flush (&os, &page)) {
                res.append ((const char *)page.header, page.header_len);
                res.append ((const char *)page.body, page.body_len);
            }
        }
        ogg_stream_clear (&os);
        return res;
    }

    // Returns the positions of the pages
    static std::vector<size_t> pagePositions (const std::string &data) {
        std::vector<size_t> res;
        for (size_t pos = 0; (pos = data.find (std::string ("OggS\0", 5), pos)) != std::string::npos; pos++) {
            res.push_back (pos);
        }
        return res;
    }

    // Adds the file to the playlist, and returns the first track
    playItem_t *insert (const std::string &data) {
        std::ofstream (path, std::ios::binary | std::ios::trunc) << data;
        plt_clear (plt);
        plugin->insert ((ddb_playlist_t *)plt, nullptr, path.c_str ());
        playItem_t *it = plt_get_item_for_idx (plt, 0, PL_MAIN);
        EXPECT_NE(it, nullptr);
        return it;
    }

    // Returns the duration in samples, or -1
    int insertedSamples (const std::string &data) {
        playItem_t *it = insert (data);
        if (!it) {
            return 0;
        }
        float duration = pl_get_item_duration (it);
        pl_item_unref (it);
        return duration < 0 ? -1 : (int)(duration * samplerate + 0.5f);
    }

    char folder[64] = "/tmp/ddb_oggflac_test.XXXXXX";
    std::string path;
    DB_decoder_t *plugin;
    playlist_t *plt;
};

TEST_F(OggFlacTests, test_insert_noSampleCount_hasDurationAndBitrate) {
    for (int samples : { 1, 100, 5000, 30000, 200000 }) {
        playItem_t *it = insert (stream (1, samples));
        ASSERT_NE(it, nullptr);
        EXPECT_NEAR(pl_get_item_duration (it) * samplerate, samples, 0.1f);
        if (samples > 1000) {
            EXPECT_NEAR(pl_find_meta_int (it, ":BITRATE", 0), 1411, 30) << samples;
        }
        pl_item_unref (it);
    }
}

TEST_F(OggFlacTests, test_insert_sampleCountInHeader_isUsed) {
    EXPECT_EQ(insertedSamples (stream (1, 5000, 7000)), 7000);
}

TEST_F(OggFlacTests, test_insert_otherDataAtTheEnd_hasDuration) {
    for (int samples : { 5000, 200000 }) {
        const std::string data = stream (1, samples);
        EXPECT_EQ(insertedSamples (data + "x"), samples);
        EXPECT_EQ(insertedSamples (data + "TAG" + std::string (125, ' ')), samples);
        EXPECT_EQ(insertedSamples (data + std::string (100000, '\0')), samples);
    }
}

TEST_F(OggFlacTests, test_insert_lastPagesOfOtherStream_hasDuration) {
    // up to 1 MB of them
    for (size_t size : { 3000, 200000, 900000 }) {
        EXPECT_EQ(insertedSamples (stream (1, 200000) + otherPages (2, size)), 200000) << size;
    }
    EXPECT_EQ(insertedSamples (stream (1, 200000) + otherPages (2, 1100000)), -1);
}

TEST_F(OggFlacTests, test_insert_chainedFile_hasDurationOfFirstStreamOrNone) {
    // only the first one is played
    EXPECT_EQ(insertedSamples (stream (1, 200000) + stream (2, 10000)), 200000);
    EXPECT_EQ(insertedSamples (stream (1, 5000) + stream (2, 10000)), 5000);
    EXPECT_EQ(insertedSamples (stream (1, 200000) + stream (2, 400000)), -1);
}

TEST_F(OggFlacTests, test_insert_incompleteFile_hasDurationOfCompletePages) {
    const std::string data = stream (1, 200000);
    const std::vector<size_t> pages = pagePositions (data);
    const int whole = insertedSamples (data.substr (0, pages.back ()));
    EXPECT_LT(whole, 200000);
    EXPECT_GT(whole, 180000);
    EXPECT_EQ(insertedSamples (data.substr (0, data.size () - 1)), whole);

    std::string damaged = data;
    damaged[pages.back () + 100] ^= 1;
    EXPECT_EQ(insertedSamples (damaged), whole);
}

TEST_F(OggFlacTests, test_insert_wrongPositionInLastPage_hasDuration) {
    std::string data = stream (1, 200000);
    ogg_page page;
    const size_t pos = pagePositions (data).back ();
    page.header = (unsigned char *)&data[pos];
    page.header_len = 27 + (unsigned char)data[pos + 26];
    page.body = page.header + page.header_len;
    page.body_len = (long)(data.size () - pos - page.header_len);
    for (char value : { '\xff', '\x7f' }) { // -1, and an extremely late one
        memset (&data[pos + 6], '\xff', 8);
        data[pos + 13] = value;
        ogg_page_checksum_set (&page);
        EXPECT_EQ(insertedSamples (data), 200000);
    }
}

TEST_F(OggFlacTests, test_insert_beginningIsMissing_hasNoDuration) {
    // the samples are counted from the beginning of the longer stream
    const std::string data = stream (1, 200000);
    const std::vector<size_t> pages = pagePositions (data);
    EXPECT_EQ(insertedSamples (data.substr (0, pages[2]) + data.substr (pages[4])), -1);
}

TEST_F(OggFlacTests, test_insert_cuesheet_tracksHaveLengths) {
    const char *cuesheet = "CUESHEET=FILE \"test.oga\" WAVE\n"
        "  TRACK 01 AUDIO\n    TITLE \"One\"\n    INDEX 01 00:00:00\n"
        "  TRACK 02 AUDIO\n    TITLE \"Two\"\n    INDEX 01 00:01:00\n"
        "  TRACK 03 AUDIO\n    TITLE \"Three\"\n    INDEX 01 00:03:00\n";
    const int samples = 200000;
    playItem_t *first = insert (stream (1, samples, 0, cuesheet));
    ASSERT_NE(first, nullptr);
    pl_item_unref (first);
    ASSERT_EQ(plt_get_item_count (plt, PL_MAIN), 3);
    const int starts[] = { 0, samplerate, 3 * samplerate, samples };
    for (int i = 0; i < 3; i++) {
        playItem_t *it = plt_get_item_for_idx (plt, i, PL_MAIN);
        EXPECT_EQ(pl_item_get_startsample (it), starts[i]);
        EXPECT_EQ(pl_item_get_endsample (it), starts[i + 1] - 1);
        EXPECT_NEAR(pl_get_item_duration (it) * samplerate, starts[i + 1] - starts[i], 0.1f);

        // plays exactly this part
        DB_fileinfo_t *info = plugin->open (0);
        ASSERT_EQ(plugin->init (info, (DB_playItem_t *)it), 0);
        int64_t position = starts[i];
        int16_t buffer[2000];
        int bytes;
        while ((bytes = plugin->read (info, (char *)buffer, sizeof (buffer))) > 0) {
            ASSERT_EQ(buffer[0], (int16_t)(noise (position) >> 16));
            position += bytes / 4;
        }
        EXPECT_EQ(position, starts[i + 1]);
        plugin->free (info);
        pl_item_unref (it);
    }
}

// The same for plain FLAC: a header without padding, so that a new file with the tags would replace the old one
TEST_F(OggFlacTests, test_writeTags_readOnlyFile_failsAndKeepsFile) {
    const std::string plain = std::string ("fLaC\x80\0\0\x22\x10\0\x10\0\0\0\0\0\0\0\x0a\xc4\x42\xf0", 22) + std::string (20, '\0');
    for (const std::string &data : { plain, stream (1, 5000, 5000) }) {
        std::ofstream (path, std::ios::binary | std::ios::trunc) << data;
        playItem_t *it = pl_item_alloc_init (path.c_str (), "stdflac");
        pl_add_meta (it, "title", "Title");
        ASSERT_EQ(chmod (path.c_str (), 0444), 0);
        const bool isRoot = access (path.c_str (), W_OK) == 0;
        if (!isRoot) {
            EXPECT_EQ(plugin->write_metadata ((DB_playItem_t *)it), -1);
            std::ifstream file (path, std::ios::binary);
            EXPECT_TRUE(std::string (std::istreambuf_iterator<char> (file), std::istreambuf_iterator<char> ()) == data);
        }

        // the only reason was the permission
        ASSERT_EQ(chmod (path.c_str (), 0644), 0);
        EXPECT_EQ(plugin->write_metadata ((DB_playItem_t *)it), 0);
        pl_item_unref (it);
        if (isRoot) {
            GTEST_SKIP() << "root can write to all files";
        }
    }
}

// The target of the link is relative to its folder, which isn't the current one
TEST_F(OggFlacTests, test_writeTags_link_staysAndItsFileGetsTheTags) {
    const std::string plain = std::string ("fLaC\x80\0\0\x22\x10\0\x10\0\0\0\0\0\0\0\x0a\xc4\x42\xf0", 22) + std::string (20, '\0');
    const std::string link = std::string (folder) + "/link.oga";
    for (const std::string &data : { plain, stream (1, 5000, 5000) }) {
        for (const std::string &target : { std::string ("test.oga"), path }) {
            SCOPED_TRACE(target);
            std::ofstream (path, std::ios::binary | std::ios::trunc) << data;
            ASSERT_EQ(symlink (target.c_str (), link.c_str ()), 0);
            playItem_t *it = pl_item_alloc_init (link.c_str (), "stdflac");
            pl_add_meta (it, "title", "New title");
            EXPECT_EQ(plugin->write_metadata ((DB_playItem_t *)it), 0);
            pl_item_unref (it);

            char text[PATH_MAX] = "";
            EXPECT_GT(readlink (link.c_str (), text, sizeof (text) - 1), 0);
            EXPECT_EQ(text, target);
            std::ifstream file (path, std::ios::binary);
            const std::string written ((std::istreambuf_iterator<char> (file)), std::istreambuf_iterator<char> ());
            EXPECT_NE(written.find ("New title"), std::string::npos);
            unlink (link.c_str ());
        }
    }
}

TEST_F(OggFlacTests, test_seek_noSampleCount_playsFromThereToTheEnd) {
    const int samples = 200000;
    playItem_t *it = insert (stream (1, samples));
    ASSERT_NE(it, nullptr);
    DB_fileinfo_t *info = plugin->open (0);
    ASSERT_EQ(plugin->init (info, (DB_playItem_t *)it), 0);
    for (int position : { 100000, 0, 1, 5000, samples - 5000, samples - 100, samples - 1, 60000 }) {
        ASSERT_EQ(plugin->seek_sample (info, position), 0) << position;
        int16_t buffer[2000];
        int bytes;
        int current = position;
        while ((bytes = plugin->read (info, (char *)buffer, sizeof (buffer))) > 0) {
            ASSERT_EQ(buffer[0], (int16_t)(noise (current) >> 16)) << position;
            ASSERT_EQ(buffer[1], (int16_t)noise (current)) << position;
            current += bytes / 4;
        }
        EXPECT_EQ(current, samples) << position;
    }
    plugin->free (info);
    pl_item_unref (it);
}

TEST_F(OggFlacTests, test_writeTags_shownFileSizeIsTheNewOne_orStaysWhenItFails) {
    const std::string plain = std::string ("fLaC\x80\0\0\x22\x10\0\x10\0\0\0\0\0\0\0\x0a\xc4\x42\xf0", 22) + std::string (20, '\0');
    for (const std::string &data : { plain, stream (1, 5000, 5000) }) {
        std::ofstream (path, std::ios::binary | std::ios::trunc) << data;
        playItem_t *it = pl_item_alloc_init (path.c_str (), "stdflac");
        pl_add_meta (it, ":FILE_SIZE", "1");
        pl_add_meta (it, "title", "A title which makes the file larger");

        ASSERT_EQ(chmod (path.c_str (), 0444), 0);
        if (access (path.c_str (), W_OK) != 0) { // root can write to all files
            EXPECT_EQ(plugin->write_metadata ((DB_playItem_t *)it), -1);
            EXPECT_STREQ(pl_find_meta (it, ":FILE_SIZE"), "1");
        }
        ASSERT_EQ(chmod (path.c_str (), 0644), 0);

        ASSERT_EQ(plugin->write_metadata ((DB_playItem_t *)it), 0);
        struct stat st;
        ASSERT_EQ(stat (path.c_str (), &st), 0);
        EXPECT_EQ(std::string (pl_find_meta (it, ":FILE_SIZE")), std::to_string ((long long)st.st_size));
        pl_item_unref (it);
    }
}
