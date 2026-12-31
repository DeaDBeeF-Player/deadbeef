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

// The PulseAudio output plugin, with a library which can't open a stream

// The plugin isn't built with the warnings of the Xcode project
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wshorten-64-to-32"
#pragma clang diagnostic ignored "-Wstrict-prototypes"
#pragma clang diagnostic ignored "-Wunused-function"
// These names are also used in the player, which is in the same program
#define deadbeef pulse_deadbeef
// needs Tests/fakepulse in the include path, for <pulse/simple.h>
#include "../plugins/pulse/pulse.c"
#pragma clang diagnostic pop
#include "fakeoutputerrors.h"

static int fake_error;

void
fake_pulse_set_error (int error) {
    fake_error = error;
}

DB_plugin_t *
fake_pulse_load (DB_functions_t *api) {
    return pulse_load (api);
}

const char *
pa_strerror (int error) {
    switch (error) {
    case PA_ERR_CONNECTIONREFUSED:
        return "Connection refused";
    case PA_ERR_NOTSUPPORTED:
        return "Not supported";
    default:
        return "Unknown error";
    }
}

pa_simple *
pa_simple_new (const char *server, const char *name, int dir, const char *dev, const char *stream_name,
    const pa_sample_spec *ss, const pa_channel_map *map, const pa_buffer_attr *attr, int *error) {
    *error = fake_error;
    return NULL;
}

pa_channel_map *pa_channel_map_init_extend (pa_channel_map *m, unsigned channels, int def) { return m; }
void pa_simple_free (pa_simple *s) {}
int pa_simple_write (pa_simple *s, const void *data, size_t bytes, int *error) { return 0; }
int pa_simple_drain (pa_simple *s, int *error) { return 0; }
int pa_simple_flush (pa_simple *s, int *error) { return 0; }
pa_usec_t pa_simple_get_latency (pa_simple *s, int *error) { return 0; }
size_t pa_frame_size (const pa_sample_spec *ss) { return 4; }
size_t pa_usec_to_bytes (pa_usec_t t, const pa_sample_spec *ss) { return 4096; }
