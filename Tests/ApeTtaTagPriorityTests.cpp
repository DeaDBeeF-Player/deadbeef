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


// Which values are read from APE and TTA files with several tags. The files are made by the tests: headers which the
// plugins accept, a few bytes in place of the audio, and tags written by junklib.

// (the headers of the player define macros "min" and "max", so they come last)
#include <fstream>
#include <gtest/gtest.h>
#include <string>
#include <unistd.h>
#include "conf.h"
#include "junklib.h"
#include "playlist.h"
#include "plmeta.h"
#include "plugins.h"
#include <deadbeef/common.h>

#ifndef __APPLE__
// on macOS the tests load the plugins of the application, elsewhere the plugins are compiled into them
extern "C" DB_plugin_t *
ffap_load (DB_functions_t *api);
extern "C" DB_plugin_t *
tta_load (DB_functions_t *api);
#endif

class ApeTtaTagPriorityTests: public ::testing::Test {
protected:
    void SetUp() override {
        conf_init ();
        conf_enable_saving (0);
#ifdef __APPLE__
        ape = (DB_decoder_t *)plug_get_for_id ("ffap");
        tta = (DB_decoder_t *)plug_get_for_id ("tta");
#else
        ape = (DB_decoder_t *)ffap_load (plug_get_api ());
        tta = (DB_decoder_t *)tta_load (plug_get_api ());
#endif
        ASSERT_NE(ape, nullptr);
        ASSERT_NE(tta, nullptr);
        ASSERT_NE(mkdtemp (folder), nullptr);
    }

    void TearDown() override {
        unlink (path.c_str ());
        rmdir (folder);
        conf_free ();
    }

    static std::string le (uint32_t value, int bytes) {
        std::string res;
        for (int i = 0; i < bytes; i++) {
            res += (char)(value >> (8 * i));
        }
        return res;
    }

    void writeFile (const char *name, const std::string &data) {
        path = std::string (folder) + "/" + name;
        std::ofstream out (path, std::ios::binary);
        out << data;
    }

    // A Monkey's Audio 3.99 file with one frame
    void makeApeFile () {
        std::string data = "MAC " + le (3990, 2) + le (0, 2);
        data += le (52, 4) + le (24, 4) + le (4, 4) + le (0, 4) + le (4, 4) + le (0, 4) + le (0, 4);
        data += std::string (16, '\0'); // MD5
        data += le (1000, 2) + le (0, 2) + le (73728, 4) + le (100, 4) + le (1, 4);
        data += le (16, 2) + le (1, 2) + le (44100, 4);
        data += le (80, 4); // seek table
        data += std::string (4, '\0'); // audio
        writeFile ("test.ape", data);
        plugin = ape;
    }

    static uint32_t crc32 (const std::string &data) {
        uint32_t crc = 0xffffffff;
        for (unsigned char c : data) {
            crc ^= c;
            for (int i = 0; i < 8; i++) {
                crc = (crc >> 1) ^ (0xedb88320 & (0 - (crc & 1)));
            }
        }
        return ~crc;
    }

    // A TTA1 file: mono, 16 bit, one second
    void makeTtaFile () {
        std::string header = "TTA1" + le (1, 2) + le (1, 2) + le (16, 2) + le (44100, 4) + le (44100, 4);
        header += le (crc32 (header), 4);
        writeFile ("test.tta", header + std::string (64, '\0'));
        plugin = tta;
    }

    typedef std::initializer_list<std::pair<const char *, const char *>> Fields;

    // Writes one tag of the file, and leaves the other one as it is
    void writeTag (uint32_t flags, Fields fields) {
        playItem_t *it = pl_item_alloc_init (path.c_str (), plugin->plugin.id);
        for (auto &field : fields) {
            pl_append_meta (it, field.first, field.second);
        }
        ASSERT_EQ(junk_rewrite_tags (it, flags, 4, "cp1252"), 0);
        pl_item_unref (it);
    }

    void id3v2 (Fields fields) {
        writeTag (JUNK_WRITE_ID3V2, fields);
    }
    void apev2 (Fields fields) {
        writeTag (JUNK_WRITE_APEV2, fields);
    }

    void apeWritesOnlyId3v2 () {
        conf_set_int ("ape.write_id3v2", 1);
        conf_set_int ("ape.write_apev2", 0);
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

    // The field of the track which adding the file makes
    std::string insertedValue (const char *key) {
        playlist_t *plt = plt_alloc ("test");
        playItem_t *it = (playItem_t *)plugin->insert ((ddb_playlist_t *)plt, NULL, path.c_str ());
        std::string res = it ? value (it, key) : "not added";
        plt_unref (plt);
        return res;
    }

    // The field of a track after reloading its tags
    std::string reloadedValue (const char *key) {
        playItem_t *it = pl_item_alloc_init (path.c_str (), plugin->plugin.id);
        EXPECT_EQ(plugin->read_metadata ((DB_playItem_t *)it), 0);
        std::string res = value (it, key);
        pl_item_unref (it);
        return res;
    }

    void expectValue (const char *key, const std::string &expected) {
        EXPECT_EQ(insertedValue (key), expected) << "added file, " << key;
        EXPECT_EQ(reloadedValue (key), expected) << "reloaded tags, " << key;
    }

    void editTitle (const char *title) {
        playItem_t *it = pl_item_alloc_init (path.c_str (), plugin->plugin.id);
        ASSERT_EQ(plugin->read_metadata ((DB_playItem_t *)it), 0);
        pl_replace_meta (it, "title", title);
        ASSERT_EQ(plugin->write_metadata ((DB_playItem_t *)it), 0);
        pl_item_unref (it);
    }

    DB_decoder_t *ape;
    DB_decoder_t *tta;
    DB_decoder_t *plugin;
    char folder[30] = "/tmp/ddb_apetta_XXXXXX";
    std::string path;
};

TEST_F(ApeTtaTagPriorityTests, apeWithApev2Only_readsItsValues) {
    makeApeFile ();
    apev2 ({{"title", "Ape"}, {"artist", "A"}, {"artist", "B"}});

    expectValue ("title", "Ape");
    expectValue ("artist", "A;B");
    apeWritesOnlyId3v2 ();
    expectValue ("title", "Ape");
}

TEST_F(ApeTtaTagPriorityTests, apeWithBothTagsAndDefaultSettings_apev2Wins) {
    makeApeFile ();
    id3v2 ({{"title", "Id3v2"}, {"album", "Id3v2 album"}});
    apev2 ({{"title", "Ape"}});

    expectValue ("title", "Ape");
    expectValue ("album", "Id3v2 album");
}

TEST_F(ApeTtaTagPriorityTests, apeWithBothTagsWhenOnlyId3v2IsWritten_id3v2Wins) {
    makeApeFile ();
    id3v2 ({{"title", "Id3v2"}});
    apev2 ({{"title", "Ape"}, {"album", "Ape album"}});
    apeWritesOnlyId3v2 ();

    expectValue ("title", "Id3v2");
    expectValue ("album", "Ape album");
}

TEST_F(ApeTtaTagPriorityTests, apeEditWithDefaultSettings_reloadHasOnlyTheNewValue) {
    makeApeFile ();
    id3v2 ({{"title", "Title 1"}});
    apev2 ({{"title", "Title 1"}});

    editTitle ("New title");

    expectValue ("title", "New title");
}

TEST_F(ApeTtaTagPriorityTests, apeEditWhenOnlyId3v2IsWritten_reloadHasOnlyTheNewValue) {
    makeApeFile ();
    apev2 ({{"title", "Title 1"}});
    apeWritesOnlyId3v2 ();

    editTitle ("New title");

    expectValue ("title", "New title");
}

TEST_F(ApeTtaTagPriorityTests, ttaWithApev2Only_readsItsValues) {
    makeTtaFile ();
    apev2 ({{"title", "Ape"}, {"artist", "A"}, {"artist", "B"}});

    expectValue ("title", "Ape");
    expectValue ("artist", "A;B");
}

TEST_F(ApeTtaTagPriorityTests, ttaWithBothTags_id3v2Wins) {
    makeTtaFile ();
    id3v2 ({{"title", "Id3v2"}});
    apev2 ({{"title", "Ape"}, {"album", "Ape album"}});

    expectValue ("title", "Id3v2");
    expectValue ("album", "Ape album");
}

TEST_F(ApeTtaTagPriorityTests, ttaEdit_reloadHasOnlyTheNewValue) {
    makeTtaFile ();
    id3v2 ({{"title", "Id3v2"}});
    apev2 ({{"title", "Ape"}, {"album", "Ape album"}});

    editTitle ("New title");

    expectValue ("title", "New title");
    expectValue ("album", "Ape album");
}

TEST_F(ApeTtaTagPriorityTests, writeTags_shownFileSizeIsTheNewOne) {
    for (int i = 0; i < 2; i++) {
        if (i == 0) {
            makeApeFile ();
        }
        else {
            unlink (path.c_str ());
            makeTtaFile ();
        }
        SCOPED_TRACE(path);
        playItem_t *it = pl_item_alloc_init (path.c_str (), plugin->plugin.id);
        pl_add_meta (it, ":FILE_SIZE", "1");
        pl_add_meta (it, "title", "Title");
        ASSERT_EQ(plugin->write_metadata ((DB_playItem_t *)it), 0);
        std::ifstream in (path, std::ios::binary | std::ios::ate);
        EXPECT_EQ(std::string (pl_find_meta (it, ":FILE_SIZE")), std::to_string ((long long)in.tellg ()));
        pl_item_unref (it);
    }
}
