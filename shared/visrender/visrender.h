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

// Software rendering of the visualizations: the pixel buffer, and the primitives which draw into it; and when to redraw.

#ifndef visrender_h
#define visrender_h

#include <deadbeef/deadbeef.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/// A pixel buffer owned by the caller. A pixel is a native endian 0xAARRGGBB value (cairo's ARGB32/RGB24,
/// CoreGraphics' 32Little), row 0 is the top one. Everything drawn into it is opaque.
typedef struct {
    uint32_t *pixels;
    int width;
    int height;
    /// Bytes per row
    int stride;
} ddb_vis_surface_t;

/// Coverage of a shape which consists of several parts: the parts which overlap don't add up.
/// A zero initialized structure is an empty mask of zero size.
typedef struct {
    uint8_t *values;
    int width;
    int height;
    int capacity;
    // the touched area, empty if x1 <= x0
    int x0, y0, x1, y1;
} ddb_vis_mask_t;

/// Opaque color from the components in the range 0..1
uint32_t
ddb_vis_rgb (float red, float green, float blue);

/// @c color over @c background, with the opacity @c alpha in the range 0..1
uint32_t
ddb_vis_blend (uint32_t color, uint32_t background, float alpha);

static inline uint32_t *
ddb_vis_row (const ddb_vis_surface_t *surface, int y) {
    return (uint32_t *)((uint8_t *)surface->pixels + (size_t)y * surface->stride);
}

void
ddb_vis_fill (const ddb_vis_surface_t *surface, uint32_t color);

/// Blend the whole surface towards @c color, by @c alpha in the range 0..1, for fading it out over many calls:
/// pass the number of the call in @c step, incremented every time. Repeated fading reaches the color exactly.
void
ddb_vis_fade (const ddb_vis_surface_t *surface, uint32_t color, float alpha, uint32_t step);

/// Copy @c source to the position @c x, @c y of the surface, clipped to the surface
void
ddb_vis_blit (const ddb_vis_surface_t *surface, const ddb_vis_surface_t *source, int x, int y);

/// Anti-aliased rectangle, clipped to the surface
void
ddb_vis_fill_rect (const ddb_vis_surface_t *surface, float x, float y, float width, float height, uint32_t color, float alpha);

/// Horizontal dashed line from @c x0 to @c x1, centered at @c y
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
    float alpha);

/// Empty the mask, and give it the specified size
void
ddb_vis_mask_reset (ddb_vis_mask_t *mask, int width, int height);

/// Add a line segment with round caps. Equal end points make a dot.
void
ddb_vis_mask_add_line (ddb_vis_mask_t *mask, float x0, float y0, float x1, float y1, float thickness);

/// Add an anti-aliased rectangle. Unlike the lines, the coverage of the rectangles adds up, so that rectangles which
/// touch each other leave no seam.
void
ddb_vis_mask_add_rect (ddb_vis_mask_t *mask, float x, float y, float width, float height);

/// Add a circle outline
void
ddb_vis_mask_add_circle (ddb_vis_mask_t *mask, float cx, float cy, float radius, float thickness);

/// Draw the mask with the color. The mask has the size of the surface.
void
ddb_vis_mask_composite (const ddb_vis_mask_t *mask, const ddb_vis_surface_t *surface, uint32_t color, float alpha);

void
ddb_vis_mask_dealloc (ddb_vis_mask_t *mask);

/// Decides for how long a visualization is redrawn by its timer, at 30 frames per second: while playing, and afterwards
/// until everything has faded, or for 3 seconds, whatever comes first.
/// A zero initialized structure is the one of a visualization which has never been played.
typedef struct {
    int ticks_left;
    int was_playing; // or paused, since the last stop
} ddb_vis_timer_t;

/// Call it when the playback state or the visibility may have changed, also when nothing is visible.
/// Returns 1 if the timer must run. If it doesn't run and this returns 0, one frame is enough.
/// @c is_fading is whether there's still something in the picture which fades after the stop.
int
ddb_vis_timer_start (ddb_vis_timer_t *timer, ddb_playback_state_t state, int is_fading);

/// Call it for every tick, before the frame is drawn. Returns 0 if the last frame was the final one: stop the timer.
int
ddb_vis_timer_tick (ddb_vis_timer_t *timer, ddb_playback_state_t state, int is_fading);

#ifdef __cplusplus
}
#endif

#endif /* visrender_h */
