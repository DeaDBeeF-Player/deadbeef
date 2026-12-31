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


// (the headers of the player define macros "min" and "max", so they come last)
#include "SaveFiles.h"
#include "playlist.h"
#include "plmeta.h"
extern "C" {
#include "undo/undomanager.h"
}
#include "../plugins/gtkui/playlistfile.h"

// The loading and saving of playlists in GTKUI, with the real core: starts with a single playlist "one"
class GtkPlaylistFileTests : public SaveFilesTests {
protected:
    void SetUp () override {
        SaveFilesTests::SetUp ();
        pl_free ();
        pl_init ();
        ddb_undomanager_shared_init (NULL); // freed by pl_free
        plt_add2 (0, "one");
        plt_set_curr_idx (0);
    }

    void TearDown () override {
        pl_free ();
        pl_init ();
        SaveFilesTests::TearDown ();
    }

    static void addTracks (playlist_t *plt, int count, const std::string &name) {
        for (int i = 0; i < count; i++) {
            playItem_t *it = pl_item_alloc_init (("/music/" + name + std::to_string (i) + ".mp3").c_str (), "stdmpg");
            playItem_t *tail = plt_get_last (plt, PL_MAIN);
            plt_insert_item (plt, tail, it);
            if (tail) {
                pl_item_unref (tail);
            }
            pl_item_unref (it);
        }
    }

    // A playlist which isn't in the list, like the one which a file is loaded into
    static playlist_t *loadedWith (int count) {
        playlist_t *plt = plt_alloc ("load-playlist");
        addTracks (plt, count, "loaded");
        return plt;
    }

    static std::string pathOf (playlist_t *plt) {
        char value[PATH_MAX];
        plt_get_file_path (plt, value, sizeof (value));
        return value;
    }

    static std::string titleOf (playlist_t *plt) {
        char value[100];
        plt_get_title (plt, value, sizeof (value));
        return value;
    }

    static void replace (playlist_t *plt, playlist_t *loaded, const char *fname, int success, const char *title) {
        gtkui_playlist_replace_with_loaded (
            deadbeef, (ddb_playlist_t *)plt, (ddb_playlist_t *)loaded, fname, success, title);
    }

    static int save (playlist_t *plt, const std::string &fname) {
        return gtkui_playlist_save_to_file (deadbeef, (ddb_playlist_t *)plt, fname.c_str ());
    }
};

TEST_F (GtkPlaylistFileTests, loading_replaces_the_tracks_and_remembers_the_file) {
    playlist_t *plt = plt_get_curr ();
    addTracks (plt, 3, "old");
    plt_set_file_path (plt, "/lists/old.dbpl");
    playlist_t *loaded = loadedWith (2);
    replace (plt, loaded, "/lists/new.m3u", 1, "new");
    EXPECT_EQ (plt_get_item_count (plt, PL_MAIN), 2);
    EXPECT_EQ (titleOf (plt), "new");
    EXPECT_EQ (pathOf (plt), "/lists/new.m3u");
    plt_unref (loaded);
    plt_unref (plt);
}

// The old tracks are gone then, and saving must not offer to overwrite their file
TEST_F (GtkPlaylistFileTests, failed_loading_forgets_the_file) {
    playlist_t *plt = plt_get_curr ();
    addTracks (plt, 3, "old");
    plt_set_file_path (plt, "/lists/old.dbpl");
    playlist_t *loaded = loadedWith (0);
    replace (plt, loaded, "/lists/broken.dbpl", 0, NULL);
    EXPECT_EQ (pathOf (plt), "");
    plt_unref (loaded);
    plt_unref (plt);
}

TEST_F (GtkPlaylistFileTests, saving_remembers_the_file) {
    playlist_t *plt = plt_get_curr ();
    addTracks (plt, 1, "own");
    EXPECT_EQ (save (plt, path ("other/first.dbpl")), 0);
    EXPECT_EQ (pathOf (plt), path ("other/first.dbpl"));
    EXPECT_EQ (save (plt, path ("other/second.dbpl")), 0);
    EXPECT_EQ (pathOf (plt), path ("other/second.dbpl"));
    plt_unref (plt);
}

TEST_F (GtkPlaylistFileTests, failed_saving_keeps_the_file) {
    playlist_t *plt = plt_get_curr ();
    plt_set_file_path (plt, "/lists/old.dbpl");
    EXPECT_EQ (save (plt, path ("missing/first.dbpl")), -1);
    EXPECT_EQ (pathOf (plt), "/lists/old.dbpl");
    plt_unref (plt);
}
