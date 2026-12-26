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
#include "playlist.h"
#include "plmeta.h"
#include <deadbeef/common.h>
#include <gtest/gtest.h>
#include <initializer_list>
#include <string>
#include <vector>
extern "C" {
#include "cueutil.h"
#include "trkproperties_shared.h"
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

    // The answer for the tracks with these indexes
    bool shared (std::initializer_list<int> indexes) {
        std::vector<DB_playItem_t *> tracks;
        for (int index : indexes) {
            tracks.push_back ((DB_playItem_t *)plt_get_item_for_idx (_plt, index, PL_MAIN));
            EXPECT_NE (tracks.back (), nullptr);
        }
        bool res = trkproperties_cue_tracks_share_file (tracks.data (), (int)tracks.size ()) != 0;
        for (DB_playItem_t *track : tracks) {
            pl_item_unref ((playItem_t *)track);
        }
        return res;
    }

    playlist_t *_plt;
};

static const char threeTracks[] = "TRACK 01 AUDIO\n"
                                  "INDEX 01 00:00:00\n"
                                  "TRACK 02 AUDIO\n"
                                  "INDEX 01 00:00:20\n"
                                  "TRACK 03 AUDIO\n"
                                  "INDEX 01 00:00:40\n";

TEST_F (TrkPropertiesSharedTests, cueTracksShareFile_separateSheet_true) {
    loadCueSheet (fileEntry ("chirp-1sec.mp3") + threeTracks);
    ASSERT_EQ (plt_get_item_count (_plt, PL_MAIN), 3);
    EXPECT_TRUE (shared ({ 0 })); // the first track isn't marked as a subtrack
    EXPECT_TRUE (shared ({ 1 }));
    EXPECT_TRUE (shared ({ 2 }));
    EXPECT_TRUE (shared ({ 0, 1, 2 }));
}

TEST_F (TrkPropertiesSharedTests, cueTracksShareFile_embeddedSheet_true) {
    playItem_t *origin = pl_item_alloc_init ("testfile.flac", "stdflac");
    pl_add_meta (origin, "cuesheet", (std::string ("FILE \"file.wav\" WAVE\n") + threeTracks).c_str ());
    plt_process_cue (_plt, NULL, origin, 60 * 10 * 44100, 44100);
    pl_item_unref (origin);
    ASSERT_EQ (plt_get_item_count (_plt, PL_MAIN), 3);
    EXPECT_TRUE (shared ({ 0 }));
    EXPECT_TRUE (shared ({ 1 }));
    EXPECT_TRUE (shared ({ 0, 1, 2 }));
}

TEST_F (TrkPropertiesSharedTests, cueTracksShareFile_embeddedSheetWithOneTrack_false) {
    playItem_t *origin = pl_item_alloc_init ("testfile.flac", "stdflac");
    pl_add_meta (origin, "cuesheet", "FILE \"file.wav\" WAVE\nTRACK 01 AUDIO\nINDEX 01 00:00:00\n");
    plt_process_cue (_plt, NULL, origin, 60 * 10 * 44100, 44100);
    pl_item_unref (origin);
    ASSERT_EQ (plt_get_item_count (_plt, PL_MAIN), 1);
    EXPECT_TRUE (pl_get_item_flags (_plt->head[PL_MAIN]) & DDB_TAG_CUESHEET);
    EXPECT_FALSE (shared ({ 0 }));
}

TEST_F (TrkPropertiesSharedTests, cueTracksShareFile_oneTrackPerFile_false) {
    loadCueSheet (fileEntry ("tone1sec_apev2.mp3") + "TRACK 01 AUDIO\nINDEX 01 00:00:00\n" + fileEntry ("tone1sec_id3v1.mp3") + "TRACK 02 AUDIO\nINDEX 01 00:00:00\n");
    ASSERT_EQ (plt_get_item_count (_plt, PL_MAIN), 2);
    EXPECT_TRUE (pl_get_item_flags (_plt->head[PL_MAIN]) & DDB_TAG_CUESHEET);
    EXPECT_FALSE (shared ({ 0 }));
    EXPECT_FALSE (shared ({ 1 }));
    EXPECT_FALSE (shared ({ 0, 1 }));
}

TEST_F (TrkPropertiesSharedTests, cueTracksShareFile_severalFilesOneWithSeveralTracks_onlyForThatFile) {
    addTrack ("/a.flac", DDB_TAG_CUESHEET);
    addTrack ("/b.flac", DDB_TAG_CUESHEET);
    addTrack ("/b.flac", DDB_TAG_CUESHEET | DDB_IS_SUBTRACK);
    EXPECT_FALSE (shared ({ 0 }));
    EXPECT_TRUE (shared ({ 1 }));
    EXPECT_TRUE (shared ({ 0, 1 }));
}

TEST_F (TrkPropertiesSharedTests, cueTracksShareFile_firstTrackSortedAfterTheOthers_true) {
    addTrack ("/a.flac", DDB_TAG_CUESHEET | DDB_IS_SUBTRACK);
    addTrack ("/other.flac", 0);
    addTrack ("/a.flac", DDB_TAG_CUESHEET);
    EXPECT_TRUE (shared ({ 2 }));
}

TEST_F (TrkPropertiesSharedTests, cueTracksShareFile_ordinaryFiles_false) {
    addTrack ("/a.flac", 0);
    addTrack ("/b.flac", DDB_TAG_VORBISCOMMENTS);
    addTrack ("/b.flac", DDB_TAG_VORBISCOMMENTS); // the same file added twice
    EXPECT_FALSE (shared ({ 0 }));
    EXPECT_FALSE (shared ({ 0, 1, 2 }));
    EXPECT_FALSE (shared ({}));
}

TEST_F (TrkPropertiesSharedTests, cueTracksShareFile_subtracksWithoutSheet_false) {
    addTrack ("/a.sid", DDB_IS_SUBTRACK);
    addTrack ("/a.sid", DDB_IS_SUBTRACK);
    EXPECT_FALSE (shared ({ 0, 1 }));
}

TEST_F (TrkPropertiesSharedTests, cueTracksShareFile_ordinaryFilesAndSheet_true) {
    addTrack ("/a.flac", 0);
    addTrack ("/b.flac", DDB_TAG_CUESHEET);
    addTrack ("/b.flac", DDB_TAG_CUESHEET | DDB_IS_SUBTRACK);
    EXPECT_FALSE (shared ({ 0 }));
    EXPECT_TRUE (shared ({ 0, 1 }));
    EXPECT_TRUE (shared ({ 0, 2 }));
}

TEST_F (TrkPropertiesSharedTests, cueTracksShareFile_trackWithoutPlaylist_dependsOnItself) {
    playItem_t *it = pl_item_alloc_init ("/a.flac", "stdflac");
    DB_playItem_t *track = (DB_playItem_t *)it;
    pl_set_item_flags (it, DDB_TAG_CUESHEET);
    EXPECT_FALSE (trkproperties_cue_tracks_share_file (&track, 1));
    pl_set_item_flags (it, DDB_TAG_CUESHEET | DDB_IS_SUBTRACK);
    EXPECT_TRUE (trkproperties_cue_tracks_share_file (&track, 1));
    pl_item_unref (it);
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
