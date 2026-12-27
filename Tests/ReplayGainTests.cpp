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
#include <math.h>

extern DB_functions_t *deadbeef;

class ReplayGainTests : public ::testing::Test {
protected:
    void SetUp () override {
        ddb_logger_init ();
        conf_init ();
        conf_enable_saving (0);
        _it = pl_item_alloc_init ("test.fake", "stdmpg");
    }

    void TearDown () override {
        pl_item_unref (_it);
        conf_free ();
        ddb_logger_free ();
    }

    ddb_replaygain_settings_t settings (int processingFlags) {
        conf_set_int ("replaygain.processing_flags", processingFlags);
        ddb_replaygain_settings_t s;
        s._size = sizeof (s);
        deadbeef->replaygain_init_settings (&s, (DB_playItem_t *)_it);
        return s;
    }

    static float amp (float db) {
        return powf (10.f, db / 20.f);
    }

    playItem_t *_it;
};

static const int GAIN_AND_PEAK = DDB_RG_PROCESSING_GAIN | DDB_RG_PROCESSING_PREVENT_CLIPPING;

TEST_F (ReplayGainTests, initSettings_allValues_eachHasItsOwn) {
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_ALBUMGAIN, -6);
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_ALBUMPEAK, 0.5f);
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_TRACKGAIN, -3);
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_TRACKPEAK, 0.25f);
    ddb_replaygain_settings_t s = settings (GAIN_AND_PEAK);
    EXPECT_EQ (s.has_album_gain, 1);
    EXPECT_EQ (s.has_track_gain, 1);
    EXPECT_NEAR (s.albumgain, amp (-6), 0.0001);
    EXPECT_NEAR (s.trackgain, amp (-3), 0.0001);
    EXPECT_FLOAT_EQ (s.albumpeak, 0.5f);
    EXPECT_FLOAT_EQ (s.trackpeak, 0.25f);
}

TEST_F (ReplayGainTests, initSettings_onlyTrackValues_usedForAlbum) {
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_TRACKGAIN, -3);
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_TRACKPEAK, 0.25f);
    ddb_replaygain_settings_t s = settings (GAIN_AND_PEAK);
    EXPECT_EQ (s.has_album_gain, 1);
    EXPECT_EQ (s.has_track_gain, 1);
    EXPECT_NEAR (s.albumgain, amp (-3), 0.0001);
    EXPECT_NEAR (s.trackgain, amp (-3), 0.0001);
    EXPECT_FLOAT_EQ (s.albumpeak, 0.25f);
    EXPECT_FLOAT_EQ (s.trackpeak, 0.25f);
}

TEST_F (ReplayGainTests, initSettings_onlyAlbumValues_usedForTrack) {
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_ALBUMGAIN, -6);
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_ALBUMPEAK, 0.5f);
    ddb_replaygain_settings_t s = settings (GAIN_AND_PEAK);
    EXPECT_EQ (s.has_album_gain, 1);
    EXPECT_EQ (s.has_track_gain, 1);
    EXPECT_NEAR (s.albumgain, amp (-6), 0.0001);
    EXPECT_NEAR (s.trackgain, amp (-6), 0.0001);
    EXPECT_FLOAT_EQ (s.albumpeak, 0.5f);
    EXPECT_FLOAT_EQ (s.trackpeak, 0.5f);
}

TEST_F (ReplayGainTests, initSettings_noValues_nothingChangesTheSound) {
    ddb_replaygain_settings_t s = settings (GAIN_AND_PEAK);
    EXPECT_EQ (s.has_album_gain, 0);
    EXPECT_EQ (s.has_track_gain, 0);
    EXPECT_FLOAT_EQ (s.albumgain, 1);
    EXPECT_FLOAT_EQ (s.trackgain, 1);
    EXPECT_FLOAT_EQ (s.albumpeak, 1);
    EXPECT_FLOAT_EQ (s.trackpeak, 1);
}

TEST_F (ReplayGainTests, initSettings_processingIsOff_valuesAreNotUsed) {
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_ALBUMGAIN, -6);
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_ALBUMPEAK, 0.5f);
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_TRACKGAIN, -3);
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_TRACKPEAK, 0.25f);
    ddb_replaygain_settings_t s = settings (0);
    EXPECT_EQ (s.has_album_gain, 0);
    EXPECT_EQ (s.has_track_gain, 0);
    EXPECT_FLOAT_EQ (s.albumgain, 1);
    EXPECT_FLOAT_EQ (s.trackgain, 1);
    EXPECT_FLOAT_EQ (s.albumpeak, 1);
    EXPECT_FLOAT_EQ (s.trackpeak, 1);
}

TEST_F (ReplayGainTests, initSettings_onlyGainIsOn_peaksAreNotUsed) {
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_TRACKGAIN, -3);
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_TRACKPEAK, 0.25f);
    ddb_replaygain_settings_t s = settings (DDB_RG_PROCESSING_GAIN);
    EXPECT_NEAR (s.trackgain, amp (-3), 0.0001);
    EXPECT_FLOAT_EQ (s.trackpeak, 1);
}

TEST_F (ReplayGainTests, flags_eachValue_hasItsBit) {
    EXPECT_EQ (deadbeef->pl_get_item_replaygain_flags ((DB_playItem_t *)_it), 0u);
    uint32_t expected = 0;
    for (int idx : { DDB_REPLAYGAIN_ALBUMGAIN,
                     DDB_REPLAYGAIN_ALBUMPEAK,
                     DDB_REPLAYGAIN_TRACKGAIN,
                     DDB_REPLAYGAIN_TRACKPEAK }) {
        pl_set_item_replaygain (_it, idx, 0); // (a value of 0 is a value too)
        expected |= 1u << idx;
        EXPECT_EQ (deadbeef->pl_get_item_replaygain_flags ((DB_playItem_t *)_it), expected);
    }
}

TEST_F (ReplayGainTests, flags_dontDependOnTheConfiguration) {
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_ALBUMGAIN, -6);
    for (int processingFlags : { 0, GAIN_AND_PEAK }) {
        conf_set_int ("replaygain.processing_flags", processingFlags);
        EXPECT_EQ (
            deadbeef->pl_get_item_replaygain_flags ((DB_playItem_t *)_it),
            1u << DDB_REPLAYGAIN_ALBUMGAIN);
    }
}

TEST_F (ReplayGainTests, initSettings_onlyClippingPreventionIsOn_gainsAreNotUsed) {
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_TRACKGAIN, -3);
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_TRACKPEAK, 0.25f);
    ddb_replaygain_settings_t s = settings (DDB_RG_PROCESSING_PREVENT_CLIPPING);
    EXPECT_EQ (s.has_track_gain, 0);
    EXPECT_FLOAT_EQ (s.trackgain, 1);
    EXPECT_FLOAT_EQ (s.trackpeak, 0.25f);
}

TEST_F (ReplayGainTests, apply_int32AboveFullScale_clips) {
    pl_set_item_replaygain (_it, DDB_REPLAYGAIN_TRACKGAIN, 6);
    ddb_replaygain_settings_t s = settings (DDB_RG_PROCESSING_GAIN);
    ddb_waveformat_t fmt = {};
    fmt.bps = 32;
    int32_t samples[] = { 0x60000000, -0x60000000 };
    deadbeef->replaygain_apply_with_settings (&s, &fmt, (char *)samples, sizeof (samples));
    EXPECT_EQ (samples[0], INT32_MAX);
    EXPECT_EQ (samples[1], INT32_MIN);
}
