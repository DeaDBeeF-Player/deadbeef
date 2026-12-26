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

#include <algorithm>
#include <fcntl.h>
#include <fstream>
#include <gtest/gtest.h>
#include <stdio.h>
#include <string>
#include <unistd.h>
#include <vector>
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

static int
collectFilename (ddb_file_found_data_t *data, void *user_data) {
    static_cast<std::vector<std::string> *> (user_data)->push_back (data->filename);
    return 0;
}

TEST_F(LongPathTests, test_addFolder_pathOfFileTooLong_onlyThisFileIsSkipped) {
    // the paths of the longer names are too long; when they are cut, they are the path of the first file
    LongPath file ("a.xyz");
    file.write ("data");
    int folder = open (file.folder.c_str (), O_RDONLY | O_DIRECTORY);
    ASSERT_GE (folder, 0);
    const char *const others[] = { "a.xyz.cue", "a.xyzabc", "b.xyz" };
    for (const char *name : others) {
        int fd = openat (folder, name, O_WRONLY | O_CREAT, 0644);
        EXPECT_GE (fd, 0) << name;
        close (fd);
    }

    std::vector<std::string> names;
    int filter = register_fileadd_filter (collectFilename, &names);
    playlist_t *plt = plt_alloc ("test");
    plt_insert_dir2 (0, plt, NULL, file.folder.c_str (), NULL, NULL, NULL);
    plt_unref (plt);
    unregister_fileadd_filter (filter);

    for (const char *name : others) {
        unlinkat (folder, name, 0);
    }
    close (folder);

    EXPECT_EQ(names, (std::vector<std::string> { file.folder, file.path, file.folder + "/b.xyz" }));
}

TEST_F(LongPathTests, test_cueWithLongRelativePath_fileIsFound) {
    // about as many bytes as the longest name on Windows needs in UTF-8
    LongPath file ("file.xyz", 800);
    file.write ("data");
    const std::string base = file.path.substr (0, file.path.find ("/ddd"));
    const std::string relative = file.path.substr (base.size () + 1);
    ASSERT_GT (relative.size (), 700);

    for (const char *quote : { "\"", "" }) {
        const std::string cue = base + "/test.cue";
        std::ofstream f (cue);
        f << "FILE " << quote << relative << quote << "\nTRACK 01 AUDIO\nINDEX 01 00:00:00\n";
        f.close ();

        std::vector<std::string> names;
        int filter = register_fileadd_filter (collectFilename, &names);
        playlist_t *plt = plt_alloc ("test");
        plt_insert_file2 (0, plt, NULL, cue.c_str (), NULL, NULL, NULL);
        plt_unref (plt);
        unregister_fileadd_filter (filter);
        unlink (cue.c_str ());

        EXPECT_NE(std::find (names.begin (), names.end (), file.path), names.end ()) << cue;
    }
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
