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
#include "../shared/visrender/scope_render.h"
#include "../shared/visrender/spectrogram_render.h"
#include "../shared/visrender/spectrum_render.h"
#include "../shared/visrender/vectorscope_render.h"
#include "../shared/visrender/visrender.h"

static const uint32_t kBlack = 0xff000000;
static const uint32_t kWhite = 0xffffffff;

namespace {
struct Image {
    std::vector<uint32_t> pixels;
    ddb_vis_surface_t surface;

    Image (int width, int height)
        : pixels (width * height, kBlack) {
        surface = { pixels.data (), width, height, (int)(width * sizeof (uint32_t)) };
    }

    uint32_t
    at (int x, int y) {
        return pixels[y * surface.width + x];
    }
};
}

TEST (VisRenderTests, rgb_packs_clamped_components) {
    EXPECT_EQ (ddb_vis_rgb (1, 0, 0), 0xffff0000u);
    EXPECT_EQ (ddb_vis_rgb (-1, 2, NAN), 0xff00ff00u);
}

TEST (VisRenderTests, blend_extremes_give_the_inputs) {
    EXPECT_EQ (ddb_vis_blend (kWhite, kBlack, 0), kBlack);
    EXPECT_EQ (ddb_vis_blend (kWhite, kBlack, 1), kWhite);
    EXPECT_EQ (ddb_vis_blend (kWhite, kBlack, 0.5f), 0xff808080u);
}

TEST (VisRenderTests, fill_rect_antialiases_fractional_edges) {
    Image image (4, 1);
    ddb_vis_fill_rect (&image.surface, 0.5f, 0, 2, 1, kWhite, 1);
    EXPECT_EQ (image.at (0, 0), 0xff808080u);
    EXPECT_EQ (image.at (1, 0), kWhite);
    EXPECT_EQ (image.at (2, 0), 0xff808080u);
    EXPECT_EQ (image.at (3, 0), kBlack);
}

TEST (VisRenderTests, fill_rect_outside_of_surface_is_clipped) {
    Image image (2, 2);
    ddb_vis_fill_rect (&image.surface, -10, -10, 100, 100, kWhite, 1);
    ddb_vis_fill_rect (&image.surface, 5, 5, 1, 1, kBlack, 1);
    ddb_vis_fill_rect (&image.surface, 0, 0, NAN, 1, kBlack, 1);
    EXPECT_EQ (image.at (0, 0), kWhite);
    EXPECT_EQ (image.at (1, 1), kWhite);
}

TEST (VisRenderTests, dashed_line_leaves_gaps) {
    Image image (6, 1);
    ddb_vis_hline_dashed (&image.surface, 0, 6, 0.5f, 1, 1, 2, kWhite, 1);
    EXPECT_EQ (image.at (0, 0), kWhite);
    EXPECT_EQ (image.at (1, 0), kBlack);
    EXPECT_EQ (image.at (2, 0), kBlack);
    EXPECT_EQ (image.at (3, 0), kWhite);
}

TEST (VisRenderTests, overlapping_lines_of_one_mask_do_not_accumulate) {
    Image image (8, 3);
    ddb_vis_mask_t mask = {};
    ddb_vis_mask_reset (&mask, 8, 3);
    ddb_vis_mask_add_line (&mask, 1, 1.5f, 7, 1.5f, 1);
    ddb_vis_mask_add_line (&mask, 1, 1.5f, 7, 1.5f, 1);
    ddb_vis_mask_composite (&mask, &image.surface, kWhite, 0.5f);
    EXPECT_EQ (image.at (4, 1), 0xff808080u);
    EXPECT_EQ (image.at (4, 0), kBlack);
    ddb_vis_mask_dealloc (&mask);
}

TEST (VisRenderTests, scope_draws_the_minmax_range_of_every_channel) {
    Image image (2, 8);
    ddb_scope_point_t points[4] = { { 1, 2 }, { 1, 2 }, { 5, 6 }, { -10, 100 } };
    ddb_scope_draw_data_t data = { DDB_SCOPE_MULTICHANNEL, 2, 2, points };
    ddb_scope_render (&image.surface, &data, kWhite, kBlack);
    EXPECT_EQ (image.at (0, 0), kBlack);
    EXPECT_EQ (image.at (0, 1), kWhite);
    EXPECT_EQ (image.at (0, 2), kWhite);
    EXPECT_EQ (image.at (0, 3), kBlack);
    EXPECT_EQ (image.at (0, 5), kWhite);
    // out of range values are clamped to the surface
    EXPECT_EQ (image.at (1, 0), kWhite);
    EXPECT_EQ (image.at (1, 7), kWhite);
}

TEST (VisRenderTests, scope_with_more_points_than_width_is_clipped) {
    Image image (1, 4);
    ddb_scope_point_t points[3] = { { 1, 1 }, { 2, 2 }, { 3, 3 } };
    ddb_scope_draw_data_t data = { DDB_SCOPE_MONO, 1, 3, points };
    ddb_scope_render (&image.surface, &data, kWhite, kBlack);
    EXPECT_EQ (image.at (0, 1), kWhite);
    EXPECT_EQ (image.at (0, 2), kBlack);
}

TEST (VisRenderTests, touching_rects_of_one_mask_leave_no_seam) {
    Image image (4, 1);
    ddb_vis_mask_t mask = {};
    ddb_vis_mask_reset (&mask, 4, 1);
    ddb_vis_mask_add_rect (&mask, 0, 0, 1.5f, 1);
    ddb_vis_mask_add_rect (&mask, 1.5f, 0, 1.5f, 1);
    ddb_vis_mask_composite (&mask, &image.surface, kWhite, 1);
    EXPECT_EQ (image.at (1, 0), kWhite);
    EXPECT_EQ (image.at (2, 0), kWhite);
    EXPECT_EQ (image.at (3, 0), kBlack);
    ddb_vis_mask_dealloc (&mask);
}

TEST (VisRenderTests, spectrum_bars_and_peaks_grow_from_the_bar_bottom) {
    Image image (4, 10);
    ddb_analyzer_draw_bar_t bar = { 1, 8, 4 };
    ddb_analyzer_draw_data_t data = {};
    data.mode = DDB_ANALYZER_MODE_OCTAVE_NOTE_BANDS;
    data.bar_count = 1;
    data.bars = &bar;
    data.bar_width = 2;
    ddb_spectrum_render_params_t params = {};
    params.background_color = kBlack;
    params.bar_color = kWhite;
    params.peak_color = 0xffff0000;
    params.bar_bottom = 10;
    params.scale = 1;
    params.line_width = 1;
    ddb_vis_mask_t mask = {};
    ddb_spectrum_render (&image.surface, &data, &params, &mask);
    EXPECT_EQ (image.at (0, 9), kBlack);
    EXPECT_EQ (image.at (1, 9), kWhite);
    EXPECT_EQ (image.at (2, 6), kWhite);
    EXPECT_EQ (image.at (1, 5), kBlack);
    EXPECT_EQ (image.at (1, 1), 0xffff0000u);
    ddb_vis_mask_dealloc (&mask);
}

TEST (VisRenderTests, blit_is_clipped_to_the_surface) {
    Image image (3, 3);
    Image source (2, 2);
    source.pixels = { kWhite, kWhite, kWhite, 0xffff0000 };
    source.surface.pixels = source.pixels.data ();
    ddb_vis_blit (&image.surface, &source.surface, -1, -1);
    ddb_vis_blit (&image.surface, &source.surface, 2, 2);
    ddb_vis_blit (&image.surface, &source.surface, 5, 0);
    EXPECT_EQ (image.at (0, 0), 0xffff0000u);
    EXPECT_EQ (image.at (1, 0), kBlack);
    EXPECT_EQ (image.at (2, 2), kWhite);
}

TEST (VisRenderTests, mask_steep_and_shallow_lines_have_no_gaps) {
    ddb_vis_mask_t mask = {};
    ddb_vis_mask_reset (&mask, 64, 64);
    ddb_vis_mask_add_line (&mask, 0.5f, 0.5f, 3.5f, 63.5f, 1);
    ddb_vis_mask_add_line (&mask, 0.5f, 0.5f, 63.5f, 3.5f, 1);
    Image image (64, 64);
    ddb_vis_mask_composite (&mask, &image.surface, kWhite, 1);
    for (int i = 0; i < 64; i++) {
        int rowSum = 0;
        int columnSum = 0;
        for (int j = 0; j < 4; j++) {
            rowSum += image.at (j, i) & 0xff;
            columnSum += image.at (i, j) & 0xff;
        }
        EXPECT_GT (rowSum, 100);
        EXPECT_GT (columnSum, 100);
    }
    ddb_vis_mask_dealloc (&mask);
}

TEST (VisRenderTests, vectorscope_single_point_is_a_dot_in_the_center) {
    Image image (9, 9);
    ddb_vectorscope_point_t point = { 0, 0 };
    ddb_vectorscope_draw_data_t data = {};
    data.points = &point;
    data.point_count = 1;
    ddb_vectorscope_render_params_t params = { kBlack, kWhite, 1, 1, 1 };
    ddb_vis_mask_t mask = {};
    ddb_vectorscope_render_trace (&image.surface, &data, &params, &mask);
    EXPECT_EQ (image.at (4, 4), kWhite);
    EXPECT_EQ (image.at (6, 4), kBlack);
    ddb_vis_mask_dealloc (&mask);
}

TEST (VisRenderTests, vectorscope_overlapping_segments_do_not_accumulate) {
    Image image (9, 9);
    ddb_vectorscope_point_t points[3] = { { -0.5f, 0 }, { 0.5f, 0 }, { -0.5f, 0 } };
    ddb_vectorscope_draw_data_t data = {};
    data.points = points;
    data.point_count = 3;
    ddb_vectorscope_render_params_t params = { kBlack, kWhite, 1, 0.5f, 1 };
    ddb_vis_mask_t mask = {};
    ddb_vectorscope_render_trace (&image.surface, &data, &params, &mask);
    EXPECT_EQ (image.at (4, 4), 0xff808080u);
    ddb_vis_mask_dealloc (&mask);
}

TEST (VisRenderTests, vectorscope_previous_trace_fades_towards_the_background) {
    Image image (9, 9);
    image.pixels[0] = kWhite;
    ddb_vectorscope_draw_data_t data = {};
    ddb_vectorscope_render_params_t params = { kBlack, kWhite, 1, 1, 0 };
    ddb_vis_mask_t mask = {};
    ddb_vectorscope_render_trace (&image.surface, &data, &params, &mask);
    EXPECT_EQ (image.at (0, 0), kWhite);
    params.fade = 0.5f;
    ddb_vectorscope_render_trace (&image.surface, &data, &params, &mask);
    EXPECT_EQ (image.at (0, 0), 0xff808080u);
    params.fade = 1;
    ddb_vectorscope_render_trace (&image.surface, &data, &params, &mask);
    EXPECT_EQ (image.at (0, 0), kBlack);
    ddb_vis_mask_dealloc (&mask);
}

// 2000 ms of persistence at 30 fps: a single step is less than half of a level near the target
TEST (VisRenderTests, fade_reaches_the_color_exactly_from_both_sides) {
    const float alpha = 1 - expf (-1.f / 30 / 2);
    const uint32_t targets[] = { kBlack, kWhite, 0xff1e8001u };
    const uint32_t sources[] = { kBlack, kWhite, 0xff1f7f00u, 0xffc80ac8u };
    for (uint32_t target : targets) {
        for (uint32_t source : sources) {
            Image image (1, 1);
            image.pixels[0] = source;
            for (uint32_t step = 0; step < 2000; step++) {
                uint32_t previous = image.pixels[0];
                ddb_vis_fade (&image.surface, target, alpha, step);
                for (int shift = 0; shift < 24; shift += 8) {
                    int goal = (target >> shift) & 0xff;
                    int before = (previous >> shift) & 0xff;
                    int after = (image.pixels[0] >> shift) & 0xff;
                    // towards the target, never past it
                    ASSERT_LE (abs (goal - after), abs (goal - before));
                    ASSERT_GE ((goal - after) * (goal - before), 0);
                }
            }
            EXPECT_EQ (image.pixels[0], target);
        }
    }
}

TEST (VisRenderTests, fade_speed_follows_the_persistence_time) {
    const float alpha = 1 - expf (-1.f / 30 / 2);
    // the alpha is applied in units of 1/256
    const float per_step = 1 - floorf (alpha * 256 + 0.5f) / 256;
    Image image (1, 1);
    image.pixels[0] = kWhite;
    for (uint32_t step = 0; step < 240; step++) {
        ddb_vis_fade (&image.surface, kBlack, alpha, step);
        EXPECT_NEAR ((int)(image.pixels[0] & 0xff), 255 * powf (per_step, step + 1.f), 3);
    }
}

TEST (VisRenderTests, vectorscope_graticule_stays_inside_of_the_plot) {
    Image image (24, 24);
    ddb_vis_mask_t mask = {};
    ddb_vectorscope_render_graticule (&image.surface, 12, 12, 8, 1, &mask);
    const uint32_t line = ddb_vis_blend (kWhite, kBlack, 0.15f);
    EXPECT_EQ (image.at (6, 12), line); // horizontal axis
    EXPECT_EQ (image.at (12, 6), line); // vertical axis
    EXPECT_EQ (image.at (4, 7), line); // frame
    EXPECT_EQ (image.at (19, 7), line);
    for (int i = 0; i < 24; i++) {
        EXPECT_EQ (image.at (i, 3), kBlack);
        EXPECT_EQ (image.at (i, 20), kBlack);
        EXPECT_EQ (image.at (3, i), kBlack);
        EXPECT_EQ (image.at (20, i), kBlack);
    }
    ddb_vis_mask_dealloc (&mask);
}

TEST (VisRenderTests, spectrogram_history_resize_keeps_the_newest_columns_at_the_right) {
    ddb_spectrogram_history_t history = {};
    ddb_spectrogram_history_resize (&history, 3, 1);
    for (float value : { 0.2f, 0.4f, 0.6f, 0.8f }) {
        ddb_spectrogram_history_append (&history, &value, 1, 1);
    }

    EXPECT_EQ (ddb_spectrogram_history_resize (&history, 2, 1), 1);
    EXPECT_EQ (history.levels[0], 153);
    EXPECT_EQ (history.levels[1], 204);

    ddb_spectrogram_history_resize (&history, 3, 1);
    EXPECT_EQ (history.levels[0], 0);
    EXPECT_EQ (history.levels[1], 153);
    EXPECT_EQ (history.levels[2], 204);

    // a different height clears the history
    ddb_spectrogram_history_resize (&history, 3, 2);
    for (int i = 0; i < 6; i++) {
        EXPECT_EQ (history.levels[i], 0);
    }
    ddb_spectrogram_history_dealloc (&history);
}

TEST (VisRenderTests, spectrogram_image_has_the_oldest_column_left_and_the_first_row_at_the_bottom) {
    ddb_spectrogram_history_t history = {};
    ddb_spectrogram_history_resize (&history, 3, 2);
    const float low_loud[] = { 2, -1 }; // out of range values are clamped
    const float high_loud[] = { 0, 1 };
    ddb_spectrogram_history_append (&history, low_loud, 2, 3);
    ddb_spectrogram_history_append (&history, high_loud, 2, 1);
    // a column of a different height is ignored
    EXPECT_EQ (ddb_spectrogram_history_append (&history, high_loud, 1, 1), 0);

    ddb_spectrogram_colors_t colors = {};
    const float background[3] = { 0, 0, 0 };
    ddb_spectrogram_colors_update (&colors, DDB_SPECTROGRAM_PALETTE_GRAYSCALE, background);

    Image image (3, 2);
    ddb_spectrogram_render_image (&image.surface, &history, &colors);
    EXPECT_EQ (image.at (0, 1), kWhite);
    EXPECT_EQ (image.at (0, 0), kBlack);
    EXPECT_EQ (image.at (2, 0), kWhite);
    EXPECT_EQ (image.at (2, 1), kBlack);
    ddb_spectrogram_history_dealloc (&history);
}

TEST (VisRenderTests, spectrogram_silence_has_the_background_color) {
    ddb_spectrogram_colors_t colors = {};
    const float background[3] = { 1, 0, 0 };
    EXPECT_EQ (ddb_spectrogram_colors_update (&colors, DDB_SPECTROGRAM_PALETTE_GRAYSCALE, background), 1);
    EXPECT_EQ (colors.lut[0], 0xffff0000u);
    // the palette takes over above 3% of the range
    EXPECT_EQ (colors.lut[128], 0xff808080u);
    EXPECT_EQ (colors.lut[255], kWhite);
    EXPECT_EQ (ddb_spectrogram_colors_update (&colors, DDB_SPECTROGRAM_PALETTE_GRAYSCALE, background), 0);
}

TEST (VisRenderTests, spectrogram_grid_is_dashed_and_the_lowest_line_stays_inside) {
    Image image (6, 4);
    const float positions[] = { 0, 3, 10 };
    ddb_spectrogram_render_grid (&image.surface, positions, 3, 1, 1);

    uint32_t line = ddb_vis_blend (kWhite, kBlack, 0.2f);
    for (int y : { 1, 3 }) {
        EXPECT_EQ (image.at (0, y), line);
        EXPECT_EQ (image.at (1, y), kBlack);
        EXPECT_EQ (image.at (2, y), kBlack);
        EXPECT_EQ (image.at (3, y), line);
    }
    EXPECT_EQ (image.at (0, 0), kBlack);
    EXPECT_EQ (image.at (0, 2), kBlack);
}

TEST (VisRenderTests, spectrogram_grid_scaled_lowest_line_stays_inside) {
    Image image (6, 8);
    const float positions[] = { 0 };
    ddb_spectrogram_render_grid (&image.surface, positions, 1, 2, 2);

    uint32_t line = ddb_vis_blend (kWhite, kBlack, 0.2f);
    EXPECT_EQ (image.at (0, 5), kBlack);
    EXPECT_EQ (image.at (0, 6), line);
    EXPECT_EQ (image.at (0, 7), line);
}

// The number of frames until the timer stops, at most 1000
static int
count_ticks (ddb_vis_timer_t *timer, ddb_playback_state_t state, int fading_ticks) {
    int count = 0;
    while (count < 1000 && ddb_vis_timer_tick (timer, state, count < fading_ticks)) {
        count++;
    }
    return count;
}

TEST (VisRenderTests, timer_runs_while_playing) {
    ddb_vis_timer_t timer = {};
    EXPECT_TRUE (ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_PLAYING, 0));
    EXPECT_EQ (count_ticks (&timer, DDB_PLAYBACK_STATE_PLAYING, 0), 1000);
}

TEST (VisRenderTests, timer_after_stop_runs_until_everything_has_faded) {
    ddb_vis_timer_t timer = {};
    ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_PLAYING, 0);
    EXPECT_EQ (count_ticks (&timer, DDB_PLAYBACK_STATE_STOPPED, 40), 40);
    EXPECT_FALSE (ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_STOPPED, 0));
}

TEST (VisRenderTests, timer_after_stop_has_a_time_limit) {
    ddb_vis_timer_t timer = {};
    ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_PLAYING, 1);
    EXPECT_TRUE (ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_STOPPED, 1));
    EXPECT_EQ (count_ticks (&timer, DDB_PLAYBACK_STATE_STOPPED, 1000), 89);
    EXPECT_FALSE (ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_STOPPED, 1));
}

TEST (VisRenderTests, timer_pause_keeps_the_picture_and_the_stop_after_it_fades) {
    ddb_vis_timer_t timer = {};
    ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_PLAYING, 1);
    EXPECT_EQ (count_ticks (&timer, DDB_PLAYBACK_STATE_PAUSED, 0), 89);
    EXPECT_FALSE (ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_PAUSED, 1));
    // the time has run out during the pause
    EXPECT_TRUE (ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_STOPPED, 1));
    EXPECT_EQ (count_ticks (&timer, DDB_PLAYBACK_STATE_STOPPED, 40), 40);
}

// Hidden while it fades: the timer is stopped, and the rest follows when the picture is visible again
TEST (VisRenderTests, timer_continues_an_interrupted_fade) {
    ddb_vis_timer_t timer = {};
    ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_PLAYING, 1);
    ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_STOPPED, 1);
    for (int i = 0; i < 30; i++) {
        EXPECT_TRUE (ddb_vis_timer_tick (&timer, DDB_PLAYBACK_STATE_STOPPED, 1));
    }
    EXPECT_TRUE (ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_STOPPED, 1));
    EXPECT_EQ (count_ticks (&timer, DDB_PLAYBACK_STATE_STOPPED, 1000), 59);
}

TEST (VisRenderTests, timer_does_not_run_before_the_first_playback) {
    ddb_vis_timer_t timer = {};
    EXPECT_FALSE (ddb_vis_timer_start (&timer, DDB_PLAYBACK_STATE_STOPPED, 1));
}

TEST (VisRenderTests, mask_reset_forgets_the_previous_shape) {
    Image image (8, 8);
    ddb_vis_mask_t mask = {};
    ddb_vis_mask_reset (&mask, 8, 8);
    ddb_vis_mask_add_circle (&mask, 4, 4, 3, 1);
    ddb_vis_mask_add_line (&mask, -100, -100, 100, 100, 1);
    ddb_vis_mask_reset (&mask, 8, 8);
    ddb_vis_mask_composite (&mask, &image.surface, kWhite, 1);
    for (uint32_t pixel : image.pixels) {
        EXPECT_EQ (pixel, kBlack);
    }
    ddb_vis_mask_dealloc (&mask);
}
