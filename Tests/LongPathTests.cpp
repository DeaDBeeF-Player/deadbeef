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

// Files with the longest path which the system can open. The name of the temporary file, with a suffix after the name of
// the file, doesn't fit then: when it's cut, it's the name of the file itself.

#include <gtest/gtest.h>
#include <stdio.h>
#include <string>
#include "LongPath.h"
#include "conf.h"
#include "junklib.h"
#include "logger.h"
#include "playlist.h"
#include "plmeta.h"
#include "pltmeta.h"
#include <deadbeef/common.h>

extern "C" int
streamer_dsp_chain_save_internal (const char *fname, struct ddb_dsp_context_s *chain);

class LongPathTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
    }

    void TearDown () override {
        conf_enable_saving (0);
        conf_free ();
        ddb_logger_free ();
    }
};

TEST_F(LongPathTests, test_writeTags_noSpaceForTemporaryName_fileStays) {
    LongPath file ("test.mp3");
    const std::string data (2000, 'a');
    file.write (data);

    playItem_t *it = pl_item_alloc_init (file.path.c_str (), "stdmpg");
    pl_add_meta (it, "title", "title");
    EXPECT_NE(junk_rewrite_tags (it, JUNK_WRITE_ID3V2, 4, NULL), 0);
    pl_item_unref (it);

    EXPECT_EQ(file.read (), data);
}

TEST_F(LongPathTests, test_savePlaylist_noSpaceForTemporaryName_fileStays) {
    LongPath file ("test.dbpl");
    file.write ("the old playlist");

    playlist_t *plt = plt_alloc ("test");
    EXPECT_NE(plt_save (plt, NULL, NULL, file.path.c_str (), NULL, NULL, NULL), 0);
    plt_unref (plt);

    EXPECT_EQ(file.read (), "the old playlist");
}

TEST_F(LongPathTests, test_saveDspChain_noSpaceForTemporaryName_fileStays) {
    LongPath file ("dspconfig");
    file.write ("the old chain");

    EXPECT_NE(streamer_dsp_chain_save_internal (file.path.c_str (), NULL), 0);

    EXPECT_EQ(file.read (), "the old chain");
}

TEST_F(LongPathTests, test_saveConfig_noSpaceForTemporaryName_fileStays) {
    LongPath file ("config");
    file.write ("the old config");
    char savedConfDir[PATH_MAX];
    char savedStateDir[PATH_MAX];
    memcpy (savedConfDir, dbconfdir, sizeof (savedConfDir));
    memcpy (savedStateDir, dbstatedir, sizeof (savedStateDir));
    snprintf (dbconfdir, sizeof (dbconfdir), "%s", file.folder.c_str ());
    snprintf (dbstatedir, sizeof (dbstatedir), "%s", file.folder.c_str ());

    conf_enable_saving (1);
    conf_set_str ("test.key", "value");
    EXPECT_NE(conf_save (), 0);
    conf_enable_saving (0);

    memcpy (dbconfdir, savedConfDir, sizeof (dbconfdir));
    memcpy (dbstatedir, savedStateDir, sizeof (dbstatedir));
    EXPECT_EQ(file.read (), "the old config");
}

// Returns what a function which copies a value writes into a buffer of 8 bytes, with the bytes after it
template <typename F> static std::string
copiedValue (F copy) {
    char buffer[17] = "################";
    copy (buffer, 8);
    return std::string (buffer, 16);
}

TEST_F(LongPathTests, test_getMeta_valueLongerThanBuffer_endsWithZero) {
    playItem_t *it = pl_item_alloc ();
    playlist_t *plt = plt_alloc ("test");
    const std::string longer = std::string ("1234567\0", 8) + "########";
    for (const char *value : { "12345678", "123456789" }) {
        pl_replace_meta (it, "title", value);
        plt_replace_meta (plt, "title", value);
        EXPECT_EQ(copiedValue ([&] (char *s, int n) { pl_get_meta (it, "title", s, n); }), longer);
        EXPECT_EQ(copiedValue ([&] (char *s, int n) { pl_get_meta_raw (it, "title", s, n); }), longer);
        EXPECT_EQ(copiedValue ([&] (char *s, int n) { pl_get_meta_with_override (it, "title", s, n); }), longer);
        EXPECT_EQ(copiedValue ([&] (char *s, int n) { plt_get_meta (plt, "title", s, n); }), longer);
    }
    plt_unref (plt);
    pl_item_unref (it);
}

TEST_F(LongPathTests, test_getMeta_valueFits_isWhole) {
    playItem_t *it = pl_item_alloc ();
    playlist_t *plt = plt_alloc ("test");
    const std::string whole = std::string ("1234567\0", 8) + "########";
    pl_replace_meta (it, "title", "1234567");
    plt_replace_meta (plt, "title", "1234567");
    EXPECT_EQ(copiedValue ([&] (char *s, int n) { pl_get_meta (it, "title", s, n); }), whole);
    EXPECT_EQ(copiedValue ([&] (char *s, int n) { pl_get_meta_raw (it, "title", s, n); }), whole);
    EXPECT_EQ(copiedValue ([&] (char *s, int n) { pl_get_meta_with_override (it, "title", s, n); }), whole);
    EXPECT_EQ(copiedValue ([&] (char *s, int n) { plt_get_meta (plt, "title", s, n); }), whole);
    plt_unref (plt);
    pl_item_unref (it);
}
