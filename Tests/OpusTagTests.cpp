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


// The tags and ReplayGain values of Opus files, also of chained ones. The files are made by the tests: streams with the smallest possible headers, and a few
// packets of silence.

// (the headers of the player define macros "min" and "max", so they come last)
#include <fstream>
#include <gtest/gtest.h>
#include <iterator>
#include <opusfile.h>
#include <string>
#include <unistd.h>
#include <vector>
#include <ogg/ogg.h>
#include "conf.h"
#include "playlist.h"
#include "plmeta.h"
#include "plugins.h"
#include <deadbeef/common.h>

extern "C" DB_plugin_t *
opus_load (DB_functions_t *api);

typedef std::vector<std::string> Comments;

class OpusTagTests: public ::testing::Test {
protected:
    void SetUp() override {
        conf_init ();
        conf_enable_saving (0);
        plugin = (DB_decoder_t *)opus_load (plug_get_api ());
        ASSERT_NE(mkdtemp (folder), nullptr);
        path = std::string (folder) + "/test.opus";
        it = pl_item_alloc_init (path.c_str (), "opus");
    }

    void TearDown() override {
        pl_item_unref (it);
        unlink (path.c_str ());
        rmdir (folder);
        conf_free ();
    }

    static std::string le32 (uint32_t value) {
        std::string res;
        for (int i = 0; i < 4; i++) {
            res += (char)(value >> (8 * i));
        }
        return res;
    }

    static void addPacket (ogg_stream_state *os, const std::string &data, int number, ogg_int64_t position, bool last) {
        ogg_packet packet = {};
        packet.packet = (unsigned char *)data.data ();
        packet.bytes = (long)data.size ();
        packet.b_o_s = number == 0;
        packet.e_o_s = last;
        packet.granulepos = position;
        packet.packetno = number;
        ogg_stream_packetin (os, &packet);
    }

    static std::string pages (ogg_stream_state *os) {
        std::string res;
        ogg_page page;
        while (ogg_stream_flush (os, &page)) {
            res.append ((const char *)page.header, page.header_len);
            res.append ((const char *)page.body, page.body_len);
        }
        return res;
    }

    // Returns a complete mono stream
    static std::string stream (int serial, const Comments &comments, int outputGain = 0) {
        const std::string head = std::string ("OpusHead\x01\x01\0\0", 12) + le32 (48000)
            + le32 ((uint16_t)outputGain).substr (0, 2) + std::string (1, '\0');
        std::string tags = "OpusTags" + le32 (6) + "vendor" + le32 ((uint32_t)comments.size ());
        for (const std::string &comment : comments) {
            tags += le32 ((uint32_t)comment.size ()) + comment;
        }

        ogg_stream_state os;
        ogg_stream_init (&os, serial);
        addPacket (&os, head, 0, 0, false);
        std::string res = pages (&os);
        addPacket (&os, tags, 1, 0, false);
        res += pages (&os);
        for (int i = 0; i < 4; i++) {
            addPacket (&os, "\xf8\xff\xfe", 2 + i, (i + 1) * 960, i == 3);
        }
        res += pages (&os);
        ogg_stream_clear (&os);
        return res;
    }

    void writeFile (const std::string &data) {
        std::ofstream f (path, std::ios::binary | std::ios::trunc);
        f << data;
    }

    std::string fileContent () {
        std::ifstream f (path, std::ios::binary);
        return std::string (std::istreambuf_iterator<char> (f), std::istreambuf_iterator<char> ());
    }

    Comments readComments (int link) {
        Comments res;
        int error = 0;
        OggOpusFile *file = op_open_file (path.c_str (), &error);
        if (!file) {
            ADD_FAILURE() << "not an Opus file: " << error;
            return res;
        }
        const OpusTags *tags = op_tags (file, link);
        for (int i = 0; tags && i < tags->comments; i++) {
            res.push_back (std::string (tags->user_comments[i], tags->comment_lengths[i]));
        }
        op_free (file);
        return res;
    }

    // Loads the tags of one part of the file, as for the track of that part
    void readPart (int link) {
        pl_set_meta_int (it, ":TRACKNUM", link);
        pl_set_item_flags (it, DDB_IS_SUBTRACK);
        ASSERT_EQ(plugin->read_metadata ((DB_playItem_t *)it), 0);
    }

    int writeTags () {
        return plugin->write_metadata ((DB_playItem_t *)it);
    }

    char folder[64] = "/tmp/ddb_opus_test.XXXXXX";
    std::string path;
    DB_decoder_t *plugin;
    playItem_t *it;

    const std::string pictures[3] = {
        "METADATA_BLOCK_PICTURE=" + std::string (100000, 'A'),
        "METADATA_BLOCK_PICTURE=" + std::string (300, 'B'),
        "METADATA_BLOCK_PICTURE=" + std::string (300, 'C'),
    };
};

TEST_F(OpusTagTests, test_writeTags_partOfChainedFile_changesOnlyThatPart) {
    const std::string parts[] = {
        stream (1, {"TITLE=One", pictures[0]}),
        stream (2, {"TITLE=Two", pictures[1]}),
        stream (3, {"TITLE=Three", pictures[2]}),
    };
    const char *titles[] = {"One", "Two", "Three"};
    for (int link = 0; link < 3; link++) {
        SCOPED_TRACE(link);
        writeFile (parts[0] + parts[1] + parts[2]);
        readPart (link);
        pl_replace_meta (it, "title", "New");
        ASSERT_EQ(writeTags (), 0);

        std::string before, after;
        for (int i = 0; i < 3; i++) {
            if (i != link) {
                (i < link ? before : after) += parts[i];
            }
        }
        const std::string data = fileContent ();
        ASSERT_GE(data.size (), before.size () + after.size ());
        EXPECT_TRUE(data.compare (0, before.size (), before) == 0);
        EXPECT_TRUE(data.compare (data.size () - after.size (), after.size (), after) == 0);

        for (int i = 0; i < 3; i++) {
            const Comments comments = readComments (i);
            const std::string title = std::string ("title=") + (i == link ? "New" : titles[i]);
            int found = 0, foundPicture = 0, pictureCount = 0;
            for (const std::string &comment : comments) {
                found += !strcasecmp (comment.c_str (), title.c_str ());
                foundPicture += comment == pictures[i];
                pictureCount += !strncasecmp (comment.c_str (), "METADATA_BLOCK_PICTURE=", 23);
            }
            EXPECT_EQ(found, 1);
            EXPECT_EQ(foundPicture, 1);
            EXPECT_EQ(pictureCount, 1);
        }
    }
}

TEST_F(OpusTagTests, test_writeTags_partWhichTheFileDoesNotHave_fails) {
    const std::string data = stream (1, {"TITLE=One"}) + stream (2, {"TITLE=Two"});
    writeFile (data);
    readPart (1);
    pl_set_meta_int (it, ":TRACKNUM", 2);
    EXPECT_NE(writeTags (), 0);
    EXPECT_TRUE(fileContent () == data);
}

// ReplayGain: the output gain of the header, and the R128 tags which are relative to it, both in 1/256 dB.
// The reference level of ReplayGain is 5 dB above the one of R128.
class OpusGainTests: public OpusTagTests {
protected:
    // Makes a file and loads its tags into the track
    void load (int outputGain, const Comments &comments = {}) {
        writeFile (stream (1, comments, outputGain));
        reload ();
    }

    void reload () {
        ASSERT_EQ(plugin->read_metadata ((DB_playItem_t *)it), 0);
    }

    void editTitleAndSave () {
        pl_replace_meta (it, "title", "New");
        ASSERT_EQ(writeTags (), 0);
    }

    int outputGain () {
        int error = 0;
        OggOpusFile *file = op_open_file (path.c_str (), &error);
        if (!file) {
            ADD_FAILURE() << "not an Opus file: " << error;
            return 0;
        }
        const int res = op_head (file, 0)->output_gain;
        op_free (file);
        return res;
    }

    // The value of the tag in the file, or "none"
    std::string tag (const std::string &name) {
        std::string res;
        for (const std::string &comment : readComments (0)) {
            if (!strncasecmp (comment.c_str (), (name + "=").c_str (), name.size () + 1)) {
                res += (res.empty () ? "" : ";") + comment.substr (name.size () + 1);
            }
        }
        return res.empty () ? "none" : res;
    }

    // The ReplayGain value of the track, or "none"
    std::string gain (const char *key) {
        const char *value = pl_find_meta (it, key);
        return value ? value : "none";
    }
    std::string trackGain () {
        return gain (":REPLAYGAIN_TRACKGAIN");
    }
    std::string albumGain () {
        return gain (":REPLAYGAIN_ALBUMGAIN");
    }
};

TEST_F(OpusGainTests, writeAlbumGain_differenceIsRoundedToTheFraction) {
    load (0);
    pl_set_item_replaygain (it, DDB_REPLAYGAIN_TRACKGAIN, -6.5f);
    pl_set_item_replaygain (it, DDB_REPLAYGAIN_ALBUMGAIN, -4.32f);
    ASSERT_EQ(writeTags (), 0);
    EXPECT_EQ(tag ("R128_ALBUM_GAIN"), "558"); // (-4.32 + 6.5) * 256 = 558.08
    reload ();
    EXPECT_EQ(albumGain (), "-4.32 dB");
}

TEST_F(OpusGainTests, writeAlbumGain_farFromTrackGain_staysInTheRangeOfTheTag) {
    load (0);
    pl_set_item_replaygain (it, DDB_REPLAYGAIN_TRACKGAIN, 100);
    pl_set_item_replaygain (it, DDB_REPLAYGAIN_ALBUMGAIN, -100);
    ASSERT_EQ(writeTags (), 0);
    EXPECT_EQ(tag ("R128_ALBUM_GAIN"), "-32768");
}

TEST_F(OpusGainTests, editTitle_headerGainWithoutR128Tags_keepsHeaderAndValues) {
    load (-2000);
    EXPECT_EQ(trackGain (), "none");
    EXPECT_EQ(albumGain (), "-2.81 dB");
    for (int i = 0; i < 2; i++) {
        editTitleAndSave ();
        EXPECT_EQ(outputGain (), -2000);
        EXPECT_EQ(tag ("R128_TRACK_GAIN"), "none");
        EXPECT_EQ(tag ("R128_ALBUM_GAIN"), "none");
        reload ();
        EXPECT_EQ(trackGain (), "none");
        EXPECT_EQ(albumGain (), "-2.81 dB");
    }
}

TEST_F(OpusGainTests, editTitle_headerGainAndR128Tags_keepsThemAll) {
    load (512, {"R128_TRACK_GAIN=-1001", "R128_ALBUM_GAIN=-301"});
    const std::string track = trackGain (), album = albumGain ();
    for (int i = 0; i < 2; i++) {
        editTitleAndSave ();
        EXPECT_EQ(outputGain (), 512);
        EXPECT_EQ(tag ("R128_TRACK_GAIN"), "-1001");
        EXPECT_EQ(tag ("R128_ALBUM_GAIN"), "-301");
        reload ();
        EXPECT_EQ(trackGain (), track);
        EXPECT_EQ(albumGain (), album);
    }
}

// The sum of header and tag is 0 here, which is a value as any other: 5 dB of ReplayGain
TEST_F(OpusGainTests, editTitle_r128TagWhichCancelsTheHeaderGain_keepsBoth) {
    load (256, {"R128_TRACK_GAIN=-256"});
    EXPECT_EQ(trackGain (), "5.00 dB");
    editTitleAndSave ();
    EXPECT_EQ(outputGain (), 256);
    EXPECT_EQ(tag ("R128_TRACK_GAIN"), "-256");
    reload ();
    EXPECT_EQ(trackGain (), "5.00 dB");
}

// The playlist file doesn't keep a gain of 0 dB, so a track which was loaded from it lacks that value
TEST_F(OpusGainTests, editTitle_valueOfZeroWhichThePlaylistDidNotKeep_keepsTheHeader) {
    load (-1280);
    EXPECT_EQ(albumGain (), "0.00 dB");
    pl_delete_meta (it, ":REPLAYGAIN_ALBUMGAIN");
    editTitleAndSave ();
    EXPECT_EQ(outputGain (), -1280);
}

// As the ReplayGain scanner does it: the track gain goes into the header, for the players which don't read the tags
TEST_F(OpusGainTests, writeNewValues_trackGainGoesIntoTheHeader) {
    load (512, {"R128_TRACK_GAIN=-1001"});
    pl_set_item_replaygain (it, DDB_REPLAYGAIN_TRACKGAIN, -6.5f);
    pl_set_item_replaygain (it, DDB_REPLAYGAIN_ALBUMGAIN, -4.32f);
    ASSERT_EQ(writeTags (), 0);
    EXPECT_EQ(outputGain (), -2944); // (-6.5 - 5) * 256
    EXPECT_EQ(tag ("R128_TRACK_GAIN"), "0");
    EXPECT_EQ(tag ("R128_ALBUM_GAIN"), "558"); // (-4.32 + 6.5) * 256 = 558.08
    for (int i = 0; i < 2; i++) {
        reload ();
        EXPECT_EQ(trackGain (), "-6.50 dB");
        EXPECT_EQ(albumGain (), "-4.32 dB");
        editTitleAndSave ();
        EXPECT_EQ(outputGain (), -2944);
        EXPECT_EQ(tag ("R128_ALBUM_GAIN"), "558");
    }
}

TEST_F(OpusGainTests, writeNewAlbumGain_keepsHeaderAndTrackGain) {
    load (512, {"R128_TRACK_GAIN=-1001"});
    pl_set_item_replaygain (it, DDB_REPLAYGAIN_ALBUMGAIN, -4.32f);
    ASSERT_EQ(writeTags (), 0);
    EXPECT_EQ(outputGain (), 512);
    EXPECT_EQ(tag ("R128_TRACK_GAIN"), "-1001");
    EXPECT_EQ(tag ("R128_ALBUM_GAIN"), "-2898"); // (-4.32 - 5) * 256 - 512 = -2897.92
    reload ();
    EXPECT_EQ(albumGain (), "-4.32 dB");
}

TEST_F(OpusGainTests, writeAlbumGainWithoutTrackGain_readsTheSameValue) {
    load (0);
    pl_set_item_replaygain (it, DDB_REPLAYGAIN_ALBUMGAIN, -4.32f);
    ASSERT_EQ(writeTags (), 0);
    EXPECT_EQ(outputGain (), 0);
    reload ();
    EXPECT_EQ(trackGain (), "none");
    EXPECT_EQ(albumGain (), "-4.32 dB");
}

TEST_F(OpusGainTests, writeHugeValues_staysInTheRangeOfTheFields) {
    load (0);
    pl_set_item_replaygain (it, DDB_REPLAYGAIN_TRACKGAIN, 200);
    pl_set_item_replaygain (it, DDB_REPLAYGAIN_ALBUMGAIN, -200);
    ASSERT_EQ(writeTags (), 0);
    EXPECT_EQ(outputGain (), 32767);
    EXPECT_EQ(tag ("R128_ALBUM_GAIN"), "-32768");
}

TEST_F(OpusGainTests, writeRemovedValues_removesHeaderGainAndTags) {
    load (512, {"R128_TRACK_GAIN=-1001", "R128_ALBUM_GAIN=-301"});
    pl_delete_meta (it, ":REPLAYGAIN_TRACKGAIN");
    pl_delete_meta (it, ":REPLAYGAIN_ALBUMGAIN");
    ASSERT_EQ(writeTags (), 0);
    EXPECT_EQ(outputGain (), 0);
    EXPECT_EQ(tag ("R128_TRACK_GAIN"), "none");
    EXPECT_EQ(tag ("R128_ALBUM_GAIN"), "none");
    reload ();
    EXPECT_EQ(trackGain (), "none");
    EXPECT_EQ(albumGain (), "none");
}

// A file of 10 GB or more. The size is reported by the player, so the file doesn't have to be that large.
static DB_functions_t largeFileApi;

static int64_t largeFileLength (DB_FILE *stream) {
    return INT64_MAX;
}

TEST_F(OpusTagTests, test_insert_hugeFile_hasTheWholeFileSize) {
    largeFileApi = *plug_get_api ();
    largeFileApi.fgetlength = largeFileLength;
    plugin = (DB_decoder_t *)opus_load (&largeFileApi);
    writeFile (stream (1, {"TITLE=One"}));

    playlist_t *plt = plt_alloc ("test");
    plugin->insert ((ddb_playlist_t *)plt, nullptr, path.c_str ());
    playItem_t *first = plt_get_first (plt, PL_MAIN);
    ASSERT_NE(first, nullptr);
    EXPECT_STREQ(pl_find_meta (first, ":FILE_SIZE"), "9223372036854775807");
    pl_item_unref (first);
    plt_unref (plt);

    opus_load (plug_get_api ()); // the plugin keeps the pointer
}
