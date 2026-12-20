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

#include "spectrogram.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Guards against a huge number of columns after a long pause between ticks
#define MAX_COLUMNS_PER_TICK 1000

static const int log_label_freqs[] = { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 };
static const int linear_label_steps[] = { 100, 200, 500, 1000, 2000, 5000, 10000 };

// Gradient stops of the palettes, from the lowest to the highest level
static const uint8_t magma_stops[][3] = {
    { 0, 0, 4 },       { 28, 16, 68 },    { 79, 18, 123 },   { 129, 37, 129 }, { 181, 54, 122 },
    { 229, 80, 100 },  { 251, 135, 97 },  { 254, 194, 135 }, { 252, 253, 191 },
};
static const uint8_t viridis_stops[][3] = {
    { 68, 1, 84 },    { 72, 40, 120 },  { 62, 74, 137 },  { 49, 104, 142 }, { 38, 130, 142 },
    { 31, 158, 137 }, { 53, 183, 121 }, { 109, 205, 89 }, { 180, 222, 44 }, { 253, 231, 37 },
};
static const uint8_t grayscale_stops[][3] = {
    { 0, 0, 0 },
    { 255, 255, 255 },
};
static const uint8_t rainbow_stops[][3] = {
    { 0, 0, 0 }, { 0, 0, 160 }, { 0, 128, 255 }, { 0, 255, 128 }, { 255, 255, 0 }, { 255, 64, 0 }, { 255, 255, 255 },
};

static const uint8_t (*const palette_stops[DDB_SPECTROGRAM_PALETTE_COUNT])[3] = {
    magma_stops,
    viridis_stops,
    grayscale_stops,
    rainbow_stops,
};

static const int palette_stop_counts[DDB_SPECTROGRAM_PALETTE_COUNT] = {
    sizeof (magma_stops) / sizeof (magma_stops[0]),
    sizeof (viridis_stops) / sizeof (viridis_stops[0]),
    sizeof (grayscale_stops) / sizeof (grayscale_stops[0]),
    sizeof (rainbow_stops) / sizeof (rainbow_stops[0]),
};

#pragma mark - Forward declarations

static float
_min_freq (const ddb_spectrogram_t *spectrogram);

static float
_max_freq (const ddb_spectrogram_t *spectrogram);

static float
_freq_for_position (const ddb_spectrogram_t *spectrogram, float position);

static float
_position_for_freq (const ddb_spectrogram_t *spectrogram, float freq);

static float
_bin_for_freq (const ddb_spectrogram_t *spectrogram, float freq);

static void
_generate_rows (ddb_spectrogram_t *spectrogram);

static void
_generate_frequency_labels (ddb_spectrogram_t *spectrogram);

static void
_add_label (ddb_spectrogram_t *spectrogram, int freq);

static float
_interpolate_bin_with_ratio (const float *fft_data, int fft_size, int bin, float ratio);

#pragma mark - Public

ddb_spectrogram_t *
ddb_spectrogram_alloc (void) {
    return calloc (1, sizeof (ddb_spectrogram_t));
}

ddb_spectrogram_t *
ddb_spectrogram_init (ddb_spectrogram_t *spectrogram) {
    spectrogram->min_freq = 20;
    spectrogram->max_freq = 22000;
    spectrogram->db_lower_bound = -80;
    spectrogram->db_upper_bound = 0;
    spectrogram->log_scale = 1;
    spectrogram->columns_per_second = 100;
    spectrogram->row_count = 256;
    return spectrogram;
}

void
ddb_spectrogram_dealloc (ddb_spectrogram_t *spectrogram) {
    free (spectrogram->fft_data);
    free (spectrogram->rows);
    free (spectrogram->column);
    memset (spectrogram, 0, sizeof (ddb_spectrogram_t));
}

void
ddb_spectrogram_free (ddb_spectrogram_t *spectrogram) {
    free (spectrogram);
}

void
ddb_spectrogram_process (ddb_spectrogram_t *spectrogram, int samplerate, int channels, const float *fft_data, int fft_size) {
    if (fft_size <= 0 || channels <= 0) {
        return;
    }

    if (channels > 2) {
        channels = 2;
    }

    if (!spectrogram->max_of_stereo_data) {
        channels = 1;
    }

    int need_regenerate = 0;

    if (spectrogram->settings_did_change || spectrogram->fft_data == NULL || channels != spectrogram->channels
        || fft_size != spectrogram->fft_size || samplerate / 2 != spectrogram->fft_samplerate
        || spectrogram->row_count != spectrogram->rows_count) {
        spectrogram->channels = channels;
        spectrogram->fft_size = fft_size;
        spectrogram->fft_samplerate = samplerate / 2;
        free (spectrogram->fft_data);
        spectrogram->fft_data = malloc (fft_size * channels * sizeof (float));
        need_regenerate = 1;
        spectrogram->settings_did_change = 0;
    }

    memcpy (spectrogram->fft_data, fft_data, fft_size * channels * sizeof (float));

    if (need_regenerate) {
        _generate_rows (spectrogram);
        _generate_frequency_labels (spectrogram);
    }
}

int
ddb_spectrogram_tick (ddb_spectrogram_t *spectrogram, float dt) {
    if (spectrogram->settings_did_change || spectrogram->fft_data == NULL || spectrogram->rows == NULL
        || spectrogram->rows_count <= 0) {
        return 0; // avoid ticks until the next data update
    }

    spectrogram->exp_lower_bound = powf (10, spectrogram->db_lower_bound / 20.f);

    float db_range = spectrogram->db_upper_bound - spectrogram->db_lower_bound;
    if (db_range < 1) {
        db_range = 1;
    }

    for (int ch = 0; ch < spectrogram->channels; ch++) {
        const float *fft_data = spectrogram->fft_data + ch * spectrogram->fft_size;
        const ddb_spectrogram_row_t *row = spectrogram->rows;
        for (int i = 0; i < spectrogram->rows_count; i++, row++) {
            float magnitude = _interpolate_bin_with_ratio (fft_data, spectrogram->fft_size, row->bin, row->ratio);

            // if the row spans more than one bin, find the max value
            for (int b = row->bin + 1; b <= row->last_bin; b++) {
                float val = fft_data[b];
                if (val > magnitude) {
                    magnitude = val;
                }
            }

            float value = 0;
            if (magnitude > spectrogram->exp_lower_bound) {
                value = (20 * log10f (magnitude) - spectrogram->db_lower_bound) / db_range;
                if (value < 0) {
                    value = 0;
                }
                else if (value > 1) {
                    value = 1;
                }
            }

            if (ch == 0 || value > spectrogram->column[i]) {
                spectrogram->column[i] = value;
            }
        }
    }

    if (dt < 0) {
        dt = 0;
    }
    spectrogram->column_remainder += dt * spectrogram->columns_per_second;
    int count = (int)spectrogram->column_remainder;
    if (count > MAX_COLUMNS_PER_TICK) {
        count = MAX_COLUMNS_PER_TICK;
        spectrogram->column_remainder = 0;
    }
    else {
        spectrogram->column_remainder -= count;
    }
    return count;
}

void
ddb_spectrogram_clear (ddb_spectrogram_t *spectrogram) {
    if (spectrogram->fft_data != NULL) {
        memset (spectrogram->fft_data, 0, spectrogram->fft_size * spectrogram->channels * sizeof (float));
    }
    if (spectrogram->column != NULL) {
        memset (spectrogram->column, 0, spectrogram->rows_count * sizeof (float));
    }
}

void
ddb_spectrogram_update_labels (ddb_spectrogram_t *spectrogram) {
    _generate_frequency_labels (spectrogram);
}

void
ddb_spectrogram_get_draw_data (ddb_spectrogram_t *spectrogram, int view_height, ddb_spectrogram_draw_data_t *draw_data) {
    if (draw_data->row_count != spectrogram->rows_count) {
        free (draw_data->values);
        draw_data->values = calloc (spectrogram->rows_count > 0 ? spectrogram->rows_count : 1, sizeof (float));
        draw_data->row_count = spectrogram->rows_count;
    }

    if (spectrogram->column != NULL && spectrogram->rows_count > 0) {
        memcpy (draw_data->values, spectrogram->column, spectrogram->rows_count * sizeof (float));
    }

    memcpy (draw_data->label_freq_texts, spectrogram->label_freq_texts, sizeof (spectrogram->label_freq_texts));
    for (int i = 0; i < spectrogram->label_freq_count; i++) {
        draw_data->label_freq_positions[i] = spectrogram->label_freq_positions[i] * view_height;
    }
    draw_data->label_freq_count = spectrogram->label_freq_count;
}

void
ddb_spectrogram_draw_data_dealloc (ddb_spectrogram_draw_data_t *draw_data) {
    free (draw_data->values);
    memset (draw_data, 0, sizeof (ddb_spectrogram_draw_data_t));
}

void
ddb_spectrogram_palette_fill (ddb_spectrogram_palette_t palette, uint8_t *rgba, int entry_count) {
    if (palette < 0 || palette >= DDB_SPECTROGRAM_PALETTE_COUNT) {
        palette = DDB_SPECTROGRAM_PALETTE_MAGMA;
    }

    const uint8_t (*stops)[3] = palette_stops[palette];
    int stop_count = palette_stop_counts[palette];

    for (int i = 0; i < entry_count; i++) {
        float position = entry_count > 1 ? (float)i / (entry_count - 1) * (stop_count - 1) : 0;
        int stop = (int)position;
        if (stop >= stop_count - 1) {
            stop = stop_count - 2;
        }
        float ratio = position - stop;
        for (int c = 0; c < 3; c++) {
            float value = stops[stop][c] + (stops[stop + 1][c] - stops[stop][c]) * ratio;
            rgba[i * 4 + c] = (uint8_t)(value + 0.5f);
        }
        rgba[i * 4 + 3] = 255;
    }
}

#pragma mark - Private

static float
_min_freq (const ddb_spectrogram_t *spectrogram) {
    return spectrogram->min_freq >= 1 ? spectrogram->min_freq : 1;
}

static float
_max_freq (const ddb_spectrogram_t *spectrogram) {
    float min_freq = _min_freq (spectrogram);
    return spectrogram->max_freq > min_freq ? spectrogram->max_freq : min_freq + 1;
}

/// Frequency at the normalized position 0..1 of the frequency axis
static float
_freq_for_position (const ddb_spectrogram_t *spectrogram, float position) {
    float min_freq = _min_freq (spectrogram);
    float max_freq = _max_freq (spectrogram);
    if (spectrogram->log_scale) {
        return min_freq * powf (max_freq / min_freq, position);
    }
    return min_freq + (max_freq - min_freq) * position;
}

/// Normalized position 0..1 on the frequency axis, for the frequency
static float
_position_for_freq (const ddb_spectrogram_t *spectrogram, float freq) {
    float min_freq = _min_freq (spectrogram);
    float max_freq = _max_freq (spectrogram);
    if (spectrogram->log_scale) {
        return log10f (freq / min_freq) / log10f (max_freq / min_freq);
    }
    return (freq - min_freq) / (max_freq - min_freq);
}

/// Fractional FFT bin for the frequency, clamped to the valid range
static float
_bin_for_freq (const ddb_spectrogram_t *spectrogram, float freq) {
    float max = spectrogram->fft_size - 1;
    float bin = freq * spectrogram->fft_size / spectrogram->fft_samplerate;
    if (bin < 0) {
        return 0;
    }
    return bin < max ? bin : max;
}

static void
_generate_rows (ddb_spectrogram_t *spectrogram) {
    int count = spectrogram->row_count > 0 ? spectrogram->row_count : 1;

    free (spectrogram->rows);
    free (spectrogram->column);
    spectrogram->rows = calloc (count, sizeof (ddb_spectrogram_row_t));
    spectrogram->column = calloc (count, sizeof (float));
    spectrogram->rows_count = count;

    int max_bin = spectrogram->fft_size - 1;

    for (int i = 0; i < count; i++) {
        float low_bin = _bin_for_freq (spectrogram, _freq_for_position (spectrogram, (float)i / count));
        float high_bin = _bin_for_freq (spectrogram, _freq_for_position (spectrogram, (float)(i + 1) / count));
        float center_bin = _bin_for_freq (spectrogram, _freq_for_position (spectrogram, (i + 0.5f) / count));

        ddb_spectrogram_row_t *row = &spectrogram->rows[i];
        if (high_bin - low_bin >= 1) {
            // the row covers several bins: use the max of them
            row->bin = (int)floorf (low_bin);
            row->last_bin = (int)floorf (high_bin);
            row->ratio = 0;
        }
        else {
            // the row is narrower than a bin: interpolate between the neighbour bins
            row->bin = (int)floorf (center_bin);
            row->last_bin = row->bin;
            row->ratio = center_bin - row->bin;
        }

        if (row->bin > max_bin) {
            row->bin = max_bin;
        }
        if (row->last_bin > max_bin) {
            row->last_bin = max_bin;
        }
    }
}

static void
_add_label (ddb_spectrogram_t *spectrogram, int freq) {
    int index = spectrogram->label_freq_count;
    if (index >= DDB_SPECTROGRAM_MAX_LABEL_FREQS) {
        return;
    }

    float position = _position_for_freq (spectrogram, freq);
    if (position < 0 || position > 1) {
        return;
    }

    spectrogram->label_freq_positions[index] = position;
    char *text = spectrogram->label_freq_texts[index];
    size_t size = sizeof (spectrogram->label_freq_texts[index]);
    if (freq < 1000) {
        snprintf (text, size, "%d", freq);
    }
    else if (freq % 1000 == 0) {
        snprintf (text, size, "%dk", freq / 1000);
    }
    else {
        snprintf (text, size, "%.1fk", freq / 1000.f);
    }
    spectrogram->label_freq_count += 1;
}

static void
_generate_frequency_labels (ddb_spectrogram_t *spectrogram) {
    spectrogram->label_freq_count = 0;

    float min_freq = _min_freq (spectrogram);
    float max_freq = _max_freq (spectrogram);

    if (spectrogram->log_scale) {
        for (size_t i = 0; i < sizeof (log_label_freqs) / sizeof (log_label_freqs[0]); i++) {
            int freq = log_label_freqs[i];
            if (freq >= min_freq && freq <= max_freq) {
                _add_label (spectrogram, freq);
            }
        }
        return;
    }

    // linear axis: pick the smallest step, which gives not more than 10 labels
    int step = linear_label_steps[sizeof (linear_label_steps) / sizeof (linear_label_steps[0]) - 1];
    for (size_t i = 0; i < sizeof (linear_label_steps) / sizeof (linear_label_steps[0]); i++) {
        if ((max_freq - min_freq) / linear_label_steps[i] <= 10) {
            step = linear_label_steps[i];
            break;
        }
    }

    int first = (int)ceilf (min_freq / step) * step;
    for (int freq = first; freq <= max_freq; freq += step) {
        _add_label (spectrogram, freq);
    }
}

static float
_interpolate_bin_with_ratio (const float *fft_data, int fft_size, int bin, float ratio) {
    float a = fft_data[bin];
    // the last bin has no neighbour to interpolate with
    float b = bin + 1 < fft_size ? fft_data[bin + 1] : a;

    if (ratio > 1) {
        return b;
    }
    if (ratio < 0) {
        return a;
    }
    return a + (b - a) * ratio;
}
