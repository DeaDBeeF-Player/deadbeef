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
#include "spectrogram_render.h"

int
ddb_spectrogram_history_resize (ddb_spectrogram_history_t *history, int width, int height) {
    if (width <= 0 || height <= 0) {
        width = height = 0;
    }
    if (width == history->width && height == history->height) {
        return 0;
    }

    uint8_t *levels = NULL;
    if (width > 0) {
        levels = calloc ((size_t)width * height, 1);

        if (levels != NULL && history->levels != NULL && height == history->height) {
            // keep the newest columns, and put them to the right edge
            int keep = width < history->width ? width : history->width;
            for (int i = 0; i < keep; i++) {
                int source = (history->write_column + history->width - keep + i) % history->width;
                int destination = width - keep + i;
                for (int y = 0; y < height; y++) {
                    levels[(size_t)y * width + destination] = history->levels[(size_t)y * history->width + source];
                }
            }
        }
    }

    free (history->levels);
    history->levels = levels;
    history->width = levels != NULL ? width : 0;
    history->height = levels != NULL ? height : 0;
    history->write_column = 0;
    return 1;
}

int
ddb_spectrogram_history_append (ddb_spectrogram_history_t *history, const float *values, int row_count, int count) {
    if (history->levels == NULL || row_count != history->height || count <= 0) {
        return 0;
    }

    // all the columns would be overwritten
    if (count > history->width) {
        count = history->width;
    }

    if (history->column_buffer_size < row_count) {
        free (history->column_buffer);
        history->column_buffer = malloc (row_count);
        history->column_buffer_size = history->column_buffer != NULL ? row_count : 0;
        if (history->column_buffer == NULL) {
            return 0;
        }
    }

    for (int r = 0; r < row_count; r++) {
        float value = values[r];
        if (value < 0) {
            value = 0;
        }
        else if (value > 1) {
            value = 1;
        }
        history->column_buffer[r] = (uint8_t)(value * (DDB_SPECTROGRAM_LEVEL_COUNT - 1) + 0.5f);
    }

    for (int i = 0; i < count; i++) {
        int column = history->write_column;
        for (int r = 0; r < row_count; r++) {
            history->levels[(size_t)r * history->width + column] = history->column_buffer[r];
        }
        history->write_column = (column + 1) % history->width;
    }
    return 1;
}

void
ddb_spectrogram_history_dealloc (ddb_spectrogram_history_t *history) {
    free (history->levels);
    free (history->column_buffer);
    memset (history, 0, sizeof (*history));
}

int
ddb_spectrogram_colors_update (
    ddb_spectrogram_colors_t *colors,
    ddb_spectrogram_palette_t palette,
    const float background[3]) {
    uint32_t background_color = ddb_vis_rgb (background[0], background[1], background[2]);
    if (colors->is_valid && colors->palette == palette && colors->background_color == background_color) {
        return 0;
    }

    // The silence is drawn with the background color: the lowest levels fade from it into the palette.
    uint8_t rgba[DDB_SPECTROGRAM_LEVEL_COUNT * 4];
    ddb_spectrogram_palette_fill (palette, rgba, DDB_SPECTROGRAM_LEVEL_COUNT);

    for (int i = 0; i < DDB_SPECTROGRAM_LEVEL_COUNT; i++) {
        float t = (float)i / (DDB_SPECTROGRAM_LEVEL_COUNT - 1) / 0.03f;
        if (t > 1) {
            t = 1;
        }
        float blend = t * t * (3 - 2 * t);
        float red = background[0] + (rgba[i * 4] / 255.f - background[0]) * blend;
        float green = background[1] + (rgba[i * 4 + 1] / 255.f - background[1]) * blend;
        float blue = background[2] + (rgba[i * 4 + 2] / 255.f - background[2]) * blend;
        colors->lut[i] = ddb_vis_rgb (red, green, blue);
    }

    colors->is_valid = 1;
    colors->palette = palette;
    colors->background_color = background_color;
    return 1;
}

void
ddb_spectrogram_render_image (
    const ddb_vis_surface_t *surface,
    const ddb_spectrogram_history_t *history,
    const ddb_spectrogram_colors_t *colors) {
    int width = history->width;
    int height = history->height;
    if (history->levels == NULL || surface->width != width || surface->height != height) {
        return;
    }

    // The oldest column goes to the left edge.
    int first_part = width - history->write_column;
    for (int y = 0; y < height; y++) {
        // row 0 of the history is at the bottom of the image
        const uint8_t *levels = history->levels + (size_t)(height - 1 - y) * width;
        uint32_t *pixels = ddb_vis_row (surface, y);

        for (int x = 0; x < first_part; x++) {
            pixels[x] = colors->lut[levels[history->write_column + x]];
        }
        for (int x = 0; x < history->write_column; x++) {
            pixels[first_part + x] = colors->lut[levels[x]];
        }
    }
}

void
ddb_spectrogram_render_grid (
    const ddb_vis_surface_t *surface,
    const float *positions,
    int count,
    float scale,
    float line_width) {
    float image_height = surface->height / scale;
    for (int i = 0; i < count; i++) {
        float y = image_height - positions[i];
        if (y < 0 || y > image_height) {
            continue;
        }
        // align the line with the pixels
        float top = floorf (y) * scale;
        if (top > surface->height - line_width) {
            top = surface->height - line_width;
        }
        ddb_vis_hline_dashed (
            surface,
            0,
            surface->width,
            top + line_width / 2,
            line_width,
            line_width,
            line_width * 2,
            0xffffffff,
            0.2f);
    }
}
