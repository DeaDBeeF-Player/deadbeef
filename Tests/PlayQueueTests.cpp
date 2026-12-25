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

#include <vector>
#include <gtest/gtest.h>
#include "messagepump.h"
#include "playlist.h"
#include "playqueue.h"

extern "C" {
#include <deadbeef/deadbeef.h>
#include "actionhandlers.h"
extern DB_functions_t *deadbeef;
}

// The queue is full in these tests: one element more than its tracks is outside of the array
class PlayQueueTests : public ::testing::Test {
protected:
    static const int SIZE = 100;
    std::vector<playItem_t *> _tracks;
    std::vector<playItem_t *> _expected;

    void SetUp () override {
        messagepump_init ();
        playqueue_clear ();
        for (int i = 0; i < SIZE; i++) {
            playItem_t *it = pl_item_alloc ();
            _tracks.push_back (it);
            ASSERT_EQ (playqueue_push (it), 0);
        }
        _expected = _tracks;
    }

    void TearDown () override {
        playqueue_clear ();
        messagepump_free ();
        for (playItem_t *it : _tracks) {
            EXPECT_EQ (it->_refc, 1);
            pl_item_unref (it);
        }
    }

    std::vector<playItem_t *> queue () {
        std::vector<playItem_t *> result;
        for (int i = 0; i < playqueue_getcount (); i++) {
            playItem_t *it = playqueue_get_item (i);
            result.push_back (it);
            pl_item_unref (it);
        }
        return result;
    }

    void testRemove (int n) {
        playqueue_remove (_tracks[n]);
        _expected.erase (_expected.begin () + n);
        EXPECT_EQ (queue (), _expected);
        EXPECT_EQ (playqueue_test (_tracks[n]), -1);
    }

    void testRemoveNth (int n) {
        playqueue_remove_nth (n);
        _expected.erase (_expected.begin () + n);
        EXPECT_EQ (queue (), _expected);
    }
};

TEST_F (PlayQueueTests, push_fullQueue_fails) {
    EXPECT_EQ (playqueue_push (_tracks[0]), -1);
    EXPECT_EQ (queue (), _expected);
}

TEST_F (PlayQueueTests, remove_firstOfFullQueue_keepsTheOrder) {
    testRemove (0);
}

TEST_F (PlayQueueTests, remove_middleOfFullQueue_keepsTheOrder) {
    testRemove (SIZE / 2);
}

TEST_F (PlayQueueTests, remove_lastOfFullQueue_keepsTheOrder) {
    testRemove (SIZE - 1);
}

TEST_F (PlayQueueTests, remove_trackWhichIsQueuedTwice_removesBoth) {
    playqueue_remove_nth (SIZE - 1);
    playqueue_insert_at (10, _tracks[50]); // now at 10 and 51, and the queue is full again
    _expected.pop_back ();
    _expected.erase (_expected.begin () + 50);

    playqueue_remove (_tracks[50]);

    EXPECT_EQ (queue (), _expected);
}

TEST_F (PlayQueueTests, removeNth_firstOfFullQueue_keepsTheOrder) {
    testRemoveNth (0);
}

TEST_F (PlayQueueTests, removeNth_middleOfFullQueue_keepsTheOrder) {
    testRemoveNth (SIZE / 2);
}

TEST_F (PlayQueueTests, removeNth_lastOfFullQueue_keepsTheOrder) {
    testRemoveNth (SIZE - 1);
}

TEST_F (PlayQueueTests, pop_fullQueue_removesTheFirst) {
    playqueue_pop ();
    _expected.erase (_expected.begin ());
    EXPECT_EQ (queue (), _expected);
}

TEST_F (PlayQueueTests, insertAt_queueWithOneFreePlace_keepsTheOrder) {
    playqueue_remove_nth (SIZE - 1);
    playqueue_insert_at (0, _tracks[SIZE - 1]);
    _expected.pop_back ();
    _expected.insert (_expected.begin (), _tracks[SIZE - 1]);
    EXPECT_EQ (queue (), _expected);
}

// The actions for the playing track. The queue has 3 tracks, and a 4th one plays.
class PlayQueueActionTests : public PlayQueueTests {
protected:
    static playItem_t *_playing;
    DB_functions_t *_api;
    DB_functions_t _fakeApi;

    static DB_playItem_t *getPlayingTrack () {
        if (_playing) {
            pl_item_ref (_playing);
        }
        return (DB_playItem_t *)_playing;
    }

    void SetUp () override {
        PlayQueueTests::SetUp ();
        while (playqueue_getcount () > 3) {
            playqueue_remove_nth (3);
        }
        _expected.resize (3);
        _playing = _tracks[3];

        _api = deadbeef;
        _fakeApi = *deadbeef;
        _fakeApi.streamer_get_playing_track_safe = getPlayingTrack;
        deadbeef = &_fakeApi;
    }

    void TearDown () override {
        deadbeef = _api;
        PlayQueueTests::TearDown ();
    }
};

playItem_t *PlayQueueActionTests::_playing;

TEST_F (PlayQueueActionTests, add_playingTrack_isLast) {
    action_add_to_playqueue_handler (NULL, DDB_ACTION_CTX_NOWPLAYING);
    _expected.push_back (_playing);
    EXPECT_EQ (queue (), _expected);
}

TEST_F (PlayQueueActionTests, prepend_playingTrack_isFirst) {
    action_prepend_to_playqueue_handler (NULL, DDB_ACTION_CTX_NOWPLAYING);
    _expected.insert (_expected.begin (), _playing);
    EXPECT_EQ (queue (), _expected);
}

TEST_F (PlayQueueActionTests, toggle_playingTrackTwice_isAddedAndRemoved) {
    action_toggle_in_playqueue_handler (NULL, DDB_ACTION_CTX_NOWPLAYING);
    EXPECT_EQ (playqueue_test (_playing), 3);
    action_toggle_in_playqueue_handler (NULL, DDB_ACTION_CTX_NOWPLAYING);
    EXPECT_EQ (queue (), _expected);
}

TEST_F (PlayQueueActionTests, remove_playingTrack_keepsTheOthers) {
    _playing = _tracks[1];
    action_remove_from_playqueue_handler (NULL, DDB_ACTION_CTX_NOWPLAYING);
    _expected.erase (_expected.begin () + 1);
    EXPECT_EQ (queue (), _expected);
}

TEST_F (PlayQueueActionTests, allActions_nothingPlays_keepTheQueue) {
    _playing = NULL;
    action_add_to_playqueue_handler (NULL, DDB_ACTION_CTX_NOWPLAYING);
    action_prepend_to_playqueue_handler (NULL, DDB_ACTION_CTX_NOWPLAYING);
    action_toggle_in_playqueue_handler (NULL, DDB_ACTION_CTX_NOWPLAYING);
    action_remove_from_playqueue_handler (NULL, DDB_ACTION_CTX_NOWPLAYING);
    EXPECT_EQ (queue (), _expected);
}
