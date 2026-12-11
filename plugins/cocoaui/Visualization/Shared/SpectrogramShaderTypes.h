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

#ifndef SpectrogramShaderTypes_h
#define SpectrogramShaderTypes_h

#include <simd/simd.h>

// Must be equal to DDB_SPECTROGRAM_MAX_LABEL_FREQS
#define SPECTROGRAM_MAX_GRID_LINES 20

// Number of colors in the palette texture
#define SPECTROGRAM_PALETTE_SIZE 256

// Texture indexes of the fragment shader
typedef enum SpectrogramTextureIndex
{
    SpectrogramTextureIndexHistory = 0,
    SpectrogramTextureIndexPalette = 1,
} SpectrogramTextureIndex;

struct SpectrogramFragParams
{
    vector_float4 backgroundColor;
    vector_float4 lineColor;

    // viewport size in pixels
    vector_uint2 size;

    // width of the history texture, in columns
    unsigned int historyWidth;

    // index of the history texture column, which is going to be written next, i.e. the oldest column
    unsigned int writeColumn;

    float backingScaleFactor;

    // frequency grid line positions in pixels, measured from the bottom of the view
    int gridLineCount;
    float gridLineY[SPECTROGRAM_MAX_GRID_LINES];
};

#endif /* SpectrogramShaderTypes_h */
