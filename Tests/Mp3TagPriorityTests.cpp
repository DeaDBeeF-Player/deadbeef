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


// Which values are read from an MP3 file with several tags. The files are made by the tests: a few frames of silence,
// with tags written by junklib.

// (the headers of the player define macros "min" and "max", so they come last)
#include <fstream>
#include <gtest/gtest.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include "conf.h"
#include "junklib.h"
#include "playlist.h"
#include "plmeta.h"
#include "plugins.h"
#include "vfs.h"
#include <deadbeef/common.h>

#ifndef __APPLE__
// on macOS the tests load the plugins of the application, elsewhere the plugin is compiled into them
extern "C" DB_plugin_t *
mp3_load (DB_functions_t *api);
#endif

class Mp3TagPriorityTests: public ::testing::Test {
protected:
    void SetUp() override {
        conf_init ();
        conf_enable_saving (0);
#ifdef __APPLE__
        plugin = (DB_decoder_t *)plug_get_for_id ("stdmpg");
#else
        plugin = (DB_decoder_t *)mp3_load (plug_get_api ());
#endif
        ASSERT_NE(plugin, nullptr);
        ASSERT_NE(mkdtemp (folder), nullptr);
        path = std::string (folder) + "/test.mp3";

        std::string frame ("\xff\xfb\x90\x64", 4);
        frame.resize (417, 0);
        std::ofstream out (path, std::ios::binary);
        for (int i = 0; i < 20; i++) {
            out << frame;
        }
    }

    void TearDown() override {
        unlink (path.c_str ());
        rmdir (folder);
        conf_free ();
    }

    typedef std::initializer_list<std::pair<const char *, const char *>> Fields;

    // Writes one tag of the file, and leaves the other ones as they are
    void writeTag (uint32_t flags, Fields fields, float trackgain = 0) {
        playItem_t *it = pl_item_alloc_init (path.c_str (), "stdmpg");
        for (auto &field : fields) {
            pl_append_meta (it, field.first, field.second);
        }
        if (trackgain != 0) {
            pl_set_item_replaygain (it, DDB_REPLAYGAIN_TRACKGAIN, trackgain);
        }
        ASSERT_EQ(junk_rewrite_tags (it, flags, 4, "cp1252"), 0);
        pl_item_unref (it);
    }

    void id3v2 (Fields fields, float trackgain = 0) {
        writeTag (JUNK_WRITE_ID3V2, fields, trackgain);
    }
    void apev2 (Fields fields, float trackgain = 0) {
        writeTag (JUNK_WRITE_APEV2, fields, trackgain);
    }
    void id3v1 (Fields fields) {
        writeTag (JUNK_WRITE_ID3V1, fields);
    }

    void settings (int write_id3v2, int write_apev2) {
        conf_set_int ("mp3.write_id3v2", write_id3v2);
        conf_set_int ("mp3.write_apev2", write_apev2);
    }

    playItem_t *read () {
        playItem_t *it = pl_item_alloc_init (path.c_str (), "stdmpg");
        EXPECT_EQ(plugin->read_metadata ((DB_playItem_t *)it), 0);
        return it;
    }

    // All values of the field, separated by ";"
    static std::string value (playItem_t *it, const char *key) {
        DB_metaInfo_t *meta = pl_meta_for_key (it, key);
        std::string res;
        if (meta) {
            for (const char *v = meta->value; v < meta->value + meta->valuesize; v += strlen (v) + 1) {
                res += (res.empty () ? "" : ";") + std::string (v);
            }
        }
        return res;
    }

    std::string readValue (const char *key) {
        playItem_t *it = read ();
        std::string res = value (it, key);
        pl_item_unref (it);
        return res;
    }

    DB_decoder_t *plugin;
    char folder[30] = "/tmp/ddb_mp3tags_XXXXXX";
    std::string path;
};

TEST_F(Mp3TagPriorityTests, apev2Only_readsItsValues) {
    apev2 ({{"title", "Ape"}, {"artist", "A"}, {"track", "3"}, {"numtracks", "9"}});

    EXPECT_EQ(readValue ("title"), "Ape");
    EXPECT_EQ(readValue ("artist"), "A");
    EXPECT_EQ(readValue ("track"), "3");
    EXPECT_EQ(readValue ("numtracks"), "9");
}

TEST_F(Mp3TagPriorityTests, id3v2AndApev2_id3v2WinsAndApev2FillsMissingFields) {
    id3v2 ({{"title", "New"}});
    apev2 ({{"title", "Old"}, {"album", "Ape album"}});

    EXPECT_EQ(readValue ("title"), "New");
    EXPECT_EQ(readValue ("album"), "Ape album");
    playItem_t *it = read ();
    EXPECT_EQ(pl_get_item_flags (it) & (DDB_TAG_ID3V24 | DDB_TAG_APEV2), DDB_TAG_ID3V24 | DDB_TAG_APEV2);
    pl_item_unref (it);
}

TEST_F(Mp3TagPriorityTests, bothTagsWritten_id3v2Wins) {
    id3v2 ({{"title", "New"}});
    apev2 ({{"title", "Old"}});
    settings (1, 1);

    EXPECT_EQ(readValue ("title"), "New");
}

TEST_F(Mp3TagPriorityTests, onlyApev2Written_apev2Wins) {
    id3v2 ({{"title", "Old"}, {"album", "Id3 album"}});
    apev2 ({{"title", "New"}});
    settings (0, 1);

    EXPECT_EQ(readValue ("title"), "New");
    EXPECT_EQ(readValue ("album"), "Id3 album");
}

TEST_F(Mp3TagPriorityTests, id3v1_onlyFillsFieldsWhichTheOtherTagsLack) {
    id3v2 ({{"title", "Id3v2"}});
    apev2 ({{"artist", "Ape"}});
    id3v1 ({{"title", "Id3v1"}, {"artist", "Id3v1"}, {"album", "Id3v1"}});

    EXPECT_EQ(readValue ("title"), "Id3v2");
    EXPECT_EQ(readValue ("artist"), "Ape");
    EXPECT_EQ(readValue ("album"), "Id3v1");

    settings (0, 1);
    EXPECT_EQ(readValue ("title"), "Id3v2");
    EXPECT_EQ(readValue ("artist"), "Ape");
}

TEST_F(Mp3TagPriorityTests, severalValuesInOneTag_areAllKept) {
    id3v2 ({{"artist", "A"}, {"artist", "B"}});
    apev2 ({{"artist", "C"}, {"composer", "D"}, {"composer", "E"}});

    EXPECT_EQ(readValue ("artist"), "A;B");
    EXPECT_EQ(readValue ("composer"), "D;E");

    settings (0, 1);
    EXPECT_EQ(readValue ("artist"), "C");
}

TEST_F(Mp3TagPriorityTests, numberAndTotal_areNotTakenFromDifferentTags) {
    id3v2 ({{"track", "3"}, {"disc", "1"}});
    apev2 ({{"track", "5"}, {"numtracks", "12"}, {"disc", "2"}, {"numdiscs", "2"}});
    id3v1 ({{"track", "7"}});

    EXPECT_EQ(readValue ("track"), "3");
    EXPECT_EQ(readValue ("numtracks"), "");
    EXPECT_EQ(readValue ("disc"), "1");
    EXPECT_EQ(readValue ("numdiscs"), "");

    settings (0, 1);
    EXPECT_EQ(readValue ("track"), "5");
    EXPECT_EQ(readValue ("numtracks"), "12");
}

TEST_F(Mp3TagPriorityTests, lyricsUnderTheOtherName_areTheSameField) {
    id3v2 ({{"lyrics", "New text"}});
    apev2 ({{"unsynced lyrics", "Old text"}});

    EXPECT_EQ(readValue ("lyrics"), "New text");
    EXPECT_EQ(readValue ("unsynced lyrics"), "");
}

TEST_F(Mp3TagPriorityTests, replayGain_isTakenFromApev2WhenId3v2HasNone) {
    id3v2 ({{"title", "T"}});
    apev2 ({{"title", "T"}}, -3);

    playItem_t *it = read ();
    EXPECT_FLOAT_EQ(pl_get_item_replaygain (it, DDB_REPLAYGAIN_TRACKGAIN), -3);
    pl_item_unref (it);
}

TEST_F(Mp3TagPriorityTests, replayGainInBothTags_id3v2WinsAsBefore) {
    id3v2 ({{"title", "T"}}, -5);
    apev2 ({{"title", "T"}}, -3);

    for (int write_apev2_only = 0; write_apev2_only < 2; write_apev2_only++) {
        settings (!write_apev2_only, write_apev2_only);
        playItem_t *it = read ();
        EXPECT_FLOAT_EQ(pl_get_item_replaygain (it, DDB_REPLAYGAIN_TRACKGAIN), -5);
        pl_item_unref (it);
    }
}

TEST_F(Mp3TagPriorityTests, editWithDefaultSettings_reloadHasOnlyTheNewValue) {
    apev2 ({{"title", "Title 1"}, {"album", "Album"}});

    playItem_t *it = read ();
    pl_replace_meta (it, "title", "New title");
    EXPECT_EQ(plugin->write_metadata ((DB_playItem_t *)it), 0);
    pl_item_unref (it);

    EXPECT_EQ(readValue ("title"), "New title");
    EXPECT_EQ(readValue ("album"), "Album");
}

TEST_F(Mp3TagPriorityTests, editWhenOnlyApev2IsWritten_reloadHasTheNewValue) {
    id3v2 ({{"title", "Title 1"}});
    apev2 ({{"title", "Title 1"}});
    settings (0, 1);

    playItem_t *it = read ();
    pl_replace_meta (it, "title", "New title");
    EXPECT_EQ(plugin->write_metadata ((DB_playItem_t *)it), 0);
    pl_item_unref (it);

    EXPECT_EQ(readValue ("title"), "New title");
}

TEST_F(Mp3TagPriorityTests, addedFile_hasTheSameValuesAsAReloadedOne) {
    id3v2 ({{"title", "New"}});
    apev2 ({{"title", "Old"}});

    playlist_t *plt = plt_alloc ("test");
    DB_playItem_t *it = plugin->insert ((ddb_playlist_t *)plt, NULL, path.c_str ());
    ASSERT_NE(it, nullptr);
    EXPECT_EQ(value ((playItem_t *)it, "title"), "New");
    plt_unref (plt);
}

static std::string fileSize (const std::string &path) {
    struct stat st = {};
    stat (path.c_str (), &st);
    return std::to_string ((long long)st.st_size);
}

TEST_F(Mp3TagPriorityTests, writeTags_shownFileSizeIsTheNewOne) {
    settings (1, 0);
    const std::string before = fileSize (path);
    playItem_t *it = pl_item_alloc_init (path.c_str (), "stdmpg");
    pl_add_meta (it, ":FILE_SIZE", before.c_str ());
    pl_add_meta (it, "title", "Title");
    EXPECT_EQ(plugin->write_metadata ((DB_playItem_t *)it), 0);
    EXPECT_NE(fileSize (path), before);
    EXPECT_EQ(value (it, ":FILE_SIZE"), fileSize (path));
    pl_item_unref (it);
}

TEST_F(Mp3TagPriorityTests, writeTags_failed_keepsTheShownFileSize) {
    playItem_t *it = pl_item_alloc_init (path.c_str (), "stdmpg");
    pl_add_meta (it, ":FILE_SIZE", "1");
    pl_add_meta (it, "title", "Title");
    ASSERT_EQ(chmod (path.c_str (), 0444), 0);
    if (access (path.c_str (), W_OK) == 0) {
        pl_item_unref (it);
        GTEST_SKIP() << "root can write to all files";
    }
    EXPECT_NE(plugin->write_metadata ((DB_playItem_t *)it), 0);
    EXPECT_EQ(value (it, ":FILE_SIZE"), "1");
    pl_item_unref (it);
}
