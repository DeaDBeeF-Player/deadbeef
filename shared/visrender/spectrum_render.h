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

#ifndef spectrum_render_h
#define spectrum_render_h

#include "../analyzer/analyzer.h"
#include "visrender.h"

#ifdef __cplusplus
extern "C" {
#endif

/// Positions and sizes are in the pixels of the surface, unless noted
typedef struct {
    uint32_t background_color;
    uint32_t bar_color;
    uint32_t peak_color;
    uint32_t grid_color;
    float grid_alpha;

    /// Left edge of the bars and of the grid
    float plot_left;
    /// Right end of the grid lines
    float grid_right;
    /// The first of the horizontal grid lines, and the height which all of them divide evenly
    float grid_top;
    float grid_height;
    int grid_line_count;
    /// Where the bars of zero height are
    float bar_bottom;

    /// Multiplier from the units of the draw data to the pixels
    float scale;
    /// Thickness of the grid lines, the peaks, and the bars of the discrete frequencies mode
    float line_width;
} ddb_spectrum_render_params_t;

/// Draw the background, the grid, the bars and the peaks. @c mask is the working memory, reused between the calls.
void
ddb_spectrum_render (
    const ddb_vis_surface_t *surface,
    const ddb_analyzer_draw_data_t *draw_data,
    const ddb_spectrum_render_params_t *params,
    ddb_vis_mask_t *mask);

#ifdef __cplusplus
}
#endif

#endif /* spectrum_render_h */
