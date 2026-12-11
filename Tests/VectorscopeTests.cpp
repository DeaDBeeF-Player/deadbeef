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
#include "../shared/vectorscope/vectorscope.h"

static const int kSampleRate = 48000;

// 50 ms at 48 kHz
static const int kFragmentFrames = 2400;

static ddb_vectorscope_t
make_vectorscope (void) {
    ddb_vectorscope_t vectorscope = {};
    ddb_vectorscope_init (&vectorscope);
    return vectorscope;
}

static std::vector<float>
make_stereo (int frames, float l, float r) {
    std::vector<float> samples (frames * 2);
    for (int i = 0; i < frames; i++) {
        samples[i * 2] = l;
        samples[i * 2 + 1] = r;
    }
    return samples;
}

TEST (VectorscopeTests, init_sets_defaults) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();

    EXPECT_EQ (vectorscope.mode, DDB_VECTORSCOPE_LISSAJOUS);
    EXPECT_FLOAT_EQ (vectorscope.gain, 1.f);
    EXPECT_EQ (vectorscope.fragment_duration, 50);
    EXPECT_EQ (vectorscope.max_points, 2048);

    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, draw_data_without_input_is_a_single_point_in_the_center) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    ddb_vectorscope_draw_data_t draw_data = {};

    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    ASSERT_EQ (draw_data.point_count, 1);
    EXPECT_FLOAT_EQ (draw_data.points[0].x, 0);
    EXPECT_FLOAT_EQ (draw_data.points[0].y, 0);
    EXPECT_FLOAT_EQ (draw_data.correlation, 0);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, process_sizes_the_buffer_by_fragment_duration) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    std::vector<float> samples = make_stereo (100, 0.f, 0.f);

    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), 100);

    EXPECT_EQ (vectorscope.sample_count, kFragmentFrames);
    EXPECT_EQ (vectorscope.channels, 2);
    EXPECT_EQ (vectorscope.samplerate, kSampleRate);

    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, lissajous_maps_left_to_x_and_right_to_y) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    ddb_vectorscope_draw_data_t draw_data = {};

    std::vector<float> samples = make_stereo (kFragmentFrames, 0.25f, -0.5f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    ASSERT_GT (draw_data.point_count, 0);
    for (int i = 0; i < draw_data.point_count; i++) {
        EXPECT_FLOAT_EQ (draw_data.points[i].x, 0.25f);
        EXPECT_FLOAT_EQ (draw_data.points[i].y, -0.5f);
    }

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, goniometer_mono_signal_is_a_vertical_line) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    vectorscope.mode = DDB_VECTORSCOPE_GONIOMETER;
    ddb_vectorscope_draw_data_t draw_data = {};

    std::vector<float> samples = make_stereo (kFragmentFrames, 0.5f, 0.5f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    for (int i = 0; i < draw_data.point_count; i++) {
        EXPECT_FLOAT_EQ (draw_data.points[i].x, 0);
        EXPECT_FLOAT_EQ (draw_data.points[i].y, 0.5f);
    }

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, goniometer_inverted_signal_is_a_horizontal_line) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    vectorscope.mode = DDB_VECTORSCOPE_GONIOMETER;
    ddb_vectorscope_draw_data_t draw_data = {};

    // R=+0.5, L=-0.5: pure side signal, to the right
    std::vector<float> samples = make_stereo (kFragmentFrames, -0.5f, 0.5f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    for (int i = 0; i < draw_data.point_count; i++) {
        EXPECT_FLOAT_EQ (draw_data.points[i].x, 0.5f);
        EXPECT_FLOAT_EQ (draw_data.points[i].y, 0);
    }

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, goniometer_full_scale_stays_inside_the_view) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    vectorscope.mode = DDB_VECTORSCOPE_GONIOMETER;
    ddb_vectorscope_draw_data_t draw_data = {};

    std::vector<float> samples = make_stereo (kFragmentFrames, 1.f, 1.f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    EXPECT_FLOAT_EQ (draw_data.points[0].x, 0);
    EXPECT_FLOAT_EQ (draw_data.points[0].y, 1.f);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, mono_input_is_displayed_as_equal_channels) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    ddb_vectorscope_draw_data_t draw_data = {};

    std::vector<float> samples (kFragmentFrames, 0.4f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 1, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    for (int i = 0; i < draw_data.point_count; i++) {
        EXPECT_FLOAT_EQ (draw_data.points[i].x, 0.4f);
        EXPECT_FLOAT_EQ (draw_data.points[i].y, 0.4f);
    }
    EXPECT_NEAR (draw_data.correlation, 1.f, 0.0001f);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, multichannel_input_uses_the_first_two_channels) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    ddb_vectorscope_draw_data_t draw_data = {};

    // 6 channels: L=0.1, R=0.2, the rest is 0.9
    std::vector<float> samples (kFragmentFrames * 6, 0.9f);
    for (int i = 0; i < kFragmentFrames; i++) {
        samples[i * 6] = 0.1f;
        samples[i * 6 + 1] = 0.2f;
    }
    ddb_vectorscope_process (&vectorscope, kSampleRate, 6, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    EXPECT_FLOAT_EQ (draw_data.points[0].x, 0.1f);
    EXPECT_FLOAT_EQ (draw_data.points[0].y, 0.2f);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, gain_scales_and_clamps_points) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    vectorscope.gain = 2.f;
    ddb_vectorscope_draw_data_t draw_data = {};

    std::vector<float> samples = make_stereo (kFragmentFrames, 0.25f, -0.75f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    EXPECT_FLOAT_EQ (draw_data.points[0].x, 0.5f);
    EXPECT_FLOAT_EQ (draw_data.points[0].y, -1.f);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, points_are_decimated_to_max_points_keeping_the_newest_frame) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    vectorscope.max_points = 100;
    ddb_vectorscope_draw_data_t draw_data = {};

    // L is a ramp from 0 to ~1 over the fragment, R is silent
    std::vector<float> samples (kFragmentFrames * 2, 0.f);
    for (int i = 0; i < kFragmentFrames; i++) {
        samples[i * 2] = (float)i / (kFragmentFrames - 1);
    }
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    ASSERT_EQ (draw_data.point_count, 100);
    EXPECT_FLOAT_EQ (draw_data.points[0].x, 0);
    EXPECT_FLOAT_EQ (draw_data.points[99].x, 1.f);
    for (int i = 1; i < draw_data.point_count; i++) {
        EXPECT_GT (draw_data.points[i].x, draw_data.points[i - 1].x);
    }

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, fewer_frames_than_max_points_are_not_decimated) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    vectorscope.max_points = 5000;
    ddb_vectorscope_draw_data_t draw_data = {};

    std::vector<float> samples = make_stereo (kFragmentFrames, 0.1f, 0.1f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    EXPECT_EQ (draw_data.point_count, kFragmentFrames);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, process_appends_new_frames_at_the_end_of_the_buffer) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    ddb_vectorscope_draw_data_t draw_data = {};

    std::vector<float> first = make_stereo (kFragmentFrames, 0.1f, 0.1f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, first.data (), kFragmentFrames);
    std::vector<float> second = make_stereo (100, 0.7f, 0.7f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, second.data (), 100);

    vectorscope.max_points = kFragmentFrames;
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    ASSERT_EQ (draw_data.point_count, kFragmentFrames);
    EXPECT_FLOAT_EQ (draw_data.points[0].x, 0.1f);
    EXPECT_FLOAT_EQ (draw_data.points[kFragmentFrames - 100 - 1].x, 0.1f);
    EXPECT_FLOAT_EQ (draw_data.points[kFragmentFrames - 100].x, 0.7f);
    EXPECT_FLOAT_EQ (draw_data.points[kFragmentFrames - 1].x, 0.7f);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, process_with_more_frames_than_the_buffer_keeps_the_tail) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    ddb_vectorscope_draw_data_t draw_data = {};

    int frames = kFragmentFrames * 2;
    std::vector<float> samples = make_stereo (frames, 0.2f, 0.2f);
    for (int i = kFragmentFrames; i < frames; i++) {
        samples[i * 2] = 0.9f;
        samples[i * 2 + 1] = 0.9f;
    }
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), frames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    EXPECT_FLOAT_EQ (draw_data.points[0].x, 0.9f);
    EXPECT_FLOAT_EQ (draw_data.points[draw_data.point_count - 1].x, 0.9f);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, correlation_is_plus_one_for_identical_channels) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    ddb_vectorscope_draw_data_t draw_data = {};

    std::vector<float> samples (kFragmentFrames * 2);
    for (int i = 0; i < kFragmentFrames; i++) {
        float value = sinf (i * 0.1f) * 0.8f;
        samples[i * 2] = value;
        samples[i * 2 + 1] = value;
    }
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    EXPECT_NEAR (draw_data.correlation, 1.f, 0.0001f);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, correlation_is_minus_one_for_inverted_channels) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    ddb_vectorscope_draw_data_t draw_data = {};

    std::vector<float> samples (kFragmentFrames * 2);
    for (int i = 0; i < kFragmentFrames; i++) {
        float value = sinf (i * 0.1f) * 0.8f;
        samples[i * 2] = value;
        samples[i * 2 + 1] = -value;
    }
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    EXPECT_NEAR (draw_data.correlation, -1.f, 0.0001f);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, correlation_is_near_zero_for_quadrature_channels) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    ddb_vectorscope_draw_data_t draw_data = {};

    // 90 degrees phase shift: a circle in the Lissajous mode, uncorrelated
    std::vector<float> samples (kFragmentFrames * 2);
    for (int i = 0; i < kFragmentFrames; i++) {
        float phase = i * 2.f * (float)M_PI * 1000.f / kSampleRate;
        samples[i * 2] = sinf (phase);
        samples[i * 2 + 1] = cosf (phase);
    }
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    EXPECT_NEAR (draw_data.correlation, 0.f, 0.01f);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, correlation_ignores_gain_and_is_zero_for_silence) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    vectorscope.gain = 4.f;
    ddb_vectorscope_draw_data_t draw_data = {};

    std::vector<float> samples = make_stereo (kFragmentFrames, 0.f, 0.f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), kFragmentFrames);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    EXPECT_FLOAT_EQ (draw_data.correlation, 0);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, clear_replaces_samples_with_silence_keeping_the_format) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    ddb_vectorscope_draw_data_t draw_data = {};

    std::vector<float> samples = make_stereo (kFragmentFrames, 0.5f, 0.5f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), kFragmentFrames);
    ddb_vectorscope_clear (&vectorscope);
    ddb_vectorscope_get_draw_data (&vectorscope, &draw_data);

    EXPECT_EQ (vectorscope.sample_count, kFragmentFrames);
    EXPECT_EQ (vectorscope.channels, 2);
    for (int i = 0; i < draw_data.point_count; i++) {
        EXPECT_FLOAT_EQ (draw_data.points[i].x, 0);
        EXPECT_FLOAT_EQ (draw_data.points[i].y, 0);
    }
    EXPECT_FLOAT_EQ (draw_data.correlation, 0);

    ddb_vectorscope_draw_data_dealloc (&draw_data);
    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, clear_without_input_does_not_crash) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();

    ddb_vectorscope_clear (&vectorscope);

    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, format_change_reallocates_the_buffer) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();

    std::vector<float> samples = make_stereo (1000, 0.5f, 0.5f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), 1000);
    ASSERT_EQ (vectorscope.sample_count, kFragmentFrames);

    ddb_vectorscope_process (&vectorscope, 96000, 2, samples.data (), 1000);
    EXPECT_EQ (vectorscope.sample_count, 4800);
    EXPECT_EQ (vectorscope.samplerate, 96000);

    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, fragment_duration_change_resizes_the_buffer) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();

    std::vector<float> samples = make_stereo (1000, 0.5f, 0.5f);
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), 1000);

    vectorscope.fragment_duration = 20;
    ddb_vectorscope_process (&vectorscope, kSampleRate, 2, samples.data (), 1000);

    EXPECT_EQ (vectorscope.sample_count, 960);

    ddb_vectorscope_dealloc (&vectorscope);
}

TEST (VectorscopeTests, invalid_format_is_ignored) {
    ddb_vectorscope_t vectorscope = make_vectorscope ();
    float sample[2] = { 0.5f, 0.5f };

    ddb_vectorscope_process (&vectorscope, kSampleRate, 0, sample, 1);
    ddb_vectorscope_process (&vectorscope, 0, 2, sample, 1);

    EXPECT_EQ (vectorscope.sample_count, 0);
    EXPECT_EQ (vectorscope.samples, nullptr);

    ddb_vectorscope_dealloc (&vectorscope);
}
