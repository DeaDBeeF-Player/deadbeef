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

#ifndef ffap_apple_intrin_h
#define ffap_apple_intrin_h

#include <stdint.h>

#if defined(__APPLE__) && defined(__aarch64__)
int32_t
ffap_scalarproduct_and_madd_int16_neon (int16_t *v1, const int16_t *v2, const int16_t *v3, int order, int mul);
#elif defined(__APPLE__) && defined(__x86_64__)
int32_t
ffap_scalarproduct_and_madd_int16_sse2 (int16_t *v1, const int16_t *v2, const int16_t *v3, int order, int mul);
#endif

#endif /* ffap_apple_intrin_h */
