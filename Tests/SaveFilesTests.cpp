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

// How the player saves its files (settings, playlists, presets, tags): a symbolic link stays a link, and its file gets the
// new content; and when the new file can't be written, the old one stays, the error is reported, and nothing is left behind.

// (the headers of the player define macros "min" and "max", so they come last)
#include <atomic>
#include <thread>
#include "SaveFiles.h"
#include "junklib.h"
#include "playlist.h"
#include "plmeta.h"
#include "pltmeta.h"
#include "../plugins/m3u/m3u.h"
#include "../shared/scriptable/scriptable.h"
#include "../shared/scriptable/scriptable_dsp.h"
#include "../shared/scriptable/scriptable_encoder.h"
extern "C" {
#include "../shared/eqpreset.h"
#include "../shared/platformfile.h"
}

extern "C" int
streamer_dsp_chain_save_internal (const char *fname, struct ddb_dsp_context_s *chain);

// MARK: - The file of a link

class ResolveLinkTests : public SaveFilesTests {
protected:
    std::string resolve (const std::string &name) {
        char out[PATH_MAX] = "unchanged";
        int res = platform_resolve_link (path (name).c_str (), out, sizeof (out));
        EXPECT_EQ (res, *out ? 0 : -1);
        const std::string start = path ("");
        return !strncmp (out, start.c_str (), start.size ()) ? out + start.size () : out;
    }
};

TEST_F (ResolveLinkTests, normal_and_new_file_stay) {
    write ("conf/file", "");
    EXPECT_EQ (resolve ("conf/file"), "conf/file");
    EXPECT_EQ (resolve ("conf/new"), "conf/new");
}

TEST_F (ResolveLinkTests, links_are_followed) {
    write ("other/file", "");
    link (path ("other/file"), "conf/absolute");
    link ("../other/file", "conf/relative");
    link ("absolute", "conf/link_to_link");
    link ("../conf/relative", "other/from_other_folder");
    EXPECT_EQ (resolve ("conf/absolute"), "other/file");
    EXPECT_EQ (resolve ("conf/relative"), "conf/../other/file");
    EXPECT_EQ (resolve ("conf/link_to_link"), "other/file");
    EXPECT_EQ (resolve ("other/from_other_folder"), "other/../conf/../other/file");
}

TEST_F (ResolveLinkTests, linked_folder_stays) {
    link ("other", "folder");
    write ("other/file", "");
    link ("file", "other/link");
    EXPECT_EQ (resolve ("folder/file"), "folder/file");
    EXPECT_EQ (resolve ("folder/link"), "folder/file");
}

TEST_F (ResolveLinkTests, file_of_the_link_does_not_exist_is_found) {
    link ("../other/new", "conf/link");
    EXPECT_EQ (resolve ("conf/link"), "conf/../other/new");
}

TEST_F (ResolveLinkTests, link_relative_to_the_current_folder) {
    char current[PATH_MAX];
    ASSERT_NE (getcwd (current, sizeof (current)), nullptr);
    ASSERT_EQ (chdir (path ("conf").c_str ()), 0);
    link ("file", "conf/link");
    char out[PATH_MAX];
    EXPECT_EQ (platform_resolve_link ("link", out, sizeof (out)), 0);
    EXPECT_STREQ (out, "file");
    EXPECT_EQ (chdir (current), 0);
}

TEST_F (ResolveLinkTests, loop_fails) {
    link ("b", "conf/a");
    link ("a", "conf/b");
    link ("self", "conf/self");
    EXPECT_EQ (resolve ("conf/a"), "");
    EXPECT_EQ (resolve ("conf/self"), "");
}

TEST_F (ResolveLinkTests, buffer_too_small_fails) {
    link ("file", "conf/link");
    const std::string expected = path ("conf/file");
    char out[PATH_MAX];
    EXPECT_EQ (platform_resolve_link (path ("conf/link").c_str (), out, expected.size () + 1), 0);
    EXPECT_EQ (out, expected);
    EXPECT_EQ (platform_resolve_link (path ("conf/link").c_str (), out, expected.size ()), -1);
    EXPECT_STREQ (out, "");
    EXPECT_EQ (platform_resolve_link (path ("conf/file").c_str (), out, expected.size ()), -1);
    EXPECT_STREQ (out, "");
}

// MARK: - Tags

class SaveTagsTests : public SaveFilesTests {
protected:
    int writeTitle (const std::string &name, const char *title) {
        playItem_t *it = pl_item_alloc_init (path (name).c_str (), "stdmpg");
        pl_add_meta (it, "title", title);
        int res = junk_rewrite_tags (it, JUNK_WRITE_ID3V2, 4, NULL);
        pl_item_unref (it);
        return res;
    }
};

TEST_F (SaveTagsTests, links_stay_and_their_file_gets_the_tags) {
    const std::string audio (2000, 'a');
    link (path ("other/song.mp3"), "conf/absolute.mp3");
    link ("../other/song.mp3", "conf/relative.mp3");
    link ("relative.mp3", "conf/link_to_link.mp3");
    for (const std::string name : { "absolute", "relative", "link_to_link" }) {
        SCOPED_TRACE (name);
        write ("other/song.mp3", audio);
        const std::string target = linkTarget ("conf/" + name + ".mp3");
        EXPECT_EQ (writeTitle ("conf/" + name + ".mp3", ("title_" + name).c_str ()), 0);
        EXPECT_EQ (linkTarget ("conf/" + name + ".mp3"), target);
        const std::string data = read ("other/song.mp3");
        EXPECT_EQ (data.compare (0, 3, "ID3"), 0);
        EXPECT_NE (data.find ("title_" + name), std::string::npos);
        EXPECT_EQ (files ("other"), Strings ({ "song.mp3" }));
    }
}
