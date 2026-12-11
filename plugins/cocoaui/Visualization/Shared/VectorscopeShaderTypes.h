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

#ifndef VectorscopeShaderTypes_h
#define VectorscopeShaderTypes_h

#include <simd/simd.h>

// Buffer indexes of the vertex and fragment shaders
typedef enum VectorscopeBufferIndex
{
    VectorscopeBufferIndexPoints = 0,
    VectorscopeBufferIndexParams = 1,
} VectorscopeBufferIndex;

// Texture indexes of the present fragment shader
typedef enum VectorscopeTextureIndex
{
    VectorscopeTextureIndexTrace = 0,
} VectorscopeTextureIndex;

/// Parameters of the fade and trace passes. All sizes are in pixels.
struct VectorscopeTraceParams
{
    vector_float4 color;

    /// Color which the persistence texture fades to, @c fade is used as its alpha
    vector_float4 backgroundColor;

    /// Texture size
    vector_uint2 size;

    /// Center of the plot, measured from the bottom left corner
    vector_float2 center;

    /// Half of the plot square side: the point at 1.0 is this far from the center
    float halfSize;

    /// Width of the trace
    float lineWidth;

    /// Opacity of the trace
    float intensity;

    /// How much of the previous frame is replaced with the background: 1 for no persistence, less for the afterglow
    float fade;
};

/// Parameters of the present pass
struct VectorscopePresentParams
{
    vector_float4 gridColor;
    vector_uint2 size;

    /// Center of the plot, measured from the bottom left corner
    vector_float2 center;
    float halfSize;
    float lineWidth;
    int showGraticule;
};

#endif /* VectorscopeShaderTypes_h */
