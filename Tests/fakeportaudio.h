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

/*
    The PortAudio output plugin with a fake device and a fake streamer: the device refuses formats, and the streamer asks for
    the format of a track only from its read function, and only once, as the real one does.
*/

#ifndef fakeportaudio_h
#define fakeportaudio_h

#include <deadbeef/deadbeef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int max_channels;       // as in the device info; more are refused
    int default_samplerate; // as in the device info
    int only_samplerate;    // if not 0: all others are refused
    int only_16bit;         // refuse all other sample formats
    int refused_channels;   // if not 0: this number and more are refused, whatever the device info says
    int refuse_all;         // the error for every format, or 0
} fake_pa_device_t;

typedef struct {
    int open_attempts;
    int open_streams;
    int max_open_streams;
    int channels;     // of the last opened stream
    int bps;          //
    int is_float;     //
    int samplerate;   //
    int bad_sizes;    // reads which weren't as large as the buffer of the device
    int stop_events;  // DB_EV_STOP sent by the plugin
    int reads;        // reads which returned data of the current track
    int loud_buffers; // buffers with sound which the device got
} fake_pa_stats_t;

// loads and starts the plugin
DB_output_t *
fake_pa_start (const fake_pa_device_t *device);

void
fake_pa_stop (void);

void
fake_pa_set_device (const fake_pa_device_t *device);

fake_pa_stats_t
fake_pa_get_stats (void);

// the plugin's format, read when the plugin isn't changing it
ddb_waveformat_t
fake_pa_plugin_format (void);

// as the streamer does it: stop, open the track, play
void
fake_pa_play_track (const ddb_waveformat_t *fmt);

// the next track without a stop in between
void
fake_pa_continue_with_track (const ddb_waveformat_t *fmt);

// 1 if the device gets data of the current track within two seconds
int
fake_pa_is_playing (void);

// the plugin's choice of the next format, after the device has refused fmt with the error; 0: nothing left
int
fake_pa_next_format (ddb_waveformat_t *fmt, int error, int max_channels, int default_samplerate);

// waits until the plugin has done everything it was asked for
void
fake_pa_wait (void);

#ifdef __cplusplus
}
#endif

#endif
