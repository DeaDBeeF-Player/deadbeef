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
#include <vector>
#include "../shared/analyzer/analyzer.h"

static const int kFFTSize = 8192;

static float
expected_height (const ddb_analyzer_t *analyzer, float magnitude) {
    float bound = -analyzer->db_lower_bound;
    return (20 * log10f (magnitude) + bound) / bound;
}

// With a low sample rate, the high bands clamp to the last FFT bin.
// Interpolating with the "next" bin used to read one float past the end of the FFT data buffer
// (caught by AddressSanitizer), and now must use the last bin's value.
TEST(AnalyzerTests, tick_octave_bands_last_bin_does_not_read_out_of_bounds) {
    ddb_analyzer_t analyzer = {};
    ddb_analyzer_init (&analyzer);
    analyzer.mode = DDB_ANALYZER_MODE_OCTAVE_NOTE_BANDS;

    std::vector<float> fft (kFFTSize, 0.1f);
    fft[kFFTSize - 1] = 0.5f;

    ddb_analyzer_process (&analyzer, 8000, 1, fft.data (), kFFTSize);
    ddb_analyzer_tick (&analyzer);

    ASSERT_GT (analyzer.bar_count, 0);
    const ddb_analyzer_bar_t *top = &analyzer.bars[analyzer.bar_count - 1];
    EXPECT_EQ (top->bin, kFFTSize - 1);
    EXPECT_NEAR (top->height, expected_height (&analyzer, 0.5f), 0.001f);

    ddb_analyzer_dealloc (&analyzer);
}

// A bar spanning several FFT bins must take the max over the bins of the channel being processed,
// not always from the first channel.
TEST(AnalyzerTests, tick_stereo_bar_max_uses_second_channel_data) {
    ddb_analyzer_t analyzer = {};
    ddb_analyzer_init (&analyzer);
    analyzer.mode = DDB_ANALYZER_MODE_OCTAVE_NOTE_BANDS;
    analyzer.max_of_stereo_data = 1;

    const float quiet = 0.001f;
    const float loud = 0.5f;
    std::vector<float> fft (kFFTSize * 2, quiet);

    // first pass to generate the bars
    ddb_analyzer_process (&analyzer, 44100, 2, fft.data (), kFFTSize);
    ASSERT_EQ (analyzer.channels, 2);

    // find a bar which spans more than 2 bins
    int bar_index = -1;
    for (int i = 0; i < analyzer.bar_count; i++) {
        if (analyzer.bars[i].last_bin >= analyzer.bars[i].bin + 2) {
            bar_index = i;
            break;
        }
    }
    ASSERT_NE (bar_index, -1);
    int bin = analyzer.bars[bar_index].bin;

    // put a peak in the second channel, in the span of the bar, but not in the bins used for interpolation
    fft[kFFTSize + bin + 2] = loud;

    ddb_analyzer_process (&analyzer, 44100, 2, fft.data (), kFFTSize);
    ddb_analyzer_tick (&analyzer);

    EXPECT_NEAR (analyzer.bars[bar_index].height, expected_height (&analyzer, loud), 0.001f);

    ddb_analyzer_dealloc (&analyzer);
}

// The analyzer after some frames of loud data
static void
play_loud (ddb_analyzer_t *analyzer, ddb_analyzer_mode_t mode) {
    ddb_analyzer_init (analyzer);
    analyzer->mode = mode;
    std::vector<float> fft (kFFTSize, 0.9f);
    for (int i = 0; i < 5; i++) {
        ddb_analyzer_process (analyzer, 44100, 1, fft.data (), kFFTSize);
        ddb_analyzer_tick (analyzer);
    }
    ASSERT_GT (analyzer->bar_count, 0);
    ASSERT_GT (analyzer->bars[0].height, 0.9f);
}

// The data stays loud: when a track ends, or can't be played, there may be no update with silence
static void
expect_smooth_fall_to_zero (ddb_analyzer_mode_t mode) {
    ddb_analyzer_t analyzer = {};
    play_loud (&analyzer, mode);
    EXPECT_FALSE (ddb_analyzer_is_empty (&analyzer));

    int ticks = 0;
    while (ticks < 90 && !ddb_analyzer_is_empty (&analyzer)) {
        float height = analyzer.bars[0].height;
        float peak = analyzer.bars[0].peak;
        ddb_analyzer_tick_stopped (&analyzer);
        ticks++;
        ASSERT_LE (analyzer.bars[0].peak, peak);
        ASSERT_GE (analyzer.bars[0].peak, analyzer.bars[0].height);
        if (height > 0) {
            ASSERT_LT (analyzer.bars[0].height, height);
            ASSERT_GT (analyzer.bars[0].height, height - 0.1f);
        }
    }
    EXPECT_GT (ticks, 10);
    EXPECT_LT (ticks, 90); // the time limit of the redrawing

    // the frame which is drawn at last
    ddb_analyzer_draw_data_t draw_data = {};
    ddb_analyzer_get_draw_data (&analyzer, 1000, 100, &draw_data);
    for (int i = 0; i < draw_data.bar_count; i++) {
        ASSERT_EQ (draw_data.bars[i].bar_height, 0);
        ASSERT_EQ (draw_data.bars[i].peak_ypos, 0);
    }
    ddb_analyzer_draw_data_dealloc (&draw_data);
    ddb_analyzer_dealloc (&analyzer);
}

TEST(AnalyzerTests, tick_stopped_octave_bands_fall_smoothly_to_zero) {
    expect_smooth_fall_to_zero (DDB_ANALYZER_MODE_OCTAVE_NOTE_BANDS);
}

TEST(AnalyzerTests, tick_stopped_frequencies_fall_smoothly_to_zero) {
    expect_smooth_fall_to_zero (DDB_ANALYZER_MODE_FREQUENCIES);
}

TEST(AnalyzerTests, tick_stopped_change_of_mode_shows_no_old_bars) {
    ddb_analyzer_t analyzer = {};
    play_loud (&analyzer, DDB_ANALYZER_MODE_OCTAVE_NOTE_BANDS);
    std::vector<float> silence (kFFTSize, 0.f);
    int all_bars = analyzer.bar_count;

    // half of the bars, and all of them again
    for (int step = 2; step > 0; step--) {
        analyzer.octave_bars_step = step;
        analyzer.mode_did_change = 1;
        for (int i = 0; i < 90; i++) {
            ddb_analyzer_process (&analyzer, 44100, 1, silence.data (), kFFTSize);
            ddb_analyzer_tick_stopped (&analyzer);
            if (step == 1) {
                ASSERT_TRUE (ddb_analyzer_is_empty (&analyzer));
            }
        }
    }
    EXPECT_EQ (analyzer.bar_count, all_bars);
    ddb_analyzer_dealloc (&analyzer);
}

TEST(AnalyzerTests, is_empty_before_the_first_data) {
    ddb_analyzer_t analyzer = {};
    ddb_analyzer_init (&analyzer);
    ddb_analyzer_tick_stopped (&analyzer);
    EXPECT_TRUE (ddb_analyzer_is_empty (&analyzer));
    ddb_analyzer_dealloc (&analyzer);
}
