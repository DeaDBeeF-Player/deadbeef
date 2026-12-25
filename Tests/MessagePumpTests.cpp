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

#include <gtest/gtest.h>
#include <deadbeef/deadbeef.h>
#include "messagepump.h"
#include "playlist.h"

class MessagePumpTests : public ::testing::Test {
protected:
    playItem_t *_track;
    playItem_t *_other;

    void SetUp () override {
        messagepump_init ();
        _track = pl_item_alloc ();
        _other = pl_item_alloc ();
    }

    void TearDown () override {
        pl_item_unref (_track);
        pl_item_unref (_other);
    }

    int pushTrackEvent () {
        ddb_event_track_t *ev = (ddb_event_track_t *)messagepump_event_alloc (DB_EV_TRACKINFOCHANGED);
        ev->track = (DB_playItem_t *)_track;
        pl_item_ref (_track);
        return messagepump_push_event ((ddb_event_t *)ev, 0, 0);
    }
};

TEST_F (MessagePumpTests, free_withQueuedTrackEvent_releasesTheTrack) {
    EXPECT_EQ (pushTrackEvent (), 0);
    EXPECT_EQ (_track->_refc, 2);

    messagepump_free ();

    EXPECT_EQ (_track->_refc, 1);
}

TEST_F (MessagePumpTests, free_withQueuedEventsOfAllKinds_releasesAllTracks) {
    ddb_event_trackchange_t *change = (ddb_event_trackchange_t *)messagepump_event_alloc (DB_EV_SONGCHANGED);
    change->from = (DB_playItem_t *)_track;
    pl_item_ref (_track);
    change->to = (DB_playItem_t *)_other;
    pl_item_ref (_other);
    messagepump_push_event ((ddb_event_t *)change, 0, 0);

    ddb_event_playpos_t *seeked = (ddb_event_playpos_t *)messagepump_event_alloc (DB_EV_SEEKED);
    seeked->track = (DB_playItem_t *)_other;
    pl_item_ref (_other);
    messagepump_push_event ((ddb_event_t *)seeked, 0, 0);

    // an event without a track, and a message which is not an event
    messagepump_push_event (messagepump_event_alloc (DB_EV_TRACKINFOCHANGED), 0, 0);
    messagepump_push (DB_EV_PLAYLISTCHANGED, 0, 0, 0);
    pushTrackEvent ();

    EXPECT_EQ (_track->_refc, 3);
    EXPECT_EQ (_other->_refc, 3);

    messagepump_free ();

    EXPECT_EQ (_track->_refc, 1);
    EXPECT_EQ (_other->_refc, 1);
}

TEST_F (MessagePumpTests, push_afterFree_failsAndReleasesTheTrack) {
    messagepump_free ();

    EXPECT_EQ (messagepump_push (DB_EV_PLAYLISTCHANGED, 0, 0, 0), -1);
    EXPECT_EQ (pushTrackEvent (), -1);

    EXPECT_EQ (_track->_refc, 1);
}
