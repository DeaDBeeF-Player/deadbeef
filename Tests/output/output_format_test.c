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
    Test of the ALSA and PulseAudio output plugins: formats which the device refuses, and the locks and threads at a
    stop. Build and run it with run-linux.sh, which defines PLUGIN_SOURCE (the plugin, it is included here) and, for
    PulseAudio, TEST_PULSE.

    The argument is the name of one test:
        format    the device refuses the format of a track
        locked    stop and play with the lock of the streamer held, as "next album" of the core did
        early     a stop before a refused format was tried, then a track with another format
        restart   stop and play at once, while the thread of the plugin is inside streamer_read
        join      the thread ends as soon as it can, before the stop gets to joining it
        fallback  ALSA only: the format which is chosen when the device refuses the sample format of a track
        buffer    PulseAudio only: a stop and a pause drop the buffer of the stream at once, nothing is lost after a
                  pause, and the last track is played to its end
        switch    PulseAudio only: a track is played to its end before the stream gets the sample rate of the next
                  one, but a stop, a pause, a seek or another track act at once

    No sound device or server is needed: ALSA uses its "null" device, and the streams of PulseAudio are simulated. The
    streamer is simulated too: as in the core, it sends a new format once, from within streamer_read and with its lock
    held, and that read returns no data.

    Exit codes: 0 pass, 1 failed check, 2 hang.
*/

#define _GNU_SOURCE
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static volatile int rejected_rate; /* 0: the device takes every sample rate */
static volatile int opened_rate;   /* 0: the device is closed */
static volatile int device_writes;

#ifdef TEST_PULSE
#    include <pulse/simple.h>
#    include <pulse/error.h>

/* A stream with a buffer, for the test "buffer": it plays in real time, and only starts when the buffer is full or
   drained, as with PulseAudio. The frames (16 bit stereo) are numbers which count up from 1, and 0 is silence. */
#    define DEVICE_BUFFER_MS 500
#    define DEVICE_MAX_FRAMES 192000

static volatile int device_buffered; /* 0: writes take 1 ms and nothing is buffered */
static pthread_mutex_t device_mutex = PTHREAD_MUTEX_INITIALIZER;
static uint32_t device_buffer[DEVICE_MAX_FRAMES];
static uint64_t device_written, device_played; /* frames */
static int device_running;
static double device_time; /* the time of device_played */
static uint32_t last_heard;
static int heard_frames, heard_errors;
/* The stream goes on playing between the moment when a pause asks how much was heard and the end of the stream. */
static volatile int heard_tolerance;

static double
now_s (void) {
    struct timespec t;
    clock_gettime (CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

static void
device_play_locked (void) {
    double now = now_s ();
    if (!device_running) {
        device_time = now;
        return;
    }
    uint64_t due = (now - device_time) * opened_rate;
    for (uint64_t i = 0; i < due && device_played < device_written; i++) {
        uint32_t frame = device_buffer[device_played++ % DEVICE_MAX_FRAMES];
        if (frame) {
            heard_errors += abs ((int)(frame - last_heard - 1)) > heard_tolerance;
            heard_frames++;
            last_heard = frame;
        }
    }
    device_time = device_played == device_written ? now : device_time + (double)due / opened_rate;
}

static int
get_heard_frames (void) {
    pthread_mutex_lock (&device_mutex);
    if (opened_rate) {
        device_play_locked ();
    }
    int res = heard_frames;
    pthread_mutex_unlock (&device_mutex);
    return res;
}

static void
device_write (const uint32_t *data, size_t frames) {
    uint64_t capacity = (uint64_t)opened_rate * DEVICE_BUFFER_MS / 1000;
    while (frames > 0) {
        pthread_mutex_lock (&device_mutex);
        device_play_locked ();
        while (frames > 0 && device_written - device_played < capacity) {
            device_buffer[device_written++ % DEVICE_MAX_FRAMES] = *data++;
            frames--;
        }
        if (device_written - device_played >= capacity) {
            device_running = 1;
        }
        pthread_mutex_unlock (&device_mutex);
        if (frames > 0) {
            usleep (1000);
        }
    }
}

static pa_simple *
t_pa_simple_new (const pa_sample_spec *ss, int *error) {
    if ((int)ss->rate == rejected_rate) {
        *error = PA_ERR_NOTSUPPORTED;
        return NULL;
    }
    opened_rate = ss->rate;
    device_running = 0;
    device_written = device_played = 0;
    return (pa_simple *)&opened_rate;
}

static void
t_pa_simple_free (void) {
    pthread_mutex_lock (&device_mutex);
    device_play_locked ();
    opened_rate = 0;
    pthread_mutex_unlock (&device_mutex);
}

static int
t_pa_simple_write (pa_simple *stream, const void *data, size_t size) {
    if (stream == NULL) {
        fprintf (stderr, "FAIL: a write without a stream\n");
        exit (1);
    }
    __sync_fetch_and_add (&device_writes, 1);
    if (device_buffered) {
        device_write (data, size / 4);
    }
    else {
        usleep (1000);
    }
    return 0;
}

static int
t_pa_simple_drain (void) {
    int left = device_buffered;
    while (left) {
        pthread_mutex_lock (&device_mutex);
        device_play_locked ();
        device_running = 1;
        left = device_written > device_played;
        pthread_mutex_unlock (&device_mutex);
        usleep (1000);
    }
    return 0;
}

static int
t_pa_simple_flush (void) {
    pthread_mutex_lock (&device_mutex);
    device_play_locked ();
    device_played = device_written;
    device_running = 0;
    pthread_mutex_unlock (&device_mutex);
    return 0;
}

static pa_usec_t
t_pa_simple_get_latency (void) {
    if (!device_buffered) {
        return 0;
    }
    pthread_mutex_lock (&device_mutex);
    device_play_locked ();
    pa_usec_t res = (device_written - device_played) * 1000000 / opened_rate;
    pthread_mutex_unlock (&device_mutex);
    return res;
}

#    define pa_simple_new(server, name, dir, dev, stream, ss, map, attr, error) t_pa_simple_new (ss, error)
#    define pa_simple_free(stream) t_pa_simple_free ()
#    define pa_simple_write(stream, data, size, error) t_pa_simple_write (stream, data, size)
#    define pa_simple_flush(stream, error) t_pa_simple_flush ()
#    define pa_simple_drain(stream, error) t_pa_simple_drain ()
#    define pa_simple_get_latency(stream, error) t_pa_simple_get_latency ()
#    define plugin_load pulse_load
#else
#    include <alsa/asoundlib.h>

static int
t_set_rate_near (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, unsigned *rate, int *dir) {
    if ((int)*rate == rejected_rate) {
        return -EINVAL;
    }
    opened_rate = *rate;
    return snd_pcm_hw_params_set_rate_near (pcm, params, rate, dir);
}

/* The formats which the device takes, for the test "fallback", ending with SND_PCM_FORMAT_UNKNOWN. NULL: all. */
static const snd_pcm_format_t *device_formats;
static snd_pcm_format_t opened_format;

static int
t_set_format (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, snd_pcm_format_t format) {
    for (const snd_pcm_format_t *f = device_formats; f && *f != format; f++) {
        if (*f == SND_PCM_FORMAT_UNKNOWN) {
            return -EINVAL;
        }
    }
    opened_format = format;
    return snd_pcm_hw_params_set_format (pcm, params, format);
}

static int
t_close (snd_pcm_t *pcm) {
    opened_rate = 0;
    return snd_pcm_close (pcm);
}

static snd_pcm_sframes_t
t_writei (snd_pcm_t *pcm, const void *data, snd_pcm_uframes_t frames) {
    __sync_fetch_and_add (&device_writes, 1);
    return snd_pcm_writei (pcm, data, frames);
}

/* The "null" device always has room for a whole buffer, so the thread of the plugin would never sleep, and would keep
   its lock nearly all the time. A real device has room for one period at a time. */
static snd_pcm_sframes_t
t_avail_update (snd_pcm_t *pcm) {
    snd_pcm_sframes_t avail = snd_pcm_avail_update (pcm);
    return avail > 1024 ? 1024 : avail;
}

#    define snd_pcm_hw_params_set_format t_set_format
#    define snd_pcm_hw_params_set_rate_near t_set_rate_near
#    define snd_pcm_close t_close
#    define snd_pcm_writei t_writei
#    define snd_pcm_avail_update t_avail_update
#    define plugin_load alsa_load
#endif

#include PLUGIN_SOURCE

static int failures;

#define CHECK(cond, ...) \
    do { \
        if (!(cond)) { \
            failures++; \
            fprintf (stderr, "FAIL (line %d): ", __LINE__); \
            fprintf (stderr, __VA_ARGS__); \
            fprintf (stderr, "\n"); \
        } \
    } while (0)

/* threads: each one which has ended must have been either joined or detached, once */

static volatile int threads_started;
static volatile int threads_released;

typedef struct {
    void (*fn) (void *);
    void *ctx;
} thread_arg_t;

static void *
thread_main (void *p) {
    thread_arg_t a = *(thread_arg_t *)p;
    free (p);
    a.fn (a.ctx);
    return NULL;
}

static intptr_t
t_thread_start (void (*fn) (void *), void *ctx) {
    thread_arg_t *a = malloc (sizeof (*a));
    a->fn = fn;
    a->ctx = ctx;
    pthread_t tid;
    if (pthread_create (&tid, NULL, thread_main, a) != 0) {
        abort ();
    }
    __sync_fetch_and_add (&threads_started, 1);
    return (intptr_t)tid;
}

static volatile int invalid_joins;

static int
t_thread_join (intptr_t tid) {
    if (!tid) {
        invalid_joins++;
        return -1;
    }
    __sync_fetch_and_add (&threads_released, 1);
    return pthread_join ((pthread_t)tid, NULL);
}

static int
t_thread_detach (intptr_t tid) {
    __sync_fetch_and_add (&threads_released, 1);
    return pthread_detach ((pthread_t)tid);
}

static uintptr_t
t_mutex_create (void) {
    pthread_mutex_t *m = malloc (sizeof (*m));
    pthread_mutexattr_t attr;
    pthread_mutexattr_init (&attr);
    pthread_mutexattr_settype (&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init (m, &attr);
    return (uintptr_t)m;
}

static void
t_mutex_free (uintptr_t m) {
    pthread_mutex_destroy ((pthread_mutex_t *)m);
    free ((void *)m);
}

static int
t_mutex_lock (uintptr_t m) {
    return pthread_mutex_lock ((pthread_mutex_t *)m);
}

/* the main thread is held up for this long after each unlock, as if the system ran other threads first */
static __thread int unlock_delay_us;

static int
t_mutex_unlock (uintptr_t m) {
    int res = pthread_mutex_unlock ((pthread_mutex_t *)m);
    if (unlock_delay_us) {
        usleep (unlock_delay_us);
    }
    return res;
}

/* the streamer */

static uintptr_t streamer_mutex;
static volatile int track_rate;
static volatile int sent_rate;
static volatile int read_us;       /* how long a read takes after it has released the lock */
static volatile int readers;       /* threads inside streamer_read */
static volatile int reads_at_once; /* streamer_read is not made for two threads */

/* A track with an end, for the test "buffer". The playing track is gone at the first read which finds no more input, as
   in the core, which still has 300 ms of audio then. From there on the core counts the reads without data, and stops the
   output after 20 of them. */
static volatile int track_frames; /* 0: the track is endless and silent */
/* Where a second track with another sample rate begins, 0: nowhere. Its frames count on. */
static volatile int second_track_pos;
static volatile int second_track_rate;
static volatile int track_pos;
static volatile int track_gone;
static volatile int stalled_reads;

static int
read_track_locked (uint32_t *frames, int count) {
    if (!second_track_pos && track_frames - track_pos <= track_rate * 3 / 10) {
        track_gone = 1;
    }
    int end = second_track_pos ? second_track_pos : track_frames;
    int n = 0;
    while (n < count && track_pos < end) {
        frames[n++] = ++track_pos;
    }
    if (track_gone) {
        stalled_reads = n > 0 ? 0 : stalled_reads + 1;
    }
    return n * 4;
}

static ddb_playItem_t *
t_get_playing_track (void) {
    t_mutex_lock (streamer_mutex);
    static ddb_playItem_t *track = (ddb_playItem_t *)&track_frames;
    ddb_playItem_t *res = track_gone ? NULL : track;
    t_mutex_unlock (streamer_mutex);
    return res;
}

static void
t_item_unref (ddb_playItem_t *it) {
}

static float
t_get_playpos (void) {
    t_mutex_lock (streamer_mutex);
    float res = track_frames ? (float)track_pos / track_rate : 0;
    t_mutex_unlock (streamer_mutex);
    return res;
}

static int
t_ok_to_read (int len) {
    t_mutex_lock (streamer_mutex);
    t_mutex_unlock (streamer_mutex);
    return 1;
}

static int
t_read (char *bytes, int size) {
    int res = size;
    if (__sync_add_and_fetch (&readers, 1) != 1) {
        reads_at_once++;
    }
    t_mutex_lock (streamer_mutex);
    if (second_track_pos && track_pos == second_track_pos) {
        second_track_pos = 0;
        track_rate = second_track_rate;
    }
    if (track_rate != sent_rate) {
        sent_rate = track_rate;
        ddb_waveformat_t fmt = {
            .samplerate = track_rate,
            .channels = 2,
            .bps = 16,
            .channelmask = DDB_SPEAKER_FRONT_LEFT | DDB_SPEAKER_FRONT_RIGHT,
        };
        plugin.setformat (&fmt);
        res = 0;
    }
    else {
        if (plugin.fmt.channels * plugin.fmt.bps < 8 || plugin.fmt.samplerate <= 0) {
            fprintf (stderr, "FAIL: a read with an invalid format\n");
            exit (1);
        }
        if (track_frames) {
            res = read_track_locked ((uint32_t *)bytes, size / 4);
        }
        else {
            memset (bytes, 0, size);
        }
    }
    t_mutex_unlock (streamer_mutex);
    if (read_us) {
        usleep (read_us);
    }
    __sync_fetch_and_sub (&readers, 1);
    return res;
}

/* config and messages */

static int
t_conf_get_int (const char *key, int def) {
    return def;
}

static void
t_conf_get_str (const char *key, const char *def, char *buffer, int size) {
    snprintf (buffer, size, "%s", !strcmp (key, "alsa_soundcard") ? "null" : def);
}

static const char *
t_conf_get_str_fast (const char *key, const char *def) {
    return def;
}

static void
t_conf_lock (void) {
}

static volatile int stop_messages;
static volatile int logged_errors;

static int
t_sendmessage (uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2) {
    if (id == DB_EV_STOP) {
        __sync_fetch_and_add (&stop_messages, 1);
    }
    return 0;
}

static void
t_log (const char *fmt, ...) {
    __sync_fetch_and_add (&logged_errors, 1);
}

static void
t_log_detailed (DB_plugin_t *p, uint32_t layers, const char *fmt, ...) {
}

/* every failure must ask the core for one stop, and log one error */
#define CHECK_FAILURES(n) \
    CHECK (stop_messages == (n) && logged_errors == (n), "%d stop messages and %d logged errors, expected %d", \
           stop_messages, logged_errors, (n))

static volatile int stop_cycles;

static void *
watchdog (void *p) {
    sleep (50);
    int before = stop_cycles;
    sleep (10);
    fprintf (stderr, "HANG: the test did not finish in 60 s (%d stop cycles done, %d of them in the last 10 s)\n",
             stop_cycles, stop_cycles - before);
    printf ("%d threads started, %d joined or detached\n", threads_started, threads_released);
    fflush (stdout);
    _exit (2);
    return NULL;
}

static void
check_playing (const char *name, int rate) {
    usleep (300000);
    int before = device_writes;
    usleep (200000);
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_PLAYING, "%s: not playing", name);
    CHECK (opened_rate == rate, "%s: the device has %d Hz, expected %d", name, opened_rate, rate);
    CHECK (device_writes > before, "%s: nothing is written to the device", name);
}

static void
check_failed (const char *name) {
    usleep (300000);
    int before = device_writes;
    usleep (100000);
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED, "%s: still shown as playing", name);
    CHECK (opened_rate == 0, "%s: the device is open", name);
    CHECK (device_writes == before, "%s: the device is written to", name);
}

static int
now_ms (void) {
    struct timespec t;
    clock_gettime (CLOCK_MONOTONIC, &t);
    return (int)(t.tv_sec * 1000 + t.tv_nsec / 1000000);
}

static int
timed_stop (void) {
    int start = now_ms ();
    plugin.stop ();
    return now_ms () - start;
}

/* Waits for cond, returns 0 after half a second without it. */
#define WAIT_FOR(cond) \
    ({ \
        int ms_ = 0; \
        while (!(cond) && ms_ < 500) { \
            usleep (1000); \
            ms_++; \
        } \
        ms_ < 500; \
    })

/* The core calls stop and play with the lock of the streamer held. The thread of the plugin needs that lock for each
   read, so a stop which waits for the thread never returns. */
static void
test_locked (void) {
    unsigned seed = 1;
    int slowest = 0;
    track_rate = 44100;
    plugin.play ();
    check_playing ("before the stops", 44100);
    for (int i = 0; i < 100; i++) {
        track_rate = i % 2 ? 44100 : 48000;
        t_mutex_lock (streamer_mutex);
        /* in every tenth round long enough for the thread to be waiting for the lock */
        usleep (i % 10 ? rand_r (&seed) % 5000 : 50000);
        int ms = timed_stop ();
        slowest = ms > slowest ? ms : slowest;
        CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED && opened_rate == 0, "round %d: not stopped", i);
        plugin.play ();
        t_mutex_unlock (streamer_mutex);
        int writes = device_writes;
        CHECK (WAIT_FOR (device_writes > writes), "round %d: nothing is played", i);
        CHECK (plugin.state () == DDB_PLAYBACK_STATE_PLAYING, "round %d: not playing", i);
        stop_cycles++;
    }
    check_playing ("after the stops", 44100);

    /* stopped for good while the thread waits for the lock */
    t_mutex_lock (streamer_mutex);
    usleep (50000);
    plugin.stop ();
    t_mutex_unlock (streamer_mutex);
    check_failed ("stopped with the lock held");
    printf ("the slowest stop took %d ms\n", slowest);
    CHECK (slowest < 300, "a stop took %d ms", slowest);
}

/* A play right after a stop, with reads which are shorter and longer than the stop waits for. */
static void
test_restart (void) {
    static const int read_times[] = { 1000, 20000, 150000 };
    static const int rounds[] = { 100, 100, 20 };
    track_rate = 44100;
    for (int t = 0; t < 3; t++) {
        int lost = 0;
        read_us = read_times[t];
        for (int i = 0; i < rounds[t]; i++) {
            plugin.play ();
            CHECK (WAIT_FOR (readers > 0), "round %d: no read", i);
            plugin.stop ();
            CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED, "round %d: not stopped", i);
            plugin.play ();
            int writes = device_writes;
            if (!WAIT_FOR (device_writes > writes) || plugin.state () != DDB_PLAYBACK_STATE_PLAYING) {
                lost++;
            }
            plugin.stop ();
            stop_cycles++;
        }
        printf ("reads of %d ms: %d of %d plays lost\n", read_times[t] / 1000, lost, rounds[t]);
        CHECK (lost == 0, "%d plays lost", lost);
    }

    /* free, which the core calls before it plays with another output and before it unloads the plugin, waits */
    plugin.play ();
    CHECK (WAIT_FOR (readers > 0), "no read before free");
    plugin.free ();
    CHECK (readers == 0, "the thread still reads after free");
}

/* Plays a track whose format is refused, and stops as soon as the streamer has sent that format: the thread is still
   inside streamer_read, and has not tried to open the device with it. */
static void
stop_before_format_is_tried (int rate) {
    rejected_rate = rate;
    track_rate = rate;
    read_us = 50000;
    plugin.play ();
    CHECK (WAIT_FOR (sent_rate == rate), "%d Hz was not sent", rate);
    plugin.stop ();
    read_us = 0;
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED && opened_rate == 0, "not stopped");
}

/* A track with another format, after a stop which came before the refused format was tried. */
static void
test_early (void) {
    /* the device took the format before */
    track_rate = 44100;
    plugin.play ();
    check_playing ("first track", 44100);
    plugin.stop ();
    stop_before_format_is_tried (96000);
    track_rate = 44100;
    plugin.play ();
    check_playing ("after a format which was not tried", 44100);
    CHECK_FAILURES (0);

    /* it refused that one too */
    rejected_rate = 96000;
    track_rate = 96000;
    check_failed ("refused format");
    CHECK_FAILURES (1);
    plugin.stop ();
    stop_before_format_is_tried (88200);
    track_rate = 44100;
    plugin.play ();
    check_playing ("after a second format which was not tried", 44100);
    CHECK_FAILURES (1);
    plugin.stop ();

    /* the same track again: it is tried, and fails once */
    stop_before_format_is_tried (96000);
    plugin.play ();
    check_failed ("the same track after a format which was not tried");
    CHECK_FAILURES (2);
    plugin.stop ();
}

static void
test_join (void) {
    track_rate = 44100;
    for (int i = 0; i < 20; i++) {
        plugin.play ();
        usleep (20000);
        unlock_delay_us = 40000;
        plugin.stop ();
        unlock_delay_us = 0;
        stop_cycles++;
    }
    printf ("%d of 20 stops joined a thread which does not exist\n", invalid_joins);
}

#ifdef TEST_PULSE
#    define PAUSES 8

/* second_rate: the sample rate of a second track of one second, 0: there is none */
static void
start_tracks (int rate, int ms, int second_rate) {
    t_mutex_lock (streamer_mutex);
    track_rate = rate;
    track_frames = (int64_t)rate * ms / 1000;
    second_track_pos = second_rate ? track_frames : 0;
    second_track_rate = second_rate;
    track_frames += second_rate;
    track_pos = 0;
    track_gone = 0;
    stalled_reads = 0;
    t_mutex_unlock (streamer_mutex);
    pthread_mutex_lock (&device_mutex);
    last_heard = 0;
    heard_frames = heard_errors = 0;
    pthread_mutex_unlock (&device_mutex);
    plugin.play ();
}

static void
start_track (int rate, int ms) {
    start_tracks (rate, ms, 0);
}

/* What the core does at the end of the last track. */
static void
play_to_end (const char *name) {
    int ms = 0;
    while (stalled_reads < 20 && ms < 10000) {
        usleep (1000);
        ms++;
    }
    CHECK (ms < 10000, "%s: the end was not reached", name);
    plugin.stop ();
    printf ("%s: heard %d of %d frames, %d gaps or repeats\n", name, heard_frames, track_frames, heard_errors);
    CHECK (abs (heard_frames - track_frames) <= heard_tolerance * PAUSES, "%s: heard %d of %d frames", name, heard_frames,
           track_frames);
    CHECK (heard_errors == 0, "%s: %d gaps or repeats", name, heard_errors);
}

static int
timed_pause (void) {
    int start = now_ms ();
    plugin.pause ();
    return now_ms () - start;
}

/* Plays a track of 44100 Hz, and returns when the streamer has sent the format of the next one: the stream still has the
   end of the first track. */
static void
start_tracks_until_switch (int second_rate) {
    start_tracks (44100, 1000, second_rate);
    int ms = 0;
    while (!(second_track_pos == 0 && sent_rate == second_rate) && ms < 3000) {
        usleep (1000);
        ms++;
    }
    CHECK (ms < 3000 && opened_rate == 44100, "the end of the first track is not playing");
}

/* The next track has another sample rate. */
static void
test_switch (void) {
    device_buffered = 1;

    start_tracks (44100, 1500, 96000);
    play_to_end ("two tracks with different rates");
    start_tracks (96000, 100, 44100);
    play_to_end ("a short track and one with another rate");

    /* a stop while the end of the first track is played */
    start_tracks_until_switch (48000);
    int ms = timed_stop ();
    printf ("a stop at the switch took %d ms\n", ms);
    CHECK (ms < 150, "a stop at the switch took %d ms", ms);
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED && opened_rate == 0, "not stopped at the switch");

    /* another track: the core stops the output first */
    start_tracks_until_switch (48000);
    int start = now_ms ();
    plugin.stop ();
    start_track (96000, 1000);
    CHECK (WAIT_FOR (opened_rate == 96000), "the next track does not start");
    ms = now_ms () - start;
    printf ("a track chosen at the switch started after %d ms\n", ms);
    CHECK (ms < 200, "a track chosen at the switch started after %d ms", ms);
    play_to_end ("a track chosen at the switch");

    /* a pause */
    heard_tolerance = 441; /* 10 ms */
    start_tracks_until_switch (48000);
    usleep (200000);
    ms = timed_pause ();
    CHECK (ms < 150, "a pause at the switch took %d ms", ms);
    int heard = get_heard_frames ();
    usleep (100000);
    CHECK (get_heard_frames () == heard && heard < 44100, "still playing during a pause, or paused too late");
    plugin.unpause ();
    play_to_end ("two tracks with a pause at the switch");
    heard_tolerance = 0;

    /* a seek: what is left of the first track is not wanted any more */
    start_tracks_until_switch (48000);
    start = now_ms ();
    t_mutex_lock (streamer_mutex);
    track_pos += 10000;
    t_mutex_unlock (streamer_mutex);
    CHECK (WAIT_FOR (opened_rate == 48000), "no switch after a seek");
    printf ("a track after a seek at the switch started after %d ms\n", now_ms () - start);
    CHECK (now_ms () - start < 150, "the switch after a seek took %d ms", now_ms () - start);
    plugin.stop ();

    track_frames = 0;
    device_buffered = 0;
}

static void
test_buffer (void) {
    device_buffered = 1;

    /* a stop drops the buffer, and the next track starts at its beginning */
    start_track (44100, 3000);
    usleep (800000);
    CHECK (get_heard_frames () > 0, "nothing is played");
    int ms = timed_stop ();
    printf ("a stop took %d ms\n", ms);
    CHECK (ms < 150, "a stop took %d ms", ms);

    /* the end of the last track, also of one which is shorter than the buffer, and with small reads */
    start_track (44100, 2000);
    play_to_end ("the end of a track");
    start_track (44100, 100);
    play_to_end ("the end of a short track");
    start_track (192000, 1500);
    play_to_end ("the end of a track with a high sample rate");

    /* a pause drops the buffer, and the rest of it is played after the pause */
    heard_tolerance = 441; /* 10 ms */
    start_track (44100, 4000);
    unsigned seed = 1;
    int slowest = 0;
    for (int i = 0; i < PAUSES; i++) {
        usleep (rand_r (&seed) % 700000);
        ms = timed_pause ();
        slowest = ms > slowest ? ms : slowest;
        int heard = get_heard_frames ();
        usleep (100000);
        CHECK (get_heard_frames () == heard, "still playing during a pause");
        plugin.unpause ();
    }
    printf ("the slowest pause took %d ms\n", slowest);
    CHECK (slowest < 150, "a pause took %d ms", slowest);
    play_to_end ("a track with pauses");
    heard_tolerance = 0;

    /* but not if there was a seek during the pause */
    start_track (44100, 4000);
    usleep (800000);
    plugin.pause ();
    t_mutex_lock (streamer_mutex);
    track_pos = 100000;
    t_mutex_unlock (streamer_mutex);
    pthread_mutex_lock (&device_mutex);
    last_heard = 100000;
    pthread_mutex_unlock (&device_mutex);
    plugin.unpause ();
    usleep (800000);
    CHECK (get_heard_frames () > 0 && heard_errors == 0, "%d gaps or repeats after a seek during a pause", heard_errors);

    /* a stop while the stream plays the end */
    plugin.stop ();
    start_track (44100, 1000);
    for (int i = 0; i < 3000 && !(track_gone && track_pos == track_frames); i++) {
        usleep (1000);
    }
    ms = timed_stop ();
    printf ("a stop at the end took %d ms\n", ms);
    CHECK (ms < 150, "a stop at the end took %d ms", ms);

    track_frames = 0;
    device_buffered = 0;
}
#endif

#ifndef TEST_PULSE
#    if WORDS_BIGENDIAN
#        define NATIVE(name) SND_PCM_FORMAT_##name##BE
#    else
#        define NATIVE(name) SND_PCM_FORMAT_##name##LE
#    endif

/* The device refuses the sample format of the track: the plugin takes the best other one, and tells the core which. */
static void
test_fallback (void) {
    static const struct {
        int bps;
        int is_float;
        int is_dop;
        snd_pcm_format_t device[5];
        snd_pcm_format_t expected; /* SND_PCM_FORMAT_UNKNOWN: none, the device isn't opened */
        int expected_bps;
        int expected_float;
    } cases[] = {
        { 32, 1, 0, { NATIVE (S16_), NATIVE (S24_3), NATIVE (S32_), -1 }, NATIVE (S32_), 32, 0 },
        { 32, 0, 0, { NATIVE (S16_), NATIVE (S24_3), NATIVE (FLOAT_), -1 }, NATIVE (FLOAT_), 32, 1 },
        { 32, 1, 0, { SND_PCM_FORMAT_S8, NATIVE (S16_), NATIVE (S24_3), -1 }, NATIVE (S24_3), 24, 0 },
        { 32, 0, 0, { SND_PCM_FORMAT_S8, NATIVE (S16_), -1 }, NATIVE (S16_), 16, 0 },
        /* 24 bits in 4 bytes: the core can't write that */
        { 32, 1, 0, { NATIVE (S16_), NATIVE (S24_), -1 }, NATIVE (S16_), 16, 0 },
        { 24, 0, 0, { NATIVE (S16_), NATIVE (S24_), NATIVE (S32_), -1 }, NATIVE (S32_), 32, 0 },
        { 24, 0, 0, { SND_PCM_FORMAT_S8, NATIVE (S16_), -1 }, NATIVE (S16_), 16, 0 },
        { 16, 0, 0, { SND_PCM_FORMAT_S8, NATIVE (S32_), -1 }, NATIVE (S32_), 32, 0 },
        { 16, 0, 0, { SND_PCM_FORMAT_S8, -1 }, SND_PCM_FORMAT_S8, 8, 0 },
        { 8, 0, 0, { NATIVE (S16_), NATIVE (S32_), -1 }, NATIVE (S16_), 16, 0 },
        { 24, 0, 1, { NATIVE (S16_), NATIVE (FLOAT_), NATIVE (S32_), -1 }, NATIVE (S32_), 32, 0 },
        { 24, 0, 1, { NATIVE (S16_), NATIVE (FLOAT_), -1 }, SND_PCM_FORMAT_UNKNOWN, 0, 0 },
    };
    for (size_t i = 0; i < sizeof (cases) / sizeof (cases[0]); i++) {
        ddb_waveformat_t fmt = {
            .samplerate = 44100,
            .channels = 2,
            .bps = cases[i].bps,
            .is_float = cases[i].is_float,
            .channelmask = DDB_SPEAKER_FRONT_LEFT | DDB_SPEAKER_FRONT_RIGHT,
            .flags = cases[i].is_dop ? DDB_WAVEFORMAT_FLAG_IS_DOP : 0,
        };
        device_formats = cases[i].device;
        opened_format = SND_PCM_FORMAT_UNKNOWN;
        plugin.setformat (&fmt);
        int res = plugin.init ();
        CHECK ((res == 0) == (cases[i].expected != SND_PCM_FORMAT_UNKNOWN), "case %d: init returned %d", (int)i, res);
        CHECK (opened_format == cases[i].expected, "case %d: the device has got %s, expected %s", (int)i,
               snd_pcm_format_name (opened_format), snd_pcm_format_name (cases[i].expected));
        CHECK (plugin.fmt.bps == cases[i].expected_bps && plugin.fmt.is_float == cases[i].expected_float,
               "case %d: the core is told %d bit, float: %d", (int)i, plugin.fmt.bps, plugin.fmt.is_float);
        plugin.free ();
    }
    device_formats = NULL;
}
#endif

static void
test_format (void);

int
main (int argc, char **argv) {
    const char *name = argc > 1 ? argv[1] : "format";
    static DB_functions_t api;
    api.thread_start = t_thread_start;
    api.thread_join = t_thread_join;
    api.thread_detach = t_thread_detach;
    api.mutex_create = t_mutex_create;
    api.mutex_free = t_mutex_free;
    api.mutex_lock = t_mutex_lock;
    api.mutex_unlock = t_mutex_unlock;
    api.streamer_ok_to_read = t_ok_to_read;
    api.streamer_read = t_read;
    api.streamer_get_playpos = t_get_playpos;
    api.streamer_get_playing_track_safe = t_get_playing_track;
    api.pl_item_unref = t_item_unref;
    api.conf_get_int = t_conf_get_int;
    api.conf_get_str = t_conf_get_str;
    api.conf_get_str_fast = t_conf_get_str_fast;
    api.conf_lock = t_conf_lock;
    api.conf_unlock = t_conf_lock;
    api.sendmessage = t_sendmessage;
    api.log = t_log;
    api.log_detailed = t_log_detailed;

    pthread_t tid;
    pthread_create (&tid, NULL, watchdog, NULL);
    streamer_mutex = t_mutex_create ();
    plugin_load (&api);
    plugin.plugin.start ();

    if (!strcmp (name, "format")) {
        test_format ();
    }
    else if (!strcmp (name, "locked")) {
        test_locked ();
    }
    else if (!strcmp (name, "restart")) {
        test_restart ();
    }
    else if (!strcmp (name, "early")) {
        test_early ();
    }
    else if (!strcmp (name, "join")) {
        test_join ();
    }
#ifdef TEST_PULSE
    else if (!strcmp (name, "buffer")) {
        test_buffer ();
    }
    else if (!strcmp (name, "switch")) {
        test_switch ();
    }
#else
    else if (!strcmp (name, "fallback")) {
        test_fallback ();
    }
#endif
    else {
        fprintf (stderr, "FAIL: there is no test %s\n", name);
        return 1;
    }

    plugin.free ();
    usleep (200000);
    CHECK (opened_rate == 0, "the device is open at the end");
    CHECK (threads_started == threads_released, "threads which were neither joined nor detached");
    CHECK (invalid_joins == 0, "%d joins without a thread", invalid_joins);
    CHECK (reads_at_once == 0, "%d times two threads were in streamer_read", reads_at_once);
    printf ("%d threads started, %d joined or detached\n", threads_started, threads_released);

    plugin.plugin.stop ();
    printf ("%s %s: %d failed checks\n", plugin.plugin.id, name, failures);
    return failures != 0;
}

static void
test_format (void) {
    /* normal playback: play, format change, pause, stop, play again; never asks for a stop */
    track_rate = 44100;
    CHECK (plugin.play () == 0, "play failed");
    check_playing ("first track", 44100);
    track_rate = 48000;
    check_playing ("format change", 48000);
    plugin.pause ();
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_PAUSED, "not paused");
    plugin.unpause ();
    check_playing ("after a pause", 48000);
    plugin.stop ();
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED, "not stopped");
    plugin.play ();
    check_playing ("after a stop", 48000);
    CHECK_FAILURES (0);

    /* the format changes to one which the device refuses, while playing; then the stop which the core does */
    rejected_rate = 96000;
    track_rate = 96000;
    check_failed ("refused format");
    CHECK_FAILURES (1);
    plugin.stop ();
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED, "not stopped after a refused format");

    /* the same track again: the core does not send the format again */
    plugin.play ();
    check_failed ("refused format, second time");
    CHECK_FAILURES (2);
    plugin.stop ();

    /* a track with another format plays, also the default one of the plugin */
    track_rate = 44100;
    CHECK (plugin.play () == 0, "play after a refused format failed");
    check_playing ("another track after a refused format", 44100);
    track_rate = 96000;
    check_failed ("refused format again");
    CHECK_FAILURES (3);
    plugin.stop ();

    /* paused and stopped while the format of the track is not known yet */
    plugin.play ();
    plugin.pause ();
    plugin.stop ();
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED, "not stopped after a pause without a device");
    stop_messages = logged_errors = 0;

    /* the device takes the format now */
    rejected_rate = 0;
    plugin.play ();
    check_playing ("the format is not refused any more", 96000);
    CHECK_FAILURES (0);
    plugin.stop ();

    /* stop and play at any moment of the failure */
    unsigned seed = 1;
    int slowest = 0;
    rejected_rate = 96000;
    for (int i = 0; i < 300; i++) {
        track_rate = i % 3 ? 96000 : 44100;
        plugin.play ();
        usleep (rand_r (&seed) % 25000);
        int ms = timed_stop ();
        slowest = ms > slowest ? ms : slowest;
        stop_cycles++;
    }
    printf ("the slowest stop took %d ms\n", slowest);
    CHECK (slowest < 300, "a stop took %d ms", slowest);
    usleep (100000);
    track_rate = 44100;
    plugin.play ();
    check_playing ("after many stops", 44100);
    plugin.stop ();
}
