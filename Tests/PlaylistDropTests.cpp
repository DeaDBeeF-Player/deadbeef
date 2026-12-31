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

#include <deadbeef/deadbeef.h>
#include "conf.h"
#include "logger.h"
#include "messagepump.h"
#include "playlist.h"
#include "plmeta.h"
#include "plpaste.h"
#include "pltmeta.h"
#include <string.h>
#include <string>
#include <gtest/gtest.h>

extern "C" {
#include "undo/undobuffer.h"
#include "undo/undomanager.h"
}

// Each track is a letter, a selected one is written in brackets
class PlaylistDropTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        messagepump_init ();
        ddb_undomanager_shared_init (NULL);
        source = plt_get_for_idx (plt_add (plt_get_count (), "source"));
        target = plt_get_for_idx (plt_add (plt_get_count (), "target"));
        append (source, "CA");
        append (target, "DB");
        ddb_undobuffer_free (consume ());
    }

    void TearDown () override {
        plt_unref (source);
        plt_unref (target);
        pl_free ();
        pl_init ();
        messagepump_free ();
    }

    static void append (playlist_t *to, const char *names) {
        for (; *names; names++) {
            std::string uri = std::string ("/music/") + *names;
            playItem_t *it = pl_item_alloc_init (uri.c_str (), NULL);
            playItem_t *tail = plt_get_last (to, PL_MAIN);
            plt_insert_item (to, tail, it);
            if (tail != NULL) {
                pl_item_unref (tail);
            }
            pl_item_unref (it);
        }
    }

    static std::string tracks (playlist_t *of) {
        std::string result;
        pl_lock ();
        for (playItem_t *it = of->head[PL_MAIN]; it != NULL; it = it->next[PL_MAIN]) {
            std::string name (1, strrchr (pl_find_meta_raw (it, ":URI"), '/')[1]);
            result += it->selected ? "[" + name + "]" : name;
        }
        pl_unlock ();
        return result;
    }

    void autosort (int mode) {
        plt_add_meta (target, "autosort_mode", "tf");
        plt_add_meta (target, "autosort_tf", "%path%");
        plt_set_meta_int (target, "autosort_ascending", 1);
        plt_set_meta_int (target, "autosort_enabled", mode);
    }

    void select (playlist_t *plt, int idx) {
        playItem_t *it = plt_get_item_for_idx (plt, idx, PL_MAIN);
        pl_set_selected (it, 1);
        pl_item_unref (it);
    }

    // Drops all of the source at the end of the target
    void drop (int copy) {
        uint32_t indices[] = { 0, 1 };
        plt_drop_items ((ddb_playlist_t *)target, NULL, (ddb_playlist_t *)source, indices, 2, copy);
    }

    static ddb_undobuffer_t *consume () {
        return ddb_undomanager_consume_buffer (ddb_undomanager_shared ());
    }

    static ddb_undobuffer_t *execute (ddb_undobuffer_t *step) {
        ddb_undobuffer_execute (step, ddb_undomanager_get_buffer (ddb_undomanager_shared ()));
        ddb_undobuffer_free (step);
        return consume ();
    }

    playlist_t *source = nullptr;
    playlist_t *target = nullptr;
};

TEST_F (PlaylistDropTests, test_MoveFromAnotherPlaylist_AutosortEntirePlaylist_SortsEntirePlaylist) {
    autosort (1);
    drop (0);
    EXPECT_EQ (tracks (target), "ABCD");
    EXPECT_EQ (tracks (source), "");
}

TEST_F (PlaylistDropTests, test_CopyFromAnotherPlaylist_AutosortEntirePlaylist_SortsEntirePlaylist) {
    autosort (1);
    drop (1);
    EXPECT_EQ (tracks (target), "ABCD");
    EXPECT_EQ (tracks (source), "CA");
}

TEST_F (PlaylistDropTests, test_MoveFromAnotherPlaylist_AutosortOnlyNewTracks_KeepsTheOldOnesInPlace) {
    autosort (2);
    drop (0);
    EXPECT_EQ (tracks (target), "DBAC");
}

TEST_F (PlaylistDropTests, test_CopyFromAnotherPlaylist_AutosortOnlyNewTracks_KeepsTheOldOnesInPlace) {
    autosort (2);
    drop (1);
    EXPECT_EQ (tracks (target), "DBAC");
}

TEST_F (PlaylistDropTests, test_DropFromAnotherPlaylist_AutosortOff_KeepsTheDropOrder) {
    autosort (0);
    drop (0);
    EXPECT_EQ (tracks (target), "DBCA");
}

TEST_F (PlaylistDropTests, test_ReorderInTheSamePlaylist_DoesNotSort) {
    autosort (1);
    uint32_t indices[] = { 1 };
    playItem_t *first = plt_get_first (target, PL_MAIN);
    plt_drop_items ((ddb_playlist_t *)target, (ddb_playItem_t *)first, (ddb_playlist_t *)target, indices, 1, 0);
    pl_item_unref (first);
    EXPECT_EQ (tracks (target), "BD");
}

TEST_F (PlaylistDropTests, test_DropFromAnotherPlaylist_SelectionAndCursorStayOnTheirTracks) {
    autosort (1);
    select (source, 1); // A
    plt_set_cursor (target, PL_MAIN, 0); // D
    drop (0);
    EXPECT_EQ (tracks (target), "[A]BCD");
    EXPECT_EQ (plt_get_cursor (target, PL_MAIN), 3);
}

TEST_F (PlaylistDropTests, test_DropFromAnotherPlaylist_IsOneUndoStepWithTheSorting) {
    autosort (1);
    drop (0);

    ddb_undobuffer_t *redo = execute (consume ());
    EXPECT_EQ (tracks (target), "DB");
    EXPECT_EQ (tracks (source), "CA");

    ddb_undobuffer_t *undo = execute (redo);
    EXPECT_EQ (tracks (target), "ABCD");
    EXPECT_EQ (tracks (source), "");

    ddb_undobuffer_free (undo);
}

// Only one addition of files can run at a time
TEST_F (PlaylistDropTests, test_DropWhileFilesAreAddedElsewhere_AutosortEntirePlaylist_SortsEntirePlaylist) {
    autosort (1);
    ASSERT_EQ (plt_add_files_begin (source, -1), 0);
    drop (1);
    plt_add_files_end (source, -1);
    EXPECT_EQ (tracks (target), "ABCD");
}

TEST_F (PlaylistDropTests, test_Paste_AutosortEntirePlaylist_SortsEntirePlaylist) {
    autosort (1);
    playItem_t *items[] = { plt_get_first (source, PL_MAIN) };
    EXPECT_EQ (plt_paste_items ((ddb_playlist_t *)target, (ddb_playItem_t **)items, 1), 1);
    pl_item_unref (items[0]);
    EXPECT_EQ (tracks (target), "BCD");
}
