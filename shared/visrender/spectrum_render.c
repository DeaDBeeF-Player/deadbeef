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
#include "spectrum_render.h"

void
ddb_spectrum_render (
    const ddb_vis_surface_t *surface,
    const ddb_analyzer_draw_data_t *draw_data,
    const ddb_spectrum_render_params_t *params,
    ddb_vis_mask_t *mask) {
    float scale = params->scale;
    float line = params->line_width;

    ddb_vis_fill (surface, params->background_color);

    for (int i = 0; i < params->grid_line_count; i++) {
        float y = params->grid_top + params->grid_height * i / params->grid_line_count;
        ddb_vis_hline_dashed (
            surface,
            params->plot_left,
            params->grid_right,
            y,
            line,
            line,
            line * 2,
            params->grid_color,
            params->grid_alpha);
    }

    int discrete = draw_data->mode == DDB_ANALYZER_MODE_FREQUENCIES;

    ddb_vis_mask_reset (mask, surface->width, surface->height);
    for (int i = 0; i < draw_data->bar_count; i++) {
        const ddb_analyzer_draw_bar_t *bar = &draw_data->bars[i];
        float x = params->plot_left + bar->xpos * scale;
        float width = draw_data->bar_width * scale;
        if (discrete) {
            x -= line / 2;
            width = line;
        }
        float height = bar->bar_height * scale;
        ddb_vis_mask_add_rect (mask, x, params->bar_bottom - height, width, height);
    }
    ddb_vis_mask_composite (mask, surface, params->bar_color, 1);

    ddb_vis_mask_reset (mask, surface->width, surface->height);
    for (int i = 0; i < draw_data->bar_count; i++) {
        const ddb_analyzer_draw_bar_t *bar = &draw_data->bars[i];
        ddb_vis_mask_add_rect (
            mask,
            params->plot_left + bar->xpos * scale,
            params->bar_bottom - bar->peak_ypos * scale - line,
            // the discrete frequencies have the width of 1 unit, which can be thinner than the bars
            fmaxf (draw_data->bar_width * scale, line),
            line);
    }
    ddb_vis_mask_composite (mask, surface, params->peak_color, 1);
}
