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

#ifndef spectrogram_render_h
#define spectrogram_render_h

#include "../spectrogram/spectrogram.h"
#include "visrender.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DDB_SPECTROGRAM_LEVEL_COUNT 256

/// The scrolling history of the levels, 0..255, in a ring buffer of columns. Row 0 is the lowest frequency.
/// A zero initialized structure is an empty history.
typedef struct {
    uint8_t *levels;
    int width;
    int height;
    /// Index of the column, which is overwritten by the next appended column, i.e. the oldest column
    int write_column;

    uint8_t *column_buffer;
    int column_buffer_size;
} ddb_spectrogram_history_t;

/// The colors of the levels. A zero initialized structure has to be updated before use.
typedef struct {
    uint32_t lut[DDB_SPECTROGRAM_LEVEL_COUNT];
    int is_valid;
    ddb_spectrogram_palette_t palette;
    uint32_t background_color;
} ddb_spectrogram_colors_t;

/// Change the size. When only the width changes, the newest columns are kept, and the rest is cleared.
/// When the height changes, the history is cleared.
/// @return 1 if the history has changed
int
ddb_spectrogram_history_resize (ddb_spectrogram_history_t *history, int width, int height);

/// Append the column of normalized values (0..1) @c count times. Ignored if @c row_count doesn't match the height.
/// @return 1 if the history has changed
int
ddb_spectrogram_history_append (ddb_spectrogram_history_t *history, const float *values, int row_count, int count);

void
ddb_spectrogram_history_dealloc (ddb_spectrogram_history_t *history);

/// Build the color table of the palette, on the background with the components in the range 0..1.
/// @return 1 if the colors have changed
int
ddb_spectrogram_colors_update (
    ddb_spectrogram_colors_t *colors,
    ddb_spectrogram_palette_t palette,
    const float background[3]);

/// Draw the history, the oldest column at the left edge, and row 0 at the bottom.
/// The surface has the size of the history, otherwise nothing is drawn.
void
ddb_spectrogram_render_image (
    const ddb_vis_surface_t *surface,
    const ddb_spectrogram_history_t *history,
    const ddb_spectrogram_colors_t *colors);

/// Draw the dashed lines of the frequency grid across the whole width of the surface.
/// @c positions and @c image_height are in the units of the draw data, the positions are measured from the bottom of
/// the image. @c scale is the number of pixels per unit, and @c line_width the thickness of the lines in pixels.
/// The line of the lowest position is below the image: if the surface has no room for it, it is moved up.
void
ddb_spectrogram_render_grid (
    const ddb_vis_surface_t *surface,
    const float *positions,
    int count,
    int image_height,
    float scale,
    float line_width);

#ifdef __cplusplus
}
#endif

#endif /* spectrogram_render_h */
