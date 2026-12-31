/*
    PulseAudio output plugin for DeaDBeeF Player
    Copyright (C) 2011 Jan D. Behrens <zykure@web.de>
    Copyright (C) 2010-2012 Oleksiy Yakovenko <waker@users.sourceforge.net>
    Copyright (C) 2010 Anton Novikov <tonn.post@gmail.com>

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#ifdef HAVE_CONFIG_H
#  include "../../config.h"
#endif

#include <pulse/simple.h>
#include <pulse/error.h>

#include <stdint.h>
#include <unistd.h>

#ifdef __linux__
    #include <sys/prctl.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <deadbeef/deadbeef.h>

#define trace(...) { deadbeef->log_detailed (&plugin.plugin, 0, __VA_ARGS__); }

static DB_output_t plugin;
DB_functions_t * deadbeef;

// serveraddr2 is a version bump, since the handling has changed, and "default"
// value has different meaning.
#define CONFSTR_PULSE_SERVERADDR "pulse.serveraddr2"
#define CONFSTR_PULSE_BUFFERSIZE "pulse.buffersize"
#define PULSE_DEFAULT_BUFFERSIZE 4096

// Lock order: the core calls play, stop, pause and setformat, sometimes with the lock of the streamer held, and they
// take this mutex. So the streamer (streamer_read, streamer_get_playpos, ...) must never be called with this mutex
// locked.
static uintptr_t mutex;
// The number of commands (play, stop, ...) which wait for the mutex. The thread keeps the mutex while it writes, that is
// nearly all the time, and would lock it again before a waiting command gets it. Atomic.
static int commands_waiting;

// The variables below are protected by the mutex.

// The current thread. pulse_terminate asks it to end; a play before it has done so lets it go on.
static intptr_t pulse_tid;
static int pulse_terminate;
// A thread which has another number than this one was taken over by _stop_and_unlock, which joins it.
static int thread_serial;
// The current thread calls the streamer, and may be waiting for the lock of the streamer: joining it could deadlock.
static int in_streamer;
// The number of _stop_and_unlock calls which wait for the end of in_streamer.
static int stop_waiting;
// Changes with every play and stop: what was read from the streamer before is outdated.
static unsigned session;

// How long a stop waits for a thread which is in the streamer. The wait is in vain if the caller holds the lock of the
// streamer. That is harmless: the stream is closed already, and the thread ends or goes on when it gets out.
#define STOP_WAIT_MS 100

static pa_simple *s;
static pa_sample_spec ss;
static int _setformat_requested;
static ddb_waveformat_t requested_fmt;
// The stream could not be opened with requested_fmt, or this was not tried yet. The core sends a format only once, and
// only from within streamer_read, so the next play has to read without a stream to get the format of its track.
static int format_failed;
static ddb_playback_state_t state = DDB_PLAYBACK_STATE_STOPPED;

static int buffer_size;

// The audio which the stream has got but may not have played yet, followed by the audio which was read but not written
// yet. A pause drops the buffer of the stream, whose length the server decides: after the pause it is written again from
// here.
static char *pending;
static size_t pending_allocated;
static size_t pending_size;
static size_t pending_written;
static ddb_waveformat_t pending_fmt;
// The position of the streamer after the last read. Another position later on means that there was a seek.
static float pending_playpos;
// The bytes of silence which were written after the pending audio, see _play_rest_locked.
static size_t silence_written;

// When the last track has been read to its end the core only waits for a number of reads without data, and then stops
// the output. The audio which is still in the stream has to be played before these reads.
typedef enum {
    END_NONE,      // a track is playing
    END_REACHED,   // the core has no track any more, but may still have some audio
    END_PLAYING,   // everything was read, the stream plays the rest
    END_PLAYED,
} end_state_t;

// The core may have up to 2 seconds of audio after the end. Read it in blocks of this length.
#define END_READ_MS 200

static void pulse_thread(void *context);

static void
_pending_clear_locked (void) {
    pending_size = 0;
    pending_written = 0;
    silence_written = 0;
}

// The number of bytes which the stream has got and which were not heard yet.
static size_t
_get_latency_bytes_locked (void) {
    if (!s) {
        return 0;
    }
    pa_usec_t latency = pa_simple_get_latency (s, NULL);
    if (latency == (pa_usec_t)-1) {
        return 0;
    }
    return pa_usec_to_bytes (latency, &ss);
}

// Forgets the audio which was heard.
static void
_pending_trim_locked (void) {
    size_t unheard = _get_latency_bytes_locked ();
    unheard = unheard > silence_written ? unheard - silence_written : 0;
    if (unheard >= pending_written) {
        return;
    }
    size_t heard = pending_written - unheard;
    pending_size -= heard;
    pending_written = unheard;
    memmove (pending, pending + heard, pending_size);
}

static void
_pending_append_locked (const char *data, size_t size, float playpos) {
    if (silence_written > 0) {
        // everything before the silence was heard
        _pending_clear_locked ();
    }
    if (pending_size + size > pending_allocated) {
        _pending_trim_locked ();
        // at least half of the buffer stays free, so that this doesn't happen at each read
        size_t needed = (pending_size + size) * 2;
        if (needed > pending_allocated) {
            char *p = realloc (pending, needed);
            if (!p) {
                return;
            }
            pending = p;
            pending_allocated = needed;
        }
    }
    memcpy (pending + pending_size, data, size);
    pending_size += size;
    pending_fmt = plugin.fmt;
    pending_playpos = playpos;
}

// The number of bytes for one write to the stream: whole frames.
static size_t
_get_write_size_locked (void) {
    size_t frame_size = pa_frame_size (&ss);
    size_t size = buffer_size - buffer_size % frame_size;
    return size > 0 ? size : frame_size;
}

static int
_pending_write_locked (void) {
    size_t size = pending_size - pending_written;
    size_t max_size = _get_write_size_locked ();
    if (size > max_size) {
        size = max_size;
    }
    const char *data = pending + pending_written;
    pending_written += size;
    return s ? pa_simple_write (s, data, size, NULL) : -1;
}

// Lets the stream play what it has got, by writing silence behind it, until as much silence was written as is still to be
// heard. Unlike pa_simple_drain this keeps the mutex only for a short time, so that a stop doesn't have to wait.
// Returns 1 if it has to be called again, 0 when everything was heard, or on error.
static int
_play_rest_locked (void) {
    size_t size = _get_write_size_locked ();
    char *silence = malloc (size);
    if (!s || !silence) {
        free (silence);
        return 0;
    }
    memset (silence, ss.format == PA_SAMPLE_U8 ? 0x80 : 0, size);
    int res = pa_simple_write (s, silence, size, NULL);
    free (silence);
    if (res < 0) {
        return 0;
    }
    silence_written += size;
    return _get_latency_bytes_locked () > silence_written;
}

// The last error of the stream, for the message of playback_failed
static int stream_error;

static int pulse_set_spec(ddb_waveformat_t *fmt)
{
    memcpy (&plugin.fmt, fmt, sizeof (ddb_waveformat_t));
    if (!plugin.fmt.channels) {
        // generic format
        plugin.fmt.bps = 16;
        plugin.fmt.is_float = 0;
        plugin.fmt.channels = 2;
        plugin.fmt.samplerate = 44100;
        plugin.fmt.channelmask = 3;
    }

    trace ("format %dbit %s %dch %dHz channelmask=%X\n", plugin.fmt.bps, plugin.fmt.is_float ? "float" : "int", plugin.fmt.channels, plugin.fmt.samplerate, plugin.fmt.channelmask);

    if (memcmp (&pending_fmt, &plugin.fmt, sizeof (ddb_waveformat_t))) {
        _pending_clear_locked ();
    }

    buffer_size = deadbeef->conf_get_int(CONFSTR_PULSE_BUFFERSIZE, PULSE_DEFAULT_BUFFERSIZE);
    if (buffer_size <= 0) {
        buffer_size = PULSE_DEFAULT_BUFFERSIZE;
    }

    ss.channels = plugin.fmt.channels;
    // Try to auto-configure the channel map, see <pulse/channelmap.h> for details
    pa_channel_map channel_map;
    pa_channel_map_init_extend(&channel_map, ss.channels, PA_CHANNEL_MAP_WAVEEX);
    trace ("pulse: channels: %d\n", ss.channels);

    // Read samplerate from config
    ss.rate = plugin.fmt.samplerate;
    trace ("pulse: samplerate: %d\n", ss.rate);

    switch (plugin.fmt.bps) {
    case 8:
        ss.format = PA_SAMPLE_U8;
        break;
    case 16:
        ss.format = PA_SAMPLE_S16LE;
        break;
    case 24:
        ss.format = PA_SAMPLE_S24LE;
        break;
    case 32:
        if (plugin.fmt.is_float) {
            ss.format = PA_SAMPLE_FLOAT32LE;
        }
        else {
            ss.format = PA_SAMPLE_S32LE;
        }
        break;
    default:
        stream_error = PA_ERR_NOTSUPPORTED;
        return -1;
    };

    if (s) {
        pa_simple_free(s);
    }

    pa_buffer_attr * attr = NULL;
    //attr->maxlength = Maximum length of the buffer.
    //attr->tlength = Playback only: target length of the buffer.
    //attr->prebuf = Playback only: pre-buffering.
    //attr->minreq = Playback only: minimum request.
    //attr->fragsize = Recording only: fragment size.

    // TODO: where list of all available devices? add this option to config too..
    char * dev = NULL;

    int error;

    // Read serveraddr from config
    char server[1000];

    // migrate from 0.7.x
    deadbeef->conf_lock ();
    int has_server2 = deadbeef->conf_get_str_fast (CONFSTR_PULSE_SERVERADDR, NULL) != NULL;
    deadbeef->conf_unlock ();

    if (!has_server2) {
        deadbeef->conf_get_str ("pulse.serveraddr", "", server, sizeof (server));
        // convert default
        if (!strcasecmp (server, "default")) {
            *server = 0;
        }
    }
    else {
        deadbeef->conf_get_str (CONFSTR_PULSE_SERVERADDR, "", server, sizeof (server));
    }

    for (;;) {
        s = pa_simple_new(*server ? server : NULL, "Deadbeef", PA_STREAM_PLAYBACK, dev, "Music", &ss, &channel_map, attr, &error);

        if (s != NULL || ss.rate <= 192000) {
            break;
        }

        // Older pulseaudio versions couldn't handle more than 192KHz,
        // so try to lower it down
        ss.rate = plugin.fmt.samplerate = 192000;
    }

    if (s == NULL)
    {
        const char *strerr = pa_strerror (error);
        fprintf (stderr, "pa_simple_new failed: %s\n", strerr);
        stream_error = error;
        return -1;
    }

    format_failed = 0;
    return 0;
}

static void
_command_lock (void) {
    __sync_fetch_and_add (&commands_waiting, 1);
    deadbeef->mutex_lock (mutex);
    __sync_fetch_and_sub (&commands_waiting, 1);
}

static int
_is_running_locked (void) {
    return pulse_tid && !pulse_terminate;
}

// Starts the thread, or lets the current one go on if it was asked to end but has not done so yet.
static void
_thread_start_locked (void) {
    pulse_terminate = 0;
    session++;
    if (!pulse_tid) {
        thread_serial++;
        pulse_tid = deadbeef->thread_start (pulse_thread, (void *)(intptr_t)thread_serial);
    }
}

static int
pulse_init(void) {
    trace ("pulse_init\n");
    deadbeef->mutex_lock (mutex);
    state = DDB_PLAYBACK_STATE_STOPPED;

    if (pending_size > 0 && _setformat_requested) {
        // paused before the end of the old track was heard: it comes first, the thread switches the format after it
        memcpy (&plugin.fmt, &pending_fmt, sizeof (ddb_waveformat_t));
    }
    else if (requested_fmt.samplerate != 0) {
        memcpy (&plugin.fmt, &requested_fmt, sizeof (ddb_waveformat_t));
        if (_setformat_requested) {
            // The stream is opened with this format right away. If that fails it counts as a format which has failed
            // before: it was sent for a track which was stopped before the thread got to it, and the next track may have
            // another one.
            _setformat_requested = 0;
            format_failed = 1;
        }
    }

    if (0 != pulse_set_spec(&plugin.fmt)) {
        deadbeef->mutex_unlock (mutex);
        return -1;
    }

    _thread_start_locked ();
    deadbeef->mutex_unlock (mutex);

    return 0;
}

static int
_setformat_apply (void) {
    _setformat_requested = 0;
    if (s && !memcmp (&requested_fmt, &plugin.fmt, sizeof (ddb_waveformat_t))) {
        return 0;
    }

    return pulse_set_spec(&requested_fmt);
}

static int
pulse_setformat (ddb_waveformat_t *fmt)
{
    deadbeef->mutex_lock(mutex);
    _setformat_requested = 1;
    memcpy (&requested_fmt, fmt, sizeof (ddb_waveformat_t));
    deadbeef->mutex_unlock(mutex);
    return 0;
}

// Closes the stream, which drops what it has not played yet, and ends the thread. Call it with the mutex locked, it
// returns with the mutex unlocked.
// new_state: stopped, or paused, which keeps the dropped audio for the unpause.
// max_wait_ms: how long to wait for a thread which is in the streamer, -1: until it gets out.
static void
_stop_and_unlock (ddb_playback_state_t new_state, int max_wait_ms) {
    state = new_state;
    session++;
    if (new_state == DDB_PLAYBACK_STATE_PAUSED) {
        _pending_trim_locked ();
        pending_written = 0;
        silence_written = 0;
    }
    else {
        _pending_clear_locked ();
    }
    if (s) {
        pa_simple_free (s);
        s = NULL;
    }

    intptr_t tid = 0;
    if (pulse_tid) {
        pulse_terminate = 1;
        stop_waiting++;
        // a play from another thread ends the wait: it resets pulse_terminate
        for (int ms = 0; pulse_tid && pulse_terminate && in_streamer && (max_wait_ms < 0 || ms < max_wait_ms); ms++) {
            deadbeef->mutex_unlock (mutex);
            usleep (1000);
            deadbeef->mutex_lock (mutex);
        }
        stop_waiting--;
        if (pulse_tid && pulse_terminate && !in_streamer) {
            // From here on the thread belongs to this call. It takes nothing but the mutex before it ends, so the join
            // is safe with any other lock held.
            tid = pulse_tid;
            pulse_tid = 0;
            pulse_terminate = 0;
            thread_serial++;
        }
    }
    deadbeef->mutex_unlock (mutex);

    if (tid) {
        deadbeef->thread_join (tid);
    }
}

// The core calls it without the lock of the streamer.
static int pulse_free(void)
{
    trace("pulse_free\n");
    _command_lock ();
    _stop_and_unlock (DDB_PLAYBACK_STATE_STOPPED, -1);
    return 0;
}

// Playback has ended because of the stream. The core does not notice when an output stops by itself, and would show the
// track as playing until the next stop or play: ask for a stop. Call it without the mutex.
static void
playback_failed (void) {
    deadbeef->mutex_lock (mutex);
    const int error = stream_error;
    const ddb_waveformat_t fmt = requested_fmt;
    deadbeef->mutex_unlock (mutex);
    // other errors say nothing about the format, for example a server which can't be reached
    if (error == PA_ERR_INVALID || error == PA_ERR_NOTSUPPORTED) {
        deadbeef->log ("pulse: the format %d Hz, %d bit, %d channels can't be played (%s), playback stopped\n", fmt.samplerate, fmt.bps, fmt.channels, pa_strerror (error));
    }
    else {
        deadbeef->log ("pulse: can't play to the server: %s, playback stopped\n", pa_strerror (error));
    }
    deadbeef->sendmessage (DB_EV_STOP, 0, 0, 0);
}

// Opens the stream and starts the thread. Call it with the mutex locked.
static int
_start_locked (void) {
    if (pulse_init () == 0) {
        return 0;
    }
    int failed_before = format_failed;
    format_failed = 1;
    if (!failed_before) {
        return -1;
    }
    // This format has failed before: the track may have another one, the thread finds out.
    // The streamer needs some valid format to read.
    plugin.fmt = (ddb_waveformat_t) {
        .bps = 16,
        .channels = 2,
        .samplerate = 44100,
        .channelmask = DDB_SPEAKER_FRONT_LEFT | DDB_SPEAKER_FRONT_RIGHT,
    };
    _thread_start_locked ();
    return 0;
}

static int pulse_play(void)
{
    trace ("pulse_play\n");
    _command_lock ();
    session++;
    _pending_clear_locked ();
    if (!_is_running_locked ())
    {
        if (_start_locked () < 0)
        {
            deadbeef->mutex_unlock (mutex);
            playback_failed ();
            return -1;
        }
    }

    if (s) {
        pa_simple_flush (s, NULL);
    }
    state = DDB_PLAYBACK_STATE_PLAYING;
    deadbeef->mutex_unlock (mutex);

    return 0;
}

static int pulse_stop(void)
{
    trace ("pulse_stop\n");
    _command_lock ();
    _stop_and_unlock (DDB_PLAYBACK_STATE_STOPPED, STOP_WAIT_MS);
    return 0;
}

static int pulse_pause(void)
{
    trace ("pulse_pause\n");
    _command_lock ();
    _stop_and_unlock (DDB_PLAYBACK_STATE_PAUSED, STOP_WAIT_MS);
    return 0;
}

static int pulse_unpause(void)
{
    trace ("pulse_unpause\n");
    float playpos = deadbeef->streamer_get_playpos ();
    _command_lock ();
    if (state == DDB_PLAYBACK_STATE_PAUSED)
    {
        if (playpos != pending_playpos) {
            _pending_clear_locked ();
        }
        if (_start_locked () < 0)
        {
            deadbeef->mutex_unlock (mutex);
            playback_failed ();
            return -1;
        }
        state = DDB_PLAYBACK_STATE_PLAYING;
    }

    deadbeef->mutex_unlock (mutex);

    return 0;
}

// Ends the calling pulse_thread because of a format which can't be played. Everything is released under one lock: the
// next play starts a new thread. Call it with the mutex locked.
static void
_thread_failed_locked (void) {
    format_failed = 1;
    state = DDB_PLAYBACK_STATE_STOPPED;
    if (s) {
        pa_simple_free (s);
        s = NULL;
    }
    deadbeef->thread_detach (pulse_tid);
    pulse_tid = 0;
}

static void pulse_thread(void *context)
{
#ifdef __linux__
    prctl(PR_SET_NAME, "deadbeef-pulse", 0, 0, 0, 0);
#endif

    trace ("pulse thread started \n");
    const int serial = (int)(intptr_t)context;
    char *buf = NULL;
    size_t buf_allocated = 0;
    end_state_t end = END_NONE;
    unsigned end_session = 0; // end belongs to this session
    for (;;)
    {
        while (__sync_fetch_and_add (&commands_waiting, 0) > 0) {
            usleep (1000);
        }
        deadbeef->mutex_lock (mutex);

        if (serial != thread_serial) {
            // taken over by _stop_and_unlock, which has closed the stream and joins this thread
            deadbeef->mutex_unlock (mutex);
            break;
        }

        if (pulse_terminate) {
            if (stop_waiting) {
                // it takes this thread over
                deadbeef->mutex_unlock (mutex);
                usleep (1000);
                continue;
            }
            // the stop has not waited any longer: nobody joins this thread
            deadbeef->thread_detach (pulse_tid);
            pulse_tid = 0;
            pulse_terminate = 0;
            deadbeef->mutex_unlock (mutex);
            break;
        }

        if (state != DDB_PLAYBACK_STATE_PLAYING)
        {
            deadbeef->mutex_unlock (mutex);
            usleep(10000);
            continue;
        }

        // setformat
        int res = 0;
        if (_setformat_requested && s && pending_size > 0
            && memcmp (&requested_fmt, &plugin.fmt, sizeof (ddb_waveformat_t))) {
            // The stream has to be opened anew, which drops what it has not played yet: the old track is played to its end
            // first, but not after a seek. The mutex is unlocked during the call of the streamer, see the lock order.
            unsigned rest_session = session;
            in_streamer = 1;
            deadbeef->mutex_unlock (mutex);
            float playpos = deadbeef->streamer_get_playpos ();
            deadbeef->mutex_lock (mutex);
            in_streamer = 0;
            if (session != rest_session) {
                deadbeef->mutex_unlock (mutex);
                continue;
            }
            if (playpos != pending_playpos) {
                _pending_clear_locked ();
            }
            else if (pending_written < pending_size) {
                res = _pending_write_locked ();
            }
            else if (!_play_rest_locked ()) {
                _pending_clear_locked ();
            }
            deadbeef->mutex_unlock (mutex);
            if (res < 0) {
                usleep (10000);
            }
            continue;
        }
        if (_setformat_requested) {
            res = _setformat_apply ();
        }
        if (res != 0) {
            _thread_failed_locked ();
            deadbeef->mutex_unlock(mutex);
            playback_failed ();
            break;
        }

        if (pending_written < pending_size) {
            res = _pending_write_locked ();
            deadbeef->mutex_unlock (mutex);
            if (res < 0) {
                usleep (10000);
            }
            continue;
        }

        if (end_session != session) {
            end_session = session;
            end = END_NONE;
        }

        if (end == END_PLAYING) {
            if (!_play_rest_locked ()) {
                end = END_PLAYED;
            }
            deadbeef->mutex_unlock (mutex);
            continue;
        }

        // the mutex is unlocked during the read, see the lock order
        size_t size = buffer_size;
        if (end != END_NONE) {
            size_t end_size = pa_usec_to_bytes (END_READ_MS * 1000, &ss);
            if (size < end_size) {
                size = end_size;
            }
        }
        unsigned read_session = session;
        in_streamer = 1;
        deadbeef->mutex_unlock(mutex);

        if (size > buf_allocated) {
            free (buf);
            buf = malloc (size);
            buf_allocated = buf ? size : 0;
        }

        int ok_to_read = buf && deadbeef->streamer_ok_to_read (-1);
        int bytesread = ok_to_read ? deadbeef->streamer_read(buf, (int)size) : 0;
        float playpos = deadbeef->streamer_get_playpos ();
        DB_playItem_t *track = deadbeef->streamer_get_playing_track_safe ();
        if (track) {
            deadbeef->pl_item_unref (track);
        }

        deadbeef->mutex_lock (mutex);
        in_streamer = 0;
        if (session != read_session) {
            // Stopped, or stopped and started again: the data is outdated. If it was a pause the data comes next.
            if (session == read_session + 1 && state == DDB_PLAYBACK_STATE_PAUSED && bytesread > 0 && !format_failed) {
                _pending_append_locked (buf, bytesread, playpos);
            }
            deadbeef->mutex_unlock (mutex);
            continue;
        }

        if (!track && ok_to_read && end == END_NONE) {
            end = END_REACHED;
        }

        if (bytesread > 0) {
            if (s) {
                _pending_append_locked (buf, bytesread, playpos);
            }
            else if (!_setformat_requested) {
                // Playing without a stream, see format_failed. A track with another format makes streamer_read call
                // setformat and return no data. Data means that the format is still the one which can't be played.
                _thread_failed_locked ();
                deadbeef->mutex_unlock(mutex);
                playback_failed ();
                break;
            }
        }
        else if (!s || !ok_to_read) {
            res = -1;
        }
        else if (end == END_REACHED && !_setformat_requested) {
            end = END_PLAYING;
        }
        else if (_setformat_requested) {
            pending_playpos = playpos;
        }
        deadbeef->mutex_unlock(mutex);

        if (res < 0)
        {
            usleep(10000);
        }
    }

    free (buf);
    trace ("pulse_thread finished\n");
}

static ddb_playback_state_t pulse_get_state(void)
{
    return state;
}

static int pulse_plugin_start(void)
{
    mutex = deadbeef->mutex_create();

    return 0;
}

static int pulse_plugin_stop(void)
{
    deadbeef->mutex_free(mutex);
    free (pending);
    pending = NULL;
    pending_allocated = 0;

    return 0;
}

DB_plugin_t * pulse_load(DB_functions_t *api)
{
    deadbeef = api;
    return DB_PLUGIN (&plugin);
}

#define STR_HELPER(x) #x
#define STR(x) STR_HELPER(x)

static const char settings_dlg[] =
    "property \"PulseAudio server (leave empty for default)\" entry " CONFSTR_PULSE_SERVERADDR " \"\";\n"
    "property \"Preferred buffer size\" entry " CONFSTR_PULSE_BUFFERSIZE " " STR(PULSE_DEFAULT_BUFFERSIZE) ";\n";

static DB_output_t plugin =
{
    DDB_PLUGIN_SET_API_VERSION
    .plugin.version_major = 0,
    .plugin.version_minor = 1,
    .plugin.type = DB_PLUGIN_OUTPUT,
//    .plugin.flags = DDB_PLUGIN_FLAG_LOGGING,
    .plugin.id = "pulseaudio",
    .plugin.name = "PulseAudio output plugin",
    .plugin.descr = "At the moment of this writing, PulseAudio seems to be very unstable in many (or most) GNU/Linux distributions.\nIf you experience problems - please try switching to ALSA or OSS output.\nIf that doesn't help - please uninstall PulseAudio from your system, and try ALSA or OSS again.\nThanks for understanding",
    .plugin.copyright =
        "PulseAudio output plugin for DeaDBeeF Player\n"
        "Copyright (C) 2011 Jan D. Behrens <zykure@web.de>\n"
        "Copyright (C) 2010-2012 Oleksiy Yakovenko <waker@users.sourceforge.net>\n"
        "Copyright (C) 2010 Anton Novikov <tonn.post@gmail.com>\n"
        "\n"
        "This program is free software; you can redistribute it and/or\n"
        "modify it under the terms of the GNU General Public License\n"
        "as published by the Free Software Foundation; either version 2\n"
        "of the License, or (at your option) any later version.\n"
        "\n"
        "This program is distributed in the hope that it will be useful,\n"
        "but WITHOUT ANY WARRANTY; without even the implied warranty of\n"
        "MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\n"
        "GNU General Public License for more details.\n"
        "\n"
        "You should have received a copy of the GNU General Public License\n"
        "along with this program; if not, write to the Free Software\n"
        "Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.\n",
    .plugin.website = "http://deadbeef.sf.net",
    .plugin.start = pulse_plugin_start,
    .plugin.stop = pulse_plugin_stop,
    .plugin.configdialog = settings_dlg,
    .init = pulse_init,
    .free = pulse_free,
    .setformat = pulse_setformat,
    .play = pulse_play,
    .stop = pulse_stop,
    .pause = pulse_pause,
    .unpause = pulse_unpause,
    .state = pulse_get_state,
};
