/*
    Test of the waveout output plugin (Windows, runs under Wine too).

    The plugin source is included, and a minimal DB_functions_t is provided: the streamer delivers silence, counts
    the requests and remembers which threads read. The scenarios are: playing, stop and play again
    (must not start a second feeding thread), a format change while playing, free called twice (switching the output
    to another plugin after the stop at quit) and the final plugin stop. A watchdog ends the program with exit code 2
    if anything hangs.

    Build (llvm-mingw):  x86_64-w64-mingw32-clang -I<repo>/include -o waveout_test.exe waveout_test.c -lwinmm -lksuser
    Exit codes: 0 pass, 1 failed check, 2 hang, 77 no wave output device (skipped).
*/

/* a device which does not take all formats: the calls of the plugin go through these functions */
#define WINVER 0x0501 /* (both as in waveout.c, before the first system header) */
#define __USE_MINGW_ANSI_STDIO 1
#include <windows.h>

static volatile int rejected_rate; /* 0: the device takes every sample rate */
static volatile int only_16bit_stereo; /* 1: the device takes only 16 bit stereo */

/* the format of the open device, and the one of the last data which the streamer returned */
typedef struct {
    int rate, channels, bps;
} test_format_t;
static test_format_t opened_format;
static test_format_t read_format;
static volatile LONG wrong_format_writes;

static MMRESULT
t_waveOutOpen (LPHWAVEOUT handle, UINT device, LPCWAVEFORMATEX fmt, DWORD_PTR callback, DWORD_PTR instance, DWORD flags)
{
    if (rejected_rate && (int)fmt->nSamplesPerSec == rejected_rate) {
        return WAVERR_BADFORMAT;
    }
    if (only_16bit_stereo && (fmt->wBitsPerSample != 16 || fmt->nChannels != 2)) {
        return WAVERR_BADFORMAT;
    }
    MMRESULT res = waveOutOpen (handle, device, fmt, callback, instance, flags);
    if (res == MMSYSERR_NOERROR && !(flags & WAVE_FORMAT_QUERY)) {
        opened_format = (test_format_t) { fmt->nSamplesPerSec, fmt->nChannels, fmt->wBitsPerSample };
    }
    return res;
}

static MMRESULT
t_waveOutWrite (HWAVEOUT handle, LPWAVEHDR hdr, UINT size)
{
    if (memcmp (&opened_format, &read_format, sizeof (test_format_t))) {
        InterlockedIncrement (&wrong_format_writes);
    }
    return waveOutWrite (handle, hdr, size);
}
#define waveOutOpen t_waveOutOpen
#define waveOutWrite t_waveOutWrite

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

/* The rate of the track (0: the test calls setformat itself). As in the core, a new format is sent once, from within
   the read, which then returns no data. */
static volatile int track_rate;
static volatile int sent_rate;
/* the rest of the format of the track */
static int track_channels = 2;
static int track_bps = 16;
static uint32_t track_flags;

static void
send_track_format (void)
{
    ddb_waveformat_t fmt = { .samplerate = track_rate, .channels = track_channels, .bps = track_bps,
        .channelmask = (1u << track_channels) - 1, .flags = track_flags };
    sent_rate = track_rate;
    plugin.setformat (&fmt);
}

static int
t_read (char *bytes, int size)
{
    int rate = track_rate;
    if (rate && rate != sent_rate) {
        send_track_format ();
        return 0;
    }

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
    /* as in the core: the data is converted to the format which the plugin has now, except for the sample rate */
    read_format = (test_format_t) { rate ? rate : plugin.fmt.samplerate,plugin.fmt.channels, plugin.fmt.bps };
    if (size % (plugin.fmt.channels * plugin.fmt.bps / 8) != 0) {
        InterlockedIncrement (&bad_size_requests);
    }
    memset (bytes, 0, size);
    InterlockedIncrement (&reads);
    /* a real streamer decodes: never faster than real time by much */
    Sleep (2);
    return size;
}

/* the config of the test: the value of "waveout_soundcard" (NULL: the key is missing); other keys are always missing */
static const char *conf_soundcard;
static int conf_wrong_key_requests;
static volatile LONG reinit_messages;
static volatile LONG stop_messages;
static volatile LONG logged_errors;

static void
t_log (const char *fmt, ...)
{
    InterlockedIncrement (&logged_errors);
}

/* every failure of the device must ask the core for one stop, and log one error */
#define CHECK_FAILURES(n) CHECK (stop_messages == (n) && logged_errors == (n), \
    "line %d: %ld stop messages and %ld logged errors, expected %d", __LINE__, \
    (long)stop_messages, (long)logged_errors, (n))

static const char *
t_conf_get_str_fast (const char *key, const char *def)
{
    if (strcmp (key, "waveout_soundcard") != 0) {
        conf_wrong_key_requests++;
        return def;
    }
    return conf_soundcard ? conf_soundcard : def;
}

static int
t_sendmessage (uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2)
{
    if (id == DB_EV_REINIT_SOUND) {
        InterlockedIncrement (&reinit_messages);
    }
    else if (id == DB_EV_STOP) {
        InterlockedIncrement (&stop_messages);
    }
    return 0;
}

/* a string placed so that it ends right before an inaccessible page: reading past its terminator crashes */
static char *
string_before_guard_page (const char *s)
{
    SYSTEM_INFO si;
    GetSystemInfo (&si);
    char *base = VirtualAlloc (NULL, si.dwPageSize * 2, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    DWORD old;
    if (!base || !VirtualProtect (base + si.dwPageSize, si.dwPageSize, PAGE_NOACCESS, &old)) {
        return NULL;
    }
    size_t n = strlen (s) + 1;
    char *p = base + si.dwPageSize - n;
    memcpy (p, s, n);
    return p;
}

static void
test_device_names (void)
{
    char name[MAXPNAMELEN + 1];

    /* trace output is off unless DEADBEEF_WAVEOUT_TRACE is set */
    if (getenv ("DEADBEEF_WAVEOUT_TRACE") == NULL) {
        CHECK (!waveout_trace_enabled (), "trace is enabled without the environment variable");
    }

    /* a short name at the end of a page: copied up to the terminator, blanks replaced, nothing read beyond it */
    char *shortname = string_before_guard_page ("Speakers (1)");
    CHECK (shortname != NULL, "cannot set up the guard page");
    if (shortname) {
        memset (name, 'x', sizeof (name));
        waveout_device_config_name (name, shortname);
        CHECK (strcmp (name, "Speakers_(1)") == 0, "short name became '%s'", name);
    }
    char *empty = string_before_guard_page ("");
    if (empty) {
        waveout_device_config_name (name, empty);
        CHECK (name[0] == '\0', "empty name became '%s'", name);
    }

    /* a name filling the whole field without a terminator is cut at MAXPNAMELEN and terminated */
    char full[MAXPNAMELEN];
    memset (full, 'a', sizeof (full));
    full[3] = ' ';
    waveout_device_config_name (name, full);
    CHECK (strlen (name) == MAXPNAMELEN && name[3] == '_', "full-length name became '%s'", name);

    /* the config message */
    int ndev = waveOutGetNumDevs ();
    WAVEOUTCAPS woc;
    char dev0[MAXPNAMELEN + 1] = "";
    CHECK (ndev > 0 && waveOutGetDevCaps (0, &woc, sizeof (woc)) == MMSYSERR_NOERROR, "no device 0");
    if (ndev > 0) {
        waveout_device_config_name (dev0, woc.szPname);
    }

    /* missing key: the default device, and no restart when it already is the default */
    conf_soundcard = NULL;
    waveout_device = WAVE_MAPPER;
    reinit_messages = 0;
    waveout_message (DB_EV_CONFIGCHANGED, 0, 0, 0);
    CHECK (waveout_device == WAVE_MAPPER, "missing key changed the device to %u", waveout_device);
    CHECK (reinit_messages == 0, "missing key restarted the output");
    CHECK (conf_wrong_key_requests == 0, "the plugin read %d other config keys", conf_wrong_key_requests);

    /* a name that matches no device (short, and one longer than any device name) keeps the device */
    conf_soundcard = "x";
    waveout_message (DB_EV_CONFIGCHANGED, 0, 0, 0);
    CHECK (waveout_device == WAVE_MAPPER && reinit_messages == 0, "a short unknown name changed the device");
    conf_soundcard = "a_name_that_is_much_longer_than_any_waveout_device_name_0123456789";
    waveout_message (DB_EV_CONFIGCHANGED, 0, 0, 0);
    CHECK (waveout_device == WAVE_MAPPER && reinit_messages == 0, "a long unknown name changed the device");
    /* a prefix of a device name is not a match */
    if (strlen (dev0) > 1) {
        char prefix[MAXPNAMELEN + 1];
        memcpy (prefix, dev0, strlen (dev0) - 1);
        prefix[strlen (dev0) - 1] = '\0';
        conf_soundcard = prefix;
        waveout_message (DB_EV_CONFIGCHANGED, 0, 0, 0);
        CHECK (waveout_device == WAVE_MAPPER && reinit_messages == 0, "a prefix of a device name matched");
    }

    /* the config name of device 0 selects it (restart), "default" goes back (restart) */
    if (ndev > 0) {
        conf_soundcard = dev0;
        waveout_message (DB_EV_CONFIGCHANGED, 0, 0, 0);
        CHECK (waveout_device == 0, "device '%s' was not selected (device %u)", dev0, waveout_device);
        CHECK (reinit_messages == 1, "selecting a device sent %ld restarts", (long)reinit_messages);
        conf_soundcard = "default";
        waveout_message (DB_EV_CONFIGCHANGED, 0, 0, 0);
        CHECK (waveout_device == WAVE_MAPPER && reinit_messages == 2, "'default' did not select the default device");
    }
    conf_soundcard = NULL;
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

/* Plays a track with the format, and checks the format the device was opened with (rate 0: playback must stop). The
   format is new for the "core", so it is sent from within the first read. */
static void
play_track (int rate, int channels, int bps, uint32_t flags, test_format_t expected)
{
    char name[100];
    snprintf (name, sizeof (name), "%d Hz, %d channels, %d bit, flags %d", rate, channels, bps, (int)flags);
    track_channels = channels;
    track_bps = bps;
    track_flags = flags;
    sent_rate = 0;
    track_rate = rate;
    if (plugin.state () != DDB_PLAYBACK_STATE_PLAYING) {
        plugin.play ();
    }
    Sleep (800);
    reset_readers ();
    Sleep (300);
    if (expected.rate == 0) {
        CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED, "%s: still playing", name);
        CHECK (device_handle == NULL, "%s: the device is open", name);
        CHECK (plugin.fmt.bps == bps && plugin.fmt.channels == channels, "%s: the plugin's format changed", name);
    }
    else {
        CHECK (plugin.state () == DDB_PLAYBACK_STATE_PLAYING, "%s: not playing", name);
        CHECK (device_handle != NULL, "%s: no device", name);
        CHECK (reads > 3, "%s: only %ld blocks were read", name, (long)reads);
        CHECK (memcmp (&opened_format, &expected, sizeof (test_format_t)) == 0,
               "%s: the device has %d Hz, %d channels, %d bit", name,
               opened_format.rate, opened_format.channels, opened_format.bps);
        CHECK (plugin.fmt.samplerate == expected.rate && plugin.fmt.channels == expected.channels
               && plugin.fmt.bps == expected.bps && !plugin.fmt.is_float
               && plugin.fmt.channelmask == (1u << expected.channels) - 1,
               "%s: the core is told %d Hz, %d channels, %d bit, mask %x", name, plugin.fmt.samplerate,
               plugin.fmt.channels, plugin.fmt.bps, (unsigned)plugin.fmt.channelmask);
    }
}

static void
test_fallback_format (void)
{
    const test_format_t stopped = { 0 };

    only_16bit_stereo = 1;
    /* bit depth, channel count, both: 16 bit stereo at the rate of the track */
    play_track (48000, 2, 24, 0, (test_format_t) { 48000, 2, 16 });
    /* the same track after a stop: the core does not send its format again */
    plugin.stop ();
    CHECK (plugin.play () == 0, "the second play with the fallback format failed");
    Sleep (300);
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_PLAYING && plugin.fmt.bps == 16,
           "the second play lost the fallback format");
    /* without a stop in between: a format change while playing */
    play_track (44100, 6, 16, 0, (test_format_t) { 44100, 2, 16 });
    play_track (96000, 1, 24, 0, (test_format_t) { 96000, 2, 16 });
    /* while stopped (as when the output is switched) */
    plugin.stop ();
    track_rate = 0;
    set_format (48000, 2, 24);
    CHECK (plugin.fmt.bps == 16 && plugin.fmt.samplerate == 48000, "stopped: the plugin has %d bit, %d Hz",
           plugin.fmt.bps, plugin.fmt.samplerate);

    /* DSD over PCM must not be converted */
    play_track (176400, 2, 24, DDB_WAVEFORMAT_FLAG_IS_DOP, stopped);
    plugin.stop ();

    /* the rate is the reason: stop, no other rate */
    rejected_rate = 96000;
    play_track (96000, 2, 24, 0, stopped);
    plugin.stop ();
    rejected_rate = 0;

    /* a device which takes the format gets it unchanged, also after a fallback */
    play_track (48000, 2, 24, 0, (test_format_t) { 48000, 2, 16 });
    only_16bit_stereo = 0;
    play_track (44100, 2, 24, 0, (test_format_t) { 44100, 2, 24 });
    plugin.stop ();
    plugin.free ();

    CHECK (wrong_format_writes == 0, "%ld blocks were played with another format than they were read with",
           (long)wrong_format_writes);
    /* the DSD track and the one with the rejected rate */
    CHECK_FAILURES (2);
    track_rate = 0;
    track_channels = 2;
    track_bps = 16;
    track_flags = 0;
}

/* Restarts the output as the core does after a change of the device: the plugin gets its own format back. The core
   doesn't send the format of the track again. */
static void
restart_output (void)
{
    ddb_playback_state_t old_state = plugin.state ();
    ddb_waveformat_t fmt;
    memcpy (&fmt, &plugin.fmt, sizeof (fmt));
    plugin.free ();
    CHECK (plugin.setformat (&fmt) == 0, "setformat failed in a restart");
    if (old_state == DDB_PLAYBACK_STATE_PLAYING) {
        CHECK (plugin.play () == 0, "play failed in a restart");
    }
}

static void
check_device_format (const char *name, int rate, int channels, int bps)
{
    Sleep (300);
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_PLAYING && device_handle != NULL, "%s: not playing", name);
    CHECK (opened_format.rate == rate && opened_format.channels == channels && opened_format.bps == bps,
           "%s: the device has %d Hz, %d channels, %d bit", name,
           opened_format.rate, opened_format.channels, opened_format.bps);
    CHECK (plugin.fmt.samplerate == rate && plugin.fmt.channels == channels && plugin.fmt.bps == bps,
           "%s: the core is told %d Hz, %d channels, %d bit", name,
           plugin.fmt.samplerate, plugin.fmt.channels, plugin.fmt.bps);
}

/* a switch from a device which takes only 16 bit stereo to one which takes everything, and back */
static void
test_switch_to_better_device (void)
{
    stop_messages = 0;
    logged_errors = 0;

    /* while stopped */
    only_16bit_stereo = 1;
    play_track (48000, 2, 24, 0, (test_format_t) { 48000, 2, 16 });
    plugin.stop ();
    only_16bit_stereo = 0;
    restart_output ();
    plugin.play ();
    check_device_format ("switched while stopped", 48000, 2, 24);
    plugin.stop ();

    /* While playing: the core still has data converted to 16 bit stereo, so the format stays until the next play. Two
       restarts, the first one with a device which is no better. */
    only_16bit_stereo = 1;
    play_track (44100, 6, 24, 0, (test_format_t) { 44100, 2, 16 });
    restart_output ();
    check_device_format ("restarted with the same device", 44100, 2, 16);
    only_16bit_stereo = 0;
    restart_output ();
    check_device_format ("switched while playing", 44100, 2, 16);
    plugin.stop ();
    plugin.play ();
    check_device_format ("the next play", 44100, 6, 24);
    plugin.stop ();

    /* back to the first device while stopped */
    only_16bit_stereo = 1;
    restart_output ();
    plugin.play ();
    check_device_format ("switched back", 44100, 2, 16);

    /* a track which is 16 bit stereo itself stays so on the better device */
    play_track (44100, 2, 16, 0, (test_format_t) { 44100, 2, 16 });
    plugin.stop ();
    only_16bit_stereo = 0;
    restart_output ();
    plugin.play ();
    check_device_format ("a 16 bit stereo track", 44100, 2, 16);
    plugin.stop ();
    plugin.free ();

    CHECK (wrong_format_writes == 0, "%ld blocks were played with another format than they were read with",
           (long)wrong_format_writes);
    CHECK_FAILURES (0);
    track_rate = 0;
    track_channels = 2;
    track_bps = 16;
    track_flags = 0;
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
    api.log = t_log;
    waveout_load (&api);

    if (plugin.plugin.start () != 0) {
        fprintf (stderr, "SKIP: no wave output device\n");
        return 77;
    }
    plugin.init ();

    /* 0. device names and the config message */
    test_device_names ();

    /* play before any setformat, as the core does for the first track: the format comes only from within
       streamer_read, so the plugin must open the device with its default format and read */
    CHECK (plugin.play () == 0, "play without a setformat failed");
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_PLAYING, "state is not playing without a setformat");
    reset_readers ();
    Sleep (300);
    CHECK (reads > 3, "play without a setformat read only %ld blocks", (long)reads);
    plugin.stop ();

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

    /* playing, stop, pause, format changes and free never ask for a stop */
    CHECK_FAILURES (0);

    /* 7. a track with a format the device does not take: playback stops, nothing is played at a wrong rate */
    rejected_rate = 96000;
    sent_rate = 44100;
    track_rate = 96000;
    CHECK (plugin.play () == 0, "play before the rejected format failed");
    Sleep (500);
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED, "still playing with a rejected format");
    CHECK (device_handle == NULL, "the device is open with a rejected format");
    CHECK_FAILURES (1);

    /* the same track again: the core does not send the format again */
    plugin.stop ();
    plugin.play ();
    Sleep (500);
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_STOPPED, "the rejected format plays the second time");
    CHECK (device_handle == NULL, "the device is open the second time");
    CHECK_FAILURES (2);

    /* a track with another format plays */
    plugin.stop ();
    track_rate = 48000;
    CHECK (plugin.play () == 0, "play after a rejected format failed");
    Sleep (500);
    reset_readers ();
    Sleep (300);
    CHECK (plugin.state () == DDB_PLAYBACK_STATE_PLAYING, "state is not playing after a rejected format");
    CHECK (device_handle != NULL && wave_format.Format.nSamplesPerSec == 48000, "wrong device format after a rejected one");
    CHECK (reads > 3, "after a rejected format only %ld blocks were read", (long)reads);
    CHECK (reader_count == 1, "after a rejected format %ld threads read the streamer", (long)reader_count);
    plugin.stop ();
    CHECK_FAILURES (2);
    track_rate = 0;

    /* the format was set while stopped, and play cannot open the device with it */
    ddb_waveformat_t rejected = { .samplerate = rejected_rate, .channels = 2, .bps = 16,
        .channelmask = DDB_SPEAKER_FRONT_LEFT | DDB_SPEAKER_FRONT_RIGHT };
    CHECK (plugin.setformat (&rejected) != 0, "setformat accepted the rejected format");
    CHECK_FAILURES (2);
    CHECK (plugin.play () != 0, "play accepted the rejected format");
    CHECK_FAILURES (3);
    plugin.stop ();
    plugin.free ();
    rejected_rate = 0;
    stop_messages = 0;
    logged_errors = 0;

    /* 8. a device which does not take the bit depth or the channel count of a track */
    test_fallback_format ();

    /* 9. another device after such a one */
    test_switch_to_better_device ();

    /* 10. free without ever playing, and the plugin stop */
    plugin.free ();
    plugin.plugin.stop ();

    if (bad_size_requests) {
        failures++;
        fprintf (stderr, "FAIL: %ld requests were not a multiple of the frame size\n", (long)bad_size_requests);
    }
    fprintf (stderr, failures ? "FAILED (%d)\n" : "PASSED\n", failures);
    return failures ? 1 : 0;
}
