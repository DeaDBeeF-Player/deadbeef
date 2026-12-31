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

#include "conf.h"
#include "logger.h"
#include "messagepump.h"
#include "playlist.h"
#include "plmeta.h"
#include "pltmeta.h"
#include <deadbeef/common.h>
#include <gtest/gtest.h>
#include <initializer_list>
#include <string.h>
#include <string>
#include <utility>
#include <vector>
extern "C" {
#include "actionhandlers.h"
#include "cueutil.h"
#include "trkproperties_shared.h"
#include "undo/undobuffer.h"
#include "undo/undomanager.h"
}

extern DB_functions_t *deadbeef;

static std::vector<std::string> reloadedFiles;

// Reads the title "Read" from each file. For the files with "unreadable" in their names it fails after it has removed the
// tags, as some plugins do.
static int
recordReadMetadata (DB_playItem_t *it) {
    std::string uri = deadbeef->pl_find_meta_raw (it, ":URI");
    reloadedFiles.push_back (uri);
    deadbeef->pl_delete_all_meta (it);
    if (uri.find ("unreadable") != std::string::npos) {
        return -1;
    }
    deadbeef->pl_add_meta (it, "title", "Read");
    deadbeef->pl_set_item_flags (it, deadbeef->pl_get_item_flags (it) | DDB_TAG_APEV2);
    return 0;
}

static DB_decoder_t recordingDecoder;
static DB_decoder_t *recordingDecoders[] = { &recordingDecoder, NULL };

static DB_decoder_t **
recordingDecoderList (void) {
    return recordingDecoders;
}

// The real one asks the plugins for streams, which are not loaded here
static int
isPathWithoutScheme (const char *uri) {
    return strstr (uri, "://") == NULL;
}

class TrkPropertiesSharedTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        _plt = plt_alloc ("test");
    }

    void TearDown () override {
        plt_free (_plt);
        conf_free ();
        ddb_logger_free ();
    }

    void addTrack (const char *uri, uint32_t flags) {
        playItem_t *it = pl_item_alloc_init (uri, "stdflac");
        pl_set_item_flags (it, flags);
        plt_insert_item (_plt, _plt->tail[PL_MAIN], it);
        pl_item_unref (it);
    }

    void loadCueSheet (const std::string &cue) {
        plt_load_cuesheet_from_buffer (_plt, _plt->tail[PL_MAIN], "/nonexistent/sheet.cue", NULL, 0, 0, (const uint8_t *)cue.c_str (), (int)cue.size (), NULL, NULL, 0);
    }

    static std::string testFile (const char *name) {
        return std::string (dbplugindir) + "/TestData/" + name;
    }

    static std::string fileEntry (const char *name) {
        return "FILE \"" + testFile (name) + "\" WAVE\n";
    }

    // The answers for the tracks with these indexes, such as "011"
    std::string shared (std::initializer_list<int> indexes) {
        std::vector<DB_playItem_t *> tracks;
        for (int index : indexes) {
            tracks.push_back ((DB_playItem_t *)plt_get_item_for_idx (_plt, index, PL_MAIN));
            EXPECT_NE (tracks.back (), nullptr);
        }
        std::string res = shared (tracks);
        for (DB_playItem_t *track : tracks) {
            pl_item_unref ((playItem_t *)track);
        }
        return res;
    }

    static std::string shared (std::vector<DB_playItem_t *> &tracks) {
        std::vector<char> flags (tracks.size (), 2);
        int count = trkproperties_find_shared_cue_tracks (tracks.data (), (int)tracks.size (), flags.data ());
        std::string res;
        for (char flag : flags) {
            res += (char)('0' + flag);
            count -= flag;
        }
        EXPECT_EQ (count, 0);
        return res;
    }

    // Calls the function with a decoder which reads the files of the tracks
    static void withDecoder (void (*func) (void)) {
        memset (&recordingDecoder, 0, sizeof (recordingDecoder));
        recordingDecoder.plugin.id = "stdflac";
        recordingDecoder.read_metadata = recordReadMetadata;
        reloadedFiles.clear ();

        DB_functions_t *savedApi = deadbeef;
        DB_functions_t api = *deadbeef;
        api.plug_get_decoder_list = recordingDecoderList;
        api.is_local_file = isPathWithoutScheme;
        // the action works on the current playlist
        api.plt_get_curr = [] {
            plt_ref (_plt);
            return (ddb_playlist_t *)_plt;
        };
        api.sendmessage = [] (uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2) { return 0; };
        deadbeef = &api;
        func ();
        deadbeef = savedApi;
    }

    // The files which are read when the tags of a list for this context (DDB_ACTION_CTX_*) are reloaded
    std::vector<std::string> reload (int ctx) {
        static int context;
        context = ctx;
        withDecoder ([] {
            DB_playItem_t **tracks = NULL;
            int count = 0;
            trkproperties_build_track_list_for_ctx ((ddb_playlist_t *)_plt, context, &tracks, &count);
            trkproperties_reload_tags (tracks, count);
            trkproperties_free_track_list (&tracks, &count);
        });
        return reloadedFiles;
    }

    // Adds a file which can't be read and another one, both with tags
    void addTracksWithTags () {
        for (const char *uri : { "/unreadable.flac", "/a.flac" }) {
            addTrack (uri, DDB_TAG_VORBISCOMMENTS);
            pl_add_meta (_plt->tail[PL_MAIN], "title", "Old");
            pl_add_meta (_plt->tail[PL_MAIN], "artist", "Old");
            pl_set_item_replaygain (_plt->tail[PL_MAIN], DDB_REPLAYGAIN_TRACKGAIN, -3);
        }
    }

    void expectOnlyReadableFileWasUpdated () {
        EXPECT_EQ (reloadedFiles, (std::vector<std::string>{ "/unreadable.flac", "/a.flac" }));
        playItem_t *it = _plt->head[PL_MAIN];
        EXPECT_STREQ (pl_find_meta (it, "title"), "Old");
        EXPECT_STREQ (pl_find_meta (it, "artist"), "Old");
        EXPECT_NE (pl_find_meta (it, ":REPLAYGAIN_TRACKGAIN"), nullptr);
        EXPECT_EQ (pl_get_item_flags (it) & DDB_TAG_MASK, DDB_TAG_VORBISCOMMENTS);

        it = _plt->tail[PL_MAIN];
        EXPECT_STREQ (pl_find_meta (it, "title"), "Read");
        EXPECT_EQ (pl_find_meta (it, "artist"), nullptr);
        EXPECT_EQ (pl_get_item_flags (it) & DDB_TAG_MASK, DDB_TAG_APEV2);
        EXPECT_STREQ (pl_find_meta (it, ":TAGS"), "APEv2");
    }

    static playlist_t *_plt;
};

playlist_t *TrkPropertiesSharedTests::_plt;

static const char threeTracks[] = "TRACK 01 AUDIO\n"
                                  "INDEX 01 00:00:00\n"
                                  "TRACK 02 AUDIO\n"
                                  "INDEX 01 00:00:20\n"
                                  "TRACK 03 AUDIO\n"
                                  "INDEX 01 00:00:40\n";

TEST_F (TrkPropertiesSharedTests, findSharedCueTracks_separateSheet_all) {
    loadCueSheet (fileEntry ("chirp-1sec.mp3") + threeTracks);
    ASSERT_EQ (plt_get_item_count (_plt, PL_MAIN), 3);
    EXPECT_EQ (shared ({ 0 }), "1"); // the first track isn't marked as a subtrack
    EXPECT_EQ (shared ({ 1 }), "1");
    EXPECT_EQ (shared ({ 2 }), "1");
    EXPECT_EQ (shared ({ 0, 1, 2 }), "111");
}

TEST_F (TrkPropertiesSharedTests, findSharedCueTracks_embeddedSheet_all) {
    playItem_t *origin = pl_item_alloc_init ("testfile.flac", "stdflac");
    pl_add_meta (origin, "cuesheet", (std::string ("FILE \"file.wav\" WAVE\n") + threeTracks).c_str ());
    plt_process_cue (_plt, NULL, origin, 60 * 10 * 44100, 44100);
    pl_item_unref (origin);
    ASSERT_EQ (plt_get_item_count (_plt, PL_MAIN), 3);
    EXPECT_EQ (shared ({ 0 }), "1");
    EXPECT_EQ (shared ({ 1 }), "1");
    EXPECT_EQ (shared ({ 0, 1, 2 }), "111");
}

TEST_F (TrkPropertiesSharedTests, findSharedCueTracks_embeddedSheetWithOneTrack_none) {
    playItem_t *origin = pl_item_alloc_init ("testfile.flac", "stdflac");
    pl_add_meta (origin, "cuesheet", "FILE \"file.wav\" WAVE\nTRACK 01 AUDIO\nINDEX 01 00:00:00\n");
    plt_process_cue (_plt, NULL, origin, 60 * 10 * 44100, 44100);
    pl_item_unref (origin);
    ASSERT_EQ (plt_get_item_count (_plt, PL_MAIN), 1);
    EXPECT_TRUE (pl_get_item_flags (_plt->head[PL_MAIN]) & DDB_TAG_CUESHEET);
    EXPECT_EQ (shared ({ 0 }), "0");
}

TEST_F (TrkPropertiesSharedTests, findSharedCueTracks_oneTrackPerFile_none) {
    loadCueSheet (fileEntry ("tone1sec_apev2.mp3") + "TRACK 01 AUDIO\nINDEX 01 00:00:00\n" + fileEntry ("tone1sec_id3v1.mp3") + "TRACK 02 AUDIO\nINDEX 01 00:00:00\n");
    ASSERT_EQ (plt_get_item_count (_plt, PL_MAIN), 2);
    EXPECT_TRUE (pl_get_item_flags (_plt->head[PL_MAIN]) & DDB_TAG_CUESHEET);
    EXPECT_EQ (shared ({ 0 }), "0");
    EXPECT_EQ (shared ({ 1 }), "0");
    EXPECT_EQ (shared ({ 0, 1 }), "00");
}

TEST_F (TrkPropertiesSharedTests, findSharedCueTracks_severalFilesOneWithSeveralTracks_onlyThatFile) {
    addTrack ("/c.flac", DDB_TAG_CUESHEET);
    addTrack ("/b.flac", DDB_TAG_CUESHEET);
    addTrack ("/b.flac", DDB_TAG_CUESHEET | DDB_IS_SUBTRACK);
    addTrack ("/a.flac", DDB_TAG_CUESHEET);
    EXPECT_EQ (shared ({ 0 }), "0");
    EXPECT_EQ (shared ({ 1 }), "1");
    EXPECT_EQ (shared ({ 0, 1, 3 }), "010");
    EXPECT_EQ (shared ({ 0, 1, 2, 3 }), "0110");
}

TEST_F (TrkPropertiesSharedTests, findSharedCueTracks_firstTrackSortedAfterTheOthers_found) {
    addTrack ("/a.flac", DDB_TAG_CUESHEET | DDB_IS_SUBTRACK);
    addTrack ("/other.flac", 0);
    addTrack ("/a.flac", DDB_TAG_CUESHEET);
    EXPECT_EQ (shared ({ 2 }), "1");
}

TEST_F (TrkPropertiesSharedTests, findSharedCueTracks_sameSheetLoadedTwice_all) {
    for (int i = 0; i < 2; i++) {
        addTrack ("/a.flac", DDB_TAG_CUESHEET);
        addTrack ("/a.flac", DDB_TAG_CUESHEET | DDB_IS_SUBTRACK);
        addTrack ("/b.flac", DDB_TAG_CUESHEET);
    }
    EXPECT_EQ (shared ({ 0, 2, 3, 5 }), "1010");
}

TEST_F (TrkPropertiesSharedTests, findSharedCueTracks_ordinaryFiles_none) {
    addTrack ("/a.flac", 0);
    addTrack ("/b.flac", DDB_TAG_VORBISCOMMENTS);
    addTrack ("/b.flac", DDB_TAG_VORBISCOMMENTS); // the same file added twice
    EXPECT_EQ (shared ({ 0 }), "0");
    EXPECT_EQ (shared ({ 0, 1, 2 }), "000");
    EXPECT_EQ (shared (std::initializer_list<int>{}), "");
}

TEST_F (TrkPropertiesSharedTests, findSharedCueTracks_subtracksWithoutSheet_none) {
    addTrack ("/a.sid", DDB_IS_SUBTRACK);
    addTrack ("/a.sid", DDB_IS_SUBTRACK);
    EXPECT_EQ (shared ({ 0, 1 }), "00");
}

TEST_F (TrkPropertiesSharedTests, findSharedCueTracks_ordinaryFilesAndSheet_onlyTracksOfSheet) {
    addTrack ("/a.flac", 0);
    addTrack ("/b.flac", DDB_TAG_CUESHEET);
    addTrack ("/b.flac", DDB_TAG_CUESHEET | DDB_IS_SUBTRACK);
    EXPECT_EQ (shared ({ 0 }), "0");
    EXPECT_EQ (shared ({ 0, 1 }), "01");
    EXPECT_EQ (shared ({ 0, 2 }), "01");
}

TEST_F (TrkPropertiesSharedTests, findSharedCueTracks_trackWithoutPlaylist_dependsOnItself) {
    playItem_t *it = pl_item_alloc_init ("/a.flac", "stdflac");
    std::vector<DB_playItem_t *> tracks = { (DB_playItem_t *)it };
    pl_set_item_flags (it, DDB_TAG_CUESHEET);
    EXPECT_EQ (shared (tracks), "0");
    pl_set_item_flags (it, DDB_TAG_CUESHEET | DDB_IS_SUBTRACK);
    EXPECT_EQ (shared (tracks), "1");
    pl_item_unref (it);
}

TEST_F (TrkPropertiesSharedTests, reloadTags_playlistWithoutSelection_readsAllFiles) {
    addTrack ("/a.flac", 0);
    addTrack ("/b.flac", 0);
    EXPECT_EQ (reload (DDB_ACTION_CTX_PLAYLIST), (std::vector<std::string>{ "/a.flac", "/b.flac" }));
}

TEST_F (TrkPropertiesSharedTests, reloadTags_playlistWithSelection_readsAllFiles) {
    addTrack ("/a.flac", 0);
    addTrack ("/b.flac", 0);
    pl_set_selected_in_playlist (_plt, _plt->head[PL_MAIN], 1);
    EXPECT_EQ (reload (DDB_ACTION_CTX_PLAYLIST), (std::vector<std::string>{ "/a.flac", "/b.flac" }));
}

TEST_F (TrkPropertiesSharedTests, reloadTags_selection_readsOnlySelectedFiles) {
    addTrack ("/a.flac", 0);
    addTrack ("/b.flac", 0);
    pl_set_selected_in_playlist (_plt, _plt->head[PL_MAIN], 1);
    EXPECT_EQ (reload (DDB_ACTION_CTX_SELECTION), (std::vector<std::string>{ "/a.flac" }));
}

TEST_F (TrkPropertiesSharedTests, reloadTags_streamAndSubtrack_areLeftOut) {
    addTrack ("http://example.org/a", 0);
    addTrack ("/b.flac", DDB_TAG_CUESHEET | DDB_IS_SUBTRACK);
    addTrack ("/c.flac", 0);
    EXPECT_EQ (reload (DDB_ACTION_CTX_PLAYLIST), (std::vector<std::string>{ "/c.flac" }));
}

TEST_F (TrkPropertiesSharedTests, reloadTags_fileCantBeRead_playlistKeepsItsTags) {
    addTracksWithTags ();
    reload (DDB_ACTION_CTX_PLAYLIST);
    expectOnlyReadableFileWasUpdated ();
}

TEST_F (TrkPropertiesSharedTests, reloadMetadataAction_fileCantBeRead_playlistKeepsItsTags) {
    addTracksWithTags ();
    withDecoder ([] { action_reload_metadata_handler (NULL, DDB_ACTION_CTX_PLAYLIST); });
    expectOnlyReadableFileWasUpdated ();
}

TEST_F (TrkPropertiesSharedTests, reloadMetadataAction_selection_readsOnlySelectedFiles) {
    addTrack ("/a.flac", 0);
    addTrack ("/b.flac", 0);
    addTrack ("/c.flac", DDB_IS_SUBTRACK);
    pl_set_selected_in_playlist (_plt, _plt->head[PL_MAIN], 1);
    pl_set_selected_in_playlist (_plt, _plt->tail[PL_MAIN], 1);
    withDecoder ([] { action_reload_metadata_handler (NULL, DDB_ACTION_CTX_SELECTION); });
    EXPECT_EQ (reloadedFiles, (std::vector<std::string>{ "/a.flac" }));
}

TEST_F (TrkPropertiesSharedTests, addTagsOfFile_chapter_getsThemExceptForEditedFields) {
    addTrack ("/a.m4b", DDB_IS_SUBTRACK);
    pl_add_meta (_plt->tail[PL_MAIN], "artist", "Removed by the user");
    static playItem_t *edited;
    edited = pl_item_alloc ();
    pl_item_copy (edited, _plt->tail[PL_MAIN]);
    pl_delete_meta (edited, "artist");
    pl_append_meta (edited, "album", "New 1");
    pl_append_meta (edited, "album", "New 2");
    withDecoder ([] {
        trkproperties_add_tags_of_file ((DB_playItem_t *)edited, (DB_playItem_t *)_plt->tail[PL_MAIN]);
    });
    EXPECT_STREQ (pl_find_meta (edited, "title"), "Read");
    EXPECT_EQ (pl_find_meta (edited, "artist"), nullptr);
    DB_metaInfo_t *album = pl_meta_for_key (edited, "album");
    ASSERT_NE (album, nullptr);
    EXPECT_EQ (std::string (album->value, album->valuesize), std::string ("New 1\0New 2\0", 12));
    EXPECT_STREQ (pl_find_meta (_plt->tail[PL_MAIN], "artist"), "Removed by the user");
    pl_item_unref (edited);
}

TEST_F (TrkPropertiesSharedTests, addTagsOfFile_editedTitle_isKept) {
    addTrack ("/a.m4b", DDB_IS_SUBTRACK);
    static playItem_t *edited;
    edited = pl_item_alloc ();
    pl_item_copy (edited, _plt->tail[PL_MAIN]);
    pl_add_meta (edited, "title", "New");
    withDecoder ([] {
        trkproperties_add_tags_of_file ((DB_playItem_t *)edited, (DB_playItem_t *)_plt->tail[PL_MAIN]);
    });
    EXPECT_STREQ (pl_find_meta (edited, "title"), "New");
    pl_item_unref (edited);
}

TEST_F (TrkPropertiesSharedTests, addTagsOfFile_otherTracks_areNotChanged) {
    addTrack ("/a.flac", 0);
    addTrack ("/a.flac", DDB_IS_SUBTRACK | DDB_TAG_CUESHEET);
    addTrack ("http://example.com/a", DDB_IS_SUBTRACK);
    addTrack ("/unreadable.m4b", DDB_IS_SUBTRACK);
    withDecoder ([] {
        for (playItem_t *it = _plt->head[PL_MAIN]; it; it = it->next[PL_MAIN]) {
            pl_add_meta (it, "title", "Old");
            playItem_t *edited = pl_item_alloc ();
            pl_item_copy (edited, it);
            trkproperties_add_tags_of_file ((DB_playItem_t *)edited, (DB_playItem_t *)it);
            EXPECT_STREQ (pl_find_meta (edited, "title"), "Old") << pl_find_meta (it, ":URI");
            pl_item_unref (edited);
        }
    });
    EXPECT_EQ (reloadedFiles, (std::vector<std::string>{ "/unreadable.m4b" }));
}

TEST_F (TrkPropertiesSharedTests, fieldNameAllowed_ordinaryNames_true) {
    for (const char *name : { "MOOD", "album artist", "a", "x_y:z!", "MY-FIELD (2)", "настроение" }) {
        EXPECT_TRUE (trkproperties_field_name_allowed (name)) << name;
    }
}

TEST_F (TrkPropertiesSharedTests, fieldNameAllowed_emptyOrSpaces_false) {
    for (const char *name : { "", " ", "   " }) {
        EXPECT_FALSE (trkproperties_field_name_allowed (name)) << "\"" << name << "\"";
    }
}

TEST_F (TrkPropertiesSharedTests, fieldNameAllowed_namesOfInternalFields_false) {
    for (const char *name : { ":URI", "_x", "!x", ":", "_", "!" }) {
        EXPECT_FALSE (trkproperties_field_name_allowed (name)) << name;
    }
}

TEST_F (TrkPropertiesSharedTests, fieldNameAllowed_equalsSignOrControlCharacters_false) {
    for (const char *name : { "a=b", "=", "a\nb", "a\tb", "a\x7f" }) {
        EXPECT_FALSE (trkproperties_field_name_allowed (name)) << name;
    }
}

// Reloading the tags reverses the order of the titles: the first file gets the last one
class ReloadTagsAutosortTests : public TrkPropertiesSharedTests {
protected:
    void SetUp () override {
        TrkPropertiesSharedTests::SetUp ();
        messagepump_init ();
        ddb_undomanager_shared_init (NULL);
        // Only the playlists of the player are searched for the tracks
        _own = _plt;
        _plt = plt_get_for_idx (plt_add (plt_get_count (), "reloaded"));
        for (const char *uri : { "/a.flac", "/b.flac", "/c.flac" }) {
            addTrack (uri, 0);
            pl_add_meta (_plt->tail[PL_MAIN], "title", uri);
        }
        plt_add_meta (_plt, "autosort_mode", "tf");
        plt_add_meta (_plt, "autosort_tf", "%title%");
        plt_set_meta_int (_plt, "autosort_ascending", 1);
    }

    void TearDown () override {
        plt_unref (_plt);
        _plt = _own;
        pl_free ();
        pl_init ();
        messagepump_free ();
        TrkPropertiesSharedTests::TearDown ();
    }

    // Reads the title "z", "y", "x" for a, b, c
    static int readReversedTitle (DB_playItem_t *it) {
        std::string uri = deadbeef->pl_find_meta_raw (it, ":URI");
        reloadedFiles.push_back (uri);
        deadbeef->pl_delete_all_meta (it);
        deadbeef->pl_add_meta (it, "title", std::string (1, (char)('z' - (uri[1] - 'a'))).c_str ());
        return 0;
    }

    static void reloadAll () {
        recordingDecoder.read_metadata = readReversedTitle;
        DB_playItem_t **tracks = NULL;
        int count = 0;
        trkproperties_build_track_list_for_ctx ((ddb_playlist_t *)_plt, DDB_ACTION_CTX_PLAYLIST, &tracks, &count);
        trkproperties_reload_tags (tracks, count);
        trkproperties_free_track_list (&tracks, &count);
    }

    static std::string order () {
        std::string result;
        for (playItem_t *it = _plt->head[PL_MAIN]; it != NULL; it = it->next[PL_MAIN]) {
            result += pl_find_meta_raw (it, ":URI")[1];
        }
        return result;
    }

    playlist_t *_own = nullptr;
};

TEST_F (ReloadTagsAutosortTests, reloadTags_autosortEntirePlaylist_sortsByTheNewTags) {
    plt_set_meta_int (_plt, "autosort_enabled", 1);
    withDecoder (reloadAll);
    EXPECT_EQ (order (), "cba");
}

TEST_F (ReloadTagsAutosortTests, reloadTags_autosortOnlyNewTracks_keepsTheOrder) {
    plt_set_meta_int (_plt, "autosort_enabled", 2);
    withDecoder (reloadAll);
    EXPECT_EQ (order (), "abc");
}

TEST_F (ReloadTagsAutosortTests, reloadTags_autosortOff_keepsTheOrder) {
    plt_set_meta_int (_plt, "autosort_enabled", 0);
    withDecoder (reloadAll);
    EXPECT_EQ (order (), "abc");
}

TEST_F (ReloadTagsAutosortTests, reloadTags_autosortRandom_isNotShuffledAgain) {
    plt_set_meta_int (_plt, "autosort_enabled", 1);
    plt_replace_meta (_plt, "autosort_mode", "random");
    for (char c = 'd'; c <= 'w'; c++) {
        addTrack ((std::string ("/") + c + ".flac").c_str (), 0);
    }
    withDecoder (reloadAll);
    EXPECT_EQ (order (), "abcdefghijklmnopqrstuvw");
}

TEST_F (ReloadTagsAutosortTests, reloadTags_otherPlaylistWithAutosort_isNotSorted) {
    plt_set_meta_int (_plt, "autosort_enabled", 1);
    playlist_t *reloaded = _plt;
    _plt = plt_get_for_idx (plt_add (plt_get_count (), "other"));
    addTrack ("/b.flac", 0);
    addTrack ("/a.flac", 0);
    plt_add_meta (_plt, "autosort_mode", "tf");
    plt_add_meta (_plt, "autosort_tf", "%path%");
    plt_set_meta_int (_plt, "autosort_ascending", 1);
    plt_set_meta_int (_plt, "autosort_enabled", 1);
    std::swap (_plt, reloaded);
    withDecoder (reloadAll);
    EXPECT_EQ (order (), "cba");
    std::swap (_plt, reloaded);
    EXPECT_EQ (order (), "ba");
    std::swap (_plt, reloaded);
    plt_unref (reloaded);
}

TEST_F (ReloadTagsAutosortTests, reloadMetadataAction_autosortEntirePlaylist_readsEachFileOnceThenSorts) {
    plt_set_meta_int (_plt, "autosort_enabled", 1);
    withDecoder ([] {
        recordingDecoder.read_metadata = readReversedTitle;
        action_reload_metadata_handler (NULL, DDB_ACTION_CTX_PLAYLIST);
    });
    EXPECT_EQ (reloadedFiles, (std::vector<std::string>{ "/a.flac", "/b.flac", "/c.flac" }));
    EXPECT_EQ (order (), "cba");
}

TEST_F (ReloadTagsAutosortTests, reloadTags_autosortEntirePlaylist_undoRestoresTheOrder) {
    plt_set_meta_int (_plt, "autosort_enabled", 1);
    ddb_undobuffer_free (ddb_undomanager_consume_buffer (ddb_undomanager_shared ()));
    withDecoder (reloadAll);
    ASSERT_EQ (order (), "cba");

    ddb_undobuffer_t *undo = ddb_undomanager_consume_buffer (ddb_undomanager_shared ());
    ddb_undobuffer_execute (undo, ddb_undomanager_get_buffer (ddb_undomanager_shared ()));
    ddb_undobuffer_free (undo);
    EXPECT_EQ (order (), "abc");
}
