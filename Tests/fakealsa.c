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

// The ALSA output plugin, with a library whose functions fail as the test wants

// The plugin isn't built with the warnings of the Xcode project
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wshorten-64-to-32"
#pragma clang diagnostic ignored "-Wstrict-prototypes"
#pragma clang diagnostic ignored "-Wunused-function"
// These names are also used in the player, which is in the same program
#define deadbeef alsa_deadbeef
// needs Tests/fakealsa in the include path, for <alsa/asoundlib.h>
#include "../plugins/alsa/alsa.c"
#pragma clang diagnostic pop
#include "fakeoutputerrors.h"

struct fake_snd_pcm {
    int unused;
};

static struct fake_snd_pcm fake_pcm;
static int fake_open_error;
static int fake_format_error;
static int fake_params_error;
static snd_pcm_format_t fake_format;
static unsigned fake_channels = 2;

void
fake_alsa_set_errors (int open_error, int format_error, int params_error) {
    fake_open_error = open_error;
    fake_format_error = format_error;
    fake_params_error = params_error;
}

DB_plugin_t *
fake_alsa_load (DB_functions_t *api) {
    return alsa_load (api);
}

const char *
snd_strerror (int err) {
    switch (err) {
    case -EBUSY:
        return "Device or resource busy";
    case -EINVAL:
        return "Invalid argument";
    default:
        return "Unknown error";
    }
}

const char *
snd_pcm_format_name (snd_pcm_format_t format) {
    return "fake";
}

int
snd_pcm_open (snd_pcm_t **pcm, const char *name, int stream, int mode) {
    *pcm = fake_open_error ? NULL : &fake_pcm;
    return fake_open_error;
}

int
snd_pcm_hw_params_set_format (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, snd_pcm_format_t format) {
    fake_format = format;
    return fake_format_error;
}

int
snd_pcm_hw_params (snd_pcm_t *pcm, snd_pcm_hw_params_t *params) {
    return fake_params_error;
}

int
snd_pcm_hw_params_get_format (const snd_pcm_hw_params_t *params, snd_pcm_format_t *format) {
    *format = fake_format;
    return 0;
}

int
snd_pcm_hw_params_get_channels (const snd_pcm_hw_params_t *params, unsigned *val) {
    *val = fake_channels;
    return 0;
}

int
snd_pcm_hw_params_get_channels_min (const snd_pcm_hw_params_t *params, unsigned *val) {
    *val = 1;
    return 0;
}

int
snd_pcm_hw_params_get_channels_max (const snd_pcm_hw_params_t *params, unsigned *val) {
    *val = 8;
    return 0;
}

int
snd_pcm_hw_params_malloc (snd_pcm_hw_params_t **params) {
    *params = NULL;
    return 0;
}

int
snd_pcm_sw_params_malloc (snd_pcm_sw_params_t **params) {
    *params = NULL;
    return 0;
}

int
snd_pcm_sw_params_get_avail_min (const snd_pcm_sw_params_t *params, snd_pcm_uframes_t *val) {
    *val = 1024;
    return 0;
}

void snd_pcm_hw_params_free (snd_pcm_hw_params_t *params) {}
void snd_pcm_sw_params_free (snd_pcm_sw_params_t *params) {}
int snd_pcm_close (snd_pcm_t *pcm) { return 0; }
int snd_pcm_prepare (snd_pcm_t *pcm) { return 0; }
int snd_pcm_start (snd_pcm_t *pcm) { return 0; }
int snd_pcm_drop (snd_pcm_t *pcm) { return 0; }
int snd_pcm_drain (snd_pcm_t *pcm) { return 0; }
int snd_pcm_nonblock (snd_pcm_t *pcm, int nonblock) { return 0; }
int snd_pcm_recover (snd_pcm_t *pcm, int err, int silent) { return err; }
snd_pcm_sframes_t snd_pcm_avail_update (snd_pcm_t *pcm) { return 0; }
snd_pcm_sframes_t snd_pcm_bytes_to_frames (snd_pcm_t *pcm, ssize_t bytes) { return bytes / 4; }
snd_pcm_sframes_t snd_pcm_writei (snd_pcm_t *pcm, const void *buffer, snd_pcm_uframes_t size) { return size; }
int snd_pcm_hw_params_any (snd_pcm_t *pcm, snd_pcm_hw_params_t *params) { return 0; }
int snd_pcm_hw_params_set_access (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, int access) { return 0; }
int snd_pcm_hw_params_set_rate (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, unsigned val, int dir) { return 0; }
int snd_pcm_hw_params_set_rate_near (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, unsigned *val, int *dir) { return 0; }
int snd_pcm_hw_params_set_rate_resample (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, unsigned val) { return 0; }
int snd_pcm_hw_params_set_channels (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, unsigned val) { return 0; }
int snd_pcm_hw_params_set_buffer_size_near (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, snd_pcm_uframes_t *val) { return 0; }
int snd_pcm_hw_params_set_period_size_near (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, snd_pcm_uframes_t *val, int *dir) { return 0; }
int snd_pcm_sw_params_current (snd_pcm_t *pcm, snd_pcm_sw_params_t *params) { return 0; }
int snd_pcm_sw_params (snd_pcm_t *pcm, snd_pcm_sw_params_t *params) { return 0; }
int snd_pcm_sw_params_set_start_threshold (snd_pcm_t *pcm, snd_pcm_sw_params_t *params, snd_pcm_uframes_t val) { return 0; }
int snd_pcm_sw_params_set_avail_min (snd_pcm_t *pcm, snd_pcm_sw_params_t *params, snd_pcm_uframes_t val) { return 0; }
int snd_device_name_hint (int card, const char *iface, void ***hints) { return -1; }
char *snd_device_name_get_hint (const void *hint, const char *id) { return NULL; }
int snd_device_name_free_hint (void **hints) { return 0; }
