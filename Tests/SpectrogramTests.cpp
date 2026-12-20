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

#include <gtest/gtest.h>
#include <math.h>
#include <string.h>
#include <vector>
#include "../shared/spectrogram/spectrogram.h"

static const int kFFTSize = 8192;
static const int kSampleRate = 44100;
static const int kRows = 200;

static int
bin_for_freq (float freq, int samplerate, int fft_size) {
    return (int)(freq * fft_size / (samplerate / 2));
}

static int
argmax (const float *values, int count) {
    int best = 0;
    for (int i = 1; i < count; i++) {
        if (values[i] > values[best]) {
            best = i;
        }
    }
    return best;
}

static ddb_spectrogram_t
make_spectrogram (void) {
    ddb_spectrogram_t spectrogram = {};
    ddb_spectrogram_init (&spectrogram);
    spectrogram.row_count = kRows;
    return spectrogram;
}

TEST (SpectrogramTests, tick_uniform_data_gives_normalized_db_value_for_every_row) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();

    // 0.1 is -20 dB: 3/4 of the way from -80 dB to 0 dB
    std::vector<float> fft (kFFTSize, 0.1f);
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);

    ASSERT_EQ (spectrogram.rows_count, kRows);
    for (int i = 0; i < kRows; i++) {
        EXPECT_NEAR (spectrogram.column[i], 0.75f, 0.001f) << "row " << i;
    }

    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, tick_values_are_clamped_to_db_bounds) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();
    spectrogram.db_lower_bound = -60;
    spectrogram.db_upper_bound = -20;

    std::vector<float> loud (kFFTSize, 1.f);
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, loud.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);
    EXPECT_FLOAT_EQ (spectrogram.column[0], 1.f);
    EXPECT_FLOAT_EQ (spectrogram.column[kRows - 1], 1.f);

    std::vector<float> silence (kFFTSize, 0.f);
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, silence.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);
    EXPECT_FLOAT_EQ (spectrogram.column[0], 0.f);
    EXPECT_FLOAT_EQ (spectrogram.column[kRows - 1], 0.f);

    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, tick_logarithmic_scale_places_peak_at_log_position) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();

    std::vector<float> fft (kFFTSize, 0.f);
    fft[bin_for_freq (1000, kSampleRate, kFFTSize)] = 1.f;
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);

    float position = log10f (1000.f / spectrogram.min_freq) / log10f (spectrogram.max_freq / spectrogram.min_freq);
    int expected_row = (int)(position * kRows);
    int peak_row = argmax (spectrogram.column, kRows);
    EXPECT_NEAR (peak_row, expected_row, 2);
    EXPECT_FLOAT_EQ (spectrogram.column[peak_row], 1.f);

    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, tick_linear_scale_places_peak_at_linear_position) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();
    spectrogram.log_scale = 0;
    spectrogram.min_freq = 0 + 1;
    spectrogram.max_freq = 20001;

    std::vector<float> fft (kFFTSize, 0.f);
    fft[bin_for_freq (10000, kSampleRate, kFFTSize)] = 1.f;
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);

    int peak_row = argmax (spectrogram.column, kRows);
    EXPECT_NEAR (peak_row, kRows / 2, 2);
    EXPECT_FLOAT_EQ (spectrogram.column[peak_row], 1.f);

    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, tick_narrow_range_interpolates_between_bins) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();
    // 100 Hz .. 200 Hz covers about 37 bins over 200 rows: several rows per bin
    spectrogram.min_freq = 100;
    spectrogram.max_freq = 200;

    std::vector<float> fft (kFFTSize, 0.f);
    int bin = bin_for_freq (150, kSampleRate, kFFTSize);
    fft[bin] = 0.5f;
    fft[bin + 1] = 0.5f;
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);

    // the rows must not jump from silence to full value without the intermediate values
    int intermediate = 0;
    for (int i = 0; i < kRows; i++) {
        float v = spectrogram.column[i];
        EXPECT_GE (v, 0.f);
        EXPECT_LE (v, 1.f);
        if (v > 0.01f && v < 0.99f) {
            intermediate++;
        }
    }
    EXPECT_GT (intermediate, 0);

    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, tick_uses_first_channel_only_unless_max_of_stereo_data_is_set) {
    std::vector<float> fft (kFFTSize * 2, 0.f);
    fft[kFFTSize + bin_for_freq (1000, kSampleRate, kFFTSize)] = 1.f;

    ddb_spectrogram_t mono = make_spectrogram ();
    ddb_spectrogram_process (&mono, kSampleRate, 2, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&mono, 0);
    EXPECT_EQ (mono.channels, 1);
    EXPECT_FLOAT_EQ (mono.column[argmax (mono.column, kRows)], 0.f);
    ddb_spectrogram_dealloc (&mono);

    ddb_spectrogram_t stereo = make_spectrogram ();
    stereo.max_of_stereo_data = 1;
    ddb_spectrogram_process (&stereo, kSampleRate, 2, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&stereo, 0);
    EXPECT_EQ (stereo.channels, 2);
    EXPECT_FLOAT_EQ (stereo.column[argmax (stereo.column, kRows)], 1.f);
    ddb_spectrogram_dealloc (&stereo);
}

TEST (SpectrogramTests, tick_stereo_takes_max_of_both_channels_per_row) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();
    spectrogram.max_of_stereo_data = 1;

    // left is loud at 100 Hz, right is loud at 5 kHz
    std::vector<float> fft (kFFTSize * 2, 0.f);
    fft[bin_for_freq (100, kSampleRate, kFFTSize)] = 1.f;
    fft[kFFTSize + bin_for_freq (5000, kSampleRate, kFFTSize)] = 1.f;
    ddb_spectrogram_process (&spectrogram, kSampleRate, 2, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);

    int loud_rows = 0;
    for (int i = 0; i < kRows; i++) {
        if (spectrogram.column[i] > 0.99f) {
            loud_rows++;
        }
    }
    EXPECT_GE (loud_rows, 2);

    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, tick_returns_column_count_and_carries_over_the_remainder) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();
    spectrogram.columns_per_second = 2;

    std::vector<float> fft (kFFTSize, 0.f);
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);

    // 0.25 s at 2 columns per second is half a column per tick
    EXPECT_EQ (ddb_spectrogram_tick (&spectrogram, 0.25f), 0);
    EXPECT_EQ (ddb_spectrogram_tick (&spectrogram, 0.25f), 1);
    EXPECT_EQ (ddb_spectrogram_tick (&spectrogram, 0.25f), 0);
    EXPECT_EQ (ddb_spectrogram_tick (&spectrogram, 0.25f), 1);
    EXPECT_EQ (ddb_spectrogram_tick (&spectrogram, 1.f), 2);

    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, tick_limits_the_column_count_after_a_long_pause) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();

    std::vector<float> fft (kFFTSize, 0.f);
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);

    int count = ddb_spectrogram_tick (&spectrogram, 100000.f);
    EXPECT_GT (count, 0);
    EXPECT_LE (count, 1000);
    EXPECT_EQ (ddb_spectrogram_tick (&spectrogram, 0), 0);

    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, tick_without_data_or_after_settings_change_returns_zero) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();
    EXPECT_EQ (ddb_spectrogram_tick (&spectrogram, 1.f), 0);

    std::vector<float> fft (kFFTSize, 0.f);
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);
    EXPECT_GT (ddb_spectrogram_tick (&spectrogram, 1.f), 0);

    spectrogram.log_scale = 0;
    spectrogram.settings_did_change = 1;
    EXPECT_EQ (ddb_spectrogram_tick (&spectrogram, 1.f), 0);

    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);
    EXPECT_EQ (spectrogram.settings_did_change, 0);
    EXPECT_GT (ddb_spectrogram_tick (&spectrogram, 1.f), 0);

    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, process_regenerates_rows_when_the_row_count_changes) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();

    std::vector<float> fft (kFFTSize, 0.1f);
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);
    EXPECT_EQ (spectrogram.rows_count, kRows);

    spectrogram.row_count = 50;
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);
    EXPECT_EQ (spectrogram.rows_count, 50);
    EXPECT_NEAR (spectrogram.column[49], 0.75f, 0.001f);

    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, process_handles_changes_of_the_fft_format) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();

    std::vector<float> fft (kFFTSize, 0.1f);
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);

    std::vector<float> smaller_fft (kFFTSize / 2, 0.1f);
    ddb_spectrogram_process (&spectrogram, 48000, 1, smaller_fft.data (), kFFTSize / 2);
    ddb_spectrogram_tick (&spectrogram, 0);
    EXPECT_EQ (spectrogram.fft_size, kFFTSize / 2);
    EXPECT_EQ (spectrogram.fft_samplerate, 24000);
    EXPECT_NEAR (spectrogram.column[10], 0.75f, 0.001f);

    ddb_spectrogram_dealloc (&spectrogram);
}

// With a low sample rate, the frequency range goes beyond the last FFT bin.
// Reading the neighbour of the last bin used to go past the end of the FFT data buffer.
TEST (SpectrogramTests, tick_frequencies_above_nyquist_do_not_read_out_of_bounds) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();

    std::vector<float> fft (kFFTSize, 0.1f);
    fft[kFFTSize - 1] = 0.5f;
    ddb_spectrogram_process (&spectrogram, 8000, 1, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);

    for (int i = 0; i < kRows; i++) {
        ASSERT_GE (spectrogram.column[i], 0.f);
        ASSERT_LE (spectrogram.column[i], 1.f);
    }
    EXPECT_GT (spectrogram.column[kRows - 1], spectrogram.column[0] - 0.001f);

    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, clear_resets_the_fft_data_and_the_column_to_silence) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();

    std::vector<float> fft (kFFTSize, 1.f);
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);
    EXPECT_FLOAT_EQ (spectrogram.column[0], 1.f);

    ddb_spectrogram_clear (&spectrogram);
    EXPECT_FLOAT_EQ (spectrogram.column[0], 0.f);
    ddb_spectrogram_tick (&spectrogram, 0);
    EXPECT_FLOAT_EQ (spectrogram.column[0], 0.f);
    EXPECT_FLOAT_EQ (spectrogram.column[kRows - 1], 0.f);

    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, labels_logarithmic_scale_are_ordered_and_scaled_to_view_height) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();

    std::vector<float> fft (kFFTSize, 0.f);
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);

    ddb_spectrogram_draw_data_t draw_data = {};
    ddb_spectrogram_get_draw_data (&spectrogram, 1000, &draw_data);

    ASSERT_GT (draw_data.label_freq_count, 3);
    EXPECT_EQ (draw_data.row_count, kRows);
    bool found_1k = false;
    for (int i = 0; i < draw_data.label_freq_count; i++) {
        if (!strcmp (draw_data.label_freq_texts[i], "1k")) {
            found_1k = true;
            float expected = 1000 * log10f (1000.f / 20) / log10f (22000.f / 20);
            EXPECT_NEAR (draw_data.label_freq_positions[i], expected, 0.5f);
        }
        if (i > 0) {
            EXPECT_GT (draw_data.label_freq_positions[i], draw_data.label_freq_positions[i - 1]);
        }
        EXPECT_GE (draw_data.label_freq_positions[i], 0.f);
        EXPECT_LE (draw_data.label_freq_positions[i], 1000.f);
    }
    EXPECT_TRUE (found_1k);

    ddb_spectrogram_draw_data_dealloc (&draw_data);
    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, labels_linear_scale_use_even_steps_within_the_range) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();
    spectrogram.log_scale = 0;
    spectrogram.min_freq = 20;
    spectrogram.max_freq = 20000;

    std::vector<float> fft (kFFTSize, 0.f);
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);

    ddb_spectrogram_draw_data_t draw_data = {};
    ddb_spectrogram_get_draw_data (&spectrogram, 100, &draw_data);

    ASSERT_GT (draw_data.label_freq_count, 1);
    ASSERT_LE (draw_data.label_freq_count, 11);
    // 2k steps: first label at 2k, evenly spaced
    EXPECT_STREQ (draw_data.label_freq_texts[0], "2k");
    float step = draw_data.label_freq_positions[1] - draw_data.label_freq_positions[0];
    for (int i = 2; i < draw_data.label_freq_count; i++) {
        EXPECT_NEAR (draw_data.label_freq_positions[i] - draw_data.label_freq_positions[i - 1], step, 0.01f);
    }

    ddb_spectrogram_draw_data_dealloc (&draw_data);
    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, labels_can_be_updated_without_fft_data) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();
    ddb_spectrogram_update_labels (&spectrogram);

    ddb_spectrogram_draw_data_t draw_data = {};
    ddb_spectrogram_get_draw_data (&spectrogram, 100, &draw_data);
    ASSERT_GT (draw_data.label_freq_count, 3);
    EXPECT_STREQ (draw_data.label_freq_texts[0], "20");

    ddb_spectrogram_draw_data_dealloc (&draw_data);
    ddb_spectrogram_dealloc (&spectrogram);
}

TEST (SpectrogramTests, palette_fill_starts_and_ends_with_the_gradient_colors) {
    uint8_t rgba[256 * 4];

    ddb_spectrogram_palette_fill (DDB_SPECTROGRAM_PALETTE_GRAYSCALE, rgba, 256);
    EXPECT_EQ (rgba[0], 0);
    EXPECT_EQ (rgba[3], 255);
    EXPECT_EQ (rgba[255 * 4], 255);
    EXPECT_EQ (rgba[255 * 4 + 1], 255);
    EXPECT_EQ (rgba[255 * 4 + 2], 255);
    EXPECT_EQ (rgba[255 * 4 + 3], 255);
    EXPECT_NEAR (rgba[128 * 4], 128, 1);

    ddb_spectrogram_palette_fill (DDB_SPECTROGRAM_PALETTE_MAGMA, rgba, 256);
    EXPECT_EQ (rgba[0], 0);
    EXPECT_EQ (rgba[2], 4);
    EXPECT_EQ (rgba[255 * 4], 252);
    EXPECT_EQ (rgba[255 * 4 + 1], 253);
    EXPECT_EQ (rgba[255 * 4 + 2], 191);
}

TEST (SpectrogramTests, palette_fill_works_for_every_palette_and_any_entry_count) {
    for (int palette = 0; palette < DDB_SPECTROGRAM_PALETTE_COUNT; palette++) {
        for (int count : { 1, 2, 3, 17, 256 }) {
            std::vector<uint8_t> rgba (count * 4 + 4, 0xaa);
            ddb_spectrogram_palette_fill ((ddb_spectrogram_palette_t)palette, rgba.data (), count);
            for (int i = 0; i < count; i++) {
                EXPECT_EQ (rgba[i * 4 + 3], 255) << "palette " << palette << " count " << count;
            }
            // nothing is written after the last entry
            EXPECT_EQ (rgba[count * 4], 0xaa);
        }
    }
}

TEST (SpectrogramTests, get_draw_data_copies_the_column) {
    ddb_spectrogram_t spectrogram = make_spectrogram ();

    std::vector<float> fft (kFFTSize, 0.1f);
    ddb_spectrogram_process (&spectrogram, kSampleRate, 1, fft.data (), kFFTSize);
    ddb_spectrogram_tick (&spectrogram, 0);

    ddb_spectrogram_draw_data_t draw_data = {};
    ddb_spectrogram_get_draw_data (&spectrogram, kRows, &draw_data);
    ASSERT_EQ (draw_data.row_count, kRows);
    EXPECT_NE (draw_data.values, spectrogram.column);
    EXPECT_NEAR (draw_data.values[0], 0.75f, 0.001f);
    EXPECT_NEAR (draw_data.values[kRows - 1], 0.75f, 0.001f);

    ddb_spectrogram_draw_data_dealloc (&draw_data);
    EXPECT_EQ (draw_data.values, nullptr);
    ddb_spectrogram_dealloc (&spectrogram);
}
