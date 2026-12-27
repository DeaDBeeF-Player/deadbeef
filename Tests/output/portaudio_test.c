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
    Test of the PortAudio output plugin: stop and play, or pause and unpause, in quick succession, and a format with more
    channels than the device has (Tests/PortaudioTests.cpp has more of these, with a fake device). Build and run it with
    run-portaudio-wine.sh, which defines PLUGIN_SOURCE (the plugin, it is included here). It plays silence with the real
    PortAudio library on the default device.

    Exit codes: 0 pass, 1 failed check, 2 hang, 77 no output device.
*/

#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include PLUGIN_SOURCE

static int failures;

#define CHECK(cond, ...) \
    do { \
        if (!(cond)) { \
            failures++; \
            printf ("FAIL (line %d): ", __LINE__); \
            printf (__VA_ARGS__); \
            printf ("\n"); \
        } \
    } while (0)

static volatile int reads;
static volatile int logged;
static volatile int start_errors;

/* the real one waits for the lock of the streamer, which is often taken when tracks are switched */
static int
t_ok_to_read (int len) {
    usleep (5000);
    return 1;
}

static int
t_read (char *bytes, int size) {
    memset (bytes, 0, size);
    __sync_fetch_and_add (&reads, 1);
    return size;
}

static void
t_streamer_reset (int full) {
}

static void
t_conf_lock (void) {
}

static const char *
t_conf_get_str_fast (const char *key, const char *def) {
    return def;
}

static int
t_conf_get_int (const char *key, int def) {
    return def;
}

static int
t_sendmessage (uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2) {
    return 0;
}

/* messages which everybody sees */
static void
t_log (const char *fmt, ...) {
    if (__sync_fetch_and_add (&logged, 1) < 3) {
        va_list ap;
        va_start (ap, fmt);
        printf ("log: ");
        vprintf (fmt, ap);
        va_end (ap);
    }
}

/* messages which are seen only when the log of the plugin is on */
static void
t_log_detailed (DB_plugin_t *p, uint32_t layers, const char *fmt, ...) {
    if (strstr (fmt, "Failed to start stream")) {
        if (__sync_fetch_and_add (&start_errors, 1) < 3) {
            va_list ap;
            va_start (ap, fmt);
            printf ("trace: ");
            vprintf (fmt, ap);
            va_end (ap);
        }
    }
}

static void *
watchdog (void *p) {
    sleep (80);
    printf ("HANG: the test did not finish in 80 s\n");
    fflush (stdout);
    _exit (2);
    return NULL;
}

/* 1 if the device asks for data within a second */
static int
is_playing (void) {
    int before = reads;
    for (int i = 0; i < 100; i++) {
        usleep (10000);
        if (reads > before + 2) {
            return plugin.state () == DDB_PLAYBACK_STATE_PLAYING;
        }
    }
    return 0;
}

static void
wait_for_commands (void) {
    dispatch_sync (command_queue, ^{
    });
}

/* From the state "playing": end playback with "end", and begin it again with "begin" after "gap_us".
   queue_delay_us: the command queue is busy for that time.
   Returns 1 if nothing is played afterwards; it plays again on return. */
static int
interrupt_playback (int (*end) (void), int (*begin) (void), int gap_us, int queue_delay_us) {
    if (queue_delay_us) {
        dispatch_async (command_queue, ^{
            usleep (queue_delay_us);
        });
    }
    end ();
    usleep (gap_us);
    begin ();
    wait_for_commands ();
    if (is_playing ()) {
        return 0;
    }
    /* repair it for the next round */
    plugin.stop ();
    wait_for_commands ();
    Pa_AbortStream (stream);
    plugin.play ();
    wait_for_commands ();
    CHECK (is_playing (), "can't play again");
    return 1;
}

int
main (int argc, char **argv) {
    static DB_functions_t api;
    api.streamer_ok_to_read = t_ok_to_read;
    api.streamer_read = t_read;
    api.streamer_reset = t_streamer_reset;
    api.conf_lock = t_conf_lock;
    api.conf_unlock = t_conf_lock;
    api.conf_get_str_fast = t_conf_get_str_fast;
    api.conf_get_int = t_conf_get_int;
    api.sendmessage = t_sendmessage;
    api.log = t_log;
    api.log_detailed = t_log_detailed;
    setvbuf (stdout, NULL, _IONBF, 0);

    pthread_t tid;
    pthread_create (&tid, NULL, watchdog, NULL);
    portaudio_load (&api);
    if (plugin.plugin.start () != 0 || Pa_GetDefaultOutputDevice () < 0) {
        printf ("no output device, skipped\n");
        return 77;
    }

    plugin.play ();
    CHECK (is_playing (), "the first play does not play");

    /* a track switch: the core stops, opens the track, and plays */
    int stuck = 0;
    logged = 0;
    for (int i = 0; i < 50; i++) {
        stuck += interrupt_playback (plugin.stop, plugin.play, 20000, 0);
    }
    printf ("50 track switches: %d messages logged, %d times nothing played\n", logged, stuck);
    CHECK (logged == 0 && stuck == 0, "track switches");

    /* the same without a gap or with a small one */
    stuck = 0;
    logged = 0;
    for (int i = 0; i < 100; i++) {
        stuck += interrupt_playback (plugin.stop, plugin.play, (i % 10) * 200, 0);
    }
    printf ("100 quick switches: %d messages logged, %d times nothing played\n", logged, stuck);
    CHECK (logged == 0 && stuck == 0, "quick switches");

    /* the abort is late: the device has asked for data in between */
    stuck = 0;
    logged = 0;
    for (int i = 0; i < 5; i++) {
        stuck += interrupt_playback (plugin.stop, plugin.play, 150000, 300000);
    }
    printf ("5 switches with a busy queue: %d messages logged, %d times nothing played\n", logged, stuck);
    CHECK (logged == 0 && stuck == 0, "switches with a busy queue");

    stuck = 0;
    logged = 0;
    for (int i = 0; i < 5; i++) {
        stuck += interrupt_playback (plugin.pause, plugin.unpause, 150000, 300000);
    }
    printf ("5 pauses with a busy queue: %d messages logged, %d times nothing played\n", logged, stuck);
    CHECK (logged == 0 && stuck == 0, "pauses with a busy queue");

    /* more channels than most devices have, then stereo; the core asks for the format from the callback of the stream */
    for (int channels = 6; channels >= 2; channels -= 4) {
        ddb_waveformat_t fmt = {
            .samplerate = channels == 6 ? 44100 : 48000,
            .channels = channels,
            .bps = 16,
            .channelmask = channels == 6 ? 0x3f : 3,
        };
        plugin.setformat (&fmt);
        /* the jobs of the queue add others */
        for (int i = 0; i < 4; i++) {
            dispatch_sync (stream_queue, ^{
            });
        }
        CHECK (is_playing (), "%d channels: nothing played", channels);
        const PaDeviceInfo *device = Pa_GetDeviceInfo (stream_parameters.device);
        printf ("%d channels at %d Hz on \"%s\" with %d channels at %d Hz: %d channels at %d Hz\n", channels, fmt.samplerate,
                device->name, device->maxOutputChannels, (int)device->defaultSampleRate, plugin.fmt.channels, plugin.fmt.samplerate);
        CHECK (plugin.stop () == 0 && plugin.play () == 0 && is_playing (), "%d channels: can't play again", channels);
    }

    /* a stop for good ends the stream */
    plugin.stop ();
    wait_for_commands ();
    CHECK (Pa_IsStreamStopped (stream) == 1, "the stream is not stopped");
    int before = reads;
    usleep (200000);
    CHECK (reads == before && plugin.state () == DDB_PLAYBACK_STATE_STOPPED, "still playing after a stop");

    plugin.free ();
    dispatch_sync (stream_queue, ^{
    });
    plugin.plugin.stop ();
    printf ("portaudio: %d failed starts, %d failed checks\n", start_errors, failures);
    return failures != 0;
}
