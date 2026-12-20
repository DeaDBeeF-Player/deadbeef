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
#include "vectorscope_render.h"

#define GRATICULE_OPACITY 0.15f

void
ddb_vectorscope_render_trace (
    const ddb_vis_surface_t *image,
    const ddb_vectorscope_draw_data_t *draw_data,
    const ddb_vectorscope_render_params_t *params,
    ddb_vis_mask_t *mask) {
    ddb_vis_fade (image, params->background_color, params->fade, params->fade_step);

    const ddb_vectorscope_point_t *points = draw_data->points;
    int count = draw_data->point_count;
    if (count < 1 || points == NULL) {
        return;
    }

    // A line which is thinner than a pixel is drawn as a fainter line of 1 pixel
    float thickness = params->line_width;
    float opacity = params->opacity;
    if (thickness < 1) {
        opacity *= thickness;
        thickness = 1;
    }

    float cx = image->width / 2.f;
    float cy = image->height / 2.f;

    ddb_vis_mask_reset (mask, image->width, image->height);
    // a single point is drawn as a dot by the round caps
    for (int i = count > 1 ? 1 : 0; i < count; i++) {
        const ddb_vectorscope_point_t *from = &points[i > 0 ? i - 1 : 0];
        const ddb_vectorscope_point_t *to = &points[i];
        ddb_vis_mask_add_line (
            mask,
            cx + from->x * cx,
            cy - from->y * cy,
            cx + to->x * cx,
            cy - to->y * cy,
            thickness);
    }
    ddb_vis_mask_composite (mask, image, params->trace_color, opacity);
}

void
ddb_vectorscope_render_graticule (
    const ddb_vis_surface_t *surface,
    float cx,
    float cy,
    float half,
    float line_width,
    ddb_vis_mask_t *mask) {
    if (!(half > 0)) {
        return;
    }

    // nothing is drawn outside of the plot
    int left = (int)floorf (cx - half);
    int top = (int)floorf (cy - half);
    int right = (int)ceilf (cx + half);
    int bottom = (int)ceilf (cy + half);
    left = left > 0 ? left : 0;
    top = top > 0 ? top : 0;
    right = right < surface->width ? right : surface->width;
    bottom = bottom < surface->height ? bottom : surface->height;
    if (left >= right || top >= bottom) {
        return;
    }
    ddb_vis_surface_t plot = {
        .pixels = ddb_vis_row (surface, top) + left,
        .width = right - left,
        .height = bottom - top,
        .stride = surface->stride,
    };
    cx -= left;
    cy -= top;

    uint32_t color = 0xffffffff;
    float side = half * 2;

    // axes and diagonals
    ddb_vis_mask_reset (mask, plot.width, plot.height);
    ddb_vis_mask_add_rect (mask, cx - half, cy, side, line_width);
    ddb_vis_mask_add_rect (mask, cx, cy - half, line_width, side);
    ddb_vis_mask_add_line (mask, cx - half, cy - half, cx + half, cy + half, line_width);
    ddb_vis_mask_add_line (mask, cx - half, cy + half, cx + half, cy - half, line_width);
    ddb_vis_mask_composite (mask, &plot, color, GRATICULE_OPACITY);

    // the circle, which touches the sides of the plot
    ddb_vis_mask_reset (mask, plot.width, plot.height);
    ddb_vis_mask_add_circle (mask, cx, cy, half - line_width / 2, line_width);
    ddb_vis_mask_composite (mask, &plot, color, GRATICULE_OPACITY);

    // the frame
    ddb_vis_mask_reset (mask, plot.width, plot.height);
    ddb_vis_mask_add_rect (mask, cx - half, cy - half, side, line_width);
    ddb_vis_mask_add_rect (mask, cx - half, cy + half - line_width, side, line_width);
    ddb_vis_mask_add_rect (mask, cx - half, cy - half + line_width, line_width, side - line_width * 2);
    ddb_vis_mask_add_rect (mask, cx + half - line_width, cy - half + line_width, line_width, side - line_width * 2);
    ddb_vis_mask_composite (mask, &plot, color, GRATICULE_OPACITY);
}
