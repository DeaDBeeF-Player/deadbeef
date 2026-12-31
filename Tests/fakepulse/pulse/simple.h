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
    Stands in for the header of the PulseAudio library, which isn't needed to build the tests: only what the output plugin
    uses. The functions are in fakepulse.c.
*/

#ifndef FAKEPULSE_SIMPLE_H
#define FAKEPULSE_SIMPLE_H

#include <stddef.h>
#include <stdint.h>

typedef struct fake_pa_simple pa_simple;
typedef uint64_t pa_usec_t;

typedef enum {
    PA_SAMPLE_U8,
    PA_SAMPLE_S16LE,
    PA_SAMPLE_S24LE,
    PA_SAMPLE_S32LE,
    PA_SAMPLE_FLOAT32LE,
} pa_sample_format_t;

typedef struct {
    pa_sample_format_t format;
    uint32_t rate;
    uint8_t channels;
} pa_sample_spec;

typedef struct {
    uint8_t channels;
} pa_channel_map;

typedef struct {
    uint32_t maxlength;
} pa_buffer_attr;

#define PA_CHANNEL_MAP_WAVEEX 0
#define PA_STREAM_PLAYBACK 1

// the numbers of the library
#define PA_ERR_INVALID 3
#define PA_ERR_CONNECTIONREFUSED 6
#define PA_ERR_NOTSUPPORTED 19

pa_channel_map *pa_channel_map_init_extend (pa_channel_map *m, unsigned channels, int def);
pa_simple *pa_simple_new (const char *server, const char *name, int dir, const char *dev, const char *stream_name,
    const pa_sample_spec *ss, const pa_channel_map *map, const pa_buffer_attr *attr, int *error);
void pa_simple_free (pa_simple *s);
int pa_simple_write (pa_simple *s, const void *data, size_t bytes, int *error);
int pa_simple_drain (pa_simple *s, int *error);
int pa_simple_flush (pa_simple *s, int *error);
pa_usec_t pa_simple_get_latency (pa_simple *s, int *error);
size_t pa_frame_size (const pa_sample_spec *ss);
size_t pa_usec_to_bytes (pa_usec_t t, const pa_sample_spec *ss);

#endif
