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
#include <stdlib.h>
#include <string.h>
#include "visrender.h"

// 3 seconds at 30 frames per second
#define TIMER_MAX_TICKS 90

static float
_clamp01 (float value) {
    if (!(value > 0)) {
        return 0;
    }
    return value < 1 ? value : 1;
}

uint32_t
ddb_vis_rgb (float red, float green, float blue) {
    uint32_t r = (uint32_t)(_clamp01 (red) * 255.f + 0.5f);
    uint32_t g = (uint32_t)(_clamp01 (green) * 255.f + 0.5f);
    uint32_t b = (uint32_t)(_clamp01 (blue) * 255.f + 0.5f);
    return 0xff000000 | (r << 16) | (g << 8) | b;
}

// weight is 0..256, rounding is 0..255: each channel is rounded up if its fraction is at least (256 - rounding) / 256
static inline uint32_t
_blend256_rounding (uint32_t color, uint32_t background, uint32_t weight, uint32_t rounding) {
    uint32_t inverse = 256 - weight;
    uint32_t rb =
        (((color & 0xff00ff) * weight + (background & 0xff00ff) * inverse + rounding * 0x010001) >> 8) & 0xff00ff;
    uint32_t g = (((color & 0x00ff00) * weight + (background & 0x00ff00) * inverse + (rounding << 8)) >> 8) & 0x00ff00;
    return 0xff000000 | rb | g;
}

// weight is 0..256, rounding to the nearest
static inline uint32_t
_blend256 (uint32_t color, uint32_t background, uint32_t weight) {
    return _blend256_rounding (color, background, weight, 128);
}

uint32_t
ddb_vis_blend (uint32_t color, uint32_t background, float alpha) {
    return _blend256 (color, background, (uint32_t)(_clamp01 (alpha) * 256.f + 0.5f));
}

void
ddb_vis_fill (const ddb_vis_surface_t *surface, uint32_t color) {
    for (int y = 0; y < surface->height; y++) {
        uint32_t *row = ddb_vis_row (surface, y);
        for (int x = 0; x < surface->width; x++) {
            row[x] = color;
        }
    }
}

static uint32_t
_reverse_bits8 (uint32_t value) {
    value = ((value & 0xf0) >> 4) | ((value & 0x0f) << 4);
    value = ((value & 0xcc) >> 2) | ((value & 0x33) << 2);
    return ((value & 0xaa) >> 1) | ((value & 0x55) << 1);
}

void
ddb_vis_fade (const ddb_vis_surface_t *surface, uint32_t color, float alpha, uint32_t step) {
    uint32_t weight = (uint32_t)(_clamp01 (alpha) * 256.f + 0.5f);
    if (weight == 0) {
        return;
    }
    // Rounding to the nearest would stop short of the color, where a step is less than half of a level. Instead, the
    // rounding changes from step to step, taking all 256 values evenly: on average the fade is exact. The first step
    // rounds to the nearest.
    uint32_t rounding = _reverse_bits8 (step & 0xff) ^ 0x80;
    for (int y = 0; y < surface->height; y++) {
        uint32_t *row = ddb_vis_row (surface, y);
        for (int x = 0; x < surface->width; x++) {
            row[x] = _blend256_rounding (color, row[x], weight, rounding);
        }
    }
}

void
ddb_vis_blit (const ddb_vis_surface_t *surface, const ddb_vis_surface_t *source, int x, int y) {
    int left = x > 0 ? x : 0;
    int top = y > 0 ? y : 0;
    int right = x + source->width < surface->width ? x + source->width : surface->width;
    int bottom = y + source->height < surface->height ? y + source->height : surface->height;
    if (left >= right) {
        return;
    }
    for (int row = top; row < bottom; row++) {
        memcpy (ddb_vis_row (surface, row) + left, ddb_vis_row (source, row - y) + (left - x), (right - left) * sizeof (uint32_t));
    }
}

/// The part of the pixel [index, index+1] which is inside of [start, end]
static inline float
_coverage_1d (int index, float start, float end) {
    float from = start > index ? start : index;
    float to = end < index + 1 ? end : index + 1;
    return to > from ? to - from : 0;
}

void
ddb_vis_fill_rect (const ddb_vis_surface_t *surface, float x, float y, float width, float height, uint32_t color, float alpha) {
    // the negated conditions reject NaN
    if (!(width > 0) || !(height > 0) || isnan (x) || isnan (y)) {
        return;
    }
    float left = x > 0 ? x : 0;
    float top = y > 0 ? y : 0;
    float right = x + width < surface->width ? x + width : surface->width;
    float bottom = y + height < surface->height ? y + height : surface->height;
    if (!(right > left) || !(bottom > top)) {
        return;
    }

    int first_column = (int)left;
    int end_column = (int)ceilf (right);
    for (int row_index = (int)top; row_index < (int)ceilf (bottom); row_index++) {
        uint32_t *row = ddb_vis_row (surface, row_index);
        float row_alpha = _coverage_1d (row_index, top, bottom) * alpha;
        for (int column = first_column; column < end_column; column++) {
            row[column] = ddb_vis_blend (color, row[column], row_alpha * _coverage_1d (column, left, right));
        }
    }
}

void
ddb_vis_hline_dashed (
    const ddb_vis_surface_t *surface,
    float x0,
    float x1,
    float y,
    float thickness,
    float dash,
    float gap,
    uint32_t color,
    float alpha) {
    if (!(dash > 0) || gap < 0) {
        return;
    }
    float end = x1 < surface->width ? x1 : surface->width;
    for (float x = x0; x < end; x += dash + gap) {
        float length = x + dash < end ? dash : end - x;
        ddb_vis_fill_rect (surface, x, y - thickness / 2, length, thickness, color, alpha);
    }
}

void
ddb_vis_mask_reset (ddb_vis_mask_t *mask, int width, int height) {
    if (width < 0 || height < 0) {
        width = height = 0;
    }
    int size = width * height;
    if (size > mask->capacity) {
        free (mask->values);
        mask->values = calloc (size, 1);
        mask->capacity = mask->values != NULL ? size : 0;
        if (mask->values == NULL) {
            width = height = 0;
        }
    }
    else if (width != mask->width || height != mask->height) {
        if (mask->values != NULL) {
            memset (mask->values, 0, mask->capacity);
        }
    }
    else {
        for (int y = mask->y0; y < mask->y1; y++) {
            if (mask->x1 > mask->x0) {
                memset (mask->values + (size_t)y * mask->width + mask->x0, 0, mask->x1 - mask->x0);
            }
        }
    }
    mask->width = width;
    mask->height = height;
    mask->x0 = width;
    mask->y0 = height;
    mask->x1 = 0;
    mask->y1 = 0;
}

/// Clip the bounding box to the mask, and add it to the touched area.
/// @return 0 if nothing is left of it
static int
_mask_box (ddb_vis_mask_t *mask, float left, float top, float right, float bottom, int *x0, int *y0, int *x1, int *y1) {
    // the negated conditions reject NaN
    if (!(right > 0 && bottom > 0 && left < mask->width && top < mask->height)) {
        return 0;
    }
    *x0 = left > 0 ? (int)left : 0;
    *y0 = top > 0 ? (int)top : 0;
    *x1 = right < mask->width ? (int)ceilf (right) : mask->width;
    *y1 = bottom < mask->height ? (int)ceilf (bottom) : mask->height;
    if (*x0 >= *x1 || *y0 >= *y1) {
        return 0;
    }
    if (*x0 < mask->x0) {
        mask->x0 = *x0;
    }
    if (*y0 < mask->y0) {
        mask->y0 = *y0;
    }
    if (*x1 > mask->x1) {
        mask->x1 = *x1;
    }
    if (*y1 > mask->y1) {
        mask->y1 = *y1;
    }
    return 1;
}

static inline void
_mask_put (ddb_vis_mask_t *mask, int x, int y, float coverage) {
    if (coverage <= 0) {
        return;
    }
    uint8_t value = coverage >= 1 ? 255 : (uint8_t)(coverage * 255.f + 0.5f);
    uint8_t *ptr = &mask->values[(size_t)y * mask->width + x];
    if (value > *ptr) {
        *ptr = value;
    }
}

void
ddb_vis_mask_add_line (ddb_vis_mask_t *mask, float x0, float y0, float x1, float y1, float thickness) {
    float reach = thickness / 2 + 0.5f;
    int left, top, right, bottom;
    if (!_mask_box (
            mask,
            fminf (x0, x1) - reach,
            fminf (y0, y1) - reach,
            fmaxf (x0, x1) + reach,
            fmaxf (y0, y1) + reach,
            &left,
            &top,
            &right,
            &bottom)) {
        return;
    }

    float dx = x1 - x0;
    float dy = y1 - y0;
    float length_squared = dx * dx + dy * dy;

    for (int y = top; y < bottom; y++) {
        float py = y + 0.5f - y0;
        // only visit the pixels near the line: the bounding box of a long diagonal line is large
        int first = left;
        int end = right;
        if (fabsf (dy) > 0.001f) {
            float center = x0 + dx * py / dy;
            float half_span = reach * sqrtf (length_squared) / fabsf (dy) + 1;
            first = (int)fmaxf (left, fminf (right, floorf (center - half_span)));
            end = (int)fmaxf (left, fminf (right, ceilf (center + half_span)));
        }
        for (int x = first; x < end; x++) {
            float px = x + 0.5f - x0;
            float t = length_squared > 0 ? _clamp01 ((px * dx + py * dy) / length_squared) : 0;
            float ex = px - t * dx;
            float ey = py - t * dy;
            _mask_put (mask, x, y, reach - sqrtf (ex * ex + ey * ey));
        }
    }
}

void
ddb_vis_mask_add_rect (ddb_vis_mask_t *mask, float x, float y, float width, float height) {
    int left, top, right, bottom;
    if (!(width > 0) || !(height > 0)
        || !_mask_box (mask, x, y, x + width, y + height, &left, &top, &right, &bottom)) {
        return;
    }

    for (int row = top; row < bottom; row++) {
        uint8_t *values = mask->values + (size_t)row * mask->width;
        float row_coverage = _coverage_1d (row, y, y + height) * 255.f;
        for (int column = left; column < right; column++) {
            int value = values[column] + (int)(row_coverage * _coverage_1d (column, x, x + width) + 0.5f);
            values[column] = value < 255 ? value : 255;
        }
    }
}

void
ddb_vis_mask_add_circle (ddb_vis_mask_t *mask, float cx, float cy, float radius, float thickness) {
    float reach = thickness / 2 + 0.5f;
    float outer = radius + reach;
    int left, top, right, bottom;
    if (!_mask_box (mask, cx - outer, cy - outer, cx + outer, cy + outer, &left, &top, &right, &bottom)) {
        return;
    }

    for (int y = top; y < bottom; y++) {
        float dy = y + 0.5f - cy;
        for (int x = left; x < right; x++) {
            float dx = x + 0.5f - cx;
            _mask_put (mask, x, y, reach - fabsf (sqrtf (dx * dx + dy * dy) - radius));
        }
    }
}

void
ddb_vis_mask_composite (const ddb_vis_mask_t *mask, const ddb_vis_surface_t *surface, uint32_t color, float alpha) {
    if (mask->width != surface->width || mask->height != surface->height) {
        return;
    }
    uint32_t scale = (uint32_t)(_clamp01 (alpha) * 256.f + 0.5f);
    for (int y = mask->y0; y < mask->y1; y++) {
        const uint8_t *values = mask->values + (size_t)y * mask->width;
        uint32_t *row = ddb_vis_row (surface, y);
        for (int x = mask->x0; x < mask->x1; x++) {
            if (values[x] != 0) {
                row[x] = _blend256 (color, row[x], (values[x] * scale + 127) / 255);
            }
        }
    }
}

void
ddb_vis_mask_dealloc (ddb_vis_mask_t *mask) {
    free (mask->values);
    memset (mask, 0, sizeof (*mask));
}

int
ddb_vis_timer_start (ddb_vis_timer_t *timer, ddb_playback_state_t state, int is_fading) {
    if (state != DDB_PLAYBACK_STATE_STOPPED) {
        timer->was_playing = 1;
        if (state == DDB_PLAYBACK_STATE_PLAYING) {
            timer->ticks_left = TIMER_MAX_TICKS;
            return 1;
        }
        return 0; // a paused picture stays as it is
    }
    if (timer->was_playing) {
        // the time may have run out already, during a pause
        timer->was_playing = 0;
        timer->ticks_left = TIMER_MAX_TICKS;
    }
    return timer->ticks_left > 0 && is_fading;
}

int
ddb_vis_timer_tick (ddb_vis_timer_t *timer, ddb_playback_state_t state, int is_fading) {
    if (state == DDB_PLAYBACK_STATE_PLAYING) {
        timer->ticks_left = TIMER_MAX_TICKS;
        return 1;
    }
    if (timer->ticks_left > 0) {
        timer->ticks_left--;
    }
    if (state == DDB_PLAYBACK_STATE_STOPPED && !is_fading) {
        return 0;
    }
    return timer->ticks_left > 0;
}
