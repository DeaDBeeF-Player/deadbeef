// modified version of Elio's waveout plugin
/*
    waveout output plugin for DeaDBeeF Player
    Copyright (C) 2016-2017 Elio Blanca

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

#ifdef __MINGW32__

/* some functions will require WindowsXP at least */
#define WINVER 0x0501

#define __USE_MINGW_ANSI_STDIO 1


#define AUDIO_BUFFER_NO                                    10  /* max number of audio blocks */
/* block buffers have to be large enough to maintain at least 20 ms of music (maybe 25?), else stuttering may be heard */
#define AUDIO_BUFFER_DURATION                              25l  /* ms of audio data per block */
/* cannot rely on time measures below 10 ms because we are really close to the NT default time granularity (1/64 s),
   so even the sound card driver may behave oddly */


#define AUDIO_BUFFER_MAXIMUM_REQ                            6  /* kilobytes per millisecond */
/* 1 ms of a 192 KHz 7.1 (32 bit/sample) stream require 6 kB */
/* this is the most demanding audio stream I can think of, so I'll use this as reference */
/* in case of more challenging streams, then less audio blocks will be used, so everything will work anyway */

/* max size reserved for audio buffers - rarely used */
#define AUDIO_BUFFER_SIZE          (AUDIO_BUFFER_NO*AUDIO_BUFFER_MAXIMUM_REQ*AUDIO_BUFFER_DURATION*1024)

#define CHARACTER_SPACE                                   ' '
#define CHARACTER_UNDERSCORE                              '_'


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <windows.h>
#include <ksmedia.h>
#include <mmreg.h>
#include <deadbeef/deadbeef.h>

/* Debug output goes to stderr only when the environment variable DEADBEEF_WAVEOUT_TRACE is set (to anything but "0"). */
static int
waveout_trace_enabled (void)
{
    static volatile LONG enabled = -1; /* -1: not looked up yet */
    LONG value = enabled;
    if (value < 0) {
        const char *env = getenv ("DEADBEEF_WAVEOUT_TRACE");
        value = (env != NULL && env[0] != '\0' && strcmp (env, "0") != 0) ? 1 : 0;
        enabled = value;
    }
    return value;
}

#define trace(...) do { if (waveout_trace_enabled ()) { fprintf (stderr, __VA_ARGS__); fflush (stderr); } } while (0)

/* both found on the internet... */
//static const GUID  KSDATAFORMAT_SUBTYPE_PCM =        {0x00000001,0x0000,0x0010,{0x80,0x00,0x00,0xaa,0x00,0x38,0x9b,0x71}};
//static const GUID  KSDATAFORMAT_SUBTYPE_IEEE_FLOAT = {0x00000003,0x0000,0x0010,{0x80,0x00,0x00,0xaa,0x00,0x38,0x9b,0x71}};

static DB_output_t plugin;
DB_functions_t *deadbeef;

/* waveOut device number and description */
static unsigned int waveout_device;
static char setup_dev[MAXPNAMELEN + 1]="default";

static intptr_t waveout_tid; /* 0: no thread */
static volatile int wave_terminate;
static volatile ddb_playback_state_t state;
/* number of blocks queued in the driver; changed by the callback thread, so only through Interlocked* */
static volatile LONG audio_blocks_sent;
static int audio_block_write_index;
static int bytesread, bytes_per_block, avail_audio_buffers;
static WAVEFORMATEXTENSIBLE wave_format;
static HWAVEOUT device_handle;
static WAVEHDR waveout_headers[AUDIO_BUFFER_NO];
/* Protects device_handle and everything done to it (open/reset/close, header prepare/write).
   The driver callback never takes it: waveOutReset/waveOutClose wait for the callback thread, so taking it there
   would deadlock. */
static CRITICAL_SECTION waveoutCS;
static void *audio_data;

static volatile int audio_format_change_pending;
/* The device could not be opened with plugin.fmt: the error of waveOutOpen, else 0. The core sends a format only once,
   and only from within streamer_read, so the next play has to read without a device to get the format of its track. */
static volatile MMRESULT device_open_failed;

/* The format which the core asked for, when the device took only 16 bit stereo instead (else have_refused_fmt is 0).
   Another device may take it, but the core does not send it again before it reads: when the output is restarted (free,
   setformat, play) it hands back plugin.fmt first, which is the 16 bit stereo one. So play tries refused_fmt first. All
   under waveoutCS. */
static ddb_waveformat_t refused_fmt;
static int have_refused_fmt;
/* after free, until the next setformat or play: a setformat with plugin.fmt is the format handed back */
static int format_handed_back;
/* after stop, until the next play: the core has discarded its data, so plugin.fmt may change. In a restart while playing
   the core still has data converted to plugin.fmt. */
static int core_data_discarded;

#define DRAIN_TIMEOUT_MS 2000

static void
pwaveout_thread (void *context);

static int
pwaveout_stop (void);

/* waits until the driver has returned all queued blocks, gives up after DRAIN_TIMEOUT_MS */
static void
wait_blocks_returned (void)
{
    int waited = 0;
    while (audio_blocks_sent > 0 && waited < DRAIN_TIMEOUT_MS) {
        Sleep (5);
        waited += 5;
    }
    if (audio_blocks_sent > 0) {
        trace ("waveout: %ld blocks were not returned by the driver\n", (long)audio_blocks_sent);
    }
}

/* Reset, unprepare and close the device. Caller holds waveoutCS. */
static void
close_device_locked (void)
{
    int idx;
    if (device_handle == NULL) {
        return;
    }
    /* a paused device does not return its blocks */
    waveOutRestart (device_handle);
    waveOutReset (device_handle);
    wait_blocks_returned ();
    for (idx = 0; idx < AUDIO_BUFFER_NO; idx++) {
        if (waveout_headers[idx].dwFlags & WHDR_PREPARED) {
            waveOutUnprepareHeader (device_handle, &waveout_headers[idx], sizeof (WAVEHDR));
        }
        memset (&waveout_headers[idx], 0, sizeof (WAVEHDR));
    }
    waveOutClose (device_handle);
    device_handle = NULL;
    InterlockedExchange (&audio_blocks_sent, 0);
}

static void CALLBACK
waveOutProc (HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2);

static void
set_wave_format_locked (const ddb_waveformat_t *fmt);

/* waveOutOpen with wave_format. If the device does not take it, tries 16 bit stereo at the same sample rate, and on
   success makes that the format of the plugin: the core converts everything it delivers to plugin.fmt, except for the
   sample rate. On failure wave_format and plugin.fmt are unchanged. Caller holds waveoutCS, and the core has no data
   converted to the previous plugin.fmt (it sends a format only when it has none, and stop discards it). */
static MMRESULT
open_wave_format_locked (HWAVEOUT *handle, DWORD_PTR callback, DWORD flags)
{
    MMRESULT res = waveOutOpen (handle, waveout_device, (WAVEFORMATEX *)&wave_format, callback, 0, flags);
    if (res != WAVERR_BADFORMAT && res != MMSYSERR_INVALPARAM && res != MMSYSERR_NOTSUPPORTED) {
        return res;
    }
    if (plugin.fmt.bps == 16 && plugin.fmt.channels == 2) {
        return res;
    }
    if (plugin.fmt.flags & DDB_WAVEFORMAT_FLAG_IS_DOP) {
        /* DSD data in PCM samples: noise after any conversion */
        return res;
    }

    ddb_waveformat_t fmt = {
        .bps = 16,
        .channels = 2,
        .samplerate = plugin.fmt.samplerate,
        .channelmask = DDB_SPEAKER_FRONT_LEFT | DDB_SPEAKER_FRONT_RIGHT,
    };
    set_wave_format_locked (&fmt);
    if (waveOutOpen (handle, waveout_device, (WAVEFORMATEX *)&wave_format, callback, 0, flags) != MMSYSERR_NOERROR) {
        set_wave_format_locked (&plugin.fmt);
        return res;
    }
    trace ("waveout: %d bit, %d channels not supported at %d Hz (result=%d), using 16 bit stereo\n",
           plugin.fmt.bps, plugin.fmt.channels, plugin.fmt.samplerate, res);
    memcpy (&refused_fmt, &plugin.fmt, sizeof (ddb_waveformat_t));
    have_refused_fmt = 1;
    memcpy (&plugin.fmt, &fmt, sizeof (ddb_waveformat_t));
    return MMSYSERR_NOERROR;
}

/* Open the device for wave_format and compute the block size. Caller holds waveoutCS. */
static MMRESULT
open_device_locked (void)
{
    MMRESULT res = open_wave_format_locked (&device_handle, (DWORD_PTR)waveOutProc, CALLBACK_FUNCTION);
    if (res != MMSYSERR_NOERROR) {
        device_handle = NULL;
        return res;
    }
    device_open_failed = 0;
    /* a block must hold a whole number of frames, otherwise every block shifts the channels (44.1 kHz: 4410 bytes) */
    bytes_per_block = wave_format.Format.nAvgBytesPerSec * AUDIO_BUFFER_DURATION / 1000;
    bytes_per_block -= bytes_per_block % wave_format.Format.nBlockAlign;
    if (bytes_per_block <= 0) {
        bytes_per_block = wave_format.Format.nBlockAlign;
    }
    avail_audio_buffers = AUDIO_BUFFER_SIZE / bytes_per_block;
    if (avail_audio_buffers > AUDIO_BUFFER_NO) avail_audio_buffers = AUDIO_BUFFER_NO;
    audio_block_write_index = 0;
    InterlockedExchange (&audio_blocks_sent, 0);
    memset (waveout_headers, 0, sizeof (waveout_headers));
    return MMSYSERR_NOERROR;
}

/* Playback has ended because the device could not be opened. The core does not notice when an output stops by itself,
   and would show the track as playing until the next stop or play: ask for a stop. Call it without waveoutCS. */
static void
playback_failed (void)
{
    deadbeef->log ("waveout: the output device can't be opened with the format %d Hz, %d bit, %d channels (error %d), "
                   "playback stopped\n",
                   plugin.fmt.samplerate, plugin.fmt.bps, plugin.fmt.channels, (int)device_open_failed);
    deadbeef->sendmessage (DB_EV_STOP, 0, 0, 0);
}

static void
remove_blanks (char *buffer, int len)
{
    int idx;

    if (buffer != NULL && len > 0)
    {
        for (idx=0; idx<len; idx++)
        {
            if (buffer[idx] == CHARACTER_SPACE)
                buffer[idx] = CHARACTER_UNDERSCORE;
        }
    }
}

/* Config name of a device: its name with blanks replaced. Reads at most MAXPNAMELEN bytes of src and stops at the
   terminator (a short name must not be read past its end); dst always ends up terminated. */
static void
waveout_device_config_name (char dst[MAXPNAMELEN + 1], const char *src)
{
    int len = 0;
    while (len < MAXPNAMELEN && src[len] != '\0') {
        dst[len] = src[len];
        len++;
    }
    dst[len] = '\0';
    remove_blanks (dst, len);
}

int
pwaveout_init (void)
{
    trace("pwaveout_init\n");
    state = DDB_PLAYBACK_STATE_STOPPED;
    wave_terminate = 0;

    return 0;
}

static int
waveout_message (uint32_t id, uintptr_t ctx, uint32_t p1, uint32_t p2)
{
    int num_devices, idx;
    WAVEOUTCAPS woc;
    char my_dev[MAXPNAMELEN + 1];
    const char *current_dev;
    unsigned int new_wdevice;

    switch (id) {
        case DB_EV_CONFIGCHANGED:
        new_wdevice = waveout_device;
        /* the key the preferences write for the output plugin: "<plugin id>_soundcard" */
        current_dev = deadbeef->conf_get_str_fast ("waveout_soundcard", "default");
        if (current_dev == NULL)
        {
            current_dev = "default";
        }

        if (strcmp(current_dev, "default") == 0)
        {
            trace("waveout_message: default device WAVE_MAPPER\n");
            new_wdevice = WAVE_MAPPER;
        }
        else
        {
            num_devices = waveOutGetNumDevs();
            if (num_devices != 0)
            {
                for (idx=0; idx<num_devices; idx++)
                {
                    if (waveOutGetDevCaps(idx, &woc, sizeof(WAVEOUTCAPS)) == MMSYSERR_NOERROR)
                    {
                        waveout_device_config_name(my_dev, woc.szPname);
                        if (strcmp(my_dev, current_dev) == 0)
                        {
                            trace("waveout_message: device match %s\n",my_dev);
                            memcpy(setup_dev, my_dev, sizeof (setup_dev));
                            new_wdevice = idx;
                            break;
                        }
                    }
                }
            }
        }

        /* new device? */
        if (waveout_device != new_wdevice)
        {
            /* replace wave device */
            waveout_device = new_wdevice;
            /* re-init output plugin */
            trace ("waveout_message: config option changed, restarting\n");
            deadbeef->sendmessage (DB_EV_REINIT_SOUND, 0, 0, 0);
        }
        break;
#if 0
        case DB_EV_SONGSTARTED:
        if (/* notification balloon requested */)
        {
        }
        break;
#endif
    }
    return 0;
}

/* Fill wave_format from fmt. Caller holds waveoutCS. */
static void
set_wave_format_locked (const ddb_waveformat_t *fmt)
{
    wave_format.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
    wave_format.Format.nChannels = fmt->channels;
    wave_format.Format.nSamplesPerSec = fmt->samplerate;
    wave_format.Format.wBitsPerSample = fmt->bps;
    wave_format.Format.nBlockAlign = wave_format.Format.nChannels * wave_format.Format.wBitsPerSample / 8;
    wave_format.Format.nAvgBytesPerSec = wave_format.Format.nSamplesPerSec * wave_format.Format.nBlockAlign;
    wave_format.Format.cbSize = 22;
    wave_format.Samples.wValidBitsPerSample = wave_format.Format.wBitsPerSample;
    wave_format.SubFormat = (fmt->is_float)? KSDATAFORMAT_SUBTYPE_IEEE_FLOAT : KSDATAFORMAT_SUBTYPE_PCM;
    /* set channel mask */
    wave_format.dwChannelMask = 0;
    if (fmt->channelmask & DDB_SPEAKER_FRONT_LEFT)
        wave_format.dwChannelMask |= SPEAKER_FRONT_LEFT;
    if (fmt->channelmask & DDB_SPEAKER_FRONT_RIGHT)
        wave_format.dwChannelMask |= SPEAKER_FRONT_RIGHT;
    if (fmt->channelmask & DDB_SPEAKER_FRONT_CENTER)
        wave_format.dwChannelMask |= SPEAKER_FRONT_CENTER;
    if (fmt->channelmask & DDB_SPEAKER_LOW_FREQUENCY)
        wave_format.dwChannelMask |= SPEAKER_LOW_FREQUENCY;
    if (fmt->channelmask & DDB_SPEAKER_BACK_LEFT)
        wave_format.dwChannelMask |= SPEAKER_BACK_LEFT;
    if (fmt->channelmask & DDB_SPEAKER_BACK_RIGHT)
        wave_format.dwChannelMask |= SPEAKER_BACK_RIGHT;
    if (fmt->channelmask & DDB_SPEAKER_FRONT_LEFT_OF_CENTER)
        wave_format.dwChannelMask |= SPEAKER_FRONT_LEFT_OF_CENTER;
    if (fmt->channelmask & DDB_SPEAKER_FRONT_RIGHT_OF_CENTER)
        wave_format.dwChannelMask |= SPEAKER_FRONT_RIGHT_OF_CENTER;
    if (fmt->channelmask & DDB_SPEAKER_BACK_CENTER)
        wave_format.dwChannelMask |= SPEAKER_BACK_CENTER;
    if (fmt->channelmask & DDB_SPEAKER_SIDE_LEFT)
        wave_format.dwChannelMask |= SPEAKER_SIDE_LEFT;
    if (fmt->channelmask & DDB_SPEAKER_SIDE_RIGHT)
        wave_format.dwChannelMask |= SPEAKER_SIDE_RIGHT;
    if (fmt->channelmask & DDB_SPEAKER_TOP_CENTER)
        wave_format.dwChannelMask |= SPEAKER_TOP_CENTER;
    if (fmt->channelmask & DDB_SPEAKER_TOP_FRONT_LEFT)
        wave_format.dwChannelMask |= SPEAKER_TOP_FRONT_LEFT;
    if (fmt->channelmask & DDB_SPEAKER_TOP_FRONT_CENTER)
        wave_format.dwChannelMask |= SPEAKER_TOP_FRONT_CENTER;
    if (fmt->channelmask & DDB_SPEAKER_TOP_FRONT_RIGHT)
        wave_format.dwChannelMask |= SPEAKER_TOP_FRONT_RIGHT;
    if (fmt->channelmask & DDB_SPEAKER_TOP_BACK_LEFT)
        wave_format.dwChannelMask |= SPEAKER_TOP_BACK_LEFT;
    if (fmt->channelmask & DDB_SPEAKER_TOP_BACK_CENTER)
        wave_format.dwChannelMask |= SPEAKER_TOP_BACK_CENTER;
    if (fmt->channelmask & DDB_SPEAKER_TOP_BACK_RIGHT)
        wave_format.dwChannelMask |= SPEAKER_TOP_BACK_RIGHT;
}

int
pwaveout_setformat (ddb_waveformat_t *fmt)
{
    int result = 0;
    MMRESULT openresult;

    trace("pwaveout_setformat\n");

    EnterCriticalSection (&waveoutCS);
    if (!format_handed_back || memcmp (&plugin.fmt, fmt, sizeof (ddb_waveformat_t))) {
        /* the core asks for a new format */
        have_refused_fmt = 0;
    }
    format_handed_back = 0;
    memcpy (&plugin.fmt, fmt, sizeof (ddb_waveformat_t));
    trace("pwaveout_setformat: new settings sr %d ch %d bps %d channelmask=%08X\n",plugin.fmt.samplerate,plugin.fmt.channels,plugin.fmt.bps,fmt->channelmask);

    set_wave_format_locked (&plugin.fmt);

    if (state == DDB_PLAYBACK_STATE_STOPPED && audio_blocks_sent == 0)
    {
        /* the device is closed while stopped, play will open it with this format */
        audio_format_change_pending = 0;
        openresult = open_wave_format_locked (NULL, 0, WAVE_FORMAT_QUERY);
        if (openresult != MMSYSERR_NOERROR)
        {
            trace("pwaveout_setformat: audio format not supported by the selected device (result=%d)\n",openresult);
            memset((void *)&wave_format, 0, sizeof(WAVEFORMATEXTENSIBLE));
            result = -1;
        }
        else
        {
            trace("pwaveout_setformat: new format supported\n");
        }
    }
    else
    {
        /* cannot query the audio device just now - promise we'll do this later */
        trace("pwaveout_setformat: audio format query deferred\n");
        audio_format_change_pending = 1;
    }
    LeaveCriticalSection (&waveoutCS);
    return result;
}

static int
pwaveout_free (void)
{
    trace("pwaveout_free\n");
    /* the thread is joined only once: a second free (stop at quit, then switching the output) must not join a
       thread that is gone */
    if (waveout_tid) {
        wave_terminate = 1;
        trace("pwaveout_free: waiting for thread join...\n");
        deadbeef->thread_join(waveout_tid);
        trace("pwaveout_free: thread join done\n");
        waveout_tid = 0;
        wave_terminate = 0;
    }
    /* the thread closes the device on exit; this covers a play that opened the device without a thread */
    EnterCriticalSection (&waveoutCS);
    close_device_locked ();
    audio_format_change_pending = 0;
    format_handed_back = 1;
    LeaveCriticalSection (&waveoutCS);
    state = DDB_PLAYBACK_STATE_STOPPED;
    return 0;
}

static void CALLBACK
waveOutProc (HWAVEOUT hwo, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2)
{
    if (uMsg == WOM_DONE)
    {
        /* DON'T call waveOutAnything or take waveoutCS here: it deadlocks with waveOutReset/waveOutClose. */
        InterlockedDecrement (&audio_blocks_sent);
    }
}

static int
pwaveout_play (void)
{
    int result = -1;
    MMRESULT openresult;

    trace("pwaveout_play\n");

    EnterCriticalSection (&waveoutCS);
    if (have_refused_fmt && core_data_discarded) {
        /* the device may be another one now; if it is not, this ends with 16 bit stereo again */
        have_refused_fmt = 0;
        memcpy (&plugin.fmt, &refused_fmt, sizeof (ddb_waveformat_t));
        set_wave_format_locked (&plugin.fmt);
    }
    core_data_discarded = 0;
    format_handed_back = 0;
    if (wave_format.Format.wFormatTag != WAVE_FORMAT_EXTENSIBLE) {
        /* The core plays without a setformat first: the format of the track comes from within streamer_read, so the
           device must be open and reading by then. Start with the current format of the plugin. */
        set_wave_format_locked (&plugin.fmt);
    }
    /* an open device from before (the previous play was not stopped) must not be leaked */
    close_device_locked ();
    audio_format_change_pending = 0;
    openresult = open_device_locked ();
    if (openresult == MMSYSERR_NOERROR)
    {
        result = 0;
        state = DDB_PLAYBACK_STATE_PLAYING;
        trace("pwaveout_play: go! (bytes_per_block=%d)\n",bytes_per_block);
    }
    else if (device_open_failed)
    {
        /* this format has failed before: the track may have another one, the thread finds out */
        result = 0;
        state = DDB_PLAYBACK_STATE_PLAYING;
        trace("pwaveout_play: no device for the last format, waiting for the format of the track\n");
    }
    else
    {
        device_open_failed = openresult;
    }
    LeaveCriticalSection (&waveoutCS);
    if (result != 0) {
        playback_failed ();
    }

    /* one feeding thread for the lifetime of the plugin instance (until free); stop leaves it idle */
    if (result == 0 && !waveout_tid) {
        wave_terminate = 0;
        waveout_tid = deadbeef->thread_start(pwaveout_thread, NULL);
    }
    return result;
}

static int
pwaveout_stop (void)
{
    trace("pwaveout_stop\n");

    /* inhibit pwaveout_thread from sending more audio blocks to the device */
    state = DDB_PLAYBACK_STATE_STOPPED;

    /* the thread submits blocks under the same lock, so after this nothing is queued any more */
    EnterCriticalSection (&waveoutCS);
    close_device_locked ();
    audio_format_change_pending = 0;
    core_data_discarded = 1;
    LeaveCriticalSection (&waveoutCS);

    deadbeef->streamer_reset(1);

    return 0;
}

static int
pwaveout_pause (void)
{
    trace("pwaveout_pause\n");
    if (state == DDB_PLAYBACK_STATE_STOPPED) {
        return -1;
    }

    if (state == DDB_PLAYBACK_STATE_PLAYING)
    {
        EnterCriticalSection (&waveoutCS);
        if (device_handle != NULL) {
            waveOutPause(device_handle);
        }
        state = DDB_PLAYBACK_STATE_PAUSED;
        LeaveCriticalSection (&waveoutCS);
    }
    return 0;
}

static int
pwaveout_unpause (void)
{
    trace("pwaveout_unpause\n");

    if (state == DDB_PLAYBACK_STATE_PAUSED)
    {
        EnterCriticalSection (&waveoutCS);
        if (device_handle != NULL) {
            waveOutRestart(device_handle);
        }
        state = DDB_PLAYBACK_STATE_PLAYING;
        LeaveCriticalSection (&waveoutCS);
    }
    return 0;
}


static void
pwaveout_thread (void *context)
{
    trace("pwaveout_thread started\n");

    while (!wave_terminate)
    {
        if (state == DDB_PLAYBACK_STATE_STOPPED) {
            Sleep (AUDIO_BUFFER_DURATION);
            continue;
        }

        if (audio_format_change_pending)
        {
            /* Let the queued blocks of the old format play out (a paused device is reset: it would never finish),
               feed nothing meanwhile, then reopen the device with the new format. */
            int failed = 0;
            EnterCriticalSection (&waveoutCS);
            if (state == DDB_PLAYBACK_STATE_PAUSED && device_handle != NULL) {
                waveOutReset (device_handle);
            }
            if (audio_blocks_sent <= 0 && audio_format_change_pending && state != DDB_PLAYBACK_STATE_STOPPED)
            {
                trace("pwaveout_thread: there is a format change pending\n");
                close_device_locked ();
                MMRESULT mmresult = open_device_locked ();
                audio_format_change_pending = 0;
                if (mmresult != MMSYSERR_NOERROR)
                {
                    /* cannot continue playback with this format */
                    trace("pwaveout_thread: audio format not supported by the selected device (result=%d)\n",mmresult);
                    memset((void *)&wave_format, 0, sizeof(WAVEFORMATEXTENSIBLE));
                    device_open_failed = mmresult;
                    state = DDB_PLAYBACK_STATE_STOPPED;
                    failed = 1;
                }
                else {
                    trace("pwaveout_thread: format change done (bytes_per_block=%d)\n",bytes_per_block);
                }
            }
            LeaveCriticalSection (&waveoutCS);
            if (failed) {
                playback_failed ();
            }
            Sleep (5);
            continue;
        }

        if (state == DDB_PLAYBACK_STATE_PLAYING && device_handle == NULL && device_open_failed) {
            /* Playing without a device, see device_open_failed. A track with another format makes streamer_read call
               setformat and return no data. Data means that the format is still the one the device does not take, not
               even as 16 bit stereo: another sample rate is not possible, because the core does not convert it. */
            char frames[4096];
            int size = sizeof (frames);
            size -= size % (plugin.fmt.channels * plugin.fmt.bps / 8);
            if (deadbeef->streamer_ok_to_read (size) && deadbeef->streamer_read (frames, size) > 0) {
                int failed = 0;
                EnterCriticalSection (&waveoutCS);
                if (state == DDB_PLAYBACK_STATE_PLAYING && device_handle == NULL && !audio_format_change_pending) {
                    trace("pwaveout_thread: the track has the format which could not be opened\n");
                    state = DDB_PLAYBACK_STATE_STOPPED;
                    failed = 1;
                }
                LeaveCriticalSection (&waveoutCS);
                if (failed) {
                    playback_failed ();
                }
            }
            Sleep (5);
            continue;
        }

        if (state != DDB_PLAYBACK_STATE_PLAYING || device_handle == NULL) {
            Sleep (AUDIO_BUFFER_DURATION);
            continue;
        }

        /* The next block to fill must be completely returned by the driver, else we would overwrite audio that is
           still queued (or about to be played). The driver returns blocks in order, so this is the oldest one. */
        WAVEHDR *hdr = &waveout_headers[audio_block_write_index];
        if ((hdr->dwFlags & WHDR_PREPARED) && !(hdr->dwFlags & WHDR_DONE)) {
            Sleep (5);
            continue;
        }

        /* 'consuming' audio data */
        if (!deadbeef->streamer_ok_to_read(bytes_per_block)) {
            Sleep (5);
            continue;
        }

        char *block = (char *)audio_data + (size_t)audio_block_write_index * bytes_per_block;
        bytesread = deadbeef->streamer_read(block, bytes_per_block);
        /* only whole frames */
        bytesread -= bytesread % wave_format.Format.nBlockAlign;
        if (bytesread <= 0) {
            Sleep (AUDIO_BUFFER_DURATION);
            continue;
        }

        EnterCriticalSection (&waveoutCS);
        /* stop/free/format change may have happened while reading: the data is dropped then */
        if (device_handle != NULL && state != DDB_PLAYBACK_STATE_STOPPED && !audio_format_change_pending)
        {
            /* I cannot "unprepare" into the callback, so this is the place to do it */
            if (hdr->dwFlags & WHDR_PREPARED) {
                waveOutUnprepareHeader (device_handle, hdr, sizeof (WAVEHDR));
            }
            memset (hdr, 0, sizeof (WAVEHDR));
            hdr->dwBufferLength = bytesread;
            hdr->lpData = block;

            if (waveOutPrepareHeader (device_handle, hdr, sizeof (WAVEHDR)) == MMSYSERR_NOERROR)
            {
                /* count before the write: the callback may run before waveOutWrite returns */
                InterlockedIncrement (&audio_blocks_sent);
                if (waveOutWrite (device_handle, hdr, sizeof (WAVEHDR)) == MMSYSERR_NOERROR) {
                    audio_block_write_index = (audio_block_write_index+1) % avail_audio_buffers;
                }
                else {
                    /* never queued, so no callback will come: do not wait for it forever */
                    InterlockedDecrement (&audio_blocks_sent);
                    waveOutUnprepareHeader (device_handle, hdr, sizeof (WAVEHDR));
                    memset (hdr, 0, sizeof (WAVEHDR));
                }
            }
        }
        LeaveCriticalSection (&waveoutCS);
    }

    /* closing operations */
    trace("pwave terminating\n");
    EnterCriticalSection (&waveoutCS);
    close_device_locked ();
    LeaveCriticalSection (&waveoutCS);

    trace("pwaveout_thread terminating\n");
}

ddb_playback_state_t
pwaveout_get_state (void) {
    //trace("pwaveout_get_state\n"); /* this routine is called several times a second, so too much logging */
    return state;
}


/*
 * 'start' is the very first function called after loading
 */
static int
waveout_start (void) {
    int result = 0;

    trace("waveout_start\n");
    state = DDB_PLAYBACK_STATE_STOPPED;
    audio_blocks_sent = 0;
    audio_format_change_pending = 0;
    device_open_failed = 0;
    have_refused_fmt = 0;
    format_handed_back = 0;
    core_data_discarded = 0;
    device_handle = NULL;
    waveout_tid = 0;
    wave_terminate = 0;
    waveout_device = WAVE_MAPPER;
    /* before anything can fail: stop/free use it even after a failed start */
    InitializeCriticalSection(&waveoutCS);

    if (waveOutGetNumDevs() != 0)
    {
        /* let's allocate enough room for needed audio data */
        audio_data = malloc(AUDIO_BUFFER_SIZE);
        if (audio_data != NULL)
        {
            trace("waveout_start: setup successful\n");
        }
        else
            /* memory allocation failed - fatal */
            result = -1;
    }
    else
        /* no audio devices detected - communicate this failure */
        result = -1;

    return result;
}


static void
pwaveout_enumdevices (void (*callback)(const char *name, const char *desc, void *), void *userdata)
{
    int idx, num_devices;
    WAVEOUTCAPS woc;
    char desc[MAXPNAMELEN + 1];

    num_devices = waveOutGetNumDevs();
    if (num_devices != 0)
    {
        /* there is at least an audio output device */
        for (idx=0; idx<num_devices; idx++)
        {
            if (waveOutGetDevCaps(idx, &woc, sizeof(WAVEOUTCAPS)) == MMSYSERR_NOERROR)
            {
                /* clean the name in order to save it into config file */
                waveout_device_config_name(desc, woc.szPname);

                callback (desc, woc.szPname, userdata);
                trace("pwaveout_enumdevices: '%s %s'\n", desc, woc.szPname);
            }
            else
            {
                callback ("(no_description)", "(no description)", userdata);
                trace("pwaveout_enumdevices: '(no_description) (no description)'\n");
            }
        }
    }
}


/*
 * 'stop' is the very last function called before closing the output plugin
 * this is the best place for freeing resources
 */
static int
waveout_stop (void) {
    trace("waveout_stop\n");
    /* the thread uses audio_data and the critical section: make sure it is gone */
    pwaveout_free ();
    free(audio_data);
    audio_data = NULL;
    DeleteCriticalSection(&waveoutCS);
    return 0;
}

DB_plugin_t *
waveout_load (DB_functions_t *api) {
    trace("waveout_load\n");
    deadbeef = api;
    return DB_PLUGIN (&plugin);
}


// define plugin interface
static DB_output_t plugin = {
    .plugin.type = DB_PLUGIN_OUTPUT,
    .plugin.api_vmajor = 1,
    .plugin.api_vminor = 10, /* log */
    .plugin.version_major = 1,
    .plugin.version_minor = 0,
    .plugin.id = "waveout",
    .plugin.name = "WaveOut output plugin",
    .plugin.descr = "Output plugin for the WaveOut interface\non Windows(R) OSs.\nRequires Windows XP at least.",
    .plugin.copyright = 
    "WaveOut output plugin for DeaDBeeF Player\n"
    "Copyright (C) 2016-2017 Elio Blanca\n"
    "\n"
    "This software is provided 'as-is', without any express or implied\n"
    "warranty.  In no event will the authors be held liable for any damages\n"
    "arising from the use of this software.\n"
    "\n"
    "Permission is granted to anyone to use this software for any purpose,\n"
    "including commercial applications, and to alter it and redistribute it\n"
    "freely, subject to the following restrictions:\n"
    "\n"
    "1. The origin of this software must not be misrepresented; you must not\n"
    "   claim that you wrote the original software. If you use this software\n"
    "   in a product, an acknowledgement in the product documentation would be\n"
    "   appreciated but is not required.\n"
    "\n"
    "2. Altered source versions must be plainly marked as such, and must not be\n"
    "   misrepresented as being the original software.\n"
    "\n"
    "3. This notice may not be removed or altered from any source distribution.\n",
    .plugin.website = "https://github.com/eblanca/deadbeef-0.7.2",
    .plugin.command = NULL,
    .plugin.start = waveout_start,
    .plugin.stop = waveout_stop,
    .plugin.connect = NULL,
    .plugin.disconnect = NULL,
    .plugin.exec_cmdline = NULL,
    .plugin.get_actions = NULL,
    .plugin.message = waveout_message,
    .plugin.configdialog = NULL,
    .init = pwaveout_init,
    .free = pwaveout_free,
    .setformat = pwaveout_setformat,
    .play = pwaveout_play,
    .stop = pwaveout_stop,
    .pause = pwaveout_pause,
    .unpause = pwaveout_unpause,
    .state = pwaveout_get_state,
    .enum_soundcards = pwaveout_enumdevices,
    .fmt = {.samplerate = 44100, .channels = 2, .bps = 16, .channelmask = DDB_SPEAKER_FRONT_LEFT | DDB_SPEAKER_FRONT_RIGHT},
    /* waveOut API has the waveOutGetVolume and waveOutSetVolume interfaces: fix this? */
    .has_volume = 0
};
#endif /* __MINGW32__ */

