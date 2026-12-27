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

#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// The plugin isn't built with the warnings of the Xcode project
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wshorten-64-to-32"
#pragma clang diagnostic ignored "-Wstrict-prototypes"
#pragma clang diagnostic ignored "-Wunused-function"
// needs Tests/fakeportaudio in the include path, for <portaudio.h>
#include "../plugins/portaudio/portaudio.c"
#pragma clang diagnostic pop
#include "fakeportaudio.h"

#define FAKE_FRAMES 64
#define FAKE_SOUND 0x55

typedef struct {
    pthread_t tid;
    int started; // needs a stop before the next start
    volatile int terminate;
    PaStreamCallback *callback;
    int frame_size;
} fake_stream_t;

static pthread_mutex_t fake_mutex = PTHREAD_MUTEX_INITIALIZER;
static fake_pa_device_t fake_device;
static fake_pa_stats_t fake_stats;
static PaDeviceInfo fake_device_info;
static PaHostApiInfo fake_api_info = { .type = paMME, .name = "Fake" };

// the streamer
static ddb_waveformat_t fake_track_fmt;
static ddb_waveformat_t fake_last_fmt;

#pragma mark - PortAudio

PaError
Pa_Initialize (void) {
    return paNoError;
}

PaError
Pa_Terminate (void) {
    return paNoError;
}

const char *
Pa_GetErrorText (PaError err) {
    return "fake error";
}

PaDeviceIndex
Pa_GetDeviceCount (void) {
    return 1;
}

PaDeviceIndex
Pa_GetDefaultOutputDevice (void) {
    return 0;
}

const PaDeviceInfo *
Pa_GetDeviceInfo (PaDeviceIndex device) {
    return device == 0 ? &fake_device_info : NULL;
}

const PaHostApiInfo *
Pa_GetHostApiInfo (PaHostApiIndex api) {
    return &fake_api_info;
}

PaError
Pa_IsFormatSupported (const PaStreamParameters *input, const PaStreamParameters *output, double samplerate) {
    pthread_mutex_lock (&fake_mutex);
    fake_pa_device_t device = fake_device;
    pthread_mutex_unlock (&fake_mutex);
    if (output->device != 0) {
        return paInvalidDevice;
    }
    if (device.refuse_all) {
        return device.refuse_all;
    }
    // the same order as in PortAudio
    if (output->channelCount > device.max_channels ||
        (device.refused_channels && output->channelCount >= device.refused_channels)) {
        return paInvalidChannelCount;
    }
    if (device.only_16bit && output->sampleFormat != paInt16) {
        return paSampleFormatNotSupported;
    }
    if (device.only_samplerate && (int)samplerate != device.only_samplerate) {
        return paInvalidSampleRate;
    }
    return paNoError;
}

PaError
Pa_OpenStream (
    PaStream **stream,
    const PaStreamParameters *input,
    const PaStreamParameters *output,
    double samplerate,
    unsigned long frames_per_buffer,
    PaStreamFlags flags,
    PaStreamCallback *callback,
    void *user_data) {
    PaError err = Pa_IsFormatSupported (input, output, samplerate);
    pthread_mutex_lock (&fake_mutex);
    fake_stats.open_attempts++;
    if (err == paNoError) {
        fake_stream_t *s = calloc (1, sizeof (fake_stream_t));
        s->callback = callback;
        fake_stats.channels = output->channelCount;
        fake_stats.samplerate = (int)samplerate;
        fake_stats.is_float = output->sampleFormat == paFloat32;
        fake_stats.bps = output->sampleFormat == paInt8 ? 8
            : output->sampleFormat == paInt16           ? 16
            : output->sampleFormat == paInt24           ? 24
                                                        : 32;
        s->frame_size = fake_stats.channels * fake_stats.bps / 8;
        fake_stats.open_streams++;
        if (fake_stats.open_streams > fake_stats.max_open_streams) {
            fake_stats.max_open_streams = fake_stats.open_streams;
        }
        *stream = s;
    }
    pthread_mutex_unlock (&fake_mutex);
    return err;
}

static void *
fake_stream_thread (void *ctx) {
    fake_stream_t *s = ctx;
    PaStreamCallbackTimeInfo time_info = { 0 };
    int size = FAKE_FRAMES * s->frame_size;
    char *buffer = malloc (size);
    while (!s->terminate) {
        memset (buffer, 0, size);
        s->callback (NULL, buffer, FAKE_FRAMES, &time_info, 0, NULL);
        pthread_mutex_lock (&fake_mutex);
        if (buffer[0] == FAKE_SOUND && buffer[size - 1] == FAKE_SOUND) {
            fake_stats.loud_buffers++;
        }
        pthread_mutex_unlock (&fake_mutex);
        usleep (1000);
    }
    free (buffer);
    return NULL;
}

PaError
Pa_StartStream (PaStream *stream) {
    fake_stream_t *s = stream;
    if (!s) {
        return paBadStreamPtr;
    }
    if (s->started) {
        return paStreamIsNotStopped;
    }
    s->started = 1;
    s->terminate = 0;
    pthread_create (&s->tid, NULL, fake_stream_thread, s);
    return paNoError;
}

PaError
Pa_StopStream (PaStream *stream) {
    fake_stream_t *s = stream;
    if (!s) {
        return paBadStreamPtr;
    }
    if (!s->started) {
        return paStreamIsStopped;
    }
    s->terminate = 1;
    pthread_join (s->tid, NULL);
    s->started = 0;
    return paNoError;
}

PaError
Pa_AbortStream (PaStream *stream) {
    return Pa_StopStream (stream);
}

PaError
Pa_CloseStream (PaStream *stream) {
    if (!stream) {
        return paBadStreamPtr;
    }
    Pa_StopStream (stream);
    free (stream);
    pthread_mutex_lock (&fake_mutex);
    fake_stats.open_streams--;
    pthread_mutex_unlock (&fake_mutex);
    return paNoError;
}

PaError
Pa_IsStreamStopped (PaStream *stream) {
    fake_stream_t *s = stream;
    return s ? !s->started : paBadStreamPtr;
}

PaError
Pa_IsStreamActive (PaStream *stream) {
    fake_stream_t *s = stream;
    return s ? s->started : paBadStreamPtr;
}

#pragma mark - The player

static int
fake_streamer_ok_to_read (int len) {
    return 1;
}

static int
fake_streamer_read (char *bytes, int size) {
    pthread_mutex_lock (&fake_mutex);
    ddb_waveformat_t fmt = fake_track_fmt;
    int changed = memcmp (&fmt, &fake_last_fmt, sizeof (fmt)) != 0;
    if (!changed) {
        fake_stats.reads++;
        if (size != FAKE_FRAMES * plugin.fmt.channels * plugin.fmt.bps / 8) {
            fake_stats.bad_sizes++;
        }
    }
    pthread_mutex_unlock (&fake_mutex);
    if (changed) {
        plugin.setformat (&fmt);
        pthread_mutex_lock (&fake_mutex);
        fake_last_fmt = fmt;
        pthread_mutex_unlock (&fake_mutex);
        return 0;
    }
    memset (bytes, FAKE_SOUND, size);
    return size;
}

static void
fake_streamer_reset (int full) {
}

static void
fake_conf_lock (void) {
}

static const char *
fake_conf_get_str_fast (const char *key, const char *def) {
    return def;
}

static int
fake_conf_get_int (const char *key, int def) {
    return def;
}

static int
fake_sendmessage (uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2) {
    if (id == DB_EV_STOP) {
        pthread_mutex_lock (&fake_mutex);
        fake_stats.stop_events++;
        pthread_mutex_unlock (&fake_mutex);
    }
    return 0;
}

static void
fake_log (const char *fmt, ...) {
}

static void
fake_log_detailed (DB_plugin_t *p, uint32_t layers, const char *fmt, ...) {
}

#pragma mark - The tests

DB_output_t *
fake_pa_start (const fake_pa_device_t *device) {
    static DB_functions_t api;
    api.streamer_ok_to_read = fake_streamer_ok_to_read;
    api.streamer_read = fake_streamer_read;
    api.streamer_reset = fake_streamer_reset;
    api.conf_lock = fake_conf_lock;
    api.conf_unlock = fake_conf_lock;
    api.conf_get_str_fast = fake_conf_get_str_fast;
    api.conf_get_int = fake_conf_get_int;
    api.sendmessage = fake_sendmessage;
    api.log = fake_log;
    api.log_detailed = fake_log_detailed;

    fake_pa_set_device (device);
    memset (&fake_stats, 0, sizeof (fake_stats));
    memset (&fake_track_fmt, 0, sizeof (fake_track_fmt));
    memset (&fake_last_fmt, 0, sizeof (fake_last_fmt));
    portaudio_load (&api);
    // the format of a player which has just started
    plugin.fmt = (ddb_waveformat_t){
        .bps = 16,
        .channels = 2,
        .samplerate = 44100,
        .channelmask = DDB_SPEAKER_FRONT_LEFT | DDB_SPEAKER_FRONT_RIGHT,
    };
    state = DDB_PLAYBACK_STATE_STOPPED;
    plugin.plugin.start ();
    return &plugin;
}

void
fake_pa_stop (void) {
    plugin.stop ();
    fake_pa_wait ();
    // the commands wait forever when there is no stream
    dispatch_semaphore_t done = dispatch_semaphore_create (0);
    dispatch_async (command_queue, ^{
        dispatch_semaphore_signal (done);
    });
    dispatch_semaphore_wait (done, dispatch_time (DISPATCH_TIME_NOW, 500 * NSEC_PER_MSEC));
    plugin.free ();
    fake_pa_wait ();
    plugin.plugin.stop ();
}

void
fake_pa_set_device (const fake_pa_device_t *device) {
    pthread_mutex_lock (&fake_mutex);
    fake_device = *device;
    fake_device_info.name = "Fake device";
    fake_device_info.maxOutputChannels = device->max_channels;
    fake_device_info.defaultSampleRate = device->default_samplerate;
    pthread_mutex_unlock (&fake_mutex);
}

fake_pa_stats_t
fake_pa_get_stats (void) {
    pthread_mutex_lock (&fake_mutex);
    fake_pa_stats_t stats = fake_stats;
    pthread_mutex_unlock (&fake_mutex);
    return stats;
}

ddb_waveformat_t
fake_pa_plugin_format (void) {
    __block ddb_waveformat_t fmt;
    dispatch_sync (stream_queue, ^{
        fmt = plugin.fmt;
    });
    return fmt;
}

int
fake_pa_next_format (ddb_waveformat_t *fmt, int error, int max_channels, int default_samplerate) {
    return pa_next_format (fmt, error, max_channels, default_samplerate);
}

void
fake_pa_wait (void) {
    // a job of the queue may add others, which may add others
    for (int i = 0; i < 4; i++) {
        dispatch_sync (stream_queue, ^{
        });
    }
}

void
fake_pa_continue_with_track (const ddb_waveformat_t *fmt) {
    pthread_mutex_lock (&fake_mutex);
    fake_track_fmt = *fmt;
    pthread_mutex_unlock (&fake_mutex);
}

void
fake_pa_play_track (const ddb_waveformat_t *fmt) {
    plugin.stop ();
    fake_pa_continue_with_track (fmt);
    plugin.play ();
}

int
fake_pa_is_playing (void) {
    // the first read with the new track asks for its format; wait for reads after the plugin has handled that
    for (int i = 0; i < 200; i++) {
        pthread_mutex_lock (&fake_mutex);
        int asked = !memcmp (&fake_track_fmt, &fake_last_fmt, sizeof (fake_track_fmt));
        pthread_mutex_unlock (&fake_mutex);
        if (asked) {
            break;
        }
        usleep (10000);
    }
    fake_pa_wait ();
    int before = fake_pa_get_stats ().reads;
    for (int i = 0; i < 200; i++) {
        pthread_mutex_lock (&fake_mutex);
        int playing = fake_stats.reads > before + 2 && !memcmp (&fake_track_fmt, &fake_last_fmt, sizeof (fake_track_fmt));
        pthread_mutex_unlock (&fake_mutex);
        if (playing) {
            return plugin.state () == DDB_PLAYBACK_STATE_PLAYING;
        }
        usleep (10000);
    }
    return 0;
}
