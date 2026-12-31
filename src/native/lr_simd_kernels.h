/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 *
 * One portable SIMD source for packed RAW unpack. Each ISA translation unit
 * defines LR_VEC_BYTES (16/32/64), LR_FN, and LR_TARGET, then includes this
 * header. Kernels use Clang/GCC vector_size, __builtin_shufflevector, and
 * __builtin_convertvector. No ISA-specific intrinsics live here.
 *
 * Loads copy exact byte counts into a zeroed temporary so a vector never
 * reads past the caller-provided row.
 */
#ifndef LR_VEC_BYTES
#error "LR_VEC_BYTES required"
#endif

#include <stdint.h>
#include <string.h>

#define LR_U16_LANES (LR_VEC_BYTES / 2)
#define LR_U8_HALF (LR_VEC_BYTES / 2)

typedef uint8_t lr_vu8 __attribute__((vector_size(LR_VEC_BYTES)));
typedef uint8_t lr_vu8h __attribute__((vector_size(LR_U8_HALF)));
typedef uint16_t lr_vu16 __attribute__((vector_size(LR_VEC_BYTES)));

#ifndef LR_TARGET
#define LR_TARGET
#endif

#ifndef LR_FN
#define LR_FN(name) name
#endif

static inline LR_TARGET lr_vu8 lr_load_u8_bytes(const uint8_t *p, size_t n) {
    uint8_t tmp[LR_VEC_BYTES];
    lr_vu8 v;
    memset(tmp, 0, sizeof tmp);
    if (n > LR_VEC_BYTES) n = LR_VEC_BYTES;
    memcpy(tmp, p, n);
    memcpy(&v, tmp, sizeof tmp);
    return v;
}

static inline LR_TARGET lr_vu8h lr_load_u8h_bytes(const uint8_t *p, size_t n) {
    uint8_t tmp[LR_U8_HALF];
    lr_vu8h v;
    memset(tmp, 0, sizeof tmp);
    if (n > LR_U8_HALF) n = LR_U8_HALF;
    memcpy(tmp, p, n);
    memcpy(&v, tmp, sizeof tmp);
    return v;
}

static inline LR_TARGET void lr_store_u16v(uint16_t *p, lr_vu16 v) {
    memcpy(p, &v, sizeof v);
}

static inline LR_TARGET lr_vu16 lr_cvt_u8h_u16(lr_vu8h x) {
    return __builtin_convertvector(x, lr_vu16);
}

#if LR_VEC_BYTES == 16
#define LR_SHUF_BSWAP16 1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14
#define LR_SHUF12_EHI 0, 3, 6, 9, 0, 0, 0, 0
#define LR_SHUF12_ELO 1, 4, 7, 10, 0, 0, 0, 0
#define LR_SHUF12_OLO 2, 5, 8, 11, 0, 0, 0, 0
#define LR_SHUF12_ILV 0, 8, 1, 9, 2, 10, 3, 11
#define LR_SHUF10_HI 0, 1, 2, 3, 5, 6, 7, 8
#define LR_SHUF10_LO 1, 2, 3, 4, 6, 7, 8, 9
#define LR_SHUF14_A 0, 1, 3, 5, 7, 8, 10, 12
#define LR_SHUF14_B 1, 3, 5, 6, 8, 10, 12, 13
#define LR_SHUF14_C 0, 2, 4, 0, 7, 9, 11, 0
#elif LR_VEC_BYTES == 32
#define LR_SHUF_BSWAP16 1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14, \
    17, 16, 19, 18, 21, 20, 23, 22, 25, 24, 27, 26, 29, 28, 31, 30
#define LR_SHUF12_EHI 0, 3, 6, 9, 12, 15, 18, 21, 0, 0, 0, 0, 0, 0, 0, 0
#define LR_SHUF12_ELO 1, 4, 7, 10, 13, 16, 19, 22, 0, 0, 0, 0, 0, 0, 0, 0
#define LR_SHUF12_OLO 2, 5, 8, 11, 14, 17, 20, 23, 0, 0, 0, 0, 0, 0, 0, 0
#define LR_SHUF12_ILV 0, 16, 1, 17, 2, 18, 3, 19, 4, 20, 5, 21, 6, 22, 7, 23
#define LR_SHUF10_HI 0, 1, 2, 3, 5, 6, 7, 8, 10, 11, 12, 13, 15, 16, 17, 18
#define LR_SHUF10_LO 1, 2, 3, 4, 6, 7, 8, 9, 11, 12, 13, 14, 16, 17, 18, 19
#define LR_SHUF14_A 0, 1, 3, 5, 7, 8, 10, 12, 14, 15, 17, 19, 21, 22, 24, 26
#define LR_SHUF14_B 1, 3, 5, 6, 8, 10, 12, 13, 15, 17, 19, 20, 22, 24, 26, 27
#define LR_SHUF14_C 0, 2, 4, 0, 7, 9, 11, 0, 14, 16, 18, 0, 21, 23, 25, 0
#elif LR_VEC_BYTES == 64
#define LR_SHUF_BSWAP16 1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14, \
    17, 16, 19, 18, 21, 20, 23, 22, 25, 24, 27, 26, 29, 28, 31, 30, \
    33, 32, 35, 34, 37, 36, 39, 38, 41, 40, 43, 42, 45, 44, 47, 46, \
    49, 48, 51, 50, 53, 52, 55, 54, 57, 56, 59, 58, 61, 60, 63, 62
#define LR_SHUF12_EHI 0, 3, 6, 9, 12, 15, 18, 21, 24, 27, 30, 33, 36, 39, 42, 45, \
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
#define LR_SHUF12_ELO 1, 4, 7, 10, 13, 16, 19, 22, 25, 28, 31, 34, 37, 40, 43, 46, \
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
#define LR_SHUF12_OLO 2, 5, 8, 11, 14, 17, 20, 23, 26, 29, 32, 35, 38, 41, 44, 47, \
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
#define LR_SHUF12_ILV 0, 32, 1, 33, 2, 34, 3, 35, 4, 36, 5, 37, 6, 38, 7, 39, \
    8, 40, 9, 41, 10, 42, 11, 43, 12, 44, 13, 45, 14, 46, 15, 47
#define LR_SHUF10_HI 0, 1, 2, 3, 5, 6, 7, 8, 10, 11, 12, 13, 15, 16, 17, 18, \
    20, 21, 22, 23, 25, 26, 27, 28, 30, 31, 32, 33, 35, 36, 37, 38
#define LR_SHUF10_LO 1, 2, 3, 4, 6, 7, 8, 9, 11, 12, 13, 14, 16, 17, 18, 19, \
    21, 22, 23, 24, 26, 27, 28, 29, 31, 32, 33, 34, 36, 37, 38, 39
#define LR_SHUF14_A 0, 1, 3, 5, 7, 8, 10, 12, 14, 15, 17, 19, 21, 22, 24, 26, \
    28, 29, 31, 33, 35, 36, 38, 40, 42, 43, 45, 47, 49, 50, 52, 54
#define LR_SHUF14_B 1, 3, 5, 6, 8, 10, 12, 13, 15, 17, 19, 20, 22, 24, 26, 27, \
    29, 31, 33, 34, 36, 38, 40, 41, 43, 45, 47, 48, 50, 52, 54, 55
#define LR_SHUF14_C 0, 2, 4, 0, 7, 9, 11, 0, 14, 16, 18, 0, 21, 23, 25, 0, \
    28, 30, 32, 0, 35, 37, 39, 0, 42, 44, 46, 0, 49, 51, 53, 0
#else
#error "unsupported LR_VEC_BYTES"
#endif

static inline LR_TARGET lr_vu8 lr_bswap16_bytes(lr_vu8 v) {
    return __builtin_shufflevector(v, v, LR_SHUF_BSWAP16);
}

LR_TARGET void LR_FN(unpack8)(const uint8_t *src, uint16_t *dst, uint64_t n) {
    uint64_t i = 0;
    for (; i + LR_U16_LANES <= n; i += LR_U16_LANES) {
        lr_vu8h b = lr_load_u8h_bytes(src + i, LR_U16_LANES);
        lr_store_u16v(dst + i, lr_cvt_u8h_u16(b));
    }
    for (; i < n; i++) dst[i] = src[i];
}

LR_TARGET void LR_FN(unpack16)(const uint8_t *src, uint16_t *dst, uint64_t n, int little) {
    uint64_t i = 0;
    if (little) {
        for (; i + LR_U16_LANES <= n; i += LR_U16_LANES) {
            lr_vu16 v;
            memcpy(&v, src + i * 2, sizeof v);
            lr_store_u16v(dst + i, v);
        }
        for (; i < n; i++) {
            dst[i] = (uint16_t)(src[i * 2] | ((uint16_t)src[i * 2 + 1] << 8));
        }
    } else {
        for (; i + LR_U16_LANES <= n; i += LR_U16_LANES) {
            lr_vu8 b = lr_load_u8_bytes(src + i * 2, LR_VEC_BYTES);
            lr_vu8 s = lr_bswap16_bytes(b);
            lr_vu16 v;
            memcpy(&v, &s, sizeof v);
            lr_store_u16v(dst + i, v);
        }
        for (; i < n; i++) {
            dst[i] = (uint16_t)(((uint16_t)src[i * 2] << 8) | src[i * 2 + 1]);
        }
    }
}

LR_TARGET void LR_FN(unpack12)(const uint8_t *src, uint16_t *dst, uint64_t n) {
    uint64_t i = 0;
    const uint64_t lanes = LR_U16_LANES;
    const size_t bytes = (size_t)(lanes * 3u / 2u);
    for (; i + lanes <= n; i += lanes) {
        lr_vu8 b = lr_load_u8_bytes(src + (i / 2) * 3, bytes);
        lr_vu8h ehi = __builtin_shufflevector(b, b, LR_SHUF12_EHI);
        lr_vu8h elo = __builtin_shufflevector(b, b, LR_SHUF12_ELO);
        lr_vu8h olo = __builtin_shufflevector(b, b, LR_SHUF12_OLO);
        lr_vu16 eh = lr_cvt_u8h_u16(ehi);
        lr_vu16 el = lr_cvt_u8h_u16(elo);
        lr_vu16 ol = lr_cvt_u8h_u16(olo);
        lr_vu16 even = (lr_vu16)((eh << 4) | (el >> 4));
        lr_vu16 odd = (lr_vu16)(((el & 0x0f) << 8) | ol);
        lr_vu16 out = __builtin_shufflevector(even, odd, LR_SHUF12_ILV);
        lr_store_u16v(dst + i, out);
    }
    {
        size_t p = (size_t)(i / 2) * 3;
        while (i + 1 < n) {
            dst[i] = (uint16_t)(((uint16_t)src[p] << 4) | (src[p + 1] >> 4));
            dst[i + 1] = (uint16_t)((((uint16_t)src[p + 1] & 15u) << 8) | src[p + 2]);
            i += 2;
            p += 3;
        }
        if (i < n) {
            dst[i] = (uint16_t)(((uint16_t)src[p] << 4) | (src[p + 1] >> 4));
        }
    }
}

LR_TARGET void LR_FN(unpack10)(const uint8_t *src, uint16_t *dst, uint64_t n) {
    uint64_t i = 0;
    const uint64_t lanes = LR_U16_LANES;
    const size_t bytes = (size_t)((lanes * 10u) / 8u);
    /* Per-lane masks/shifts for the repeating 4-sample 10-bit group. */
    lr_vu16 mask, shl, shr;
    {
        uint16_t m[LR_U16_LANES], l[LR_U16_LANES], r[LR_U16_LANES];
        for (int k = 0; k < LR_U16_LANES; k++) {
            int ph = k & 3;
            if (ph == 0) { m[k] = 0xff; l[k] = 2; r[k] = 6; }
            else if (ph == 1) { m[k] = 63; l[k] = 4; r[k] = 4; }
            else if (ph == 2) { m[k] = 15; l[k] = 6; r[k] = 2; }
            else { m[k] = 3; l[k] = 8; r[k] = 0; }
        }
        memcpy(&mask, m, sizeof m);
        memcpy(&shl, l, sizeof l);
        memcpy(&shr, r, sizeof r);
    }
    for (; i + lanes <= n && ((i % 4u) == 0); i += lanes) {
        if ((lanes % 4u) != 0) break;
        lr_vu8 b = lr_load_u8_bytes(src + (i / 4) * 5, bytes);
        lr_vu8h hi8 = __builtin_shufflevector(b, b, LR_SHUF10_HI);
        lr_vu8h lo8 = __builtin_shufflevector(b, b, LR_SHUF10_LO);
        lr_vu16 hi = lr_cvt_u8h_u16(hi8);
        lr_vu16 lo = lr_cvt_u8h_u16(lo8);
        lr_vu16 out = (lr_vu16)(((hi & mask) << shl) | (lo >> shr));
        lr_store_u16v(dst + i, out);
    }
    {
        size_t p = (size_t)((i / 4) * 5);
        uint64_t buf = 0;
        uint32_t bits = 0;
        /* restart bit reader from sample i; recompute p from i */
        p = (size_t)((i * 10u) / 8u);
        /* if i is not byte-aligned in the packed stream, use bit reader from start of remainder */
        {
            uint32_t skip = (uint32_t)((i * 10u) % 8u);
            if (skip) {
                buf = src[p++];
                bits = 8u - skip;
                buf &= (1u << bits) - 1u;
            }
        }
        while (i < n) {
            while (bits < 10) {
                buf = (buf << 8) | src[p++];
                bits += 8;
            }
            bits -= 10;
            dst[i] = (uint16_t)((buf >> bits) & 0x3ffu);
            i++;
        }
    }
}

LR_TARGET void LR_FN(unpack14)(const uint8_t *src, uint16_t *dst, uint64_t n) {
    uint64_t i = 0;
    const uint64_t lanes = LR_U16_LANES;
    const size_t bytes = (size_t)((lanes * 14u) / 8u);
    lr_vu16 mask, shl, shr, mid_shl;
    {
        uint16_t m[LR_U16_LANES], l[LR_U16_LANES], r[LR_U16_LANES], ms[LR_U16_LANES];
        for (int k = 0; k < LR_U16_LANES; k++) {
            int ph = k & 3;
            if (ph == 0) { m[k] = 0xff; l[k] = 6; r[k] = 2; ms[k] = 0; }
            else if (ph == 1) { m[k] = 3; l[k] = 12; r[k] = 4; ms[k] = 4; }
            else if (ph == 2) { m[k] = 15; l[k] = 10; r[k] = 6; ms[k] = 2; }
            else { m[k] = 63; l[k] = 8; r[k] = 0; ms[k] = 0; }
        }
        memcpy(&mask, m, sizeof m);
        memcpy(&shl, l, sizeof l);
        memcpy(&shr, r, sizeof r);
        memcpy(&mid_shl, ms, sizeof ms);
    }
    for (; i + lanes <= n && ((i % 4u) == 0); i += lanes) {
        if ((lanes % 4u) != 0) break;
        lr_vu8 b = lr_load_u8_bytes(src + (i / 4) * 7, bytes);
        lr_vu8h a8 = __builtin_shufflevector(b, b, LR_SHUF14_A);
        lr_vu8h b8 = __builtin_shufflevector(b, b, LR_SHUF14_B);
        lr_vu8h c8 = __builtin_shufflevector(b, b, LR_SHUF14_C);
        lr_vu16 a = lr_cvt_u8h_u16(a8);
        lr_vu16 bb = lr_cvt_u8h_u16(b8);
        lr_vu16 c = lr_cvt_u8h_u16(c8);
        lr_vu16 out = (lr_vu16)(((a & mask) << shl) | (c << mid_shl) | (bb >> shr));
        /* phase 0/3 ignore mid; phase 1/2 add mid. mid_shl is 0 for phase 0/3 so c<<0 would add c.
           Zero the mid contribution on phase 0/3. */
        {
            uint16_t keep[LR_U16_LANES];
            lr_vu16 km;
            for (int k = 0; k < LR_U16_LANES; k++) keep[k] = ((k & 3) == 1 || (k & 3) == 2) ? 0xffff : 0;
            memcpy(&km, keep, sizeof keep);
            out = (lr_vu16)((((a & mask) << shl) | (bb >> shr)) | ((c << mid_shl) & km));
        }
        lr_store_u16v(dst + i, out);
    }
    {
        size_t p = (size_t)((i * 14u) / 8u);
        uint64_t buf = 0;
        uint32_t bits = 0;
        uint32_t skip = (uint32_t)((i * 14u) % 8u);
        if (skip) {
            buf = src[p++];
            bits = 8u - skip;
            buf &= (1u << bits) - 1u;
        }
        while (i < n) {
            while (bits < 14) {
                buf = (buf << 8) | src[p++];
                bits += 8;
            }
            bits -= 14;
            dst[i] = (uint16_t)((buf >> bits) & 0x3fffu);
            i++;
        }
    }
}
