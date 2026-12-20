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

#ifndef spectrogram_h
#define spectrogram_h

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DDB_SPECTROGRAM_MAX_LABEL_FREQS 20

typedef enum {
    DDB_SPECTROGRAM_PALETTE_MAGMA,
    DDB_SPECTROGRAM_PALETTE_VIRIDIS,
    DDB_SPECTROGRAM_PALETTE_GRAYSCALE,
    DDB_SPECTROGRAM_PALETTE_RAINBOW,
    DDB_SPECTROGRAM_PALETTE_COUNT,
} ddb_spectrogram_palette_t;
#define DDB_SPECTROGRAM_LABEL_TEXT_SIZE 8

typedef struct {
    // Interpolation data. If last_bin > bin, the row spans several FFT bins, and the max value is used.
    int bin;
    int last_bin;
    float ratio;
} ddb_spectrogram_row_t;

typedef struct {
    /// Normalized magnitudes in the range 0..1 (0 is at or below @c db_lower_bound, 1 is at or above @c db_upper_bound).
    /// Index 0 is the lowest frequency, which is drawn at the bottom of the view.
    float *values;
    int row_count;

    /// Frequency label (and grid line) positions in view space, measured from the bottom of the view
    float label_freq_positions[DDB_SPECTROGRAM_MAX_LABEL_FREQS];
    char label_freq_texts[DDB_SPECTROGRAM_MAX_LABEL_FREQS][DDB_SPECTROGRAM_LABEL_TEXT_SIZE];
    int label_freq_count;
} ddb_spectrogram_draw_data_t;

typedef struct ddb_spectrogram_s {
    // Settings

    float min_freq;
    float max_freq;

    /// dB value corresponding to the lowest color of the palette
    float db_lower_bound;

    /// dB value corresponding to the highest color of the palette
    float db_upper_bound;

    /// 1 for the logarithmic frequency axis, 0 for linear. Default is 1.
    int log_scale;

    /// How many columns the history advances per second. Default is 100.
    float columns_per_second;

    /// Process 2 channels, if available, and use the max value. Default is 0.
    int max_of_stereo_data;

    /// Number of rows to generate, normally the (backing) height of the view.
    int row_count;

    /// Set to 1 after changing @c min_freq, @c max_freq, @c log_scale or @c row_count at runtime,
    /// to refresh the internal state.
    int settings_did_change;

    // State

    int fft_samplerate;
    int channels;
    int fft_size;
    float *fft_data;

    /// Per row lookup data, @c rows_count entries
    ddb_spectrogram_row_t *rows;
    int rows_count;

    /// The latest column, @c rows_count entries, see @c ddb_spectrogram_draw_data_t.values
    float *column;

    /// Fractional number of columns, which are due to be appended to the history
    float column_remainder;

    /// Calculated label texts and positions, normalized to 0..1 from the bottom
    float label_freq_positions[DDB_SPECTROGRAM_MAX_LABEL_FREQS];
    char label_freq_texts[DDB_SPECTROGRAM_MAX_LABEL_FREQS][DDB_SPECTROGRAM_LABEL_TEXT_SIZE];
    int label_freq_count;

    /// Cached value for the lower bound of log10 argument
    float exp_lower_bound;
} ddb_spectrogram_t;

ddb_spectrogram_t *
ddb_spectrogram_alloc (void);

ddb_spectrogram_t *
ddb_spectrogram_init (ddb_spectrogram_t *spectrogram);

void
ddb_spectrogram_dealloc (ddb_spectrogram_t *spectrogram);

void
ddb_spectrogram_free (ddb_spectrogram_t *spectrogram);

/// Store the fft data, and regenerate the row tables if the format or the settings changed
void
ddb_spectrogram_process (ddb_spectrogram_t *spectrogram, int samplerate, int channels, const float *fft_data, int fft_size);

/// Calculate the column for the current fft data.
/// @param dt Seconds since the previous tick
/// @return The number of times the column must be appended to the history
int
ddb_spectrogram_tick (ddb_spectrogram_t *spectrogram, float dt);

/// Replace the fft data and the column with silence, keeping the format
void
ddb_spectrogram_clear (ddb_spectrogram_t *spectrogram);

/// Regenerate the frequency labels from the settings, without waiting for new fft data
void
ddb_spectrogram_update_labels (ddb_spectrogram_t *spectrogram);

void
ddb_spectrogram_get_draw_data (ddb_spectrogram_t *spectrogram, int view_height, ddb_spectrogram_draw_data_t *draw_data);

void
ddb_spectrogram_draw_data_dealloc (ddb_spectrogram_draw_data_t *draw_data);

/// Fill the lookup table with @c entry_count RGBA8 colors (4 bytes each), interpolated along the palette gradient.
/// The first entry is the color of the lowest level, and the last entry is the color of the highest level.
void
ddb_spectrogram_palette_fill (ddb_spectrogram_palette_t palette, uint8_t *rgba, int entry_count);

#ifdef __cplusplus
}
#endif

#endif /* spectrogram_h */
