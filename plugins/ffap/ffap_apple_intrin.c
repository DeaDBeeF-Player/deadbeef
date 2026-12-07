/*
    DeaDBeeF - The Ultimate Music Player
    Copyright (C) 2009-2026 Oleksiy Yakovenko <waker@users.sourceforge.net>

    This program is free software; you can redistribute it and/or
    modify it under the terms of the GNU General Public License
    as published by the Free Software Foundation; either version 2
    of the License, or (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the Free Software
    Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
*/

#include "ffap_apple_intrin.h"

/*
 * Architecture-specific NEON/SSE2 intrinsics are used instead of <simd/simd.h>
 * because on x86_64, widening via simd_int(a) * simd_int(b) must preserve all 8
 * lanes before reducing and is ~1.5x slower than _mm_madd_epi16 (pmaddwd),
 * which fuses the pairwise 16x16->32 multiply-and-add into a single instruction.
 */

#if defined(__APPLE__) && defined(__aarch64__)

#include <arm_neon.h>

int32_t
ffap_scalarproduct_and_madd_int16_neon (int16_t *v1, const int16_t *v2, const int16_t *v3, int order, int mul) {
    int16x8_t vmul = vdupq_n_s16 ((int16_t)mul);
    int32x4_t acc0 = vdupq_n_s32 (0);
    int32x4_t acc1 = vdupq_n_s32 (0);
    int32x4_t acc2 = vdupq_n_s32 (0);
    int32x4_t acc3 = vdupq_n_s32 (0);

    int i = 0;
    for (; i + 16 <= order; i += 16) {
        int16x8_t a0 = vld1q_s16 (v1 + i);
        int16x8_t b0 = vld1q_s16 (v2 + i);
        int16x8_t c0 = vld1q_s16 (v3 + i);
        int16x8_t a1 = vld1q_s16 (v1 + i + 8);
        int16x8_t b1 = vld1q_s16 (v2 + i + 8);
        int16x8_t c1 = vld1q_s16 (v3 + i + 8);

        acc0 = vmlal_s16 (acc0, vget_low_s16 (a0), vget_low_s16 (b0));
        acc1 = vmlal_high_s16 (acc1, a0, b0);
        acc2 = vmlal_s16 (acc2, vget_low_s16 (a1), vget_low_s16 (b1));
        acc3 = vmlal_high_s16 (acc3, a1, b1);

        a0 = vmlaq_s16 (a0, c0, vmul);
        a1 = vmlaq_s16 (a1, c1, vmul);

        vst1q_s16 (v1 + i, a0);
        vst1q_s16 (v1 + i + 8, a1);
    }

    int32x4_t sum = vaddq_s32 (vaddq_s32 (acc0, acc1), vaddq_s32 (acc2, acc3));
    int32_t res = vaddvq_s32 (sum);

    for (; i < order; i++) {
        res += v1[i] * v2[i];
        v1[i] += mul * v3[i];
    }
    return res;
}

#elif defined(__APPLE__) && defined(__x86_64__)

#include <emmintrin.h>

int32_t
ffap_scalarproduct_and_madd_int16_sse2 (int16_t *v1, const int16_t *v2, const int16_t *v3, int order, int mul) {
    __m128i vmul = _mm_set1_epi16 ((short)mul);
    __m128i acc = _mm_setzero_si128 ();

    int i = 0;
    for (; i + 16 <= order; i += 16) {
        __m128i a0 = _mm_loadu_si128 ((const __m128i *)(v1 + i));
        __m128i b0 = _mm_loadu_si128 ((const __m128i *)(v2 + i));
        __m128i c0 = _mm_loadu_si128 ((const __m128i *)(v3 + i));
        __m128i a1 = _mm_loadu_si128 ((const __m128i *)(v1 + i + 8));
        __m128i b1 = _mm_loadu_si128 ((const __m128i *)(v2 + i + 8));
        __m128i c1 = _mm_loadu_si128 ((const __m128i *)(v3 + i + 8));

        acc = _mm_add_epi32 (acc, _mm_madd_epi16 (a0, b0));
        acc = _mm_add_epi32 (acc, _mm_madd_epi16 (a1, b1));

        a0 = _mm_add_epi16 (a0, _mm_mullo_epi16 (c0, vmul));
        a1 = _mm_add_epi16 (a1, _mm_mullo_epi16 (c1, vmul));

        _mm_storeu_si128 ((__m128i *)(v1 + i), a0);
        _mm_storeu_si128 ((__m128i *)(v1 + i + 8), a1);
    }

    __m128i hi = _mm_unpackhi_epi64 (acc, acc);
    acc = _mm_add_epi32 (acc, hi);
    hi = _mm_shuffle_epi32 (acc, _MM_SHUFFLE (1, 1, 1, 1));
    acc = _mm_add_epi32 (acc, hi);
    int32_t res = _mm_cvtsi128_si32 (acc);

    for (; i < order; i++) {
        res += v1[i] * v2[i];
        v1[i] += mul * v3[i];
    }
    return res;
}

#else

typedef int ffap_apple_intrin_unused;

#endif
