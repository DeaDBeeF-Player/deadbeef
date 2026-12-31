//
//  PlaylistTests.m
//  Tests
//
//  Created by Oleksiy Yakovenko on 24/10/2018.
//  Copyright © 2018 Oleksiy Yakovenko. All rights reserved.
//

#include <deadbeef/deadbeef.h>
#include <deadbeef/common.h>
#include "conf.h"
#include "logger.h"
#include "messagepump.h"
#include "playlist.h"
#include "plmeta.h"
#include "plpaste.h"
#include "pltmeta.h"
#include "plugins.h"
#include "sort.h"
#include <string.h>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include <gmock/gmock.h>

extern "C" {
#include "undo/undobuffer.h"
#include "undo/undomanager.h"
}

TEST(PlaylistTests, test_FreeWithRemovedPlaylistInUndoHistory_ReleasesTheHistory) {
    ddb_logger_init ();
    conf_init ();
    conf_enable_saving (0);
    messagepump_init ();
    ddb_undomanager_shared_init (NULL);

    plt_add (plt_get_count (), "kept");
    int idx = plt_add (plt_get_count (), "removed");
    playlist_t *plt = plt_get_for_idx (idx);
    playItem_t *it = pl_item_alloc ();
    plt_insert_item (plt, NULL, it);
    plt_unref (plt);
    plt_remove (idx); // now only the undo history holds the playlist

    EXPECT_TRUE (ddb_undobuffer_has_operations (ddb_undomanager_get_buffer (ddb_undomanager_shared ())));
    EXPECT_GT (it->_refc, 1);

    pl_free ();

    EXPECT_EQ (ddb_undomanager_shared (), nullptr);
    EXPECT_EQ (it->_refc, 1);

    pl_init ();
    pl_item_unref (it);
    messagepump_free ();
}

class PlaylistUndoTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        messagepump_init ();
        ddb_undomanager_shared_init (NULL);
        plt = plt_get_for_idx (plt_add (plt_get_count (), "old title"));
    }

    void TearDown () override {
        plt_unref (plt);
        pl_free ();
        pl_init ();
        messagepump_free ();
    }

    static void append (playlist_t *to, const char *uri) {
        playItem_t *it = pl_item_alloc_init (uri, NULL);
        playItem_t *tail = plt_get_last (to, PL_MAIN);
        plt_insert_item (to, tail, it);
        if (tail != NULL) {
            pl_item_unref (tail);
        }
        pl_item_unref (it);
    }

    static std::string title (playlist_t *of) {
        char buffer[100];
        plt_get_title (of, buffer, sizeof (buffer));
        return buffer;
    }

    static std::vector<std::string> uris (playlist_t *of) {
        std::vector<std::string> result;
        pl_lock ();
        for (playItem_t *it = of->head[PL_MAIN]; it != NULL; it = it->next[PL_MAIN]) {
            result.push_back (pl_find_meta (it, ":URI"));
        }
        pl_unlock ();
        return result;
    }

    // Takes what was recorded since the last call
    static ddb_undobuffer_t *consume () {
        return ddb_undomanager_consume_buffer (ddb_undomanager_shared ());
    }

    // Executes and frees the step, returns the opposite one
    static ddb_undobuffer_t *execute (ddb_undobuffer_t *step) {
        ddb_undobuffer_execute (step, ddb_undomanager_get_buffer (ddb_undomanager_shared ()));
        ddb_undobuffer_free (step);
        return consume ();
    }

    playlist_t *plt = nullptr;
};

TEST_F(PlaylistUndoTests, test_SetTitle_UndoAndRedo_ChangeTheTitle) {
    plt_set_title (plt, "new title");

    ddb_undobuffer_t *redo = execute (consume ());
    EXPECT_EQ (title (plt), "old title");

    ddb_undobuffer_t *undo = execute (redo);
    EXPECT_EQ (title (plt), "new title");

    ddb_undobuffer_free (undo);
}

TEST_F(PlaylistUndoTests, test_SetTitleToTheSame_RecordsNothing) {
    plt_set_title (plt, "old title");
    EXPECT_FALSE (ddb_undobuffer_has_operations (ddb_undomanager_get_buffer (ddb_undomanager_shared ())));
}

TEST_F(PlaylistUndoTests, test_SetTitleOfTemporaryPlaylist_RecordsNothing) {
    playlist_t *temp = plt_alloc ("temp");
    plt_set_title (temp, "other");
    EXPECT_EQ (title (temp), "other");
    EXPECT_FALSE (ddb_undobuffer_has_operations (ddb_undomanager_get_buffer (ddb_undomanager_shared ())));
    plt_unref (temp);
}

TEST_F(PlaylistUndoTests, test_ReplaceContentsAndTitle_IsOneStep) {
    append (plt, "/own1");
    append (plt, "/own2");
    ddb_undobuffer_free (consume ());

    playlist_t *temp = plt_alloc ("temp");
    append (temp, "/loaded1");
    append (temp, "/loaded2");
    append (temp, "/loaded3");
    plt_add_meta (temp, "autosort_mode", "random");

    plt_replace_contents (plt, temp);
    plt_set_title (plt, "loaded");
    plt_unref (temp);

    const std::vector<std::string> own = { "/own1", "/own2" };
    const std::vector<std::string> loaded = { "/loaded1", "/loaded2", "/loaded3" };
    EXPECT_EQ (uris (plt), loaded);
    pl_lock ();
    EXPECT_STREQ (plt_find_meta (plt, "autosort_mode"), "random");
    pl_unlock ();

    ddb_undobuffer_t *redo = execute (consume ());
    EXPECT_EQ (uris (plt), own);
    EXPECT_EQ (title (plt), "old title");

    ddb_undobuffer_t *undo = execute (redo);
    EXPECT_EQ (uris (plt), loaded);
    EXPECT_EQ (title (plt), "loaded");

    ddb_undobuffer_free (undo);
}

static std::string
filePath (playlist_t *plt) {
    char path[PATH_MAX];
    plt_get_file_path (plt, path, sizeof (path));
    return path;
}

TEST_F(PlaylistUndoTests, test_SetFilePathWithOtherChanges_UndoAndRedoChangeIt) {
    plt_set_file_path (plt, "/music/first.dbpl");
    ddb_undobuffer_free (consume ());

    plt_clear (plt);
    append (plt, "/loaded");
    plt_set_file_path (plt, "/music/second.m3u");

    ddb_undobuffer_t *redo = execute (consume ());
    EXPECT_EQ (filePath (plt), "/music/first.dbpl");

    ddb_undobuffer_t *undo = execute (redo);
    EXPECT_EQ (filePath (plt), "/music/second.m3u");

    ddb_undobuffer_free (undo);
}

// Saving changes nothing else, and must not become a step of its own
TEST_F(PlaylistUndoTests, test_SetFilePathAlone_RecordsNothing) {
    plt_set_file_path (plt, "/music/first.dbpl");
    EXPECT_EQ (filePath (plt), "/music/first.dbpl");
    EXPECT_FALSE (ddb_undobuffer_has_operations (ddb_undomanager_get_buffer (ddb_undomanager_shared ())));
}

TEST(PlaylistTests, test_SearchForValueInSingleValueItems_FindsTheItem) {
    playlist_t *plt = plt_alloc("test");
    playItem_t *it = pl_item_alloc();

    plt_insert_item(plt, NULL, it);

    pl_add_meta(it, "title", "value");

    plt_search_process(plt, "value");

    EXPECT_TRUE(plt->head[PL_SEARCH] != NULL);
    EXPECT_TRUE(plt->head[PL_MAIN]->selected);

    pl_item_unref(it);
    plt_unref (plt);
}


TEST(PlaylistTests, test_SearchFor2ndValueInMultiValueItems_FindsTheItem) {
    playlist_t *plt = plt_alloc("test");
    playItem_t *it = pl_item_alloc();

    plt_insert_item(plt, NULL, it);

    const char values[] = "value1\0value2\0";
    pl_add_meta_full(it, "title", values, sizeof(values));

    plt_search_process(plt, "value2");

    EXPECT_TRUE(plt->head[PL_SEARCH] != NULL);
    EXPECT_TRUE(plt->head[PL_MAIN]->selected);

    pl_item_unref(it);
    plt_unref (plt);
}

TEST(PlaylistTests, test_CopyItemsToNonCurrentPlaylist_AppendsToTargetPlaylist) {
    playlist_t *from = plt_alloc("from");
    playlist_t *to = plt_alloc("to");

    playItem_t *it = pl_item_alloc();
    plt_insert_item(from, NULL, it);
    playItem_t *existing = pl_item_alloc();
    plt_insert_item(to, NULL, existing);

    uint32_t indices[] = {0};
    plt_copy_items(to, PL_MAIN, from, NULL, indices, 1);

    EXPECT_EQ(plt_get_item_count(from, PL_MAIN), 1);
    EXPECT_EQ(plt_get_item_count(to, PL_MAIN), 2);
    EXPECT_EQ(to->head[PL_MAIN], existing);
    EXPECT_NE(to->tail[PL_MAIN], existing);

    pl_item_unref(it);
    pl_item_unref(existing);
    plt_unref (from);
    plt_unref (to);
}

TEST(PlaylistTests, test_CopyItems_PreservesFlags) {
    playlist_t *from = plt_alloc("from");
    playlist_t *to = plt_alloc("to");

    playItem_t *it = pl_item_alloc();
    const uint32_t flags = DDB_IS_SUBTRACK | DDB_IS_READONLY | DDB_TAG_CUESHEET;
    pl_set_item_flags(it, flags);
    plt_insert_item(from, NULL, it);

    uint32_t indices[] = {0};
    plt_copy_items(to, PL_MAIN, from, NULL, indices, 1);

    ASSERT_TRUE(to->head[PL_MAIN] != NULL);
    EXPECT_EQ(pl_get_item_flags(to->head[PL_MAIN]), flags);

    pl_item_unref(it);
    plt_unref (from);
    plt_unref (to);
}

TEST(PlaylistTests, test_CopyItemWith64BitSamplePositions_PreservesPositions) {
    playItem_t *it = pl_item_alloc();
    const int64_t start = 0x80000000LL;
    const int64_t end = 0x100000000LL;
    pl_item_set_startsample(it, start);
    pl_item_set_endsample(it, end);

    playItem_t *copy = pl_item_alloc();
    pl_item_copy(copy, it);

    EXPECT_EQ(pl_item_get_startsample(copy), start);
    EXPECT_EQ(pl_item_get_endsample(copy), end);

    pl_item_unref(copy);
    pl_item_unref(it);
}

TEST(PlaylistTests, test_PlaylistSort) {
    messagepump_init();

    const char sort_tf[] = "%artist%";

    playlist_t *plt = plt_alloc("test");

    playItem_t *it_A = pl_item_alloc();
    playItem_t *it_B = pl_item_alloc();
    playItem_t *it_C = pl_item_alloc();

    pl_add_meta(it_A, "artist", "A");
    pl_add_meta(it_B, "artist", "B");
    pl_add_meta(it_C, "artist", "C");

    playItem_t *tail = plt_insert_item(plt, NULL, it_A);
    tail = plt_insert_item(plt, tail, it_C);
    tail = plt_insert_item(plt, tail, it_B);

    plt_sort_v2(plt, PL_MAIN, -1, sort_tf, DDB_SORT_ASCENDING);

    EXPECT_STREQ(plt_find_meta(plt, "autosort_tf"), sort_tf);

    playItem_t *head = plt_get_head_item(plt, PL_MAIN);
    EXPECT_STREQ("A", pl_find_meta_raw(head, "artist"));
    pl_item_unref(head);

    tail = plt_get_tail_item(plt, PL_MAIN);
    EXPECT_STREQ("C", pl_find_meta_raw(tail, "artist"));

    pl_item_unref(tail);

    pl_item_unref(it_A);
    pl_item_unref(it_B);
    pl_item_unref(it_C);

    plt_unref(plt);
}

static std::string
sorted_tracks (const std::vector<const char *> &tracks, int order) {
    messagepump_init();

    playlist_t *plt = plt_alloc("test");
    playItem_t *tail = NULL;
    for (const char *track : tracks) {
        playItem_t *it = pl_item_alloc();
        if (track != NULL) {
            pl_add_meta(it, "track", track);
        }
        tail = plt_insert_item(plt, tail, it);
        pl_item_unref(it);
    }

    plt_sort_v2(plt, PL_MAIN, -1, "%tracknumber%", order);

    std::string result;
    for (playItem_t *it = plt->head[PL_MAIN]; it != NULL; it = it->next[PL_MAIN]) {
        const char *track = pl_find_meta_raw(it, "track");
        result += track ? track : "-";
        result += " ";
    }

    plt_unref(plt);
    return result;
}

TEST(PlaylistTests, sort_by_track_number_with_letter_suffix_sorts_by_letter) {
    EXPECT_EQ(sorted_tracks({"02b", "01b", "10", "02a", "01a", "2"}, DDB_SORT_ASCENDING), "01a 01b 2 02a 02b 10 ");
    EXPECT_EQ(sorted_tracks({"01a", "02a", "01b", "02b"}, DDB_SORT_DESCENDING), "02b 02a 01b 01a ");
}

TEST(PlaylistTests, sort_by_track_number_with_side_letter_sorts_by_side_then_number) {
    EXPECT_EQ(sorted_tracks({"B1", "A10", "b2", "A2", "A1"}, DDB_SORT_ASCENDING), "A1 A2 A10 B1 b2 ");
}

TEST(PlaylistTests, sort_by_track_number_keeps_missing_first_and_letters_last) {
    EXPECT_EQ(sorted_tracks({"A1", "2", NULL, "01"}, DDB_SORT_ASCENDING), "- 01 2 A1 ");
}

TEST(PlaylistTests, sort_by_track_number_with_total_ignores_total) {
    EXPECT_EQ(sorted_tracks({"2/9", "1/12", "1/9", "1"}, DDB_SORT_ASCENDING), "1/12 1/9 1 2/9 ");
    EXPECT_EQ(sorted_tracks({"1/12", "1/9", "1", "2/9"}, DDB_SORT_DESCENDING), "2/9 1/12 1/9 1 ");
    EXPECT_EQ(sorted_tracks({"1b/9", "1a/12", "1/12"}, DDB_SORT_ASCENDING), "1/12 1a/12 1b/9 ");
}

TEST(PlaylistTests, test_PlaylistAutosort) {
    messagepump_init();

    const char sort_tf[] = "%artist%";

    playlist_t *plt = plt_alloc("test");
    plt_add_meta(plt, "autosort_enabled", "1");
    plt_add_meta(plt, "autosort_mode", "tf");
    plt_add_meta(plt, "autosort_tf", "%artist%");
    plt_add_meta(plt, "autosort_ascending", "1");

    playItem_t *it_A = pl_item_alloc();
    playItem_t *it_B = pl_item_alloc();
    playItem_t *it_C = pl_item_alloc();

    pl_add_meta(it_A, "artist", "A");
    pl_add_meta(it_B, "artist", "B");
    pl_add_meta(it_C, "artist", "C");

    playItem_t *tail = plt_insert_item(plt, NULL, it_A);
    tail = plt_insert_item(plt, tail, it_C);
    tail = plt_insert_item(plt, tail, it_B);

    plt_autosort(plt);

    EXPECT_STREQ(plt_find_meta(plt, "autosort_tf"), sort_tf);

    playItem_t *head = plt_get_head_item(plt, PL_MAIN);
    EXPECT_STREQ("A", pl_find_meta_raw(head, "artist"));
    pl_item_unref(head);

    tail = plt_get_tail_item(plt, PL_MAIN);
    EXPECT_STREQ("C", pl_find_meta_raw(tail, "artist"));

    pl_item_unref(tail);

    pl_item_unref(it_A);
    pl_item_unref(it_B);
    pl_item_unref(it_C);

    plt_unref(plt);
}

class PlaylistAutosortTests: public ::testing::Test {
protected:
    playlist_t *plt;

    void SetUp() override {
        messagepump_init();
        plt = plt_alloc("test");
        plt_add_meta(plt, "autosort_mode", "tf");
        plt_add_meta(plt, "autosort_tf", "%path%");
        plt_set_meta_int(plt, "autosort_ascending", 1);
        appendTrack(plt, "/music/D");
        appendTrack(plt, "/music/B");
    }

    void TearDown() override {
        plt_unref(plt);
    }

    void appendTrack(playlist_t *playlist, const char *path) {
        playItem_t *it = pl_item_alloc();
        pl_add_meta(it, ":URI", path);
        plt_insert_item(playlist, playlist->tail[PL_MAIN], it);
        pl_item_unref(it);
    }

    std::string order() {
        std::string result;
        for (playItem_t *it = plt->head[PL_MAIN]; it; it = it->next[PL_MAIN]) {
            result += strrchr(pl_find_meta_raw(it, ":URI"), '/')[1];
        }
        return result;
    }
};

TEST_F(PlaylistAutosortTests, test_AddFiles_AutosortOffByDefault_PreservesInsertionOrder) {
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    appendTrack(plt, "/music/C");
    appendTrack(plt, "/music/A");
    plt_add_files_end(plt, 0);

    EXPECT_EQ("DBCA", order());
}

TEST_F(PlaylistAutosortTests, test_AddFiles_AutosortDisabled_PreservesInsertionOrder) {
    plt_set_meta_int(plt, "autosort_enabled", 0);
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    appendTrack(plt, "/music/C");
    appendTrack(plt, "/music/A");
    plt_add_files_end(plt, 0);

    EXPECT_EQ("DBCA", order());
}

TEST_F(PlaylistAutosortTests, test_AddFiles_AutosortEntirePlaylist_SortsEntirePlaylist) {
    plt_set_meta_int(plt, "autosort_enabled", 1);
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    appendTrack(plt, "/music/C");
    appendTrack(plt, "/music/A");
    plt_add_files_end(plt, 0);

    EXPECT_EQ("ABCD", order());
}

TEST_F(PlaylistAutosortTests, test_AddFiles_DescendingAutosortEntirePlaylist_SortsEntirePlaylist) {
    plt_set_meta_int(plt, "autosort_enabled", 1);
    plt_set_meta_int(plt, "autosort_ascending", 0);
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    appendTrack(plt, "/music/A");
    appendTrack(plt, "/music/C");
    plt_add_files_end(plt, 0);

    EXPECT_EQ("DCBA", order());
}

TEST_F(PlaylistAutosortTests, test_MoveIncomingItemsDuringAddition_AutosortEntirePlaylist_SortsEntirePlaylist) {
    plt_set_meta_int(plt, "autosort_enabled", 1);
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    playlist_t *incoming = plt_alloc("incoming");
    appendTrack(incoming, "/music/C");
    appendTrack(incoming, "/music/A");
    plt_move_all_items(plt, incoming, plt->tail[PL_MAIN]);
    plt_add_files_end(plt, 0);
    plt_unref(incoming);

    EXPECT_EQ("ABCD", order());
}

TEST_F(PlaylistAutosortTests, test_AddFiles_AutosortOnlyNewTracks_SortsOnlyAddedTracks) {
    plt_set_meta_int(plt, "autosort_enabled", 2);
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    appendTrack(plt, "/music/C");
    appendTrack(plt, "/music/A");
    plt_add_files_end(plt, 0);

    EXPECT_EQ("DBAC", order());
}

TEST_F(PlaylistAutosortTests, test_AddFiles_DescendingAutosortOnlyNewTracks_SortsOnlyAddedTracks) {
    plt_set_meta_int(plt, "autosort_enabled", 2);
    plt_set_meta_int(plt, "autosort_ascending", 0);
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    appendTrack(plt, "/music/A");
    appendTrack(plt, "/music/C");
    plt_add_files_end(plt, 0);

    EXPECT_EQ("DBCA", order());
}

TEST_F(PlaylistAutosortTests, test_MoveIncomingItemsDuringAddition_SortsIncomingTracks) {
    plt_set_meta_int(plt, "autosort_enabled", 2);
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    playlist_t *incoming = plt_alloc("incoming");
    appendTrack(incoming, "/music/C");
    appendTrack(incoming, "/music/A");
    plt_move_all_items(plt, incoming, plt->tail[PL_MAIN]);
    plt_add_files_end(plt, 0);
    plt_unref(incoming);

    EXPECT_EQ("DBAC", order());
}

TEST_F(PlaylistAutosortTests, test_MoveExistingTrackDuringAddition_DoesNotIncludeItInAutosort) {
    plt_set_meta_int(plt, "autosort_enabled", 2);
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    uint32_t indices[] = {0};
    plt_move_items(plt, PL_MAIN, plt, NULL, indices, 1);
    appendTrack(plt, "/music/C");
    appendTrack(plt, "/music/A");
    plt_add_files_end(plt, 0);

    EXPECT_EQ("BDAC", order());
}

TEST_F(PlaylistAutosortTests, test_MoveItems_AutosortEnabled_DoesNotSortPlaylist) {
    plt_set_meta_int(plt, "autosort_enabled", 1);
    appendTrack(plt, "/music/C");
    uint32_t indices[] = {1};
    plt_move_items(plt, PL_MAIN, plt, NULL, indices, 1);

    EXPECT_EQ("DCB", order());
}

TEST_F(PlaylistAutosortTests, test_AddFiles_AfterPreviousAddition_SortsOnlyLatestBatch) {
    plt_set_meta_int(plt, "autosort_enabled", 2);
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    appendTrack(plt, "/music/C");
    appendTrack(plt, "/music/A");
    plt_add_files_end(plt, 0);
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    appendTrack(plt, "/music/F");
    appendTrack(plt, "/music/0");
    plt_add_files_end(plt, 0);

    EXPECT_EQ("DBAC0F", order());
}

TEST_F(PlaylistAutosortTests, test_Autosort_AfterAddition_SortsEntirePlaylist) {
    plt_set_meta_int(plt, "autosort_enabled", 2);
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    appendTrack(plt, "/music/C");
    appendTrack(plt, "/music/A");
    plt_add_files_end(plt, 0);

    plt_autosort(plt);

    EXPECT_EQ("ABCD", order());
}

TEST_F(PlaylistAutosortTests, test_ExplicitSort_DuringAddition_SortsEntirePlaylist) {
    plt_set_meta_int(plt, "autosort_enabled", 1);
    ASSERT_EQ(0, plt_add_files_begin(plt, 0));
    appendTrack(plt, "/music/C");
    appendTrack(plt, "/music/A");

    plt_sort_v2(plt, PL_MAIN, -1, "%path%", DDB_SORT_DESCENDING);
    plt_add_files_end(plt, 0);

    EXPECT_EQ("DCBA", order());
}

TEST(PlaylistTests, test_MoveSelectedItemsToAnotherPlaylist_SelectionPlaybackTimeIsPreserved) {
    messagepump_init();

    playlist_t *from = plt_alloc("from");
    playlist_t *to = plt_alloc("to");

    playItem_t *it_A = pl_item_alloc();
    playItem_t *it_B = pl_item_alloc();

    playItem_t *tail = plt_insert_item(from, NULL, it_A);
    plt_set_item_duration(from, it_A, 10);
    tail = plt_insert_item(from, tail, it_B);
    plt_set_item_duration(from, it_B, 20);

    plt_select_all(from);
    EXPECT_EQ(30, plt_get_selection_playback_time(from));
    EXPECT_EQ(0, plt_get_selection_playback_time(to));

    uint32_t indexes[] = {0, 1};
    plt_move_items(to, PL_MAIN, from, NULL, indexes, 2);

    EXPECT_EQ(0, plt_get_selection_playback_time(from));
    EXPECT_EQ(30, plt_get_selection_playback_time(to));

    pl_item_unref(it_A);
    pl_item_unref(it_B);

    plt_unref(from);
    plt_unref(to);
}

class PlaylistAddFilesTests: public ::testing::Test {
protected:
    void SetUp() override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
    }

    void TearDown() override {
        conf_free ();
        ddb_logger_free ();
    }
};

TEST_F(PlaylistAddFilesTests, test_InsertStreamUrlWhileAddingFiles_GoesToTargetPlaylistNotAddFilesPlaylist) {
    messagepump_init();

    playlist_t *curr = plt_alloc("curr");
    playlist_t *scratch = plt_alloc("scratch");

    EXPECT_EQ(0, plt_add_files_begin(curr, 0));

    int abort = 0;
    playItem_t *it = plt_insert_file2(0, scratch, NULL, "http://example.com/stream", &abort, NULL, NULL);
    EXPECT_NE(nullptr, it);

    plt_add_files_end(curr, 0);

    EXPECT_EQ(1, plt_get_item_count(scratch, PL_MAIN));
    EXPECT_EQ(0, plt_get_item_count(curr, PL_MAIN));

    plt_unref(scratch);
    plt_unref(curr);
}

TEST (PlaylistTests, test_LoadDBPLWithRelativepaths) {
    using ::testing::StartsWith;
    ddb_playlist_t *plt = deadbeef->plt_alloc ("test");

    char dname[PATH_MAX];
    snprintf (dname, sizeof (dname), "%s/TestData", dbplugindir);
    char fname[] = "RelativePaths.dbpl";
    char plt_path[PATH_MAX];
    snprintf (plt_path, sizeof (plt_path), "%s/%s", dname, fname);

    ddb_playItem_t *after = deadbeef->plt_load2 (-1, plt, NULL, plt_path, NULL, NULL, NULL);

    ASSERT_TRUE (after);
    EXPECT_EQ (deadbeef->plt_get_item_count (plt, PL_MAIN), 8);

    ddb_playItem_t **its;
    size_t n_its = deadbeef->plt_get_items (plt, &its);
    for (size_t k = 0; k < n_its; k++) {
        EXPECT_THAT (deadbeef->pl_find_meta (its[k], ":URI"), StartsWith (dname));
        deadbeef->pl_item_unref (its[k]);
    }
    free (its);

    deadbeef->plt_unref (plt);
}

TEST (PlaylistTests, test_SaveAndLoadDBPL_ItemWithEmbeddedPicture_PictureIsNotSaved) {
    playlist_t *plt = plt_alloc ("test");
    playItem_t *it = pl_item_alloc_init ("file.opus", "opus");
    pl_add_meta (it, "title", "value");
    pl_add_meta (it, "metadata_block_picture", "picturedata");
    plt_insert_item (plt, NULL, it);

    uint8_t *buffer = NULL;
    ssize_t size = plt_save_to_buffer (plt, &buffer);
    ASSERT_GT (size, 0);
    std::string saved ((const char *)buffer, size);
    EXPECT_EQ (saved.find ("picturedata"), std::string::npos);

    playlist_t *loaded = plt_alloc ("loaded");
    EXPECT_EQ (plt_load_from_buffer (loaded, buffer, size), 0);
    ASSERT_TRUE (loaded->head[PL_MAIN] != NULL);
    EXPECT_STREQ (pl_find_meta (loaded->head[PL_MAIN], "title"), "value");

    free (buffer);
    pl_item_unref (it);
    plt_unref (loaded);
    plt_unref (plt);
}

TEST (PlaylistTests, test_LoadDBPL_SavedWithEmbeddedPicture_PictureIsIgnored) {
    playlist_t *plt = plt_alloc ("test");
    playItem_t *it = pl_item_alloc_init ("file.opus", "opus");
    // a placeholder of the same length, because the picture itself can't be saved
    pl_add_meta (it, "xetadata_block_picture", "picturedata");
    plt_insert_item (plt, NULL, it);

    uint8_t *buffer = NULL;
    ssize_t size = plt_save_to_buffer (plt, &buffer);
    ASSERT_GT (size, 0);
    std::string saved ((const char *)buffer, size);
    size_t offset = saved.find ("xetadata_block_picture");
    ASSERT_NE (offset, std::string::npos);
    buffer[offset] = 'm';

    playlist_t *loaded = plt_alloc ("loaded");
    EXPECT_EQ (plt_load_from_buffer (loaded, buffer, size), 0);
    ASSERT_TRUE (loaded->head[PL_MAIN] != NULL);
    EXPECT_EQ (pl_find_meta (loaded->head[PL_MAIN], "metadata_block_picture"), nullptr);

    free (buffer);
    pl_item_unref (it);
    plt_unref (loaded);
    plt_unref (plt);
}

#pragma mark - IsRelativePathPosix

TEST(PlaylistTests, test_IsRelativePathPosix_AbsolutePath_False) {
    int res = is_relative_path_posix ("/path");
    EXPECT_FALSE(res);
}

TEST(PlaylistTests, test_IsRelativePathPosix_AbsolutePathWithUriScheme_False) {
    int res = is_relative_path_posix ("file:///path");
    EXPECT_FALSE(res);
}

TEST(PlaylistTests, test_IsRelativePathPosix_RelativePathWithUriScheme_True) {
    int res = is_relative_path_posix ("file://path");
    EXPECT_TRUE(res);
}

TEST(PlaylistTests, test_IsRelativePathPosix_VFSPath_False) {
    int res = is_relative_path_posix ("zip://path");
    EXPECT_FALSE(res);
}

TEST(PlaylistTests, test_IsRelativePathPosix_HTTPPath_False) {
    int res = is_relative_path_posix ("http://path");
    EXPECT_FALSE(res);
}

TEST(PlaylistTests, test_IsRelativePathPosix_RelativePath_True) {
    int res = is_relative_path_posix ("path");
    EXPECT_TRUE(res);
}

TEST(PlaylistTests, test_IsRelativePathPosix_RelativeWithFoldersPath_True) {
    int res = is_relative_path_posix ("path/filename");
    EXPECT_TRUE(res);
}

TEST(PlaylistTests, test_IsRelativePathPosix_WeirdPath_True) {
    int res = is_relative_path_posix ("something:something");
    EXPECT_TRUE(res);
}

#pragma mark - IsRelativePathWin32

TEST(PlaylistTests, test_IsRelativePathWin32_AbsolutePath_False) {
    int res = is_relative_path_win32 ("z:\\path");
    EXPECT_FALSE(res);
}

TEST(PlaylistTests, test_IsRelativePathWin32_AbsolutePathWithUriScheme_False) {
    int res = is_relative_path_win32 ("file://z:\\path");
    EXPECT_FALSE(res);
}

TEST(PlaylistTests, test_IsRelativePathWin32_AbsolutePathForwardSlash_False) {
    int res = is_relative_path_win32 ("z:/path");
    EXPECT_FALSE(res);
}

TEST(PlaylistTests, test_IsRelativePathWin32_AbsolutePathForwardSlashWithUriScheme_False) {
    int res = is_relative_path_win32 ("file://z:/path");
    EXPECT_FALSE(res);
}

TEST(PlaylistTests, test_IsRelativePathWin32_RelativePathWithUriScheme_True) {
    int res = is_relative_path_win32 ("file://path");
    EXPECT_TRUE(res);
}

TEST(PlaylistTests, test_IsRelativePathWin32_VFSPath_False) {
    int res = is_relative_path_win32 ("zip://path");
    EXPECT_FALSE(res);
}

TEST(PlaylistTests, test_IsRelativePathWin32_HTTPPath_False) {
    int res = is_relative_path_win32 ("http://path");
    EXPECT_FALSE(res);
}

TEST(PlaylistTests, test_IsRelativePathWin32_RelativePath_True) {
    int res = is_relative_path_win32 ("path");
    EXPECT_TRUE(res);
}

TEST(PlaylistTests, test_IsRelativePathWin32_RelativeWithFoldersPath_True) {
    int res = is_relative_path_win32 ("path/filename");
    EXPECT_TRUE(res);
}

TEST(PlaylistTests, test_IsRelativePathWin32_WeirdPath_True) {
    int res = is_relative_path_win32 ("something:something");
    EXPECT_TRUE(res);
}

class PlaylistAddTests: public ::testing::Test {
protected:
    void SetUp() override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        messagepump_init ();
        // plt_remove never removes the last remaining playlist, make sure there's one to keep
        if (plt_get_count () == 0) {
            plt_add2 (0, "Baseline");
        }
        _initialCount = plt_get_count ();
    }

    void TearDown() override {
        // remove all playlists added by the test
        while (plt_get_count () > _initialCount) {
            int count = plt_get_count ();
            plt_remove (count - 1);
            if (plt_get_count () == count) {
                break;
            }
        }
        conf_free ();
        ddb_logger_free ();
    }

    int _initialCount = 0;

    static std::string
    TitleAt (int idx) {
        playlist_t *plt = plt_get_for_idx (idx);
        char title[100];
        plt_get_title (plt, title, sizeof (title));
        plt_unref (plt);
        return title;
    }
};

TEST_F(PlaylistAddTests, test_AddWithTitle_UsesTitleAsIs) {
    int idx = plt_add2 (plt_get_count (), "My Playlist");
    EXPECT_EQ ("My Playlist", TitleAt (idx));

    int idx2 = plt_add2 (plt_get_count (), "My Playlist");
    EXPECT_EQ ("My Playlist", TitleAt (idx2));
}

TEST_F(PlaylistAddTests, test_AddWithNullTitle_GeneratesUniqueTitles) {
    int idx1 = plt_add2 (plt_get_count (), NULL);
    int idx2 = plt_add2 (plt_get_count (), NULL);
    int idx3 = plt_add2 (plt_get_count (), NULL);

    EXPECT_EQ ("New Playlist", TitleAt (idx1));
    EXPECT_EQ ("New Playlist (1)", TitleAt (idx2));
    EXPECT_EQ ("New Playlist (2)", TitleAt (idx3));
}

TEST_F(PlaylistAddTests, test_AddWithNullTitle_ExistingTitleDiffersByCase_GeneratesUniqueTitle) {
    plt_add2 (plt_get_count (), "new playlist");
    int idx = plt_add2 (plt_get_count (), NULL);

    EXPECT_EQ ("New Playlist (1)", TitleAt (idx));
}

TEST_F(PlaylistAddTests, test_AddWithNullTitle_FreedTitleIsReused) {
    plt_add2 (plt_get_count (), NULL);
    int idx2 = plt_add2 (plt_get_count (), NULL);
    plt_remove (idx2);

    int idx3 = plt_add2 (plt_get_count (), NULL);
    EXPECT_EQ ("New Playlist (1)", TitleAt (idx3));
}

class PlaylistPasteTests : public ::testing::Test {
protected:
    void SetUp() override {
        messagepump_init ();
        _plt = deadbeef->plt_alloc ("test");
    }

    void TearDown() override {
        if (_plt != NULL) {
            deadbeef->plt_unref (_plt);
            _plt = NULL;
        }
        messagepump_free ();
    }

    ddb_playItem_t *MakeItem (const char *title) {
        ddb_playItem_t *it = deadbeef->pl_item_alloc ();
        deadbeef->pl_add_meta (it, "title", title);
        return it;
    }

    void AppendTitles (std::initializer_list<const char *> titles) {
        ddb_playItem_t *after = deadbeef->plt_get_tail_item (_plt, PL_MAIN);
        for (const char *title : titles) {
            ddb_playItem_t *it = MakeItem (title);
            deadbeef->plt_insert_item (_plt, after, it);
            if (after != NULL) {
                deadbeef->pl_item_unref (after);
            }
            after = it;
        }
        if (after != NULL) {
            deadbeef->pl_item_unref (after);
        }
    }

    std::vector<std::string> Titles () {
        std::vector<std::string> res;
        for (ddb_playItem_t *it = deadbeef->plt_get_first (_plt, PL_MAIN); it != NULL; ) {
            const char *title = deadbeef->pl_find_meta (it, "title");
            res.emplace_back (title ? title : "");
            ddb_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
            deadbeef->pl_item_unref (it);
            it = next;
        }
        return res;
    }

    void SelectIndex (int idx) {
        ddb_playItem_t *it = deadbeef->plt_get_item_for_idx (_plt, idx, PL_MAIN);
        ASSERT_NE (it, nullptr);
        deadbeef->pl_set_selected (it, 1);
        deadbeef->pl_item_unref (it);
    }

    ddb_playlist_t *_plt = NULL;
};

TEST_F(PlaylistPasteTests, test_SingleSelectedItem_InsertsBeforeSelectedItem) {
    AppendTitles ({"A", "B", "C"});
    SelectIndex (1);
    deadbeef->plt_set_cursor (_plt, PL_MAIN, 0);

    ddb_playItem_t *items[] = { MakeItem ("X"), MakeItem ("Y") };
    EXPECT_EQ (plt_paste_items (_plt, items, 2), 1);

    deadbeef->pl_item_unref (items[0]);
    deadbeef->pl_item_unref (items[1]);

    EXPECT_THAT (Titles (), ::testing::ElementsAre ("A", "X", "Y", "B", "C"));
    EXPECT_EQ (deadbeef->plt_getselcount (_plt), 0);
    EXPECT_EQ (deadbeef->plt_get_cursor (_plt, PL_MAIN), 3);
}

TEST_F(PlaylistPasteTests, test_MultipleSelectedItems_InsertsBeforeFirstSelectedItem) {
    AppendTitles ({"A", "B", "C", "D"});
    SelectIndex (1);
    SelectIndex (3);
    deadbeef->plt_set_cursor (_plt, PL_MAIN, 3);

    ddb_playItem_t *items[] = { MakeItem ("X"), MakeItem ("Y") };
    EXPECT_EQ (plt_paste_items (_plt, items, 2), 1);

    deadbeef->pl_item_unref (items[0]);
    deadbeef->pl_item_unref (items[1]);

    EXPECT_THAT (Titles (), ::testing::ElementsAre ("A", "X", "Y", "B", "C", "D"));
    EXPECT_EQ (deadbeef->plt_getselcount (_plt), 0);
    EXPECT_EQ (deadbeef->plt_get_cursor (_plt, PL_MAIN), 3);
}

TEST_F(PlaylistPasteTests, test_FirstItemSelected_InsertsAtBeginning) {
    AppendTitles ({"A", "B"});
    SelectIndex (0);
    deadbeef->plt_set_cursor (_plt, PL_MAIN, 1);

    ddb_playItem_t *items[] = { MakeItem ("X") };
    EXPECT_EQ (plt_paste_items (_plt, items, 1), 1);

    deadbeef->pl_item_unref (items[0]);

    EXPECT_THAT (Titles (), ::testing::ElementsAre ("X", "A", "B"));
    EXPECT_EQ (deadbeef->plt_getselcount (_plt), 0);
    EXPECT_EQ (deadbeef->plt_get_cursor (_plt, PL_MAIN), 1);
}

TEST_F(PlaylistPasteTests, test_LastItemSelected_InsertsBeforeLastItem) {
    AppendTitles ({"A", "B", "C"});
    SelectIndex (2);

    ddb_playItem_t *items[] = { MakeItem ("X") };
    EXPECT_EQ (plt_paste_items (_plt, items, 1), 1);

    deadbeef->pl_item_unref (items[0]);

    EXPECT_THAT (Titles (), ::testing::ElementsAre ("A", "B", "X", "C"));
    EXPECT_EQ (deadbeef->plt_getselcount (_plt), 0);
    EXPECT_EQ (deadbeef->plt_get_cursor (_plt, PL_MAIN), 3);
}

TEST_F(PlaylistPasteTests, test_NoSelection_InsertsAtEndIgnoringCursor) {
    AppendTitles ({"A", "B", "C"});
    deadbeef->plt_set_cursor (_plt, PL_MAIN, 0);

    ddb_playItem_t *items[] = { MakeItem ("X"), MakeItem ("Y") };
    EXPECT_EQ (plt_paste_items (_plt, items, 2), 1);

    deadbeef->pl_item_unref (items[0]);
    deadbeef->pl_item_unref (items[1]);

    EXPECT_THAT (Titles (), ::testing::ElementsAre ("A", "B", "C", "X", "Y"));
    EXPECT_EQ (deadbeef->plt_getselcount (_plt), 0);
    EXPECT_EQ (deadbeef->plt_get_cursor (_plt, PL_MAIN), 4);
}

TEST_F(PlaylistPasteTests, test_NoSelectionAndNoCursor_InsertsAtEnd) {
    AppendTitles ({"A", "B"});
    deadbeef->plt_set_cursor (_plt, PL_MAIN, -1);

    ddb_playItem_t *items[] = { MakeItem ("X") };
    EXPECT_EQ (plt_paste_items (_plt, items, 1), 1);

    deadbeef->pl_item_unref (items[0]);

    EXPECT_THAT (Titles (), ::testing::ElementsAre ("A", "B", "X"));
    EXPECT_EQ (deadbeef->plt_getselcount (_plt), 0);
    EXPECT_EQ (deadbeef->plt_get_cursor (_plt, PL_MAIN), 2);
}

TEST_F(PlaylistPasteTests, test_EmptyPlaylist_InsertsItems) {
    deadbeef->plt_set_cursor (_plt, PL_MAIN, -1);

    ddb_playItem_t *items[] = { MakeItem ("X"), MakeItem ("Y") };
    EXPECT_EQ (plt_paste_items (_plt, items, 2), 1);

    deadbeef->pl_item_unref (items[0]);
    deadbeef->pl_item_unref (items[1]);

    EXPECT_THAT (Titles (), ::testing::ElementsAre ("X", "Y"));
    EXPECT_EQ (deadbeef->plt_getselcount (_plt), 0);
    EXPECT_EQ (deadbeef->plt_get_cursor (_plt, PL_MAIN), 1);
}

TEST_F(PlaylistPasteTests, test_EmptyItems_DoesNothing) {
    AppendTitles ({"A", "B"});
    SelectIndex (0);
    deadbeef->plt_set_cursor (_plt, PL_MAIN, 0);

    EXPECT_EQ (plt_paste_items (_plt, NULL, 0), 0);

    EXPECT_THAT (Titles (), ::testing::ElementsAre ("A", "B"));
    EXPECT_EQ (deadbeef->plt_getselcount (_plt), 1);
    EXPECT_EQ (deadbeef->plt_get_cursor (_plt, PL_MAIN), 0);
}

// longer than any buffer of a path
TEST(PlaylistTests, test_FormatTitle_LongPathWithBackslashes_IsComplete) {
    std::string path;
    for (int i = 0; i < 1000; i++) {
        path += "folder name/";
    }
    path += "file.mp3";
    std::string expected = path;
    for (char &c : expected) {
        if (c == '/') {
            c = '\\';
        }
    }

    playItem_t *it = pl_item_alloc ();
    pl_add_meta (it, ":URI", path.c_str ());
    int windows_paths = pl_format_title_windows_paths;
    pl_format_title_windows_paths = 1;
    std::vector<char> output (2 * path.size () + 100);
    pl_format_title (it, -1, output.data (), (int)output.size (), -1, "%F|%F");
    EXPECT_EQ (std::string (output.data ()), expected + "|" + expected);
    pl_format_title_escaped (it, -1, output.data (), (int)output.size (), -1, "%F");
    EXPECT_EQ (std::string (output.data ()), "'" + expected + "'");
    char small[10];
    pl_format_title (it, -1, small, sizeof (small), -1, "%F");
    EXPECT_EQ (std::string (small), expected.substr (0, 9));
    pl_format_title_windows_paths = windows_paths;
    pl_item_unref (it);
}

TEST(PlaylistTests, test_FormatTitle_NumberColumnLongerThanTheBuffer_IsCutAndTerminated) {
    playItem_t *it = pl_item_alloc ();
    char output[8];
    memset (output, 'x', sizeof (output));
    EXPECT_EQ (pl_format_title (it, 12344, output, 3, DB_COLUMN_FILENUMBER, NULL), 2);
    EXPECT_EQ (std::string (output), "12");
    EXPECT_EQ (output[3], 'x');
    pl_item_unref (it);
}
