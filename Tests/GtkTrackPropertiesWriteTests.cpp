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
#include <gtest/gtest.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "../plugins/gtkui/trkproperties_write.h"

extern DB_functions_t *deadbeef;

// A decoder which writes nothing, and fails for the files with "bad" in their names
static std::vector<std::string> writtenFiles;

static int
fakeWriteMetadata (DB_playItem_t *it) {
    std::string uri = deadbeef->pl_find_meta_raw (it, ":URI");
    writtenFiles.push_back (uri);
    return uri.find ("bad") == std::string::npos ? 0 : -1;
}

// Reads the title "read" from each file. For the files with "unreadable" in their names it fails after it has removed the
// tags, as some plugins do.
static std::vector<std::string> readFiles;

static int
fakeReadMetadata (DB_playItem_t *it) {
    std::string uri = deadbeef->pl_find_meta_raw (it, ":URI");
    readFiles.push_back (uri);
    deadbeef->pl_delete_all_meta (it);
    if (uri.find ("unreadable") != std::string::npos) {
        return -1;
    }
    deadbeef->pl_add_meta (it, "title", "read");
    deadbeef->pl_set_item_replaygain (it, DDB_REPLAYGAIN_TRACKGAIN, -3);
    deadbeef->pl_set_item_flags (it, deadbeef->pl_get_item_flags (it) | DDB_TAG_APEV2);
    return 0;
}

static DB_decoder_t fakeDecoder;
static DB_decoder_t *fakeDecoders[] = { &fakeDecoder, NULL };

static DB_decoder_t **
fakeDecoderList (void) {
    return fakeDecoders;
}

// The real one asks the plugins for streams, which are not loaded here
static int
fakeIsLocalFile (const char *uri) {
    return strstr (uri, "://") == NULL;
}

static int
willWrite (DB_playItem_t *track, void *user_data) {
    int *left = (int *)user_data;
    return (*left)-- > 0;
}

class GtkTrackPropertiesWriteTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        writtenFiles.clear ();
        readFiles.clear ();
        memset (&fakeDecoder, 0, sizeof (fakeDecoder));
        fakeDecoder.plugin.id = "fakedecoder";
        fakeDecoder.write_metadata = fakeWriteMetadata;
        _savedApi = deadbeef;
        _api = *deadbeef;
        _api.plug_get_decoder_list = fakeDecoderList;
        _api.is_local_file = fakeIsLocalFile;
        deadbeef = &_api;
    }

    void TearDown () override {
        deadbeef = _savedApi;
        for (DB_playItem_t *it : _origTracks) {
            pl_item_unref ((playItem_t *)it);
        }
        for (DB_playItem_t *it : _tracks) {
            pl_item_unref ((playItem_t *)it);
        }
        conf_free ();
        ddb_logger_free ();
    }

    // A track with the title "old" in the playlist, which was changed to "new" in the window
    void addTrack (const char *uri, uint32_t flags = 0, const char *decoder = "fakedecoder") {
        playItem_t *orig = pl_item_alloc_init (uri, decoder);
        pl_set_item_flags (orig, flags);
        pl_add_meta (orig, "title", "old");
        playItem_t *copy = pl_item_alloc ();
        pl_item_copy (copy, orig);
        pl_replace_meta (copy, "title", "new");
        _origTracks.push_back ((DB_playItem_t *)orig);
        _tracks.push_back ((DB_playItem_t *)copy);
    }

    void write (int maxFiles = 1000) {
        _results.resize (_tracks.size (), TRKPROPERTIES_WRITTEN);
        trkproperties_write_tags (_tracks.data (), (int)_tracks.size (), _results.data (), willWrite, &maxFiles);
    }

    int update () {
        return trkproperties_update_written_tracks (
            _origTracks.data (),
            _tracks.data (),
            (int)_tracks.size (),
            _results.data ());
    }

    std::string playlistTitle (int i) {
        return deadbeef->pl_find_meta_raw (_origTracks[i], "title");
    }

    std::string failedNames (int maxNames, int *count) {
        char *names =
            trkproperties_failed_file_names (_tracks.data (), (int)_tracks.size (), _results.data (), maxNames, count);
        std::string result = names;
        free (names);
        return result;
    }

    DB_functions_t _api;
    DB_functions_t *_savedApi;
    std::vector<DB_playItem_t *> _origTracks;
    std::vector<DB_playItem_t *> _tracks;
    std::vector<trkproperties_write_result_t> _results;
};

TEST_F (GtkTrackPropertiesWriteTests, all_written_playlist_shows_new_values) {
    addTrack ("/music/a.mp3");
    addTrack ("/music/b.mp3");
    write ();
    EXPECT_EQ (writtenFiles.size (), 2u);
    EXPECT_EQ (update (), 0);
    EXPECT_EQ (playlistTitle (0), "new");
    EXPECT_EQ (playlistTitle (1), "new");
    int count = -1;
    EXPECT_EQ (failedNames (5, &count), "");
    EXPECT_EQ (count, 0);
}

TEST_F (GtkTrackPropertiesWriteTests, removed_field_removed_from_playlist) {
    addTrack ("/music/a.mp3");
    deadbeef->pl_delete_meta (_tracks[0], "title");
    write ();
    EXPECT_EQ (update (), 0);
    EXPECT_EQ (deadbeef->pl_find_meta_raw (_origTracks[0], "title"), nullptr);
}

// (the name of the field isn't in use anywhere after it is removed from the first track with it)
TEST_F (GtkTrackPropertiesWriteTests, removed_field_of_one_of_several_tracks_removed_from_playlist) {
    addTrack ("/music/a.mp3");
    addTrack ("/music/b.mp3");
    deadbeef->pl_add_meta (_origTracks[0], "onlyhere", "old");
    write ();
    EXPECT_EQ (update (), 0);
    EXPECT_EQ (deadbeef->pl_find_meta_raw (_origTracks[0], "onlyhere"), nullptr);
    EXPECT_EQ (playlistTitle (1), "new");
}

TEST_F (GtkTrackPropertiesWriteTests, failed_file_playlist_keeps_old_values) {
    addTrack ("/music/a.mp3");
    addTrack ("/music/bad.mp3");
    addTrack ("/music/c.mp3");
    write ();
    EXPECT_EQ (writtenFiles.size (), 3u);
    EXPECT_EQ (update (), 1);
    EXPECT_EQ (playlistTitle (0), "new");
    EXPECT_EQ (playlistTitle (1), "old");
    EXPECT_EQ (playlistTitle (2), "new");
}

TEST_F (GtkTrackPropertiesWriteTests, cancelled_files_playlist_keeps_old_values) {
    addTrack ("/music/a.mp3");
    addTrack ("/music/b.mp3");
    addTrack ("/music/c.mp3");
    write (1);
    EXPECT_EQ (writtenFiles.size (), 1u);
    EXPECT_EQ (update (), 2);
    EXPECT_EQ (playlistTitle (0), "new");
    EXPECT_EQ (playlistTitle (1), "old");
    EXPECT_EQ (playlistTitle (2), "old");
    int count = -1;
    EXPECT_EQ (failedNames (5, &count), "");
    EXPECT_EQ (count, 0);
}

TEST_F (GtkTrackPropertiesWriteTests, subtracks_have_result_of_their_file) {
    addTrack ("/music/bad.flac");
    addTrack ("/music/bad.flac", DDB_IS_SUBTRACK);
    addTrack ("/music/good.flac");
    addTrack ("/music/good.flac", DDB_IS_SUBTRACK);
    write ();
    EXPECT_EQ (writtenFiles.size (), 2u);
    EXPECT_EQ (update (), 2);
    EXPECT_EQ (playlistTitle (0), "old");
    EXPECT_EQ (playlistTitle (1), "old");
    EXPECT_EQ (playlistTitle (2), "new");
    EXPECT_EQ (playlistTitle (3), "new");
    int count = -1;
    EXPECT_EQ (failedNames (5, &count), "bad.flac");
    EXPECT_EQ (count, 1);
}

TEST_F (GtkTrackPropertiesWriteTests, stream_or_unknown_decoder_is_no_failure) {
    addTrack ("http://example.com/bad");
    addTrack ("/music/bad.xyz", 0, "nosuchdecoder");
    write ();
    EXPECT_EQ (update (), 0);
    EXPECT_EQ (playlistTitle (0), "new");
    EXPECT_EQ (playlistTitle (1), "new");
}

TEST_F (GtkTrackPropertiesWriteTests, failed_names_limited_all_counted) {
    addTrack ("/music/bad1.mp3");
    addTrack ("/music/good.mp3");
    addTrack ("/other/bad2.mp3");
    addTrack ("/music/bad1.mp3");
    addTrack ("/music/bad3.mp3");
    addTrack ("/other/bad3.mp3");
    write ();
    int count = -1;
    EXPECT_EQ (failedNames (2, &count), "bad1.mp3\nbad2.mp3");
    EXPECT_EQ (count, 4);
}

// The playlists of the written tracks have to be saved. The window can be open for another playlist than the current one, and
// the tracks can be moved, or the playlist removed, while it is open.

// (plt_add would save a file, so the player is given these)
static std::vector<playlist_t *> fakePlaylists;

class GtkTrackPropertiesPlaylistTests : public GtkTrackPropertiesWriteTests {
protected:
    void SetUp () override {
        GtkTrackPropertiesWriteTests::SetUp ();
        for (const char *name : { "a", "b", "c" }) {
            fakePlaylists.push_back (plt_alloc (name));
        }
        _api.plt_get_count = [] { return (int)fakePlaylists.size (); };
        _api.plt_get_for_idx = [] (int idx) {
            plt_ref (fakePlaylists[idx]);
            return (ddb_playlist_t *)fakePlaylists[idx];
        };
    }

    void TearDown () override {
        for (playlist_t *plt : fakePlaylists) {
            plt_unref (plt);
        }
        fakePlaylists.clear ();
        GtkTrackPropertiesWriteTests::TearDown ();
    }

    void addTrackToPlaylist (int index, const char *uri) {
        addTrack (uri);
        playlist_t *plt = fakePlaylists[index];
        plt_insert_item (plt, plt->tail[PL_MAIN], (playItem_t *)_origTracks.back ());
    }

    static std::vector<int> modificationIndexes () {
        std::vector<int> res;
        for (playlist_t *plt : fakePlaylists) {
            res.push_back (plt_get_modification_idx (plt));
        }
        return res;
    }

    // Writes the tags. Returns the names of the playlists which are marked as changed by it.
    std::string changedPlaylists () {
        write ();
        std::vector<int> before = modificationIndexes ();
        update ();
        std::vector<int> after = modificationIndexes ();
        std::string res;
        for (size_t i = 0; i < before.size (); i++) {
            if (before[i] != after[i]) {
                res += (char)('a' + i);
            }
        }
        return res;
    }
};

TEST_F (GtkTrackPropertiesPlaylistTests, written_tracks_their_playlist_is_changed) {
    addTrackToPlaylist (1, "/music/a.mp3");
    addTrackToPlaylist (1, "/music/b.mp3");
    EXPECT_EQ (changedPlaylists (), "b");
}

TEST_F (GtkTrackPropertiesPlaylistTests, tracks_of_several_playlists_all_are_changed) {
    addTrackToPlaylist (2, "/music/a.mp3");
    addTrackToPlaylist (0, "/music/b.mp3");
    EXPECT_EQ (changedPlaylists (), "ac");
}

TEST_F (GtkTrackPropertiesPlaylistTests, failed_file_its_playlist_is_not_changed) {
    addTrackToPlaylist (0, "/music/bad.mp3");
    addTrackToPlaylist (1, "/music/good.mp3");
    EXPECT_EQ (changedPlaylists (), "b");
}

TEST_F (GtkTrackPropertiesPlaylistTests, tracks_without_playlist_none_is_changed) {
    addTrack ("/music/a.mp3");
    EXPECT_EQ (changedPlaylists (), "");
}

// The tags are read from the file after they were written

class GtkTrackPropertiesReadBackTests : public GtkTrackPropertiesWriteTests {
protected:
    void SetUp () override {
        GtkTrackPropertiesWriteTests::SetUp ();
        fakeDecoder.read_metadata = fakeReadMetadata;
    }

    const char *playlistValue (const char *key) {
        return deadbeef->pl_find_meta_raw (_origTracks[0], key);
    }

    uint32_t playlistFlags () {
        return deadbeef->pl_get_item_flags (_origTracks[0]);
    }
};

TEST_F (GtkTrackPropertiesReadBackTests, playlist_shows_what_is_in_the_file) {
    addTrack ("/music/a.mp3", DDB_TAG_ID3V1);
    deadbeef->pl_add_meta (_tracks[0], "notwritten", "x");
    write ();
    EXPECT_EQ (playlistTitle (0), "old"); // it changes only once
    EXPECT_EQ (update (), 0);
    EXPECT_EQ (readFiles.size (), 1u);
    EXPECT_EQ (playlistTitle (0), "read");
    EXPECT_EQ (playlistValue ("notwritten"), nullptr);
    EXPECT_STREQ (playlistValue (":URI"), "/music/a.mp3");
    EXPECT_STREQ (playlistValue (":DECODER"), "fakedecoder");
    EXPECT_EQ (playlistFlags () & DDB_TAG_MASK, (uint32_t)DDB_TAG_APEV2);
}

TEST_F (GtkTrackPropertiesReadBackTests, playlist_gets_replaygain_of_the_file) {
    addTrack ("/music/a.mp3");
    for (DB_playItem_t *it : { _origTracks[0], _tracks[0] }) {
        deadbeef->pl_add_meta (it, ":REPLAYGAIN_TRACKGAIN", "-1.00 dB");
        deadbeef->pl_add_meta (it, ":REPLAYGAIN_TRACKPEAK", "0.500000");
        deadbeef->pl_add_meta (it, ":OTHER", "kept");
    }
    write ();
    EXPECT_EQ (update (), 0);
    EXPECT_STREQ (playlistValue (":REPLAYGAIN_TRACKGAIN"), "-3.00 dB");
    EXPECT_EQ (playlistValue (":REPLAYGAIN_TRACKPEAK"), nullptr);
    EXPECT_STREQ (playlistValue (":OTHER"), "kept");
}

TEST_F (GtkTrackPropertiesReadBackTests, unreadable_file_playlist_gets_written_values) {
    addTrack ("/music/unreadable.mp3", DDB_TAG_ID3V1);
    deadbeef->pl_add_meta (_tracks[0], ":REPLAYGAIN_TRACKGAIN", "-1.00 dB");
    write ();
    EXPECT_EQ (readFiles.size (), 1u);
    EXPECT_EQ (update (), 0);
    EXPECT_EQ (playlistTitle (0), "new");
    EXPECT_STREQ (playlistValue (":REPLAYGAIN_TRACKGAIN"), "-1.00 dB");
    EXPECT_EQ (playlistFlags (), (uint32_t)DDB_TAG_ID3V1);
}

TEST_F (GtkTrackPropertiesReadBackTests, track_of_cue_sheet_is_not_read) {
    addTrack ("/music/a.flac", DDB_TAG_CUESHEET);
    write ();
    EXPECT_EQ (writtenFiles.size (), 1u);
    EXPECT_EQ (readFiles.size (), 0u);
    EXPECT_EQ (update (), 0);
    EXPECT_EQ (playlistTitle (0), "new");
    EXPECT_EQ (playlistFlags (), (uint32_t)DDB_TAG_CUESHEET);
}

TEST_F (GtkTrackPropertiesReadBackTests, stream_or_failed_file_is_not_read) {
    addTrack ("http://example.com/good");
    addTrack ("http://example.com/bad");
    addTrack ("/music/bad.mp3");
    write ();
    EXPECT_EQ (writtenFiles.size (), 3u);
    EXPECT_EQ (readFiles.size (), 0u);
    EXPECT_EQ (update (), 1);
    EXPECT_EQ (playlistTitle (0), "new");
    EXPECT_EQ (playlistTitle (1), "new");
    EXPECT_EQ (playlistTitle (2), "old");
}

TEST_F (GtkTrackPropertiesReadBackTests, format_without_writer_is_not_read) {
    fakeDecoder.write_metadata = NULL;
    addTrack ("/music/a.mod");
    write ();
    EXPECT_EQ (readFiles.size (), 0u);
    EXPECT_EQ (update (), 0);
    EXPECT_EQ (playlistTitle (0), "new");
}

// Files which the tracks of a CUE sheet share are not written

static std::vector<std::string> loggedLines;

static void
fakeLog (const char *fmt, ...) {
    char text[1000];
    va_list args;
    va_start (args, fmt);
    vsnprintf (text, sizeof (text), fmt, args);
    va_end (args);
    loggedLines.push_back (text);
}

class GtkTrackPropertiesCueTests : public GtkTrackPropertiesWriteTests {
protected:
    void SetUp () override {
        GtkTrackPropertiesWriteTests::SetUp ();
        _plt = plt_alloc ("test");
        _api.log = fakeLog;
        loggedLines.clear ();
    }

    void TearDown () override {
        plt_free (_plt);
        GtkTrackPropertiesWriteTests::TearDown ();
    }

    // Adds the track to the playlist, and to the window if it is selected
    void addToPlaylist (const char *uri, uint32_t flags, bool isSelected) {
        if (isSelected) {
            addTrack (uri, flags);
            plt_insert_item (_plt, _plt->tail[PL_MAIN], (playItem_t *)_origTracks.back ());
        }
        else {
            playItem_t *it = pl_item_alloc_init (uri, "fakedecoder");
            pl_set_item_flags (it, flags);
            plt_insert_item (_plt, _plt->tail[PL_MAIN], it);
            pl_item_unref (it);
        }
    }

    // Returns the number of tracks which could be written another time
    int apply (int maxFiles = 1000) {
        _results.resize (_tracks.size ());
        trkproperties_leave_out_shared_cue_files (_origTracks.data (), (int)_origTracks.size (), _results.data ());
        write (maxFiles);
        return update ();
    }

    std::string windowTitle (int i) {
        return deadbeef->pl_find_meta_raw (_tracks[i], "title");
    }

    playlist_t *_plt;
};

TEST_F (GtkTrackPropertiesCueTests, all_tracks_of_shared_file_not_written_and_logged_once) {
    addToPlaylist ("/music/a.flac", DDB_TAG_CUESHEET, true);
    addToPlaylist ("/music/a.flac", DDB_TAG_CUESHEET | DDB_IS_SUBTRACK, true);
    deadbeef->pl_add_meta (_tracks[0], "added", "new");
    EXPECT_EQ (apply (), 0);
    EXPECT_EQ (writtenFiles.size (), 0u);
    ASSERT_EQ (loggedLines.size (), 1u);
    EXPECT_NE (loggedLines[0].find ("/music/a.flac"), std::string::npos);
    for (int i = 0; i < 2; i++) {
        EXPECT_EQ (playlistTitle (i), "old");
        EXPECT_EQ (windowTitle (i), "old");
    }
    EXPECT_EQ (deadbeef->pl_find_meta_raw (_tracks[0], "added"), nullptr);
}

TEST_F (GtkTrackPropertiesCueTests, only_first_track_of_shared_file_not_written) {
    addToPlaylist ("/music/a.flac", DDB_TAG_CUESHEET, true);
    addToPlaylist ("/music/a.flac", DDB_TAG_CUESHEET | DDB_IS_SUBTRACK, false);
    EXPECT_EQ (apply (), 0);
    EXPECT_EQ (writtenFiles.size (), 0u);
    EXPECT_EQ (playlistTitle (0), "old");
}

TEST_F (GtkTrackPropertiesCueTests, only_later_track_of_shared_file_playlist_keeps_old_values) {
    addToPlaylist ("/music/a.flac", DDB_TAG_CUESHEET, false);
    addToPlaylist ("/music/a.flac", DDB_TAG_CUESHEET | DDB_IS_SUBTRACK, true);
    EXPECT_EQ (apply (), 0);
    EXPECT_EQ (writtenFiles.size (), 0u);
    EXPECT_EQ (loggedLines.size (), 1u);
    EXPECT_EQ (playlistTitle (0), "old");
    EXPECT_EQ (windowTitle (0), "old");
}

TEST_F (GtkTrackPropertiesCueTests, other_files_are_written) {
    addToPlaylist ("/music/a.flac", DDB_TAG_CUESHEET, true);
    addToPlaylist ("/music/a.flac", DDB_TAG_CUESHEET | DDB_IS_SUBTRACK, true);
    addToPlaylist ("/music/ordinary.flac", 0, true);
    addToPlaylist ("/music/bad.flac", 0, true);
    EXPECT_EQ (apply (), 1);
    EXPECT_EQ (writtenFiles.size (), 2u);
    EXPECT_EQ (playlistTitle (0), "old");
    EXPECT_EQ (playlistTitle (1), "old");
    EXPECT_EQ (playlistTitle (2), "new");
    EXPECT_EQ (playlistTitle (3), "old");
    EXPECT_EQ (windowTitle (3), "new"); // it can be tried again
    int count = -1;
    EXPECT_EQ (failedNames (5, &count), "bad.flac");
    EXPECT_EQ (count, 1);
}

TEST_F (GtkTrackPropertiesCueTests, one_track_per_file_all_written) {
    addToPlaylist ("/music/a.flac", DDB_TAG_CUESHEET, true);
    addToPlaylist ("/music/b.flac", DDB_TAG_CUESHEET, true);
    EXPECT_EQ (apply (), 0);
    EXPECT_EQ (writtenFiles.size (), 2u);
    EXPECT_EQ (loggedLines.size (), 0u);
    EXPECT_EQ (playlistTitle (0), "new");
    EXPECT_EQ (playlistTitle (1), "new");
}
