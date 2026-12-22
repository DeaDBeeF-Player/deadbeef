/*
    Test of the waveout output plugin (Windows, runs under Wine too).

    The plugin source is included, and a minimal DB_functions_t is provided: the streamer delivers silence, counts
    the requests and remembers which threads read. The scenarios are the ones of N155: playing, stop and play again
    (must not start a second feeding thread), a format change while playing, free called twice (switching the output
    to another plugin after the stop at quit) and the final plugin stop. A watchdog ends the program with exit code 2
    if anything hangs.

    Build (llvm-mingw):  x86_64-w64-mingw32-clang -I<repo>/include -o waveout_test.exe waveout_test.c -lwinmm -lksuser
    Exit codes: 0 pass, 1 failed check, 2 hang, 77 no wave output device (skipped).
*/

#include "../waveout.c"

#include <stdio.h>
#include <stdlib.h>

#define MAX_THREADS 16

static volatile LONG reads;
static volatile LONG bad_size_requests;
static DWORD reader_ids[MAX_THREADS];
static volatile LONG reader_count;
static int failures;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf (stderr, "FAIL: " __VA_ARGS__); fprintf (stderr, "\n"); } } while (0)

typedef struct {
    void (*fn) (void *);
    void *ctx;
} thread_arg_t;

static DWORD WINAPI
thread_main (void *p)
{
    thread_arg_t a = *(thread_arg_t *)p;
    free (p);
    a.fn (a.ctx);
    return 0;
}

static intptr_t
t_thread_start (void (*fn) (void *), void *ctx)
{
    thread_arg_t *a = malloc (sizeof (*a));
    a->fn = fn;
    a->ctx = ctx;
    return (intptr_t)CreateThread (NULL, 0, thread_main, a, 0, NULL);
}

static int
t_thread_join (intptr_t tid)
{
    WaitForSingleObject ((HANDLE)tid, INFINITE);
    CloseHandle ((HANDLE)tid);
    return 0;
}

static int
t_ok_to_read (int len)
{
    return 1;
}

static void
t_reset (int full)
{
}

static int
t_read (char *bytes, int size)
{
    DWORD id = GetCurrentThreadId ();
    LONG n = reader_count;
    int known = 0;
    for (LONG i = 0; i < n; i++) {
        if (reader_ids[i] == id) {
            known = 1;
        }
    }
    if (!known && n < MAX_THREADS) {
        reader_ids[n] = id;
        reader_count = n + 1;
    }
    /* all formats of this test are 16 bit stereo: 4 bytes per frame */
    if (size % 4 != 0) {
        InterlockedIncrement (&bad_size_requests);
    }
    memset (bytes, 0, size);
    InterlockedIncrement (&reads);
    /* a real streamer decodes: never faster than real time by much */
    Sleep (2);
    return size;
}

static const char *
t_conf_get_str_fast (const char *key, const char *def)
{
    return def;
}

static int
t_sendmessage (uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2)
{
    return 0;
}

static DB_functions_t api;

static DWORD WINAPI
watchdog (void *p)
{
    Sleep (60000);
    fprintf (stderr, "HANG: the test did not finish in 60 s\n");
    fflush (stderr);
    ExitProcess (2);
    return 0;
}

static void
reset_readers (void)
{
    reader_count = 0;
    reads = 0;
}

static void
set_format (int samplerate, int channels, int bps)
{
    ddb_waveformat_t fmt = { .samplerate = samplerate, .channels = channels, .bps = bps,
        .channelmask = DDB_SPEAKER_FRONT_LEFT | DDB_SPEAKER_FRONT_RIGHT };
    CHECK (plugin.setformat (&fmt) == 0, "setformat %d/%d/%d failed", samplerate, channels, bps);
}

int
main (int argc, char **argv)
{
    CreateThread (NULL, 0, watchdog, NULL, 0, NULL);

    api.thread_start = t_thread_start;
    api.thread_join = t_thread_join;
    api.streamer_ok_to_read = t_ok_to_read;
    api.streamer_read = t_read;
    api.streamer_reset = t_reset;
    api.conf_get_str_fast = t_conf_get_str_fast;
    api.sendmessage = t_sendmessage;
    waveout_load (&api);

    if (plugin.plugin.start () != 0) {
        fprintf (stderr, "SKIP: no wave output device\n");
        return 77;
    }
    plugin.init ();

    /* 1. play: blocks are requested, whole frames only (44.1 kHz: 25 ms is 4410 bytes, not a multiple of 4) */
    set_format (44100, 2, 16);
    CHECK (plugin.play () == 0, "play failed");
    CHECK (bytes_per_block % 4 == 0, "bytes_per_block %d is not a whole number of frames", bytes_per_block);
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_PLAYING, "state is not playing");
    reset_readers ();
    Sleep (600);
    CHECK (reads > 3, "the feeding thread read only %ld blocks", (long)reads);
    CHECK (reader_count == 1, "%ld threads read the streamer", (long)reader_count);

    /* 2. stop and play again: still one feeding thread, the device was closed and opens again */
    plugin.stop ();
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED, "state is not stopped after stop");
    CHECK (device_handle == NULL, "the device is still open after stop");
    CHECK (audio_blocks_sent == 0, "%ld blocks are still counted after stop", (long)audio_blocks_sent);
    Sleep (100);
    reset_readers ();
    Sleep (100);
    CHECK (reads == 0, "the streamer was read while stopped");
    set_format (44100, 2, 16);
    CHECK (plugin.play () == 0, "second play failed");
    Sleep (600);
    CHECK (reads > 3, "no reading after the second play");
    CHECK (reader_count == 1, "after stop+play %ld threads read the streamer (a feeding thread leaked)", (long)reader_count);

    /* 3. pause and continue */
    plugin.pause ();
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_PAUSED, "state is not paused");
    Sleep (200);
    plugin.unpause ();
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_PLAYING, "state is not playing after unpause");

    /* 4. format change while playing */
    set_format (48000, 2, 16);
    Sleep (800);
    CHECK (audio_format_change_pending == 0, "the format change was not applied");
    CHECK (wave_format.Format.nSamplesPerSec == 48000, "wrong rate after the change");
    CHECK (device_handle != NULL, "no device after the format change");
    reset_readers ();
    Sleep (300);
    CHECK (reads > 3, "no reading after the format change");

    /* 5. quit sequence of the core: stop, free; then switching the output frees again */
    plugin.stop ();
    plugin.free ();
    plugin.free ();
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED, "state is not stopped after free");

    /* 6. switch back while playing: free (as streamer_set_output does) must end the thread and close the device */
    set_format (44100, 2, 16);
    CHECK (plugin.play () == 0, "play after free failed");
    Sleep (300);
    plugin.free ();
    CHECK (device_handle == NULL, "the device is open after free");

    /* 7. free without ever playing, and the plugin stop */
    plugin.free ();
    plugin.plugin.stop ();

    if (bad_size_requests) {
        failures++;
        fprintf (stderr, "FAIL: %ld requests were not a multiple of the frame size\n", (long)bad_size_requests);
    }
    fprintf (stderr, failures ? "FAILED (%d)\n" : "PASSED\n", failures);
    return failures ? 1 : 0;
}
