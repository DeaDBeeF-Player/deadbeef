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

#include "alsaformat.h"

int
alsa_sample_formats_to_try (int bps, int is_float, int is_dop, alsa_sample_format_t formats[ALSA_MAX_SAMPLE_FORMATS]) {
    // from the lowest to the highest number of bits
    static const alsa_sample_format_t all[ALSA_MAX_SAMPLE_FORMATS] = {
        { 8, 0 }, { 16, 0 }, { 24, 0 }, { 32, 0 }, { 32, 1 },
    };
    int count = 0;

    for (int i = 0; i < ALSA_MAX_SAMPLE_FORMATS; i++) {
        if (all[i].bps == bps && all[i].is_float == !!is_float) {
            formats[count++] = all[i];
        }
    }
    for (int i = 0; i < ALSA_MAX_SAMPLE_FORMATS; i++) {
        if (all[i].bps == bps && all[i].is_float != !!is_float && !is_dop) {
            formats[count++] = all[i];
        }
    }
    for (int i = 0; i < ALSA_MAX_SAMPLE_FORMATS; i++) {
        if (all[i].bps > bps && !(is_dop && (all[i].bps < 24 || all[i].is_float))) {
            formats[count++] = all[i];
        }
    }
    for (int i = ALSA_MAX_SAMPLE_FORMATS - 1; i >= 0; i--) {
        if (all[i].bps < bps && !(is_dop && all[i].bps < 24)) {
            formats[count++] = all[i];
        }
    }
    return count;
}
