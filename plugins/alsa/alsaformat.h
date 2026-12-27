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

#ifndef alsaformat_h
#define alsaformat_h

#ifdef __cplusplus
extern "C" {
#endif

#define ALSA_MAX_SAMPLE_FORMATS 5

// Signed integers of 8, 16, 24 (in 3 bytes) or 32 bits, or 32 bit float
typedef struct {
    int bps;
    int is_float;
} alsa_sample_format_t;

/// Which sample formats to try with a device, in this order, for audio with the given format: the format itself, the
/// other one with the same number of bits, then those with more bits, which lose nothing, the lowest first, then those
/// with fewer bits, the highest first. DoP only survives in integers of at least 24 bits.
/// @return the number of formats
int
alsa_sample_formats_to_try (int bps, int is_float, int is_dop, alsa_sample_format_t formats[ALSA_MAX_SAMPLE_FORMATS]);

#ifdef __cplusplus
}
#endif

#endif /* alsaformat_h */
