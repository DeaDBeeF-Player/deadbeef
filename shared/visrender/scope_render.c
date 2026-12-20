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

#include <math.h>
#include "scope_render.h"

/// Anti-aliased vertical line from @c y0 to @c y1, which are inside of the surface
static void
_draw_vline_aa (const ddb_vis_surface_t *surface, int x, float y0, float y1, uint32_t color, uint32_t background) {
    int last = (int)ceilf (y1);
    for (int y = (int)floorf (y0); y <= last; y++) {
        uint32_t final_color = color;

        float d = y0 - y;
        if (d > 0 && d < 1) {
            final_color = ddb_vis_blend (color, background, 1 - d);
        }
        else {
            d = y - y1;
            if (d > 0 && d < 1) {
                final_color = ddb_vis_blend (color, background, 1 - d);
            }
        }

        ddb_vis_row (surface, y)[x] = final_color;
    }
}

void
ddb_scope_render (
    const ddb_vis_surface_t *surface,
    const ddb_scope_draw_data_t *draw_data,
    uint32_t color,
    uint32_t background) {
    ddb_vis_fill (surface, background);

    if (draw_data->point_count == 0 || draw_data->points == NULL || surface->height <= 2) {
        return;
    }

    int width = draw_data->point_count < surface->width ? draw_data->point_count : surface->width;
    int channels = draw_data->mode == DDB_SCOPE_MONO ? 1 : draw_data->channels;
    float bottom = (float)(surface->height - 1);

    for (int c = 0; c < channels; c++) {
        const ddb_scope_point_t *minmax = draw_data->points + (size_t)c * draw_data->point_count;
        for (int x = 0; x < width; x++) {
            float ymin = fminf (bottom, fmaxf (0, minmax[x].ymin));
            float ymax = fminf (bottom, fmaxf (0, minmax[x].ymax));
            _draw_vline_aa (surface, x, ymin, ymax, color, background);
        }
    }
}
