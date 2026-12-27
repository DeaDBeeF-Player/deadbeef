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

// Takes the place of libfaad in the AAC plugin, which only asks it for the format of the audio. Nothing is decoded.

#include <stddef.h>
#include <stdint.h>
#include "../plugins/aac/aac_decoder_faad2.h"

static void
_close (aacDecoderHandle_t *dec) {
}

static int
_init (aacDecoderHandle_t *dec, uint8_t *buff, size_t buffSize, unsigned *samplerate, unsigned *channels) {
    *samplerate = 44100;
    *channels = 2;
    return 0;
}

static uint8_t *
_decode_frame (aacDecoderHandle_t *dec, aacDecoderFrameInfo_t *frameInfo, const uint8_t *buffer, size_t bufferSize) {
    return NULL;
}

aacDecoderHandle_t *
aacDecoderOpenFAAD2 (void) {
    static aacDecoderCallbacks_t callbacks = { _close, _init, _init, _decode_frame };
    static aacDecoderHandle_t handle = { &callbacks };
    return &handle;
}
