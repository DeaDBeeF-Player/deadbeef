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
    Stands in for the header of the ALSA library, which isn't needed to build the tests: only what the output plugin
    uses. The functions are in fakealsa.c.
*/

#ifndef FAKEALSA_ASOUNDLIB_H
#define FAKEALSA_ASOUNDLIB_H

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#ifndef ESTRPIPE
#define ESTRPIPE 86 // only Linux has it
#endif

typedef struct fake_snd_pcm snd_pcm_t;
typedef struct fake_snd_pcm_hw_params snd_pcm_hw_params_t;
typedef struct fake_snd_pcm_sw_params snd_pcm_sw_params_t;
typedef unsigned long snd_pcm_uframes_t;
typedef long snd_pcm_sframes_t;

typedef enum {
    SND_PCM_FORMAT_UNKNOWN = -1,
    SND_PCM_FORMAT_S8,
    SND_PCM_FORMAT_S16_LE,
    SND_PCM_FORMAT_S16_BE,
    SND_PCM_FORMAT_S24_3LE,
    SND_PCM_FORMAT_S24_3BE,
    SND_PCM_FORMAT_S32_LE,
    SND_PCM_FORMAT_S32_BE,
    SND_PCM_FORMAT_FLOAT_LE,
    SND_PCM_FORMAT_FLOAT_BE,
} snd_pcm_format_t;

#define SND_PCM_STREAM_PLAYBACK 0
#define SND_PCM_ACCESS_RW_INTERLEAVED 0

const char *snd_strerror (int err);
const char *snd_pcm_format_name (snd_pcm_format_t format);
int snd_pcm_open (snd_pcm_t **pcm, const char *name, int stream, int mode);
int snd_pcm_close (snd_pcm_t *pcm);
int snd_pcm_prepare (snd_pcm_t *pcm);
int snd_pcm_start (snd_pcm_t *pcm);
int snd_pcm_drop (snd_pcm_t *pcm);
int snd_pcm_drain (snd_pcm_t *pcm);
int snd_pcm_nonblock (snd_pcm_t *pcm, int nonblock);
int snd_pcm_recover (snd_pcm_t *pcm, int err, int silent);
snd_pcm_sframes_t snd_pcm_avail_update (snd_pcm_t *pcm);
snd_pcm_sframes_t snd_pcm_bytes_to_frames (snd_pcm_t *pcm, ssize_t bytes);
snd_pcm_sframes_t snd_pcm_writei (snd_pcm_t *pcm, const void *buffer, snd_pcm_uframes_t size);

int snd_pcm_hw_params_malloc (snd_pcm_hw_params_t **params);
void snd_pcm_hw_params_free (snd_pcm_hw_params_t *params);
int snd_pcm_hw_params_any (snd_pcm_t *pcm, snd_pcm_hw_params_t *params);
int snd_pcm_hw_params (snd_pcm_t *pcm, snd_pcm_hw_params_t *params);
int snd_pcm_hw_params_set_access (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, int access);
int snd_pcm_hw_params_set_format (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, snd_pcm_format_t format);
int snd_pcm_hw_params_get_format (const snd_pcm_hw_params_t *params, snd_pcm_format_t *format);
int snd_pcm_hw_params_set_rate (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, unsigned val, int dir);
int snd_pcm_hw_params_set_rate_near (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, unsigned *val, int *dir);
int snd_pcm_hw_params_set_rate_resample (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, unsigned val);
int snd_pcm_hw_params_set_channels (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, unsigned val);
int snd_pcm_hw_params_get_channels (const snd_pcm_hw_params_t *params, unsigned *val);
int snd_pcm_hw_params_get_channels_min (const snd_pcm_hw_params_t *params, unsigned *val);
int snd_pcm_hw_params_get_channels_max (const snd_pcm_hw_params_t *params, unsigned *val);
int snd_pcm_hw_params_set_buffer_size_near (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, snd_pcm_uframes_t *val);
int snd_pcm_hw_params_set_period_size_near (snd_pcm_t *pcm, snd_pcm_hw_params_t *params, snd_pcm_uframes_t *val, int *dir);

int snd_pcm_sw_params_malloc (snd_pcm_sw_params_t **params);
void snd_pcm_sw_params_free (snd_pcm_sw_params_t *params);
int snd_pcm_sw_params_current (snd_pcm_t *pcm, snd_pcm_sw_params_t *params);
int snd_pcm_sw_params (snd_pcm_t *pcm, snd_pcm_sw_params_t *params);
int snd_pcm_sw_params_set_start_threshold (snd_pcm_t *pcm, snd_pcm_sw_params_t *params, snd_pcm_uframes_t val);
int snd_pcm_sw_params_set_avail_min (snd_pcm_t *pcm, snd_pcm_sw_params_t *params, snd_pcm_uframes_t val);
int snd_pcm_sw_params_get_avail_min (const snd_pcm_sw_params_t *params, snd_pcm_uframes_t *val);

int snd_device_name_hint (int card, const char *iface, void ***hints);
char *snd_device_name_get_hint (const void *hint, const char *id);
int snd_device_name_free_hint (void **hints);

#endif
