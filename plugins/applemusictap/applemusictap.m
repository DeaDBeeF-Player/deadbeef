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

// Captures the audio of the Apple Music app using a Core Audio process tap, for visualization.

#import <Foundation/Foundation.h>
#import <CoreAudio/CoreAudio.h>
#import <CoreAudio/AudioHardwareTapping.h>
#import <CoreAudio/CATapDescription.h>
#include <pthread.h>
#include <time.h>
#include <deadbeef/deadbeef.h>
#import "nowplaying.h"

#define MUSIC_BUNDLE_ID @"com.apple.Music"
#define FRAME_SIZE 8 // stereo float32
#define RING_SIZE (48000 * FRAME_SIZE / 2) // 0.5 sec at 48KHz
// must cover the longest output latency which the streamer compensates (3 sec), plus the visualization window
#define HISTORY_SECONDS 4

static DB_functions_t *deadbeef;
static ddb_decoder2_t plugin;

typedef struct {
    DB_fileinfo_t info;

    AudioObjectID process;
    AudioObjectID tap;
    AudioObjectID device;
    AudioDeviceIOProcID ioproc;
    uint64_t last_check_time;

    pthread_mutex_t mutex;
    pthread_cond_t cond;

    // data which has not been consumed by `read` yet
    char ring[RING_SIZE];
    size_t ring_pos;
    size_t ring_fill;

    // the most recently captured data, for visualization, sized for the tap sample rate
    char *history;
    size_t history_size;
    size_t history_pos;
    uint64_t last_capture_time;

    DB_playItem_t *item; // the item which shows the current track information
} tap_info_t;

static AudioObjectID
tap_find_music_process (void) {
    AudioObjectPropertyAddress addr = {
        kAudioHardwarePropertyProcessObjectList,
        kAudioObjectPropertyScopeGlobal,
        kAudioObjectPropertyElementMain
    };
    UInt32 size = 0;
    if (AudioObjectGetPropertyDataSize (kAudioObjectSystemObject, &addr, 0, NULL, &size) || !size) {
        return kAudioObjectUnknown;
    }
    AudioObjectID *processes = malloc (size);
    if (AudioObjectGetPropertyData (kAudioObjectSystemObject, &addr, 0, NULL, &size, processes)) {
        free (processes);
        return kAudioObjectUnknown;
    }

    AudioObjectID result = kAudioObjectUnknown;
    addr.mSelector = kAudioProcessPropertyBundleID;
    for (UInt32 i = 0; i < size / sizeof (AudioObjectID) && result == kAudioObjectUnknown; i++) {
        CFStringRef bundle_id = NULL;
        UInt32 data_size = sizeof (bundle_id);
        if (AudioObjectGetPropertyData (processes[i], &addr, 0, NULL, &data_size, &bundle_id) || !bundle_id) {
            continue;
        }
        if ([(__bridge_transfer NSString *)bundle_id isEqualToString:MUSIC_BUNDLE_ID]) {
            result = processes[i];
        }
    }
    free (processes);
    return result;
}

// Writes to a circular buffer at `pos`, the size must not exceed the buffer size.
static void
tap_buffer_write (char *buffer, size_t buffer_size, size_t pos, const char *data, size_t size) {
    size_t head = MIN (size, buffer_size - pos);
    memcpy (buffer + pos, data, head);
    memcpy (buffer, data + head, size - head);
}

// Reads from a circular buffer at `pos`, the size must not exceed the buffer size.
static void
tap_buffer_read (const char *buffer, size_t buffer_size, size_t pos, char *data, size_t size) {
    size_t head = MIN (size, buffer_size - pos);
    memcpy (data, buffer + pos, head);
    memcpy (data + head, buffer, size - head);
}

static OSStatus
tap_io_proc (
    AudioObjectID device,
    const AudioTimeStamp *now,
    const AudioBufferList *input,
    const AudioTimeStamp *input_time,
    AudioBufferList *output,
    const AudioTimeStamp *output_time,
    void *ctx) {
    tap_info_t *info = ctx;
    if (!input || !input->mNumberBuffers) {
        return noErr;
    }
    const char *data = input->mBuffers[0].mData;
    size_t size = input->mBuffers[0].mDataByteSize;
    if (size > RING_SIZE) {
        data += size - RING_SIZE;
        size = RING_SIZE;
    }

    pthread_mutex_lock (&info->mutex);
    // drop the oldest data if the reader fell behind
    if (info->ring_fill + size > RING_SIZE) {
        size_t drop = info->ring_fill + size - RING_SIZE;
        info->ring_pos = (info->ring_pos + drop) % RING_SIZE;
        info->ring_fill -= drop;
    }
    tap_buffer_write (info->ring, RING_SIZE, (info->ring_pos + info->ring_fill) % RING_SIZE, data, size);
    info->ring_fill += size;

    tap_buffer_write (info->history, info->history_size, info->history_pos, data, size);
    info->history_pos = (info->history_pos + size) % info->history_size;
    info->last_capture_time = clock_gettime_nsec_np (CLOCK_MONOTONIC);

    pthread_cond_signal (&info->cond);
    pthread_mutex_unlock (&info->mutex);

    return noErr;
}

static void
tap_detach (tap_info_t *info) {
    if (@available(macOS 14.2, *)) {
        if (info->ioproc) {
            AudioDeviceStop (info->device, info->ioproc);
            AudioDeviceDestroyIOProcID (info->device, info->ioproc);
            info->ioproc = NULL;
        }
        if (info->device != kAudioObjectUnknown) {
            AudioHardwareDestroyAggregateDevice (info->device);
            info->device = kAudioObjectUnknown;
        }
        if (info->tap != kAudioObjectUnknown) {
            AudioHardwareDestroyProcessTap (info->tap);
            info->tap = kAudioObjectUnknown;
        }
    }
    info->process = kAudioObjectUnknown;
}

// Must not be called while capturing.
static int
tap_alloc_history (tap_info_t *info, int samplerate) {
    size_t size = (size_t)samplerate * FRAME_SIZE * HISTORY_SECONDS;
    char *history = calloc (1, size);
    if (history == NULL) {
        return -1;
    }

    pthread_mutex_lock (&info->mutex);
    char *prev = info->history;
    info->history = history;
    info->history_size = size;
    info->history_pos = 0;
    pthread_mutex_unlock (&info->mutex);

    free (prev);
    return 0;
}

static int
tap_attach (tap_info_t *info, AudioObjectID process) {
    if (@available(macOS 14.2, *)) {
        CATapDescription *description = [[CATapDescription alloc] initStereoMixdownOfProcesses:@[ @(process) ]];
        description.name = @"DeaDBeeF Apple Music Tap";
        description.privateTap = YES;
        description.muteBehavior = CATapUnmuted;

        OSStatus err = AudioHardwareCreateProcessTap (description, &info->tap);
        if (err) {
            deadbeef->log ("applemusictap: failed to create process tap, error %d\n", (int)err);
            info->tap = kAudioObjectUnknown;
            return -1;
        }

        AudioStreamBasicDescription format = { 0 };
        AudioObjectPropertyAddress addr = {
            kAudioTapPropertyFormat,
            kAudioObjectPropertyScopeGlobal,
            kAudioObjectPropertyElementMain
        };
        UInt32 size = sizeof (format);
        err = AudioObjectGetPropertyData (info->tap, &addr, 0, NULL, &size, &format);
        if (err || format.mFormatID != kAudioFormatLinearPCM || !(format.mFormatFlags & kAudioFormatFlagIsFloat)
            || (format.mFormatFlags & kAudioFormatFlagIsNonInterleaved) || format.mChannelsPerFrame != 2
            || format.mBitsPerChannel != 32) {
            deadbeef->log ("applemusictap: unsupported tap format, error %d\n", (int)err);
            tap_detach (info);
            return -1;
        }

        NSDictionary *aggregate = @{
            @kAudioAggregateDeviceNameKey: @"DeaDBeeF Apple Music Tap",
            @kAudioAggregateDeviceUIDKey: NSUUID.UUID.UUIDString,
            @kAudioAggregateDeviceIsPrivateKey: @YES,
            @kAudioAggregateDeviceTapListKey: @[
                @{
                    @kAudioSubTapUIDKey: description.UUID.UUIDString,
                    @kAudioSubTapDriftCompensationKey: @YES,
                },
            ],
        };
        err = AudioHardwareCreateAggregateDevice ((__bridge CFDictionaryRef)aggregate, &info->device);
        if (err) {
            deadbeef->log ("applemusictap: failed to create aggregate device, error %d\n", (int)err);
            info->device = kAudioObjectUnknown;
            tap_detach (info);
            return -1;
        }

        info->info.fmt.samplerate = (int)format.mSampleRate;
        if (tap_alloc_history (info, info->info.fmt.samplerate)) {
            tap_detach (info);
            return -1;
        }

        err = AudioDeviceCreateIOProcID (info->device, tap_io_proc, info, &info->ioproc);
        if (!err) {
            err = AudioDeviceStart (info->device, info->ioproc);
        }
        if (err) {
            deadbeef->log ("applemusictap: failed to start capture, error %d\n", (int)err);
            tap_detach (info);
            return -1;
        }
        info->process = process;
        return 0;
    }
    return -1;
}

// Attach when the Music app appears, and re-attach after it has been restarted.
static void
tap_update (tap_info_t *info) {
    uint64_t now = clock_gettime_nsec_np (CLOCK_MONOTONIC);
    if (info->last_check_time && now - info->last_check_time < NSEC_PER_SEC) {
        return;
    }
    info->last_check_time = now;

    @autoreleasepool {
        AudioObjectID process = tap_find_music_process ();
        if (process != info->process) {
            tap_detach (info);
            if (process != kAudioObjectUnknown) {
                tap_attach (info, process);
            }
        }
    }
}

static DB_fileinfo_t *
tap_open (uint32_t hints) {
    tap_info_t *info = calloc (1, sizeof (tap_info_t));
    pthread_mutex_init (&info->mutex, NULL);
    pthread_cond_init (&info->cond, NULL);
    return &info->info;
}

static int
tap_init (DB_fileinfo_t *_info, DB_playItem_t *it) {
    tap_info_t *info = (tap_info_t *)_info;

    if (@available(macOS 14.2, *)) {
        _info->plugin = &plugin.decoder;
        _info->fmt.bps = 32;
        _info->fmt.is_float = 1;
        _info->fmt.channels = 2;
        _info->fmt.channelmask = DDB_SPEAKER_FRONT_LEFT | DDB_SPEAKER_FRONT_RIGHT;
        _info->fmt.samplerate = 48000; // replaced with the tap sample rate on attach
        tap_update (info);
        info->item = it;
        [TapNowPlaying.sharedInstance followItem:it api:deadbeef];
        return 0;
    }
    deadbeef->log ("applemusictap: macOS 14.2 or newer is required\n");
    return -1;
}

static void
tap_free (DB_fileinfo_t *_info) {
    tap_info_t *info = (tap_info_t *)_info;
    if (info->item) {
        [TapNowPlaying.sharedInstance unfollowItem:info->item];
    }
    tap_detach (info);
    pthread_cond_destroy (&info->cond);
    pthread_mutex_destroy (&info->mutex);
    free (info->history);
    free (info);
}

// Always returns the full size, padded with silence: a short read would end the track.
static int
tap_read (DB_fileinfo_t *_info, char *bytes, int size) {
    tap_info_t *info = (tap_info_t *)_info;
    tap_update (info);

    // wait for the duration of the requested audio, plus some headroom
    uint64_t wait_ns = (uint64_t)size * NSEC_PER_SEC / (_info->fmt.samplerate * FRAME_SIZE) + 30 * NSEC_PER_MSEC;
    uint64_t deadline = clock_gettime_nsec_np (CLOCK_MONOTONIC) + wait_ns;

    pthread_mutex_lock (&info->mutex);
    while (info->ring_fill < (size_t)size) {
        uint64_t now = clock_gettime_nsec_np (CLOCK_MONOTONIC);
        if (now >= deadline) {
            break;
        }
        struct timespec timeout = {
            .tv_sec = (deadline - now) / NSEC_PER_SEC,
            .tv_nsec = (deadline - now) % NSEC_PER_SEC,
        };
        pthread_cond_timedwait_relative_np (&info->cond, &info->mutex, &timeout);
    }

    size_t n = MIN ((size_t)size, info->ring_fill);
    tap_buffer_read (info->ring, RING_SIZE, info->ring_pos, bytes, n);
    info->ring_pos = (info->ring_pos + n) % RING_SIZE;
    info->ring_fill -= n;
    pthread_mutex_unlock (&info->mutex);

    memset (bytes + n, 0, size - n);

    _info->readpos += (float)size / (_info->fmt.samplerate * FRAME_SIZE);
    return size;
}

static void
tap_read_visualization (DB_fileinfo_t *_info, char *buffer, int size, int delay_frames) {
    tap_info_t *info = (tap_info_t *)_info;
    memset (buffer, 0, size);

    pthread_mutex_lock (&info->mutex);
    // nothing is being captured when Music is not playing, don't keep showing the last audio
    if (info->history != NULL
        && clock_gettime_nsec_np (CLOCK_MONOTONIC) - info->last_capture_time < 200 * NSEC_PER_MSEC) {
        size_t n = MIN ((size_t)size, info->history_size);
        size_t delay = MIN ((size_t)delay_frames * FRAME_SIZE, info->history_size - n);
        size_t pos = (info->history_pos + info->history_size - delay - n) % info->history_size;
        tap_buffer_read (info->history, info->history_size, pos, buffer, n);
    }
    pthread_mutex_unlock (&info->mutex);
}

static int
tap_seek (DB_fileinfo_t *_info, float seconds) {
    return -1;
}

static int
tap_seek_sample (DB_fileinfo_t *_info, int sample) {
    return -1;
}

static int
tap_seek_sample64 (DB_fileinfo_t *_info, int64_t sample) {
    return -1;
}

static const char *exts[] = { NULL };

static ddb_decoder2_t plugin = {
    .decoder.plugin.api_vmajor = DB_API_VERSION_MAJOR,
    .decoder.plugin.api_vminor = DB_API_VERSION_MINOR,
    .decoder.plugin.version_major = 1,
    .decoder.plugin.version_minor = 0,
    .decoder.plugin.type = DB_PLUGIN_DECODER,
    .decoder.plugin.flags = DDB_PLUGIN_FLAG_SILENT_OUTPUT | DDB_PLUGIN_FLAG_REPLAYGAIN
        | DDB_PLUGIN_FLAG_IMPLEMENTS_DECODER2,
    .decoder.plugin.id = "applemusictap",
    .decoder.plugin.name = "Apple Music audio tap",
    .decoder.plugin.descr = "Visualizes the audio played by the Apple Music app",
    .decoder.plugin.copyright = "Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors",
    .decoder.plugin.website = "https://deadbeef.sourceforge.io",
    .decoder.open = tap_open,
    .decoder.init = tap_init,
    .decoder.free = tap_free,
    .decoder.read = tap_read,
    .decoder.seek = tap_seek,
    .decoder.seek_sample = tap_seek_sample,
    .decoder.exts = exts,
    .seek_sample64 = tap_seek_sample64,
    .read_visualization = tap_read_visualization,
};

DB_plugin_t *
applemusictap_load (DB_functions_t *api) {
    deadbeef = api;
    return DB_PLUGIN (&plugin);
}
