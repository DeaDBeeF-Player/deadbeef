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
        locked    stop and play with the lock of the streamer held, as "next album" of the core does
        restart   stop and play at once, while the thread of the plugin is inside streamer_read
        join      the thread ends as soon as it can, before the stop gets to joining it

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

static pa_simple *
t_pa_simple_new (const pa_sample_spec *ss, int *error) {
    if ((int)ss->rate == rejected_rate) {
        *error = PA_ERR_NOTSUPPORTED;
        return NULL;
    }
    opened_rate = ss->rate;
    return (pa_simple *)&opened_rate;
}

static void
t_pa_simple_free (void) {
    opened_rate = 0;
}

static int
t_pa_simple_write (pa_simple *stream) {
    if (stream == NULL) {
        fprintf (stderr, "FAIL: a write without a stream\n");
        exit (1);
    }
    __sync_fetch_and_add (&device_writes, 1);
    usleep (1000);
    return 0;
}

#    define pa_simple_new(server, name, dir, dev, stream, ss, map, attr, error) t_pa_simple_new (ss, error)
#    define pa_simple_free(stream) t_pa_simple_free ()
#    define pa_simple_write(stream, data, size, error) t_pa_simple_write (stream)
#    define pa_simple_flush(stream, error) 0
#    define pa_simple_drain(stream, error) 0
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
        memset (bytes, 0, size);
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
    else if (!strcmp (name, "join")) {
        test_join ();
    }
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
