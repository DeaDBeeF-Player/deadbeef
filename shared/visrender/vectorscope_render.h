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

#ifndef vectorscope_render_h
#define vectorscope_render_h

#include "../vectorscope/vectorscope.h"
#include "visrender.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t background_color;
    uint32_t trace_color;

    /// Width of the trace, pixels of the persistence image
    float line_width;

    /// Opacity of the trace, 0..1
    float opacity;

    /// How much of the previous image is replaced with the background, 0..1: 1 means no persistence
    float fade;

    /// Number of the rendered frame, incremented by the caller every time: see ddb_vis_fade
    uint32_t fade_step;
} ddb_vectorscope_render_params_t;

/// Fade the persistence image, and draw the trace over it. The image is the square plot area: it keeps its contents
/// between the calls, and must be filled with the background color before the first one.
void
ddb_vectorscope_render_trace (
    const ddb_vis_surface_t *image,
    const ddb_vectorscope_draw_data_t *draw_data,
    const ddb_vectorscope_render_params_t *params,
    ddb_vis_mask_t *mask);

/// Draw the axes, the diagonals, the circle and the frame over the square plot area with the center at @c cx, @c cy,
/// and the side of @c half * 2. The horizontal axis is below @c cy, and the vertical one is to the right of @c cx.
/// Must not be drawn into the persistence image.
void
ddb_vectorscope_render_graticule (
    const ddb_vis_surface_t *surface,
    float cx,
    float cy,
    float half,
    float line_width,
    ddb_vis_mask_t *mask);

#ifdef __cplusplus
}
#endif

#endif /* vectorscope_render_h */
