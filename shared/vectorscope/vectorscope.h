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

#ifndef vectorscope_h
#define vectorscope_h

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    /// L on the X axis, R on the Y axis
    DDB_VECTORSCOPE_LISSAJOUS,

    /// Lissajous rotated by 45 degrees: S=(R-L)/2 on the X axis, M=(L+R)/2 on the Y axis. A mono signal is a vertical line.
    DDB_VECTORSCOPE_GONIOMETER,
} ddb_vectorscope_mode_t;

typedef struct {
    float x, y;
} ddb_vectorscope_point_t;

typedef struct {
    /// Points in the view space: -1..1, X to the right, Y up. Ordered from the oldest to the newest sample.
    ddb_vectorscope_point_t *points;
    int point_count;

    /// Number of points allocated in @c points
    int point_capacity;

    /// Phase correlation of the L and R channels: +1 mono, 0 uncorrelated, -1 inverted. 0 for silence.
    float correlation;
} ddb_vectorscope_draw_data_t;

typedef struct {
    // Settings

    ddb_vectorscope_mode_t mode;

    /// Amplitude multiplier, 1 by default. Points outside of the view are clamped to the edges.
    float gain;

    /// Duration of the displayed audio fragment, ms. Default is 50.
    int fragment_duration;

    /// Upper limit for the number of points to draw, the samples are decimated evenly if there are more. Default is 2048.
    int max_points;

    // State

    int samplerate;

    /// Channel count of the incoming audio. Mono is displayed as L=R, only the first 2 channels are used otherwise.
    int channels;

    /// Number of frames in @c samples
    int sample_count;

    /// Stereo frames (L, R), @c sample_count * 2 floats
    float *samples;
} ddb_vectorscope_t;

ddb_vectorscope_t *
ddb_vectorscope_alloc (void);

ddb_vectorscope_t *
ddb_vectorscope_init (ddb_vectorscope_t *vectorscope);

void
ddb_vectorscope_dealloc (ddb_vectorscope_t *vectorscope);

void
ddb_vectorscope_free (ddb_vectorscope_t *vectorscope);

/// Append the samples (interleaved, @c channels per frame) to the buffer of the latest @c fragment_duration ms
void
ddb_vectorscope_process (ddb_vectorscope_t *vectorscope, int samplerate, int channels, const float *samples, int sample_count);

/// Replace the buffered samples with silence, keeping the format
void
ddb_vectorscope_clear (ddb_vectorscope_t *vectorscope);

/// Generate the points and the correlation for the buffered samples. Reuses the allocated @c draw_data.
void
ddb_vectorscope_get_draw_data (ddb_vectorscope_t *vectorscope, ddb_vectorscope_draw_data_t *draw_data);

void
ddb_vectorscope_draw_data_dealloc (ddb_vectorscope_draw_data_t *draw_data);

#ifdef __cplusplus
}
#endif

#endif /* vectorscope_h */
