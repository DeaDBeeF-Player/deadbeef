/*
 * DSD to PCM conversion
 * based on BSD licensed dsd2pcm by Sebastian Gesemann
 * Copyright (c) 2009, 2011 Sebastian Gesemann. All rights reserved.
 * Copyright (c) 2014 Peter Ross
 *
 * This file is based on libswresample/dsd2pcm.c of FFmpeg.
 *
 * FFmpeg is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * FFmpeg is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with FFmpeg; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

#ifndef DSD2PCM_H
#define DSD2PCM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DSD2PCM_FIFO_SIZE 16 // a power of two, holds the 96 bits of the filter

// The state of one channel
typedef struct {
    uint8_t buf[DSD2PCM_FIFO_SIZE];
    unsigned pos;
} dsd2pcm_t;

// Makes the tables. Has to be called once, before anything is converted.
void
dsd2pcm_init (void);

// Starts anew, as after silence
void
dsd2pcm_reset (dsd2pcm_t *state);

// Converts one channel. Each byte of src has 8 bits of DSD, the first one is the most significant, and gives one sample.
// The strides are the distances to the next byte and sample of the channel.
void
dsd2pcm_convert (dsd2pcm_t *state, size_t count, const uint8_t *src, size_t src_stride, float *dst, size_t dst_stride);

#ifdef __cplusplus
}
#endif

#endif // DSD2PCM_H
