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

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "vectorscope.h"

#define DEFAULT_FRAGMENT_DURATION 50
#define DEFAULT_MAX_POINTS 2048

#pragma mark - Public

ddb_vectorscope_t *
ddb_vectorscope_alloc (void) {
    return calloc (1, sizeof (ddb_vectorscope_t));
}

ddb_vectorscope_t *
ddb_vectorscope_init (ddb_vectorscope_t *vectorscope) {
    vectorscope->mode = DDB_VECTORSCOPE_LISSAJOUS;
    vectorscope->gain = 1.f;
    vectorscope->fragment_duration = DEFAULT_FRAGMENT_DURATION;
    vectorscope->max_points = DEFAULT_MAX_POINTS;
    return vectorscope;
}

void
ddb_vectorscope_dealloc (ddb_vectorscope_t *vectorscope) {
    free (vectorscope->samples);
    memset (vectorscope, 0, sizeof (ddb_vectorscope_t));
}

void
ddb_vectorscope_free (ddb_vectorscope_t *vectorscope) {
    free (vectorscope);
}

void
ddb_vectorscope_process (
    ddb_vectorscope_t *restrict vectorscope,
    int samplerate,
    int channels,
    const float *restrict samples,
    int sample_count) {
    if (channels <= 0 || samplerate <= 0) {
        return;
    }

    if (vectorscope->fragment_duration <= 0) {
        vectorscope->fragment_duration = DEFAULT_FRAGMENT_DURATION;
    }

    int fragment_sample_count = (int)((float)vectorscope->fragment_duration / 1000.f * samplerate);
    if (fragment_sample_count < 1) {
        fragment_sample_count = 1;
    }

    if (channels != vectorscope->channels || samplerate != vectorscope->samplerate
        || fragment_sample_count != vectorscope->sample_count || vectorscope->samples == NULL) {
        free (vectorscope->samples);
        vectorscope->samples = calloc ((size_t)fragment_sample_count * 2, sizeof (float));
        vectorscope->sample_count = fragment_sample_count;
        vectorscope->channels = channels;
        vectorscope->samplerate = samplerate;
    }

    // Input larger than the buffer: only the tail is used.
    if (sample_count > vectorscope->sample_count) {
        samples += (size_t)(sample_count - vectorscope->sample_count) * channels;
        sample_count = vectorscope->sample_count;
    }

    // Make room for the new frames at the end
    int keep = vectorscope->sample_count - sample_count;
    if (keep > 0) {
        memmove (vectorscope->samples, vectorscope->samples + (size_t)sample_count * 2, (size_t)keep * 2 * sizeof (float));
    }

    float *restrict out = vectorscope->samples + (size_t)keep * 2;
    if (channels == 1) {
        for (int i = 0; i < sample_count; i++) {
            out[i * 2] = samples[i];
            out[i * 2 + 1] = samples[i];
        }
    }
    else {
        for (int i = 0; i < sample_count; i++) {
            out[i * 2] = samples[i * channels];
            out[i * 2 + 1] = samples[i * channels + 1];
        }
    }
}

void
ddb_vectorscope_clear (ddb_vectorscope_t *vectorscope) {
    if (vectorscope->samples != NULL) {
        memset (vectorscope->samples, 0, (size_t)vectorscope->sample_count * 2 * sizeof (float));
    }
}

static float
_clamp (float value) {
    if (value > 1.f) {
        return 1.f;
    }
    if (value < -1.f) {
        return -1.f;
    }
    return value;
}

void
ddb_vectorscope_get_draw_data (ddb_vectorscope_t *restrict vectorscope, ddb_vectorscope_draw_data_t *restrict draw_data) {
    int max_points = vectorscope->max_points > 0 ? vectorscope->max_points : DEFAULT_MAX_POINTS;

    // No data received yet: a single point in the center, as if the signal was silence.
    int frame_count = vectorscope->samples != NULL ? vectorscope->sample_count : 0;
    int point_count = frame_count < max_points ? frame_count : max_points;
    if (point_count == 0) {
        point_count = 1;
    }

    if (draw_data->point_capacity < point_count) {
        free (draw_data->points);
        draw_data->points = calloc (point_count, sizeof (ddb_vectorscope_point_t));
        draw_data->point_capacity = point_count;
    }
    draw_data->point_count = point_count;
    draw_data->correlation = 0;

    if (frame_count == 0) {
        draw_data->points[0].x = 0;
        draw_data->points[0].y = 0;
        return;
    }

    const float *restrict samples = vectorscope->samples;
    float gain = vectorscope->gain;
    int goniometer = vectorscope->mode == DDB_VECTORSCOPE_GONIOMETER;

    // Decimation: spread the points evenly, the last point is always the newest frame
    for (int i = 0; i < point_count; i++) {
        int frame = point_count == 1 ? frame_count - 1 : (int)((int64_t)i * (frame_count - 1) / (point_count - 1));
        float l = samples[frame * 2];
        float r = samples[frame * 2 + 1];
        float x;
        float y;
        if (goniometer) {
            x = (r - l) * 0.5f;
            y = (l + r) * 0.5f;
        }
        else {
            x = l;
            y = r;
        }
        draw_data->points[i].x = _clamp (x * gain);
        draw_data->points[i].y = _clamp (y * gain);
    }

    // The correlation is calculated from all frames, not only from the decimated points
    double sum_lr = 0;
    double sum_ll = 0;
    double sum_rr = 0;
    for (int i = 0; i < frame_count; i++) {
        double l = samples[i * 2];
        double r = samples[i * 2 + 1];
        sum_lr += l * r;
        sum_ll += l * l;
        sum_rr += r * r;
    }
    double denominator = sqrt (sum_ll * sum_rr);
    if (denominator > 1e-12) {
        double correlation = sum_lr / denominator;
        if (correlation > 1) {
            correlation = 1;
        }
        else if (correlation < -1) {
            correlation = -1;
        }
        draw_data->correlation = (float)correlation;
    }
}

void
ddb_vectorscope_draw_data_dealloc (ddb_vectorscope_draw_data_t *draw_data) {
    free (draw_data->points);
    memset (draw_data, 0, sizeof (ddb_vectorscope_draw_data_t));
}
