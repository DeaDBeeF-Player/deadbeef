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
