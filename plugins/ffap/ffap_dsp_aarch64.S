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

// int32_t ff_scalarproduct_and_madd_int16_aarch64(
//     int16_t *v1, const int16_t *v2, const int16_t *v3, int order, int mul)
//
// x0 = v1, x1 = v2, x2 = v3, w3 = order, w4 = mul

#ifdef __APPLE__
#    define SYM(name) _##name
#else
#    define SYM(name) name
#endif

        .text
        .p2align 4
        .global SYM(ff_scalarproduct_and_madd_int16_aarch64)
#ifdef __ELF__
        .type SYM(ff_scalarproduct_and_madd_int16_aarch64), %function
#endif
SYM(ff_scalarproduct_and_madd_int16_aarch64):
        dup     v20.8h, w4
        movi    v0.4s, #0
        movi    v1.4s, #0
        movi    v2.4s, #0
        movi    v3.4s, #0

        cmp     w3, #16
        b.lt    2f

1:
        ldp     q4, q5, [x0]
        ldp     q6, q7, [x1], #32
        ldp     q16, q17, [x2], #32

        smlal   v0.4s, v4.4h, v6.4h
        smlal2  v1.4s, v4.8h, v6.8h
        smlal   v2.4s, v5.4h, v7.4h
        smlal2  v3.4s, v5.8h, v7.8h

        mla     v4.8h, v16.8h, v20.8h
        mla     v5.8h, v17.8h, v20.8h

        stp     q4, q5, [x0], #32

        sub     w3, w3, #16
        cmp     w3, #16
        b.ge    1b

2:
        add     v0.4s, v0.4s, v1.4s
        add     v2.4s, v2.4s, v3.4s
        add     v0.4s, v0.4s, v2.4s
        addv    s0, v0.4s
        fmov    w5, s0

        cmp     w3, #0
        b.le    4f

3:
        ldrsh   w6, [x0]
        ldrsh   w7, [x1], #2
        ldrsh   w9, [x2], #2
        madd    w5, w6, w7, w5
        madd    w6, w4, w9, w6
        strh    w6, [x0], #2
        subs    w3, w3, #1
        b.gt    3b

4:
        mov     w0, w5
        ret

#ifdef __ELF__
        .size SYM(ff_scalarproduct_and_madd_int16_aarch64), . - SYM(ff_scalarproduct_and_madd_int16_aarch64)
        .section .note.GNU-stack,"",%progbits
#endif
