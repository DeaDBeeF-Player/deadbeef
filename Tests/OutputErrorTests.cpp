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

// What the user is told when an output plugin can't play

#include <cstdarg>
#include <gtest/gtest.h>
#include <mutex>
#include <string>
#include <unistd.h>
#include <vector>
#include "conf.h"
#include "plugins.h"
#include "fakeoutputerrors.h"

static std::mutex _mutex;
static std::vector<std::string> _messages;

static void
_log (const char *fmt, ...) {
    char message[1000];
    va_list args;
    va_start (args, fmt);
    vsnprintf (message, sizeof (message), fmt, args);
    va_end (args);
    std::lock_guard<std::mutex> lock (_mutex);
    _messages.push_back (message);
}

static void
_log_detailed (DB_plugin_t *plugin, uint32_t layers, const char *fmt, ...) {
}

class OutputErrorTests : public ::testing::Test {
protected:
    void SetUp () override {
        conf_init ();
        conf_enable_saving (0);
        _messages.clear ();
        _api = *plug_get_api ();
        _api.log = _log;
        _api.log_detailed = _log_detailed;
        _api.sendmessage = [](uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2) { return 0; };
        // the streamer has data in the format which could not be played
        _api.streamer_ok_to_read = [](int len) { return 1; };
        _api.streamer_read = [](char *bytes, int size) {
            memset (bytes, 0, size);
            return size;
        };
        _api.streamer_get_playpos = []() { return 0.f; };
        _api.streamer_get_playing_track_safe = []() -> DB_playItem_t * { return NULL; };
    }

    void TearDown () override {
        if (_output) {
            _output->stop ();
            _output->plugin.stop ();
        }
        conf_free ();
    }

    void load (DB_plugin_t *plugin) {
        _output = (DB_output_t *)plugin;
        _output->plugin.start ();
    }

    // The message of a play: it comes from the call, or from the thread of the plugin
    std::string play () {
        size_t count;
        {
            std::lock_guard<std::mutex> lock (_mutex);
            count = _messages.size ();
        }
        _output->play ();
        for (int i = 0; i < 2000; i++) {
            {
                std::lock_guard<std::mutex> lock (_mutex);
                if (_messages.size () > count) {
                    return _messages[count];
                }
            }
            usleep (1000);
        }
        return "(no message)";
    }

    // The first play fails by itself; after that the thread of the plugin finds out
    void expectMessage (const std::string &message) {
        for (int i = 0; i < 3; i++) {
            EXPECT_EQ (play (), message);
        }
    }

    DB_functions_t _api;
    DB_output_t *_output = nullptr;
};

TEST_F (OutputErrorTests, alsa_busy_device_is_not_blamed_on_the_format) {
    fake_alsa_set_errors (-EBUSY, 0, 0);
    load (fake_alsa_load (&_api));
    expectMessage ("alsa: can't use the output device \"default\": Device or resource busy, playback stopped\n");
}

TEST_F (OutputErrorTests, alsa_device_busy_when_parameters_are_set) {
    fake_alsa_set_errors (0, 0, -EBUSY);
    load (fake_alsa_load (&_api));
    expectMessage ("alsa: can't use the output device \"default\": Device or resource busy, playback stopped\n");
}

TEST_F (OutputErrorTests, alsa_refused_format_is_named_with_the_reason) {
    fake_alsa_set_errors (0, -EINVAL, 0);
    load (fake_alsa_load (&_api));
    ddb_waveformat_t fmt = {};
    fmt.bps = 24;
    fmt.channels = 2;
    fmt.samplerate = 96000;
    fmt.channelmask = 3;
    _output->setformat (&fmt);
    expectMessage ("alsa: the output device can't play the format 96000 Hz, 24 bit, 2 channels (Invalid argument), playback stopped\n");
}

TEST_F (OutputErrorTests, pulse_missing_server_is_not_blamed_on_the_format) {
    fake_pulse_set_error (6); // PA_ERR_CONNECTIONREFUSED
    load (fake_pulse_load (&_api));
    expectMessage ("pulse: can't play to the server: Connection refused, playback stopped\n");
}

TEST_F (OutputErrorTests, pulse_refused_format_is_named_with_the_reason) {
    fake_pulse_set_error (19); // PA_ERR_NOTSUPPORTED
    load (fake_pulse_load (&_api));
    ddb_waveformat_t fmt = {};
    fmt.bps = 24;
    fmt.channels = 2;
    fmt.samplerate = 96000;
    fmt.channelmask = 3;
    _output->setformat (&fmt);
    expectMessage ("pulse: the format 96000 Hz, 24 bit, 2 channels can't be played (Not supported), playback stopped\n");
}
