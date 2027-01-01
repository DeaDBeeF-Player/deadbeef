/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2018 Oleksiy Yakovenko and other contributors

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
#include <deadbeef/deadbeef.h>
#include "playlist.h"
#include "plugins.h"
#include "conf.h"
#include <deadbeef/common.h>
#include "streamer.h"
#include "threading.h"
#include "messagepump.h"
#include "fakein.h"
#include "fakeout.h"
#include "playmodes.h"
#include "dsp.h"
#include "../shared/scriptable/scriptable.h"
#include "../shared/scriptable/scriptable_dsp.h"
extern "C" {
#include "../shared/eqpreset.h"
}
#include "TemporaryConfigDir.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

extern "C" DB_plugin_t * fakein_load (DB_functions_t *api);
extern "C" DB_plugin_t * fakeout_load (DB_functions_t *api);
extern "C" DB_plugin_t * nullout_load (DB_functions_t *api);
extern "C" {
#include "streamreader.h"
}



class StreamerTests: public ::testing::Test {
protected:
    TemporaryConfigDir _configDir; // for dspconfig

    void SetUp() override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        messagepump_init ();

        // register fakein and fakeout plugin
        plug_init_plugin (fakein_load, NULL);
        plug_init_plugin (fakeout_load, NULL);

        _fakein = fakein_load (plug_get_api ());
        _fakeout = (DB_output_t *)fakeout_load (plug_get_api ());
        plug_register_in (_fakein);
        plug_register_out ((DB_plugin_t *)_fakeout);

        plug_set_output (_fakeout);

        streamer_init ();

        streamer_set_repeat(DDB_REPEAT_OFF);
        count_played = 0;
        {
            std::lock_guard<std::mutex> lock (_song_events_mutex);
            _song_events.clear ();
        }

        _mainloop_tid = thread_start (mainloop_wrapper, this);
    }

    void TearDown() override {
        deadbeef->sendmessage (DB_EV_TERMINATE, 0, 0, 0);
        thread_join (_mainloop_tid);

        _fakeout->stop ();
        streamer_free ();
        conf_free();
        ddb_logger_free();
        plug_remove_plugin((DB_plugin_t *)_fakeout);
    }

protected:

    DB_plugin_t *_fakein;
    DB_output_t *_fakeout;
    uintptr_t _mainloop_tid;

    DB_playItem_t *switchtest_tracks[2];
    int switchtest_counts[2];
    int count_played;
    std::atomic<int> count_configchanged { 0 };
    std::atomic<int> count_activated { 0 };

    // Waits until the main loop has handled everything which was sent before; false if it doesn't within 5 seconds.
    bool
    wait_for_mainloop (void) {
        int count = count_activated;
        messagepump_push (DB_EV_ACTIVATED, 0, 0, 0);
        for (int i = 0; i < 5000 && count_activated == count; i++) {
            usleep (1000);
        }
        return count_activated != count;
    }

    struct SongEvent {
        uint32_t id;
        playItem_t *track;
    };
    std::mutex _song_events_mutex;
    std::vector<SongEvent> _song_events;

    static void switchtest_trackinfochanged_handler (ddb_event_track_t *ev, StreamerTests *self) {
        if (deadbeef->streamer_ok_to_read (-1)) {
            DB_playItem_t *playing = deadbeef->streamer_get_playing_track_safe ();
            if (ev->track == self->switchtest_tracks[0] && playing == ev->track) {
                self->switchtest_counts[0]++;
            }
            else if (ev->track == self->switchtest_tracks[1] && playing == ev->track) {
                self->switchtest_counts[1]++;
            }
            if (playing) {
                deadbeef->pl_item_unref (playing);
            }
        }
    }

    // super oversimplified mainloop
    static void
    mainloop_wrapper (void *ctx) {
        StreamerTests *self = (StreamerTests *)ctx;
        self->mainloop();
    }

    static void (*_trackinfochanged_handler)(ddb_event_track_t *ev, StreamerTests *self);

    void mainloop() {
        for (;;) {
            uint32_t msg;
            uintptr_t ctx;
            uint32_t p1;
            uint32_t p2;
            int term = 0;
            while (messagepump_pop(&msg, &ctx, &p1, &p2) != -1) {
                if (!term) {
                    DB_output_t *output = plug_get_output ();
                    switch (msg) {
                    case DB_EV_TERMINATE:
                        term = 1;
                        break;
                    case DB_EV_PLAY_CURRENT:
                        streamer_play_current_track ();
                        break;
                    case DB_EV_PLAY_NUM:
                        streamer_set_nextsong (p1, 0);
                        break;
                    case DB_EV_STOP:
                        streamer_set_nextsong (-1, 0);
                        break;
                    case DB_EV_NEXT:
                        streamer_move_to_nextsong (1);
                        break;
                    case DB_EV_PREV:
                        streamer_move_to_prevsong (1);
                        break;
                    case DB_EV_PAUSE:
                        if (output->state () != DDB_PLAYBACK_STATE_PAUSED) {
                            output->pause ();
                            messagepump_push (DB_EV_PAUSED, 0, 1, 0);
                        }
                        break;
                    case DB_EV_TOGGLE_PAUSE:
                        if (output->state () != DDB_PLAYBACK_STATE_PLAYING) {
                            streamer_play_current_track ();
                        }
                        else {
                            output->pause ();
                            messagepump_push (DB_EV_PAUSED, 0, 1, 0);
                        }
                        break;
                    case DB_EV_PLAY_RANDOM:
                        streamer_move_to_randomsong (1);
                        break;
                    case DB_EV_SEEK:
                        {
                            int32_t pos = (int32_t)p1;
                            if (pos < 0) {
                                pos = 0;
                            }
                            streamer_set_seek (p1 / 1000.f);
                        }
                        break;
                    case DB_EV_CONFIGCHANGED:
                        count_configchanged++;
                        break;
                    case DB_EV_ACTIVATED:
                        count_activated++;
                        break;
                    case DB_EV_SONGSTARTED:
                        count_played++;
                        if (ctx) {
                            ddb_event_track_t *ev = (ddb_event_track_t *)ctx;
                            std::lock_guard<std::mutex> lock (_song_events_mutex);
                            _song_events.push_back ({ DB_EV_SONGSTARTED, (playItem_t *)ev->track });
                        }
                        break;
                    case DB_EV_SONGFINISHED:
                        if (ctx) {
                            ddb_event_track_t *ev = (ddb_event_track_t *)ctx;
                            std::lock_guard<std::mutex> lock (_song_events_mutex);
                            _song_events.push_back ({ DB_EV_SONGFINISHED, (playItem_t *)ev->track });
                        }
                        break;
                    case DB_EV_TRACKINFOCHANGED:
                        if (_trackinfochanged_handler) {
                            _trackinfochanged_handler ((ddb_event_track_t *)ctx, this);
                        }
                        break;
                    }
                }
                if (msg >= DB_EV_FIRST && ctx) {
                    messagepump_event_free ((ddb_event_t *)ctx);
                }
            }
            if (term) {
                return;
            }
            messagepump_wait ();
        }
    }

    void
    wait_until_stopped (void) {
        // wait until finished!
        bool finished = false;

        while (!finished) {
            playItem_t *streaming_track = streamer_get_streaming_track();
            playItem_t *playing_track = streamer_get_playing_track();
            if (!streaming_track && !playing_track) {
                finished = true;
            }
            if (streaming_track) {
                pl_item_unref (streaming_track);
            }
            if (playing_track) {
                pl_item_unref(playing_track);
            }
        }
    }
};

void (*StreamerTests::_trackinfochanged_handler)(ddb_event_track_t *ev, StreamerTests *self);

TEST_F(StreamerTests, test_Play2TracksNoLoop_Sends2SongChanged) {
    playlist_t *plt = plt_alloc ("testplt");
    // create two test fake tracks
//    DB_playItem_t *_sinewave = deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, "/sine.fake", NULL, NULL, NULL);
//    DB_playItem_t *_squarewave = deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, _sinewave, "/square.fake", NULL, NULL, NULL);

    plt_set_curr (plt);

    streamer_set_nextsong (0, 0);
    streamer_yield ();

    wait_until_stopped ();

    plt_set_curr (NULL);
    deadbeef->plt_unref ((ddb_playlist_t *)plt);


    EXPECT_TRUE(count_played = 2);
}

// This test is a complicated
// Given two tracks A and B
// Start track A
// Start track B
// Monitor trackinfochanged events, and make sure that track A is never in "playing" state after track B started "buffering"

TEST_F(StreamerTests, test_SwitchBetweenTracks_DoesNotJumpBackToPrevious) {
    // for this test, we want "loop single" mode, to make sure first track is playing when we start the 2nd one.
    streamer_set_repeat(DDB_REPEAT_SINGLE);

    playlist_t *plt = plt_alloc ("testplt");
    // create two test fake tracks
    switchtest_tracks[0] = deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, "/sine.fake", NULL, NULL, NULL);
    switchtest_tracks[1] = deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, switchtest_tracks[0], "/square.fake", NULL, NULL, NULL);

    plt_set_curr (plt);

    printf ("A:%p B:%p\n", switchtest_tracks[0], switchtest_tracks[1]);

    switchtest_counts[0] = switchtest_counts[1] = 0;

    fakein_set_sleep (100000);
    fakeout_set_manual (1);
    fakeout_set_realtime (1);

    printf ("start track A...\n");
    streamer_set_nextsong (0, 0);
    streamer_yield ();

    printf ("consume 1 sec...\n");
    fakeout_consume (44100 * 4 * 2);

    printf ("start track B...\n");
    streamer_set_nextsong (1, 0);
    streamer_yield ();

    // we're testing that track A is never "playing" after this point
    _trackinfochanged_handler = switchtest_trackinfochanged_handler;

    printf ("consume 1 sec...\n");
    fakeout_consume (44100 * 4 * 2);
    fakeout_set_manual (0);

    _trackinfochanged_handler = NULL;

    plt_set_curr (NULL);
    deadbeef->plt_unref ((ddb_playlist_t *)plt);

    EXPECT_TRUE(switchtest_counts[0] == 0);
    EXPECT_TRUE(count_played = 2);
}

TEST_F(StreamerTests, test_nextTrack_currentWasDeleted_picksNextTrack) {
    streamer_set_repeat(DDB_REPEAT_OFF);
    streamer_set_shuffle(DDB_SHUFFLE_OFF);
    ddb_playlist_t *plt = deadbeef->plt_alloc ("testplt");

    ddb_playItem_t *tracks[5] = {
        deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, "/sine.fake", NULL, NULL, NULL),
        deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, "/sine.fake", NULL, NULL, NULL),
        deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, "/sine.fake", NULL, NULL, NULL),
        deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, "/sine.fake", NULL, NULL, NULL),
        deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, "/sine.fake", NULL, NULL, NULL),
    };

    fakein_set_sleep (0);
    fakeout_set_manual (1);
    fakeout_set_realtime (0);

    deadbeef->plt_set_curr (plt);

    streamer_set_nextsong (2, 0);
    streamer_yield ();
    fakeout_consume (44100 * 4 * 2);

    ddb_playItem_t *curr = deadbeef->streamer_get_streaming_track();
    EXPECT_EQ(curr, tracks[2]);

    deadbeef->plt_remove_item(plt, tracks[2]);

    streamer_move_to_nextsong(0);
    streamer_yield ();
    fakeout_consume (44100 * 4 * 2);

    curr = deadbeef->streamer_get_streaming_track();

    EXPECT_EQ(deadbeef->plt_get_item_count(plt, PL_MAIN), 4);
    EXPECT_EQ(curr, tracks[1]); // the list is reversed

    deadbeef->pl_item_unref(curr);

    plt_set_curr (NULL);
    deadbeef->plt_unref(plt);
}

// Such as after a change in the settings of the output. The device plays the track in another format than its own.
TEST_F(StreamerTests, test_restartOutput_whilePlaying_asksForFormatOfTrackAgain) {
    playlist_t *plt = plt_alloc ("testplt");
    deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, "/sine.fake", NULL, NULL, NULL);
    plt_set_curr (plt);

    fakein_set_sleep (0);
    fakeout_set_manual (1);
    fakeout_set_realtime (0);
    streamer_set_nextsong (0, 0);
    streamer_yield ();
    fakeout_consume (44100 * 4);
    const ddb_waveformat_t track_fmt = _fakeout->fmt;

    ddb_waveformat_t device_fmt = track_fmt;
    device_fmt.samplerate = track_fmt.samplerate * 2;
    _fakeout->setformat (&device_fmt);
    streamer_set_output (_fakeout);
    EXPECT_EQ (_fakeout->state (), DDB_PLAYBACK_STATE_PLAYING);
    // what is in the buffer was made for the old format
    EXPECT_EQ (_fakeout->fmt.samplerate, device_fmt.samplerate);

    fakeout_consume (44100 * 4 * 2);
    EXPECT_EQ (_fakeout->fmt.samplerate, track_fmt.samplerate);

    fakeout_set_manual (0);
    plt_set_curr (NULL);
    plt_unref (plt);
}

TEST_F(StreamerTests, test_NaturalTrackTransition_SmallReads_FiresSongEventsOnce) {
    playlist_t *plt = plt_alloc ("testplt");
    playItem_t *trackA = (playItem_t *)deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, "/sine.fake", NULL, NULL, NULL);
    playItem_t *trackB = (playItem_t *)deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, (DB_playItem_t *)trackA, "/square.fake", NULL, NULL, NULL);

    fakein_set_sleep (0);
    fakeout_set_manual (1);
    fakeout_set_realtime (0);

    plt_set_curr (plt);
    streamer_set_repeat (DDB_REPEAT_OFF);
    streamer_set_shuffle (DDB_SHUFFLE_OFF);

    streamer_set_nextsong (0, 0);
    streamer_yield ();

    int wait_start = 0;
    while (plug_get_output ()->state () != DDB_PLAYBACK_STATE_PLAYING && wait_start < 5000) {
        usleep (1000);
        wait_start++;
    }
    ASSERT_EQ (plug_get_output ()->state (), DDB_PLAYBACK_STATE_PLAYING);

    char buf[1024];
    const int max_iterations = 10000;
    int iterations = 0;
    while (plug_get_output ()->state () != DDB_PLAYBACK_STATE_STOPPED && iterations < max_iterations) {
        int rb = 0;
        if (deadbeef->streamer_ok_to_read (sizeof (buf))) {
            rb = deadbeef->streamer_read (buf, sizeof (buf));
        }
        if (rb <= 0) {
            usleep (1000);
        }
        iterations++;
    }
    EXPECT_EQ (plug_get_output ()->state (), DDB_PLAYBACK_STATE_STOPPED);

    fakeout_set_manual (0);
    streamer_yield ();
    usleep (50000);

    plt_set_curr (NULL);
    plt_unref (plt);

    std::vector<SongEvent> events;
    {
        std::lock_guard<std::mutex> lock (_song_events_mutex);
        events = _song_events;
    }

    ASSERT_EQ (events.size (), 4u);
    EXPECT_EQ (events[0].id, DB_EV_SONGSTARTED);
    EXPECT_EQ (events[0].track, trackA);
    EXPECT_EQ (events[1].id, DB_EV_SONGFINISHED);
    EXPECT_EQ (events[1].track, trackA);
    EXPECT_EQ (events[2].id, DB_EV_SONGSTARTED);
    EXPECT_EQ (events[2].track, trackB);
    EXPECT_EQ (events[3].id, DB_EV_SONGFINISHED);
    EXPECT_EQ (events[3].track, trackB);
}

TEST_F(StreamerTests, test_PlayManyUnplayableTracks_StopsAfterConsecutiveFailureLimit) {
    playlist_t *plt = plt_alloc ("testplt");
    std::vector<playItem_t *> tracks;
    playItem_t *after = NULL;
    for (int i = 0; i < 30; i++) {
        char uri[64];
        snprintf (uri, sizeof (uri), "/nonexistent/track_%d.missing", i);
        playItem_t *it = pl_item_alloc_init (uri, NULL);
        after = plt_insert_item (plt, after, it);
        pl_item_unref (it);
        tracks.push_back (after);
    }

    fakein_set_sleep (0);
    fakeout_set_manual (0);
    fakeout_set_realtime (0);

    plt_set_curr (plt);
    streamer_set_repeat (DDB_REPEAT_OFF);
    streamer_set_shuffle (DDB_SHUFFLE_OFF);

    streamer_set_nextsong (0, 0);
    streamer_yield ();

    int wait_ms = 0;
    while (wait_ms < 5000) {
        playItem_t *streaming = streamer_get_streaming_track ();
        playItem_t *playing = streamer_get_playing_track ();
        int stopped = (_fakeout->state () == DDB_PLAYBACK_STATE_STOPPED && !streaming && !playing);
        if (streaming) {
            pl_item_unref (streaming);
        }
        if (playing) {
            pl_item_unref (playing);
        }
        if (stopped) {
            break;
        }
        usleep (1000);
        wait_ms++;
    }

    EXPECT_EQ (_fakeout->state (), DDB_PLAYBACK_STATE_STOPPED);

    int attempted = 0;
    for (playItem_t *it : tracks) {
        if (pl_get_played (it)) {
            attempted++;
        }
    }
    EXPECT_GT (attempted, 0);
    EXPECT_LE (attempted, 10);

    plt_set_curr (NULL);
    plt_unref (plt);
}

TEST_F(StreamerTests, test_PlayFewUnplayableThenPlayable_SkipsToPlayable) {
    playlist_t *plt = plt_alloc ("testplt");
    playItem_t *after = NULL;
    for (int i = 0; i < 3; i++) {
        char uri[64];
        snprintf (uri, sizeof (uri), "/nonexistent/track_%d.missing", i);
        playItem_t *it = pl_item_alloc_init (uri, NULL);
        after = plt_insert_item (plt, after, it);
        pl_item_unref (it);
    }
    playItem_t *playable = (playItem_t *)deadbeef->plt_insert_file2 (
        0,
        (ddb_playlist_t *)plt,
        (DB_playItem_t *)after,
        "/sine.fake",
        NULL,
        NULL,
        NULL);
    ASSERT_NE (playable, nullptr);

    fakein_set_sleep (0);
    fakeout_set_manual (0);
    fakeout_set_realtime (0);

    plt_set_curr (plt);
    streamer_set_repeat (DDB_REPEAT_OFF);
    streamer_set_shuffle (DDB_SHUFFLE_OFF);

    streamer_set_nextsong (0, 0);
    streamer_yield ();

    int wait_ms = 0;
    while (wait_ms < 5000) {
        playItem_t *streaming = streamer_get_streaming_track ();
        playItem_t *playing = streamer_get_playing_track ();
        int stopped = (_fakeout->state () == DDB_PLAYBACK_STATE_STOPPED && !streaming && !playing);
        if (streaming) {
            pl_item_unref (streaming);
        }
        if (playing) {
            pl_item_unref (playing);
        }
        if (stopped) {
            break;
        }
        usleep (1000);
        wait_ms++;
    }

    EXPECT_EQ (_fakeout->state (), DDB_PLAYBACK_STATE_STOPPED);

    usleep (50000);

    EXPECT_EQ (pl_get_played (playable), 1);

    bool playable_started = false;
    bool playable_finished = false;
    {
        std::lock_guard<std::mutex> lock (_song_events_mutex);
        for (const SongEvent &ev : _song_events) {
            if (ev.track == playable && ev.id == DB_EV_SONGSTARTED) {
                playable_started = true;
            }
            if (ev.track == playable && ev.id == DB_EV_SONGFINISHED) {
                playable_finished = true;
            }
        }
    }
    EXPECT_TRUE (playable_started);
    EXPECT_TRUE (playable_finished);

    plt_set_curr (NULL);
    plt_unref (plt);
}

// The stop of fakeout waits for its thread, and that thread needs the streamer lock for each read:
// switching must not stop the output with that lock held.
TEST_F(StreamerTests, test_SwitchAlbumsWhilePlaying_OutputStopWaitsForItsThread_EverySwitchPlays) {
    const int num_albums = 3;
    const int tracks_per_album = 2;

    playlist_t *plt = plt_alloc ("testplt");
    std::vector<playItem_t *> tracks;
    DB_playItem_t *after = NULL;
    for (int i = 0; i < num_albums * tracks_per_album; i++) {
        after = deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, after, "/sine.fake", NULL, NULL, NULL);
        ASSERT_NE (after, nullptr);
        char album[20];
        snprintf (album, sizeof (album), "album%d", i / tracks_per_album);
        deadbeef->pl_replace_meta (after, "artist", "artist");
        deadbeef->pl_replace_meta (after, "album", album);
        tracks.push_back ((playItem_t *)after);
    }

    fakein_set_sleep (0);
    fakeout_set_manual (0);
    fakeout_set_realtime (0);

    // the output reads as fast as it can: stay on the chosen track
    streamer_set_repeat (DDB_REPEAT_SINGLE);
    streamer_set_shuffle (DDB_SHUFFLE_OFF);

    plt_set_curr (plt);
    streamer_set_nextsong (0, 0);
    streamer_yield ();

    // a deadlock would also block the end of the test: abort instead
    std::atomic<bool> done (false);
    std::atomic<int> switches (0);
    std::thread watchdog ([&] {
        for (int ms = 0; !done; ms += 10) {
            if (ms >= 60000) {
                fprintf (stderr, "hang after %d album switches\n", switches.load ());
                abort ();
            }
            usleep (10000);
        }
    });

    int album = 0;
    int lost = 0;
    for (int i = 0; i < 60; i++) {
        bool random = i % 3 == 2;
        if (random) {
            streamer_move_to_randomalbum (1);
        }
        else if (album < num_albums - 1 && (album == 0 || i % 2)) {
            album++;
            streamer_move_to_nextalbum (1);
        }
        else {
            // from the first track of an album
            album--;
            streamer_move_to_prevalbum (1);
        }
        streamer_yield ();

        bool playing = false;
        for (int ms = 0; ms < 5000 && !playing; ms++) {
            playItem_t *it = streamer_get_playing_track ();
            if (random) {
                for (int n = 0; n < num_albums; n++) {
                    if (it == tracks[n * tracks_per_album]) {
                        album = n;
                    }
                }
            }
            playing = it == tracks[album * tracks_per_album] && _fakeout->state () == DDB_PLAYBACK_STATE_PLAYING
                && streamer_get_playpos () > 0;
            if (it) {
                pl_item_unref (it);
            }
            if (!playing) {
                usleep (1000);
            }
        }
        if (!playing) {
            lost++;
        }
        switches++;
    }
    done = true;
    watchdog.join ();

    EXPECT_EQ (lost, 0);

    streamer_set_nextsong (-1, 0);
    streamer_yield ();
    streamer_set_repeat (DDB_REPEAT_OFF);
    plt_set_curr (NULL);
    plt_unref (plt);
}

// Plays one track of fakein (5 seconds) with the null output, and pauses it for a moment.
// Returns how long it was playing, without the pause.
static double
play_track_with_nullout (int realtime) {
    const double pause_duration = 0.7;

    DB_output_t *nullout = (DB_output_t *)nullout_load (plug_get_api ());
    conf_set_int ("nullout.realtime", realtime);
    nullout->plugin.message (DB_EV_CONFIGCHANGED, 0, 0, 0);
    DB_output_t *prev_output = plug_get_output_plugin ();
    streamer_set_output (nullout);

    playlist_t *plt = plt_alloc ("testplt");
    deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, "/sine.fake", NULL, NULL, NULL);
    plt_set_curr (plt);
    streamer_set_repeat (DDB_REPEAT_OFF);

    auto start = std::chrono::steady_clock::now ();
    streamer_set_nextsong (0, 0);
    streamer_yield ();

    double paused = 0;
    if (realtime) {
        usleep (1000000);
        auto pause_start = std::chrono::steady_clock::now ();
        nullout->pause ();
        usleep ((useconds_t)(pause_duration * 1000000));
        nullout->unpause ();
        paused = std::chrono::duration<double> (std::chrono::steady_clock::now () - pause_start).count ();
    }
    for (int ms = 0; ms < 15000 && nullout->state () != DDB_PLAYBACK_STATE_STOPPED; ms++) {
        usleep (1000);
    }
    std::chrono::duration<double> elapsed = std::chrono::steady_clock::now () - start;
    EXPECT_EQ (nullout->state (), DDB_PLAYBACK_STATE_STOPPED);

    streamer_set_output (prev_output);
    conf_set_int ("nullout.realtime", 0);
    nullout->plugin.message (DB_EV_CONFIGCHANGED, 0, 0, 0);
    plt_set_curr (NULL);
    plt_unref (plt);
    return elapsed.count () - paused;
}

TEST_F(StreamerTests, test_NullOutput_RealtimePaceOn_TrackTakesItsDuration) {
    fakein_set_sleep (0);
    double duration = play_track_with_nullout (1);
    EXPECT_GT (duration, 4.9);
    // About 5.4 seconds, with the silence which the output plays until the streamer stops it. A busy computer adds to that;
    // at half the speed it would be 10 seconds.
    EXPECT_LT (duration, 9);
}

TEST_F(StreamerTests, test_NullOutput_RealtimePaceOff_TrackIsReadAsFastAsPossible) {
    fakein_set_sleep (0);
    double duration = play_track_with_nullout (0);
    EXPECT_LT (duration, 3);
}

static const int fakein_track_frames = 44100 * 5;
static const int fakein_frame_size = 8;

typedef struct {
    int frames;           // how many frames streamer_read returned
    int empty_reads;      // the reads without data after them, until the output was stopped
    double empty_seconds; // how long that took
    bool stopped;
} end_of_playback_t;

// Plays two tracks of fakein (5 seconds each, on two albums) to the end, reading in blocks of the given number of frames.
// From the end of the input on it reads in real time, and with end_read_size, if that isn't 0.
static end_of_playback_t
play_to_the_end (int read_frames, int end_read_size) {
    playlist_t *plt = plt_alloc ("testplt");
    DB_playItem_t *track = NULL;
    for (int i = 0; i < 2; i++) {
        track = deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, track, "/sine.fake", NULL, NULL, NULL);
        deadbeef->pl_replace_meta (track, "artist", "artist");
        deadbeef->pl_replace_meta (track, "album", i ? "album2" : "album1");
    }
    plt_set_curr (plt);

    fakein_set_sleep (0);
    fakeout_set_manual (1);
    fakeout_set_realtime (0);
    streamer_set_repeat (DDB_REPEAT_OFF);
    streamer_set_shuffle (DDB_SHUFFLE_OFF);

    streamer_set_nextsong (0, 0);
    streamer_yield ();

    end_of_playback_t res = {};
    std::vector<char> buffer (read_frames * fakein_frame_size);
    int size = (int)buffer.size ();
    DB_output_t *output = plug_get_output ();
    bool ended = false;
    auto start = std::chrono::steady_clock::now ();
    auto last_data = start;
    auto next_read = start;
    while (std::chrono::steady_clock::now () - start < std::chrono::seconds (15)) {
        if (output->state () == DDB_PLAYBACK_STATE_STOPPED) {
            res.stopped = true;
            break;
        }
        int bytes = 0;
        if (deadbeef->streamer_ok_to_read (size)) {
            bytes = deadbeef->streamer_read (buffer.data (), size);
        }
        auto now = std::chrono::steady_clock::now ();
        if (bytes > 0) {
            res.frames += bytes / fakein_frame_size;
            res.empty_reads = 0;
            last_data = now;
        }
        else {
            res.empty_reads++;
        }
        if (!ended) {
            playItem_t *playing_track = streamer_get_playing_track ();
            playItem_t *streaming_track = streamer_get_streaming_track ();
            ended = res.frames > 0 && !playing_track && !streaming_track;
            if (playing_track) {
                pl_item_unref (playing_track);
            }
            if (streaming_track) {
                pl_item_unref (streaming_track);
            }
            next_read = now;
            if (ended && end_read_size) {
                size = end_read_size;
            }
        }
        if (ended) {
            next_read += std::chrono::microseconds ((int64_t)read_frames * 1000000 / 44100);
            std::this_thread::sleep_until (next_read);
        }
        else if (bytes <= 0) {
            usleep (1000);
        }
    }
    res.empty_seconds = std::chrono::duration<double> (std::chrono::steady_clock::now () - last_data).count ();

    streamer_set_nextsong (-1, 0);
    streamer_yield ();
    fakeout_set_manual (0);
    plt_set_curr (NULL);
    plt_unref (plt);
    return res;
}

// The end of the last track must not be lost, however short the reads of the output are.
TEST_F(StreamerTests, test_EndOfPlaylist_AnyReadSize_EverythingIsReadBeforeTheStop) {
    static const int read_frames[] = { 128, 256, 1024, 4096 };
    for (int frames : read_frames) {
        end_of_playback_t end = play_to_the_end (frames, 0);
        EXPECT_TRUE (end.stopped) << frames;
        EXPECT_EQ (end.frames, fakein_track_frames * 2) << frames;
        // the output gets time to play its own buffer, but not forever
        EXPECT_GE (end.empty_reads, 19) << frames;
        EXPECT_LT (end.empty_seconds, frames * 20 / 44100. + 0.5) << frames;
    }
}

TEST_F(StreamerTests, test_StopAfterCurrentAlbumAndQueue_SmallReads_StopsAtTheEndOfTheTrack) {
    static const char *const options[] = {
        "playlist.stop_after_current",
        "playlist.stop_after_album",
        "playlist.stop_after_queue",
    };
    for (const char *option : options) {
        conf_set_int (option, 1);
        streamer_configchanged ();
        end_of_playback_t end = play_to_the_end (128, 0);
        conf_set_int (option, 0);
        streamer_configchanged ();
        EXPECT_TRUE (end.stopped) << option;
        EXPECT_EQ (end.frames, fakein_track_frames) << option;
        EXPECT_LT (end.empty_seconds, 0.6) << option;
    }
}

// The option which stopped the playback is switched off again, and everybody is told of it once, not at every read until
// the output is stopped.
TEST_F(StreamerTests, test_StopAfterCurrentAlbumAndQueueWithReset_EndOfTrack_SendsConfigChangedOnce) {
    static const char *const options[] = {
        "playlist.stop_after_current",
        "playlist.stop_after_album",
        "playlist.stop_after_queue",
    };
    for (const char *option : options) {
        conf_set_int ((std::string (option) + "_reset").c_str (), 1);
    }
    for (const char *option : options) {
        conf_set_int (option, 1);
        streamer_configchanged ();
        ASSERT_TRUE (wait_for_mainloop ());
        count_configchanged = 0;
        end_of_playback_t end = play_to_the_end (128, 0);
        ASSERT_TRUE (wait_for_mainloop ());
        EXPECT_TRUE (end.stopped) << option;
        EXPECT_EQ (end.frames, fakein_track_frames) << option;
        EXPECT_EQ (conf_get_int (option, -1), 0) << option;
        EXPECT_EQ (count_configchanged, 1) << option;

        // off now: the next time everything is played, and there is nothing to tell
        count_configchanged = 0;
        end = play_to_the_end (128, 0);
        ASSERT_TRUE (wait_for_mainloop ());
        EXPECT_TRUE (end.stopped) << option;
        EXPECT_EQ (end.frames, fakein_track_frames * 2) << option;
        EXPECT_EQ (count_configchanged, 0) << option;
    }
}

// An output whose reads are too short for a single frame never gets the rest: it is stopped nevertheless.
TEST_F(StreamerTests, test_EndOfPlaylist_ReadsWithoutData_OutputIsStopped) {
    end_of_playback_t end = play_to_the_end (128, fakein_frame_size - 1);
    EXPECT_TRUE (end.stopped);
    EXPECT_LT (end.frames, fakein_track_frames * 2);
    EXPECT_LT (end.empty_seconds, 1);
}

typedef struct {
    std::mutex mutex;
    std::vector<std::vector<float>> data; // of every call
} vis_data_t;

static void
vis_data_listener (void *ctx, const ddb_audio_data_t *data) {
    vis_data_t *vis = (vis_data_t *)ctx;
    std::lock_guard<std::mutex> lock (vis->mutex);
    vis->data.emplace_back (data->data, data->data + data->nframes * data->fmt->channels);
}

// Plays the start of a track with the given format, and returns what each read got. There is always enough input, so a
// short read is a fault. The first read which is returned is the first one with data.
static std::vector<std::vector<float>>
read_start_of_track (const char *fname, int samplerate, int channels, int read_frames, int total_frames) {
    playlist_t *plt = plt_alloc ("testplt");
    fakein_set_format (samplerate, channels);
    deadbeef->plt_insert_file2 (0, (ddb_playlist_t *)plt, NULL, fname, NULL, NULL, NULL);
    plt_set_curr (plt);

    fakein_set_sleep (0);
    fakeout_set_manual (1);
    fakeout_set_realtime (0);
    streamer_set_repeat (DDB_REPEAT_OFF);
    streamer_set_shuffle (DDB_SHUFFLE_OFF);
    streamer_set_nextsong (0, 0);
    streamer_yield ();

    std::vector<std::vector<float>> reads;
    std::vector<float> buffer (read_frames * channels);
    int size = (int)(buffer.size () * sizeof (float));
    auto start = std::chrono::steady_clock::now ();
    int frames = 0;
    bool all_decoded = false;
    while (frames < total_frames && std::chrono::steady_clock::now () - start < std::chrono::seconds (5)) {
        if (!all_decoded && !reads.empty ()) {
            playItem_t *streaming_track = streamer_get_streaming_track ();
            all_decoded = streaming_track == NULL;
            if (streaming_track) {
                pl_item_unref (streaming_track);
            }
        }
        if (!deadbeef->streamer_ok_to_read (size) || (!all_decoded && streamreader_num_blocks_ready () < 8)) {
            usleep (1000);
            continue;
        }
        int bytes = deadbeef->streamer_read ((char *)buffer.data (), size);
        if (bytes > 0 || !reads.empty ()) {
            reads.emplace_back (buffer.begin (), buffer.begin () + bytes / sizeof (float));
            frames += bytes / (int)sizeof (float) / channels;
        }
    }
    EXPECT_GE (frames, total_frames);

    streamer_set_nextsong (-1, 0);
    streamer_yield ();
    fakeout_set_manual (0);
    fakein_set_format (44100, 2);
    plt_set_curr (NULL);
    plt_unref (plt);
    return reads;
}

// Output plugins fill the rest of a short read with silence: it's heard as a click.
TEST_F(StreamerTests, test_AnySampleRateAndReadSize_WithEnoughInput_ReadsAreNeverShort) {
    static const int samplerates[] = { 8000, 11025, 22050, 44100 };
    static const int read_frames[] = { 1000, 1024, 8192 };
    for (int samplerate : samplerates) {
        for (int channels = 1; channels <= 2; channels++) {
            for (int size : read_frames) {
                SCOPED_TRACE (
                    std::to_string (samplerate) + " Hz, channels: " + std::to_string (channels) +
                    ", frames: " + std::to_string (size));
                auto reads = read_start_of_track ("/ramp.fake", samplerate, channels, size, 40000);
                int short_reads = 0;
                int wrong_samples = 0;
                int frame = 0;
                for (auto &read : reads) {
                    short_reads += (int)read.size () != size * channels;
                    for (size_t i = 0; i < read.size (); i++) {
                        wrong_samples += read[i] != fakein_ramp_value (frame + (int)i / channels);
                    }
                    frame += (int)read.size () / channels;
                }
                EXPECT_EQ (short_reads, 0) << "of " << reads.size ();
                EXPECT_EQ (wrong_samples, 0);
            }
        }
    }
}

static int (*normal_setformat) (ddb_waveformat_t *fmt);
static ddb_waveformat_t requested_format;

static int
setformat_with_32_channels (ddb_waveformat_t *fmt) {
    requested_format = *fmt;
    ddb_waveformat_t wide = *fmt;
    wide.channels = 32;
    wide.channelmask = 0xffffffff;
    return normal_setformat (&wide);
}

// The buffer has 24 times the size of a block. The data which doesn't fit is dropped, and not written past the end.
TEST_F(StreamerTests, test_OutputDataLargerThanTheBuffer_IsCutOff) {
    normal_setformat = _fakeout->setformat;
    _fakeout->setformat = setformat_with_32_channels;
    auto reads = read_start_of_track ("/ramp.fake", 44100, 1, 1024, 40000);
    _fakeout->setformat = normal_setformat;
    normal_setformat (&requested_format);

    ASSERT_FALSE (reads.empty ());
    ASSERT_EQ (reads[0].size (), 1024);
    for (int frame = 0; frame < 1024 / 32; frame++) {
        EXPECT_EQ (reads[0][frame * 32], fakein_ramp_value (frame));
        EXPECT_EQ (reads[0][frame * 32 + 1], 0);
    }
}

// How many reads of a mono track got other data than the waveform listener, which should get silence after the end of it.
static int
count_different_waveforms (int samplerate, int read_frames, int total_frames) {
    vis_data_t vis;
    deadbeef->vis_waveform_listen (&vis, vis_data_listener);
    auto reads = read_start_of_track ("/ramp.fake", samplerate, 1, read_frames, total_frames);

    // The listener is called on another thread, once for every read. The reads before the first one with data don't count.
    std::vector<std::vector<float>> data;
    for (int i = 0; i < 2000 && data.size () < reads.size (); i++) {
        usleep (1000);
        data.clear ();
        std::lock_guard<std::mutex> lock (vis.mutex);
        for (auto &d : vis.data) {
            if (!data.empty () || (!d.empty () && d[0] != 0)) {
                data.push_back (d);
            }
        }
    }
    deadbeef->vis_waveform_unlisten (&vis);

    EXPECT_GE (data.size (), reads.size ());
    int different = 0;
    for (size_t i = 0; i < reads.size () && i < data.size (); i++) {
        reads[i].resize (read_frames);
        different += data[i] != reads[i];
    }
    return different;
}

// The oscilloscope shows what is read by the output
TEST_F(StreamerTests, test_LowSampleRate_WaveformListener_GetsTheSameDataAsTheOutput) {
    EXPECT_EQ (count_different_waveforms (11025, 1000, 40000), 0);
}

// The last read of the track gets 500 frames. The listener must not get older data after them.
TEST_F(StreamerTests, test_EndOfTrack_WaveformListener_GetsSilenceAfterIt) {
    EXPECT_EQ (count_different_waveforms (44100, 1000, fakein_track_frames), 0);
}

// The spectrum of a steady tone doesn't change, and has nothing but the tone.
TEST_F(StreamerTests, test_LowSampleRate_SpectrumListener_GetsASteadySpectrum) {
    vis_data_t vis;
    deadbeef->vis_spectrum_listen2 (&vis, vis_data_listener);
    auto reads = read_start_of_track ("/tone.fake", 11025, 1, 1000, 40000);
    deadbeef->vis_spectrum_unlisten (&vis);

    // the first reads have no data, and the last one is the empty update at the stop
    int count = 0;
    float min_peak = 0;
    float max_peak = 0;
    float max_other = 0;
    for (auto &d : vis.data) {
        size_t peak = std::max_element (d.begin (), d.end ()) - d.begin ();
        if (d.empty () || d[peak] <= 0) {
            continue;
        }
        // (min and max can be macros of common.h)
        min_peak = count ? std::min<float> (min_peak, d[peak]) : d[peak];
        max_peak = std::max<float> (max_peak, d[peak]);
        for (size_t i = 0; i < d.size (); i++) {
            if (i + 8 < peak || i > peak + 8) {
                max_other = std::max<float> (max_other, d[i] / d[peak]);
            }
        }
        count++;
    }
    EXPECT_GE (count, 40);
    EXPECT_GT (min_peak, max_peak * 0.99);
    EXPECT_LT (max_other, 0.001);
}

// A DSP plugin with one parameter
typedef struct {
    ddb_dsp_context_t ctx;
} used_dsp_t;

static DB_dsp_t used_dsp;
static std::atomic<int> used_dsp_closed;
static float used_dsp_param;
static std::function<void ()> used_dsp_hook; // called once, by set_param or get_param
static DB_functions_t used_dsp_api; // calls the hook in streamer_get_dsp_chain, too
// freed at the end of the test: a failure must not crash the program
static std::vector<ddb_dsp_context_t *> used_dsp_closed_contexts;

static ddb_dsp_context_t *
used_dsp_open (void) {
    used_dsp_t *dsp = (used_dsp_t *)malloc (sizeof (used_dsp_t));
    DDB_INIT_DSP_CONTEXT (dsp, used_dsp_t, &used_dsp);
    return &dsp->ctx;
}

static void
used_dsp_close (ddb_dsp_context_t *ctx) {
    used_dsp_closed_contexts.push_back (ctx);
    used_dsp_closed++;
}

static void
used_dsp_call_hook (void) {
    std::function<void ()> hook;
    hook.swap (used_dsp_hook);
    if (hook) {
        hook ();
    }
}

// The playing DSP chain is replaced on another thread while the UI uses it
class StreamerDspChainTests: public StreamerTests {
protected:
    std::thread _streamer;
    int _closed_while_used = -1;
    scriptableItem_t *_list = NULL;

    void SetUp() override {
        StreamerTests::SetUp ();
        used_dsp.plugin.type = DB_PLUGIN_DSP;
        used_dsp.plugin.id = "used_dsp";
        used_dsp.plugin.name = "Used DSP";
        used_dsp.open = used_dsp_open;
        used_dsp.close = used_dsp_close;
        used_dsp.num_params = [] () { return 1; };
        used_dsp.set_param = [] (ddb_dsp_context_t *ctx, int p, const char *val) {
            used_dsp_param = atof (val);
            used_dsp_call_hook ();
        };
        used_dsp.get_param = [] (ddb_dsp_context_t *ctx, int p, char *val, int sz) {
            snprintf (val, sz, "%f", used_dsp_param);
            used_dsp_call_hook ();
        };
        DB_dsp_t **dsps = deadbeef->plug_get_dsp_list ();
        while (*dsps) {
            dsps++;
        }
        dsps[0] = &used_dsp;
        dsps[1] = NULL;

        scriptableDspInit (deadbeef);
        streamer_set_dsp_chain_real (used_dsp_open ());
        _list = scriptableDspPresetFromDspChain (streamer_get_dsp_chain ());
        used_dsp_closed = 0;
        used_dsp_hook = [this] () {
            _streamer = std::thread ([] () { streamer_set_dsp_chain_real (used_dsp_open ()); });
            // long enough for the other thread, if nothing stops it
            for (int i = 0; i < 200 && !used_dsp_closed; i++) {
                usleep (1000);
            }
            _closed_while_used = used_dsp_closed;
        };
    }

    void TearDown() override {
        used_dsp_hook = nullptr;
        deadbeef = plug_get_api ();
        scriptableDspInit (deadbeef);
        streamer_set_dsp_chain_real (NULL);
        scriptableItemFree (_list);
        plug_remove_plugin (&used_dsp);
        StreamerTests::TearDown ();
        for (auto ctx : used_dsp_closed_contexts) {
            free (ctx);
        }
        used_dsp_closed_contexts.clear ();
    }

    // Runs a function of the UI. The chain is replaced as soon as the function has got it, before it's used.
    void expectChainIsKeptWhile (std::function<void ()> use) {
        used_dsp_api = *deadbeef;
        used_dsp_api.streamer_get_dsp_chain = [] () {
            ddb_dsp_context_t *chain = streamer_get_dsp_chain ();
            used_dsp_call_hook ();
            return chain;
        };
        deadbeef = &used_dsp_api;
        scriptableDspInit (deadbeef);
        use ();
        ASSERT_TRUE (_streamer.joinable ());
        _streamer.join (); // it never ends if the function has left the chain locked
        EXPECT_EQ (_closed_while_used, 0);
        EXPECT_EQ (used_dsp_closed, 1);
    }
};

TEST_F(StreamerDspChainTests, test_ReplaceChainWhileParameterIsSet_FreesItAfterwards) {
    scriptableItem_t *node = scriptableItemChildren (_list);
    while (strcmp (scriptableItemPropertyValueForKey (node, "pluginId"), "used_dsp")) {
        node = scriptableItemNext (node); // the equalizer of the streamer
    }
    scriptableItemSetPropertyValueForKey (node, "5", "0");
    EXPECT_EQ (used_dsp_param, 5);
    ASSERT_TRUE (_streamer.joinable ());
    _streamer.join ();
    EXPECT_EQ (_closed_while_used, 0);
    EXPECT_EQ (used_dsp_closed, 1);
}

TEST_F(StreamerDspChainTests, test_ReplaceChainWhileItIsSaved_FreesItAfterwards) {
    deadbeef->streamer_dsp_chain_save ();
    ASSERT_TRUE (_streamer.joinable ());
    _streamer.join ();
    EXPECT_EQ (_closed_while_used, 0);
    EXPECT_EQ (used_dsp_closed, 1);
}

TEST_F(StreamerDspChainTests, test_ReplaceChainWhileListIsMade_FreesItAfterwards) {
    expectChainIsKeptWhile ([this] () {
        scriptableItemFree (_list);
        used_dsp_param = 3;
        _list = scriptableDspPresetFromPlayingChain ();
        EXPECT_EQ (atof (scriptableItemPropertyValueForKey (scriptableItemChildren (_list), "0")), 3);
    });
}

TEST_F(StreamerDspChainTests, test_ReplaceChainWhileListIsUpdated_FreesItAfterwards) {
    expectChainIsKeptWhile ([this] () {
        used_dsp_param = 4;
        EXPECT_EQ (scriptableDspPresetUpdateFromPlayingChain (_list), 0);
        EXPECT_EQ (atof (scriptableItemPropertyValueForKey (scriptableItemChildren (_list), "0")), 4);
    });
}

TEST_F(StreamerDspChainTests, test_ReplaceChainWhileEqualizerIsRead_FreesItAfterwards) {
    used_dsp.plugin.id = "supereq";
    used_dsp_param = 2;
    float values[2] = { 0, 0 };
    expectChainIsKeptWhile ([&values] () { EXPECT_EQ (eq_get_params (1, 2, values), 0); });
    EXPECT_EQ (values[0], 2);
    EXPECT_EQ (values[1], 2);
}

TEST_F(StreamerDspChainTests, test_ReplaceChainWhileEqualizerIsSet_FreesItAfterwards) {
    used_dsp.plugin.id = "supereq";
    const float values[2] = { 5, 6 };
    expectChainIsKeptWhile ([&values] () { EXPECT_EQ (eq_set_params (1, 2, values), 0); });
    EXPECT_EQ (used_dsp_param, 6);
}

TEST_F(StreamerDspChainTests, test_ReplaceChainWhileEqualizerIsSwitchedOff_FreesItAfterwards) {
    used_dsp.plugin.id = "supereq";
    ddb_dsp_context_t *previous = streamer_get_dsp_chain ();
    previous->enabled = 1;
    expectChainIsKeptWhile ([] () { EXPECT_EQ (eq_set_enabled (0), 0); });
    EXPECT_EQ (previous->enabled, 0);
}

TEST_F(StreamerDspChainTests, test_ReplaceChainWhileStateOfEqualizerIsRead_FreesItAfterwards) {
    used_dsp.plugin.id = "supereq";
    streamer_get_dsp_chain ()->enabled = 1;
    expectChainIsKeptWhile ([] () { EXPECT_EQ (eq_get_enabled (), 1); });
}

TEST_F(StreamerDspChainTests, test_ReplaceChainWhileEqualizerPresetIsSaved_FreesItAfterwards) {
    used_dsp.plugin.id = "supereq";
    std::string file = std::string (deadbeef->get_system_dir (DDB_SYS_DIR_CONFIG)) + "/test.ddbeq";
    expectChainIsKeptWhile ([&file] () { EXPECT_EQ (eq_preset_save (file.c_str ()), 0); });
    EXPECT_EQ (unlink (file.c_str ()), 0);
}

TEST_F(StreamerDspChainTests, test_NoEqualizer_FunctionsFailAndLeaveChainUnlocked) {
    float value = 1;
    expectChainIsKeptWhile ([&value] () {
        EXPECT_EQ (eq_get_enabled (), -1);
        EXPECT_EQ (eq_set_enabled (1), -1);
        EXPECT_EQ (eq_get_params (0, 1, &value), -1);
        EXPECT_EQ (eq_set_params (0, 1, &value), -1);
    });
    EXPECT_EQ (value, 1);
}

#pragma mark - Reset while a block is read

// A decoder which gives blocks with the numbers 1, 2, 3...
static char _numbered_reads;
// During this read the streamer is reset, as by vfs_curl when a radio station sends nothing any more
static char _read_with_reset;

static int
_numbered_read (DB_fileinfo_t *info, char *buffer, int size) {
    memset (buffer, ++_numbered_reads, size);
    if (_numbered_reads == _read_with_reset) {
        streamreader_reset ();
    }
    return size;
}

class StreamreaderTests: public ::testing::Test {
protected:
    void SetUp() override {
        conf_init (); // for the settings of ReplayGain
        conf_enable_saving (0);
        streamreader_init ();
        _mutex = mutex_create ();
        _track = pl_item_alloc ();
        _numbered_reads = 0;
        _decoder.read = _numbered_read;
        _info.plugin = &_decoder;
        _info.fmt.bps = 16;
        _info.fmt.channels = 2;
        _info.fmt.samplerate = 44100;
    }

    void TearDown() override {
        streamreader_free ();
        pl_item_unref (_track);
        mutex_free (_mutex);
        conf_free ();
    }

    void readBlock () {
        streamblock_t *block = streamreader_get_next_block ();
        ASSERT_NE (block, nullptr);
        ASSERT_EQ (streamreader_read_block (block, _track, &_info, _mutex), 0);
        streamreader_enqueue_block (block);
        mutex_unlock (_mutex);
    }

    void expectNextBlock (char number) {
        streamblock_t *block = streamreader_get_curr_block ();
        ASSERT_NE (block, nullptr);
        EXPECT_EQ (block->pos, 0);
        EXPECT_EQ (block->buf[0], number);
        streamreader_next_block ();
    }

    uintptr_t _mutex;
    playItem_t *_track;
    DB_decoder_t _decoder = {};
    DB_fileinfo_t _info = {};
};

TEST_F(StreamreaderTests, test_resetDuringRead_laterBlocksArePlayedInOrder) {
    _read_with_reset = 3;
    for (int i = 0; i < 5; i++) {
        readBlock ();
    }
    EXPECT_EQ (streamreader_num_blocks_ready (), 3);
    // the block which was read during the reset is dropped with the others, and another one is read for it
    expectNextBlock (4);
    expectNextBlock (5);
    expectNextBlock (6);
    EXPECT_EQ (streamreader_get_curr_block (), nullptr);
}

TEST_F(StreamreaderTests, test_noReset_allBlocksArePlayedInOrder) {
    _read_with_reset = 0;
    for (int i = 0; i < 3; i++) {
        readBlock ();
    }
    expectNextBlock (1);
    expectNextBlock (2);
    expectNextBlock (3);
    EXPECT_EQ (streamreader_get_curr_block (), nullptr);
}
