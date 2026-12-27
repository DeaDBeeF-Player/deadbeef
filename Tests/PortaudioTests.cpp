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
#include <string.h>
#include <unistd.h>
#include "fakeportaudio.h"

static const uint32_t MASK_MONO = DDB_SPEAKER_FRONT_LEFT;
static const uint32_t MASK_STEREO = DDB_SPEAKER_FRONT_LEFT | DDB_SPEAKER_FRONT_RIGHT;
static const uint32_t MASK_QUAD = MASK_STEREO | DDB_SPEAKER_BACK_LEFT | DDB_SPEAKER_BACK_RIGHT;
static const uint32_t MASK_5_1 = MASK_QUAD | DDB_SPEAKER_FRONT_CENTER | DDB_SPEAKER_LOW_FREQUENCY;

static ddb_waveformat_t
format (int samplerate, int bps, int channels, uint32_t mask, int is_float = 0) {
    ddb_waveformat_t fmt = {};
    fmt.samplerate = samplerate;
    fmt.bps = bps;
    fmt.channels = channels;
    fmt.channelmask = mask;
    fmt.is_float = is_float;
    return fmt;
}

static fake_pa_device_t
device (int max_channels, int default_samplerate = 44100) {
    fake_pa_device_t dev = {};
    dev.max_channels = max_channels;
    dev.default_samplerate = default_samplerate;
    return dev;
}

class PortaudioTests : public ::testing::Test {
protected:
    DB_output_t *_plugin = nullptr;
    const ddb_waveformat_t _stereo = format (44100, 16, 2, MASK_STEREO);
    const ddb_waveformat_t _surround = format (44100, 16, 6, MASK_5_1);

    void start (const fake_pa_device_t &dev) {
        _plugin = fake_pa_start (&dev);
    }

    void TearDown () override {
        if (_plugin) {
            fake_pa_stop ();
            EXPECT_EQ (fake_pa_get_stats ().open_streams, 0);
            EXPECT_LE (fake_pa_get_stats ().max_open_streams, 1);
        }
    }

    // the plugin has tried everything and gives up
    void waitForStopEvent () {
        for (int i = 0; i < 200 && fake_pa_get_stats ().stop_events == 0; i++) {
            usleep (10000);
        }
        fake_pa_wait ();
        // the player is told once
        EXPECT_EQ (fake_pa_get_stats ().stop_events, 1);
    }

    // the plugin says what the device really has got, and the data fits
    void expectFormat (const ddb_waveformat_t &expected) {
        ddb_waveformat_t fmt = fake_pa_plugin_format ();
        EXPECT_EQ (fmt.samplerate, expected.samplerate);
        EXPECT_EQ (fmt.bps, expected.bps);
        EXPECT_EQ (fmt.is_float, expected.is_float);
        EXPECT_EQ (fmt.channels, expected.channels);
        EXPECT_EQ (fmt.channelmask, expected.channelmask);

        fake_pa_stats_t stats = fake_pa_get_stats ();
        EXPECT_EQ (stats.samplerate, expected.samplerate);
        EXPECT_EQ (stats.bps, expected.bps);
        EXPECT_EQ (stats.is_float, expected.is_float);
        EXPECT_EQ (stats.channels, expected.channels);
        EXPECT_EQ (stats.bad_sizes, 0);
        EXPECT_EQ (stats.stop_events, 0);
    }
};

#pragma mark - The choice of the next format

static const int ERROR_HOST = -9999;
static const int ERROR_CHANNELS = -9998;
static const int ERROR_SAMPLERATE = -9997;
static const int ERROR_SAMPLEFORMAT = -9994;
static const int ERROR_UNAVAILABLE = -9985;

TEST_F (PortaudioTests, nextFormat_namedProperty_changesOnlyThat) {
    const ddb_waveformat_t refused = format (96000, 32, 6, MASK_5_1, 1);
    ddb_waveformat_t expected;

    ddb_waveformat_t fmt = refused;
    EXPECT_EQ (fake_pa_next_format (&fmt, ERROR_CHANNELS, 2, 48000), 1);
    expected = format (96000, 32, 2, MASK_STEREO, 1);
    EXPECT_EQ (memcmp (&fmt, &expected, sizeof (fmt)), 0);

    fmt = refused;
    EXPECT_EQ (fake_pa_next_format (&fmt, ERROR_SAMPLERATE, 2, 48000), 1);
    expected = format (48000, 32, 6, MASK_5_1, 1);
    EXPECT_EQ (memcmp (&fmt, &expected, sizeof (fmt)), 0);

    fmt = refused;
    EXPECT_EQ (fake_pa_next_format (&fmt, ERROR_SAMPLEFORMAT, 6, 48000), 1);
    expected = format (96000, 16, 6, MASK_5_1);
    EXPECT_EQ (memcmp (&fmt, &expected, sizeof (fmt)), 0);
}

TEST_F (PortaudioTests, nextFormat_otherError_givesUp) {
    ddb_waveformat_t fmt = _surround;
    EXPECT_EQ (fake_pa_next_format (&fmt, ERROR_UNAVAILABLE, 2, 48000), 0);
    EXPECT_EQ (memcmp (&fmt, &_surround, sizeof (fmt)), 0);
}

TEST_F (PortaudioTests, nextFormat_unknownDevice_endsWithMono) {
    for (int error : { ERROR_HOST, ERROR_CHANNELS, ERROR_SAMPLERATE, ERROR_SAMPLEFORMAT }) {
        SCOPED_TRACE (error);
        ddb_waveformat_t fmt = format (192000, 32, 8, 0x63f, 1);
        int count = 0;
        while (count < 20 && fake_pa_next_format (&fmt, error, 0, 48000)) {
            count++;
        }
        EXPECT_EQ (count, 6); // the sample rate, 16 bit, 6, 4, 2 channels, 1 channel
        ddb_waveformat_t expected = format (48000, 16, 1, MASK_MONO);
        EXPECT_EQ (memcmp (&fmt, &expected, sizeof (fmt)), 0);
    }
}

#pragma mark - Formats which the device takes

TEST_F (PortaudioTests, play_supportedFormats_opensEachOnce) {
    start (device (8));
    fake_pa_play_track (&_stereo);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (_stereo);
    EXPECT_EQ (fake_pa_get_stats ().open_attempts, 1);

    ddb_waveformat_t hires = format (96000, 32, 6, MASK_5_1, 1);
    fake_pa_play_track (&hires);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (hires);
    EXPECT_EQ (fake_pa_get_stats ().open_attempts, 2);
}

TEST_F (PortaudioTests, play_refusedSampleRate_usesTheRateOfTheDevice) {
    fake_pa_device_t dev = device (2, 48000);
    dev.only_samplerate = 48000;
    start (dev);
    ddb_waveformat_t track = format (96000, 24, 2, MASK_STEREO);
    fake_pa_play_track (&track);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (format (48000, 24, 2, MASK_STEREO));
}

#pragma mark - Refused channels

TEST_F (PortaudioTests, play_6ChannelsOnStereoDevice_playsStereo) {
    start (device (2));
    fake_pa_play_track (&_surround);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (_stereo);
}

TEST_F (PortaudioTests, play_stereoAfter6ChannelsOnStereoDevice_plays) {
    start (device (2));
    fake_pa_play_track (&_surround);
    fake_pa_is_playing ();
    ddb_waveformat_t next = format (48000, 16, 2, MASK_STEREO);
    fake_pa_play_track (&next);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (next);

    // and again
    fake_pa_play_track (&_surround);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (_stereo);
}

TEST_F (PortaudioTests, continue_6ChannelsAfterStereoAndBack_plays) {
    start (device (2));
    fake_pa_play_track (&_stereo);
    ASSERT_TRUE (fake_pa_is_playing ());
    fake_pa_continue_with_track (&_surround);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (_stereo);
    fake_pa_continue_with_track (&_stereo);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (_stereo);
}

TEST_F (PortaudioTests, stopAndPlay_6ChannelsOnStereoDevice_playsAgain) {
    start (device (2));
    fake_pa_play_track (&_surround);
    fake_pa_is_playing ();
    _plugin->stop ();
    _plugin->play ();
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (_stereo);
}

TEST_F (PortaudioTests, play_6ChannelsOnMonoDevice_playsMono) {
    start (device (1));
    fake_pa_play_track (&_surround);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (format (44100, 16, 1, MASK_MONO));
}

TEST_F (PortaudioTests, play_stereoOnMonoDevice_playsMono) {
    start (device (1));
    fake_pa_play_track (&_stereo);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (format (44100, 16, 1, MASK_MONO));
}

TEST_F (PortaudioTests, play_6ChannelsOn4ChannelDevice_plays4Channels) {
    start (device (4));
    fake_pa_play_track (&_surround);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (format (44100, 16, 4, MASK_QUAD));
}

TEST_F (PortaudioTests, play_deviceTakesFewerChannelsThanItSays_playsStereo) {
    fake_pa_device_t dev = device (8);
    dev.refused_channels = 3;
    start (dev);
    fake_pa_play_track (&_surround);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (_stereo);
}

#pragma mark - Combined

TEST_F (PortaudioTests, play_6ChannelsAt96kHzOnStereo48kHzDevice_playsStereoAt48kHz) {
    fake_pa_device_t dev = device (2, 48000);
    dev.only_samplerate = 48000;
    start (dev);
    ddb_waveformat_t track = format (96000, 24, 6, MASK_5_1);
    fake_pa_play_track (&track);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (format (48000, 24, 2, MASK_STEREO));
}

TEST_F (PortaudioTests, play_refusedFloat_plays16bit) {
    fake_pa_device_t dev = device (2);
    dev.only_16bit = 1;
    start (dev);
    ddb_waveformat_t track = format (44100, 32, 2, MASK_STEREO, 1);
    fake_pa_play_track (&track);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (_stereo);
}

TEST_F (PortaudioTests, play_allPropertiesRefused_playsWithOthers) {
    fake_pa_device_t dev = device (1, 48000);
    dev.only_samplerate = 48000;
    dev.only_16bit = 1;
    start (dev);
    ddb_waveformat_t track = format (192000, 32, 6, MASK_5_1, 1);
    fake_pa_play_track (&track);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (format (48000, 16, 1, MASK_MONO));
}

#pragma mark - Nothing works

TEST_F (PortaudioTests, play_everythingRefusedThenGoodFormat_plays) {
    for (int error : { ERROR_HOST, ERROR_CHANNELS, ERROR_SAMPLERATE, ERROR_SAMPLEFORMAT }) {
        SCOPED_TRACE (error);
        fake_pa_device_t dev = device (2);
        start (dev);
        fake_pa_play_track (&_stereo);
        ASSERT_TRUE (fake_pa_is_playing ());

        dev.refuse_all = error;
        fake_pa_set_device (&dev);
        int before = fake_pa_get_stats ().open_attempts;
        fake_pa_continue_with_track (&_surround);
        waitForStopEvent ();
        int attempts = fake_pa_get_stats ().open_attempts - before;
        EXPECT_GE (attempts, 1);
        EXPECT_LE (attempts, 8);
        // nothing goes on trying
        usleep (100000);
        EXPECT_EQ (fake_pa_get_stats ().open_attempts - before, attempts);

        dev.refuse_all = 0;
        fake_pa_set_device (&dev);
        ddb_waveformat_t next = format (48000, 16, 2, MASK_STEREO);
        fake_pa_play_track (&next);
        EXPECT_TRUE (fake_pa_is_playing ());
        EXPECT_EQ (fake_pa_plugin_format ().samplerate, 48000);
        EXPECT_EQ (fake_pa_plugin_format ().channels, 2);
        fake_pa_stop ();
        _plugin = nullptr;
    }
}

TEST_F (PortaudioTests, play_sameTrackAfterTheDeviceIsBack_playsItsFormat) {
    fake_pa_device_t dev = device (6);
    start (dev);
    fake_pa_play_track (&_stereo);
    ASSERT_TRUE (fake_pa_is_playing ());
    dev.refuse_all = ERROR_UNAVAILABLE; // other formats don't help
    fake_pa_set_device (&dev);
    int before = fake_pa_get_stats ().open_attempts;
    fake_pa_continue_with_track (&_surround);
    waitForStopEvent ();
    EXPECT_EQ (fake_pa_get_stats ().open_attempts, before + 1);

    dev.refuse_all = 0;
    fake_pa_set_device (&dev);
    fake_pa_play_track (&_surround);
    ASSERT_TRUE (fake_pa_is_playing ());
    EXPECT_EQ (fake_pa_plugin_format ().channels, 6);
    EXPECT_EQ (fake_pa_plugin_format ().channelmask, MASK_5_1);
}

TEST_F (PortaudioTests, play_deviceRefusesItsOwnDefaultRate_goodTrackPlaysAfterRefusedOne) {
    fake_pa_device_t dev = device (2, 48000);
    dev.only_samplerate = 44100;
    start (dev);
    ddb_waveformat_t track = format (96000, 24, 6, MASK_5_1);
    fake_pa_play_track (&track);
    fake_pa_is_playing ();
    ddb_waveformat_t next = format (44100, 24, 2, MASK_STEREO);
    fake_pa_play_track (&next);
    ASSERT_TRUE (fake_pa_is_playing ());
    expectFormat (next);
}

#pragma mark - DSD over PCM

TEST_F (PortaudioTests, play_dopInAnotherFormat_isSilentUntilTheNextTrack) {
    fake_pa_device_t dev = device (2, 48000);
    dev.only_samplerate = 48000;
    start (dev);
    ddb_waveformat_t dop = format (176400, 24, 2, MASK_STEREO);
    dop.flags = DDB_WAVEFORMAT_FLAG_IS_DOP;
    fake_pa_play_track (&dop);
    ASSERT_TRUE (fake_pa_is_playing ());
    // converted DSD data is noise; the first stream may have got a buffer of it, before the change of the format
    int before = fake_pa_get_stats ().loud_buffers;
    usleep (20000);
    EXPECT_EQ (fake_pa_get_stats ().loud_buffers, before);
    EXPECT_EQ (fake_pa_plugin_format ().flags & DDB_WAVEFORMAT_FLAG_IS_DOP, 0);

    // the same format as the open stream has
    ddb_waveformat_t next = format (48000, 24, 2, MASK_STEREO);
    fake_pa_play_track (&next);
    ASSERT_TRUE (fake_pa_is_playing ());
    usleep (20000);
    EXPECT_GT (fake_pa_get_stats ().loud_buffers, before);
}

TEST_F (PortaudioTests, play_dopWhichTheDeviceTakes_isPassedThrough) {
    start (device (2));
    ddb_waveformat_t dop = format (176400, 24, 2, MASK_STEREO);
    dop.flags = DDB_WAVEFORMAT_FLAG_IS_DOP;
    fake_pa_play_track (&dop);
    ASSERT_TRUE (fake_pa_is_playing ());
    usleep (20000);
    EXPECT_GT (fake_pa_get_stats ().loud_buffers, 0);
    EXPECT_NE (fake_pa_plugin_format ().flags & DDB_WAVEFORMAT_FLAG_IS_DOP, 0u);
}
