/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 *
 * Portable C shim for Blood 0.0.28 gaps. Scalar fallbacks always exist.
 * Unpack SIMD is one portable vector kernel compiled per ISA (see
 * lr_simd_kernels.h). x86 selects SSE4.1 / AVX2 / AVX-512 at runtime;
 * ARM64 uses NEON at compile time. Prefetch lives inside these kernels
 * so Blood never pays a per-pixel FFI call.
 */

#include "lr_intrin.h"
#include "lr_simd.h"

#include <stdlib.h>
#include <string.h>


#if defined(_MSC_VER) && (defined(_M_X64) || defined(__x86_64__))
#include <intrin.h>
#endif

#if defined(__GNUC__) || defined(__clang__)
#define LR_PREFETCH(p) __builtin_prefetch((p), 0, 3)
#define LR_BSWAP16(x) __builtin_bswap16(x)
#define LR_BSWAP32(x) __builtin_bswap32(x)
#define LR_BSWAP64(x) __builtin_bswap64(x)
#define LR_CLZ32(x) ((x) ? (uint32_t)__builtin_clz(x) : 32u)
#define LR_CTZ32(x) ((x) ? (uint32_t)__builtin_ctz(x) : 32u)
#if defined(__clang__)
#define LR_RBIT32(x) __builtin_bitreverse32(x)
#else
static uint32_t LR_RBIT32(uint32_t x) {
    x = ((x & 0x55555555u) << 1) | ((x >> 1) & 0x55555555u);
    x = ((x & 0x33333333u) << 2) | ((x >> 2) & 0x33333333u);
    x = ((x & 0x0F0F0F0Fu) << 4) | ((x >> 4) & 0x0F0F0F0Fu);
    x = ((x & 0x00FF00FFu) << 8) | ((x >> 8) & 0x00FF00FFu);
    return (x << 16) | (x >> 16);
}
#endif
#else
#define LR_PREFETCH(p) ((void)(p))
static uint16_t LR_BSWAP16(uint16_t x) { return (uint16_t)((x << 8) | (x >> 8)); }
static uint32_t LR_BSWAP32(uint32_t x) {
    return (x << 24) | ((x << 8) & 0x00FF0000u) | ((x >> 8) & 0x0000FF00u) | (x >> 24);
}
static uint64_t LR_BSWAP64(uint64_t x) {
    return ((uint64_t)LR_BSWAP32((uint32_t)x) << 32) | LR_BSWAP32((uint32_t)(x >> 32));
}
static uint32_t LR_CLZ32(uint32_t x) {
    uint32_t n = 0;
    if (x == 0) return 32;
    while ((x & 0x80000000u) == 0) { n++; x <<= 1; }
    return n;
}
static uint32_t LR_CTZ32(uint32_t x) {
    uint32_t n = 0;
    if (x == 0) return 32;
    while ((x & 1u) == 0) { n++; x >>= 1; }
    return n;
}
static uint32_t LR_RBIT32(uint32_t x) {
    uint32_t o = 0;
    for (uint32_t i = 0; i < 32; i++) {
        o = (o << 1) | (x & 1u);
        x >>= 1;
    }
    return o;
}
#endif

#if (defined(__x86_64__) || defined(_M_X64)) && (defined(__GNUC__) || defined(__clang__))
static void lr_cpuid(unsigned int leaf, unsigned int subleaf, unsigned int out[4]) {
    __asm__ volatile ("cpuid"
        : "=a"(out[0]), "=b"(out[1]), "=c"(out[2]), "=d"(out[3])
        : "a"(leaf), "c"(subleaf));
}
#endif

static uint32_t g_features;
static int g_features_ready;
static uint32_t g_forced_isa;
static uint32_t g_active_isa;
static int g_isa_ready;

static void lr_detect_cpu(void) {
    uint32_t f = 0;
#if (defined(__x86_64__) || defined(_M_X64)) && (defined(__GNUC__) || defined(__clang__))
    /* Query CPUID directly: some Windows linkers do not provide the compiler
     * runtime used by __builtin_cpu_supports. */
    unsigned int b = 0, c = 0;
    unsigned int info[4];
    lr_cpuid(0, 0, info);
    unsigned int max_leaf = info[0];
    if (max_leaf >= 1) {
        lr_cpuid(1, 0, info);
        b = info[1]; c = info[2];
        if (c & (1u << 19)) f |= LR_FEAT_SSE41;
        int osxsave = (c & (1u << 27)) != 0;
        int avx = (c & (1u << 28)) != 0;
        unsigned int xcr0 = 0;
        if (osxsave) {
            unsigned int hi = 0;
            __asm__ volatile ("xgetbv" : "=a"(xcr0), "=d"(hi) : "c"(0));
        }
        if (max_leaf >= 7) {
            lr_cpuid(7, 0, info);
            b = info[1]; c = info[2];
            if (b & (1u << 8)) f |= LR_FEAT_BMI2;
            if (osxsave && avx && (xcr0 & 0x6u) == 0x6u) {
                if (b & (1u << 5)) f |= LR_FEAT_AVX2;
                if ((xcr0 & 0xe0u) == 0xe0u) {
                    if (b & (1u << 16)) f |= LR_FEAT_AVX512F;
                    if (b & (1u << 30)) f |= LR_FEAT_AVX512BW;
                }
            }
        }
    }
#elif defined(_MSC_VER) && (defined(_M_X64) || defined(__x86_64__))
    int info[4];
    __cpuid(info, 1);
    if (info[2] & (1 << 19)) f |= LR_FEAT_SSE41;
    __cpuidex(info, 7, 0);
    if (info[1] & (1 << 5)) f |= LR_FEAT_AVX2;
    if (info[1] & (1 << 16)) f |= LR_FEAT_AVX512F;
    if (info[1] & (1 << 30)) f |= LR_FEAT_AVX512BW;
    if (info[1] & (1 << 8)) f |= LR_FEAT_BMI2;
#endif
#if defined(__aarch64__) || defined(_M_ARM64)
    f |= LR_FEAT_NEON;
#endif
#if defined(__wasm_simd128__)
    f |= LR_FEAT_WASM128;
#endif
    g_features = f;
    g_features_ready = 1;
}

static uint32_t lr_parse_isa_name(const char *s) {
    if (!s || !s[0] || (s[0] == 'a' && s[1] == 'u')) return LR_ISA_AUTO;
    if (s[0] == 's' && s[1] == 'c') return LR_ISA_SCALAR;
    if (s[0] == 's' && s[1] == 's') return LR_ISA_SSE41;
    if (s[0] == 'a' && s[1] == 'v' && s[2] == 'x' && s[3] == '2') return LR_ISA_AVX2;
    if (s[0] == 'a' && s[1] == 'v' && s[2] == 'x' && s[3] == '5') return LR_ISA_AVX512;
    if (s[0] == 'n' && s[1] == 'e') return LR_ISA_NEON;
    if (s[0] == 'w' && s[1] == 'a') return LR_ISA_WASM128;
    return LR_ISA_AUTO;
}

static int lr_isa_available(uint32_t isa) {
    uint32_t f = lr_cpu_features();
    switch (isa) {
    case LR_ISA_SCALAR: return 1;
    case LR_ISA_SSE41: return (f & LR_FEAT_SSE41) != 0;
    case LR_ISA_AVX2: return (f & LR_FEAT_AVX2) != 0;
    case LR_ISA_AVX512: return (f & (LR_FEAT_AVX512F | LR_FEAT_AVX512BW)) == (LR_FEAT_AVX512F | LR_FEAT_AVX512BW);
    case LR_ISA_NEON: return (f & LR_FEAT_NEON) != 0;
    case LR_ISA_WASM128: return (f & LR_FEAT_WASM128) != 0;
    default: return 0;
    }
}

static uint32_t lr_best_isa(void) {
    uint32_t f = lr_cpu_features();
#if defined(__aarch64__) || defined(_M_ARM64)
    (void)f;
    return LR_ISA_NEON;
#elif defined(__wasm__)
    if (f & LR_FEAT_WASM128) return LR_ISA_WASM128;
    return LR_ISA_SCALAR;
#else
    if ((f & (LR_FEAT_AVX512F | LR_FEAT_AVX512BW)) == (LR_FEAT_AVX512F | LR_FEAT_AVX512BW)) return LR_ISA_AVX512;
    if (f & LR_FEAT_AVX2) return LR_ISA_AVX2;
    if (f & LR_FEAT_SSE41) return LR_ISA_SSE41;
    return LR_ISA_SCALAR;
#endif
}

static void lr_select_isa(void) {
    const char *env;
    if (g_isa_ready) return;
    env = getenv("LAMARAW_SIMD");
    if (env && env[0]) g_forced_isa = lr_parse_isa_name(env);
    if (g_forced_isa != LR_ISA_AUTO && lr_isa_available(g_forced_isa)) {
        g_active_isa = g_forced_isa;
    } else {
        g_active_isa = lr_best_isa();
    }
    g_isa_ready = 1;
}

int lr_simd_force(uint32_t isa) {
    if (isa == LR_ISA_AUTO) {
        g_forced_isa = LR_ISA_AUTO;
        g_isa_ready = 0;
        lr_select_isa();
        return 0;
    }
    if (!lr_isa_available(isa)) return -1;
    g_forced_isa = isa;
    g_active_isa = isa;
    g_isa_ready = 1;
    return 0;
}

uint32_t lr_simd_active(void) {
    lr_select_isa();
    return g_active_isa;
}

uint32_t lr_cpu_features(void) {
    if (!g_features_ready) lr_detect_cpu();
    return g_features;
}

void lr_prefetch_t0(const uint8_t *p, size_t n, size_t at) {
    if (p && at < n) LR_PREFETCH(p + at);
}

void lr_prefetch_range(const uint8_t *p, size_t n, size_t at, size_t bytes) {
    size_t end;
    if (!p || at >= n) return;
    end = at + bytes;
    if (end > n) end = n;
    while (at < end) {
        LR_PREFETCH(p + at);
        at += 64;
    }
}

static int lr_have(size_t n, size_t at, size_t need) {
    return at <= n && need <= n - at;
}

uint64_t lr_load_u64_be(const uint8_t *p, size_t n, size_t at) {
    uint64_t w = 0;
    if (!p || !lr_have(n, at, 8)) return 0;
    w = ((uint64_t)p[at] << 56) | ((uint64_t)p[at + 1] << 48) |
        ((uint64_t)p[at + 2] << 40) | ((uint64_t)p[at + 3] << 32) |
        ((uint64_t)p[at + 4] << 24) | ((uint64_t)p[at + 5] << 16) |
        ((uint64_t)p[at + 6] << 8) | (uint64_t)p[at + 7];
    return w;
}

uint64_t lr_load_u64_le(const uint8_t *p, size_t n, size_t at) {
    uint64_t w = 0;
    if (!p || !lr_have(n, at, 8)) return 0;
    w = (uint64_t)p[at] | ((uint64_t)p[at + 1] << 8) |
        ((uint64_t)p[at + 2] << 16) | ((uint64_t)p[at + 3] << 24) |
        ((uint64_t)p[at + 4] << 32) | ((uint64_t)p[at + 5] << 40) |
        ((uint64_t)p[at + 6] << 48) | ((uint64_t)p[at + 7] << 56);
    return w;
}

uint16_t lr_bswap16(uint16_t x) { return LR_BSWAP16(x); }
uint32_t lr_bswap32(uint32_t x) { return LR_BSWAP32(x); }
uint64_t lr_bswap64(uint64_t x) { return LR_BSWAP64(x); }
uint32_t lr_lzcnt32(uint32_t x) { return LR_CLZ32(x); }
uint32_t lr_tzcnt32(uint32_t x) { return LR_CTZ32(x); }
uint32_t lr_rbit32(uint32_t x) { return LR_RBIT32(x); }

uint64_t lr_pext64(uint64_t x, uint64_t mask) {
    uint64_t out = 0;
    uint64_t bit = 1;
    while (mask) {
        if (mask & 1u) {
            if (x & 1u) out |= bit;
            bit <<= 1;
        }
        x >>= 1;
        mask >>= 1;
    }
    return out;
}

int lr_bitcast_u8x32_to_u16(const uint8_t *src, size_t src_n,
                            uint16_t *dst, size_t dst_n) {
    if (!src || !dst || src_n < 32 || dst_n < 16) return -1;
    memcpy(dst, src, 32);
    return 0;
}

int lr_stream_u16x16(const uint16_t *src, size_t src_n,
                     uint16_t *dst, size_t dst_n) {
    if (!src || !dst || src_n < 16 || dst_n < 16) return -1;
    memcpy(dst, src, 32);
    return 0;
}

static uint16_t lr_curve(uint16_t v, const uint16_t *curve, size_t curve_n) {
    if (!curve || curve_n == 0) return v;
    if ((size_t)v >= curve_n) return curve[curve_n - 1];
    return curve[v];
}

static size_t lr_row_bytes(uint64_t samples, uint32_t bps) {
    return (size_t)((samples * (uint64_t)bps + 7u) / 8u);
}

static void lr_unpack8_scalar(const uint8_t *src, uint16_t *dst, uint64_t n,
                              const uint16_t *curve, size_t curve_n) {
    uint64_t i;
    for (i = 0; i < n; i++) dst[i] = lr_curve(src[i], curve, curve_n);
}

static void lr_unpack16_scalar(const uint8_t *src, uint16_t *dst, uint64_t n,
                               int little, const uint16_t *curve, size_t curve_n) {
    uint64_t i;
    for (i = 0; i < n; i++) {
        uint16_t v;
        if (little) {
            v = (uint16_t)(src[i * 2] | ((uint16_t)src[i * 2 + 1] << 8));
        } else {
            v = (uint16_t)(((uint16_t)src[i * 2] << 8) | src[i * 2 + 1]);
        }
        dst[i] = lr_curve(v, curve, curve_n);
    }
}

static void lr_unpack12_scalar(const uint8_t *src, uint16_t *dst, uint64_t n,
                               const uint16_t *curve, size_t curve_n) {
    uint64_t i = 0;
    size_t p = 0;
    while (i + 1 < n) {
        uint8_t b0 = src[p];
        uint8_t b1 = src[p + 1];
        uint8_t b2 = src[p + 2];
        dst[i] = lr_curve((uint16_t)(((uint16_t)b0 << 4) | (b1 >> 4)), curve, curve_n);
        dst[i + 1] = lr_curve((uint16_t)((((uint16_t)b1 & 15u) << 8) | b2), curve, curve_n);
        i += 2;
        p += 3;
    }
    if (i < n) {
        uint16_t v = (uint16_t)(((uint16_t)src[p] << 4) | (src[p + 1] >> 4));
        dst[i] = lr_curve(v, curve, curve_n);
    }
}

static void lr_unpack14_scalar(const uint8_t *src, uint16_t *dst, uint64_t n,
                               const uint16_t *curve, size_t curve_n) {
    uint64_t i = 0;
    size_t p = 0;
    while (i + 3 < n) {
        uint8_t b0 = src[p], b1 = src[p + 1], b2 = src[p + 2], b3 = src[p + 3];
        uint8_t b4 = src[p + 4], b5 = src[p + 5], b6 = src[p + 6];
        dst[i] = lr_curve((uint16_t)(((uint16_t)b0 << 6) | (b1 >> 2)), curve, curve_n);
        dst[i + 1] = lr_curve((uint16_t)((((uint16_t)b1 & 3u) << 12) | ((uint16_t)b2 << 4) | (b3 >> 4)), curve, curve_n);
        dst[i + 2] = lr_curve((uint16_t)((((uint16_t)b3 & 15u) << 10) | ((uint16_t)b4 << 2) | (b5 >> 6)), curve, curve_n);
        dst[i + 3] = lr_curve((uint16_t)((((uint16_t)b5 & 63u) << 8) | b6), curve, curve_n);
        i += 4;
        p += 7;
    }
    {
        uint64_t buf = 0;
        uint32_t bits = 0;
        while (i < n) {
            while (bits < 14) {
                buf = (buf << 8) | src[p++];
                bits += 8;
            }
            bits -= 14;
            dst[i] = lr_curve((uint16_t)((buf >> bits) & 0x3FFFu), curve, curve_n);
            i++;
        }
    }
}

static void lr_unpack10_scalar(const uint8_t *src, uint16_t *dst, uint64_t n,
                               const uint16_t *curve, size_t curve_n) {
    uint64_t i = 0;
    size_t p = 0;
    uint64_t buf = 0;
    uint32_t bits = 0;
    while (i < n) {
        while (bits < 10) {
            buf = (buf << 8) | src[p++];
            bits += 8;
        }
        bits -= 10;
        dst[i] = lr_curve((uint16_t)((buf >> bits) & 0x3FFu), curve, curve_n);
        i++;
    }
}

static void lr_unpack_generic(const uint8_t *src, uint16_t *dst, uint64_t n,
                              uint32_t bps, const uint16_t *curve, size_t curve_n) {
    uint64_t i = 0;
    size_t p = 0;
    uint64_t buf = 0;
    uint32_t bits = 0;
    uint32_t mask = (1u << bps) - 1u;
    while (i < n) {
        while (bits < bps) {
            buf = (buf << 8) | src[p++];
            bits += 8;
        }
        bits -= bps;
        dst[i] = lr_curve((uint16_t)((buf >> bits) & mask), curve, curve_n);
        i++;
    }
}

int64_t lr_unpack_row(const uint8_t *src, size_t src_n, size_t src_off,
                      uint16_t *dst, size_t dst_n, size_t dst_off,
                      uint64_t samples, uint32_t bps, uint32_t little,
                      const uint16_t *curve, size_t curve_n) {
    size_t need;
    const uint8_t *row_src;
    uint16_t *row_dst;
    if (samples == 0) return 0;
    if (!src || !dst) return -1;
    if (samples > (uint64_t)SIZE_MAX) return -1;
    if (dst_off > dst_n || samples > dst_n - dst_off) return -1;
    if (bps == 0 || bps > 16) return -1;
    if (samples > (UINT64_MAX / 16u)) return -1;
    need = lr_row_bytes(samples, bps);
    if (src_off > src_n || need > src_n - src_off) return -1;
    row_src = src + src_off;
    row_dst = dst + dst_off;
    if (src_off + 64 < src_n) LR_PREFETCH(src + src_off + 64);
    lr_select_isa();
    if (g_active_isa != LR_ISA_SCALAR && (bps == 8 || bps == 10 || bps == 12 || bps == 14 || bps == 16)) {
        int used = 0;
#if defined(__x86_64__) || defined(_M_X64)
        if (g_active_isa == LR_ISA_AVX512) {
            if (bps == 16) lr_unpack16_avx512(row_src, row_dst, samples, little != 0);
            else if (bps == 8) lr_unpack8_avx512(row_src, row_dst, samples);
            else if (bps == 12) lr_unpack12_avx512(row_src, row_dst, samples);
            else if (bps == 14) lr_unpack14_avx512(row_src, row_dst, samples);
            else lr_unpack10_avx512(row_src, row_dst, samples);
            used = 1;
        } else if (g_active_isa == LR_ISA_AVX2) {
            if (bps == 16) lr_unpack16_avx2(row_src, row_dst, samples, little != 0);
            else if (bps == 8) lr_unpack8_avx2(row_src, row_dst, samples);
            else if (bps == 12) lr_unpack12_avx2(row_src, row_dst, samples);
            else if (bps == 14) lr_unpack14_avx2(row_src, row_dst, samples);
            else lr_unpack10_avx2(row_src, row_dst, samples);
            used = 1;
        } else if (g_active_isa == LR_ISA_SSE41) {
            if (bps == 16) lr_unpack16_sse41(row_src, row_dst, samples, little != 0);
            else if (bps == 8) lr_unpack8_sse41(row_src, row_dst, samples);
            else if (bps == 12) lr_unpack12_sse41(row_src, row_dst, samples);
            else if (bps == 14) lr_unpack14_sse41(row_src, row_dst, samples);
            else lr_unpack10_sse41(row_src, row_dst, samples);
            used = 1;
        }
#endif
#if defined(__aarch64__) || defined(_M_ARM64)
        if (g_active_isa == LR_ISA_NEON) {
            if (bps == 16) lr_unpack16_neon(row_src, row_dst, samples, little != 0);
            else if (bps == 8) lr_unpack8_neon(row_src, row_dst, samples);
            else if (bps == 12) lr_unpack12_neon(row_src, row_dst, samples);
            else if (bps == 14) lr_unpack14_neon(row_src, row_dst, samples);
            else lr_unpack10_neon(row_src, row_dst, samples);
            used = 1;
        }
#endif
#if defined(__wasm__)
        if (g_active_isa == LR_ISA_WASM128) {
            if (bps == 16) lr_unpack16_wasm128(row_src, row_dst, samples, little != 0);
            else if (bps == 8) lr_unpack8_wasm128(row_src, row_dst, samples);
            else if (bps == 12) lr_unpack12_wasm128(row_src, row_dst, samples);
            else if (bps == 14) lr_unpack14_wasm128(row_src, row_dst, samples);
            else lr_unpack10_wasm128(row_src, row_dst, samples);
            used = 1;
        }
#endif
        if (used) {
            if (curve && curve_n) {
                uint64_t i;
                for (i = 0; i < samples; i++) row_dst[i] = lr_curve(row_dst[i], curve, curve_n);
            }
            return (int64_t)samples;
        }
    }
    if (bps == 16) {
        lr_unpack16_scalar(row_src, row_dst, samples, little != 0, curve, curve_n);
    } else if (bps == 8) {
        lr_unpack8_scalar(row_src, row_dst, samples, curve, curve_n);
    } else if (bps == 12) {
        lr_unpack12_scalar(row_src, row_dst, samples, curve, curve_n);
    } else if (bps == 14) {
        lr_unpack14_scalar(row_src, row_dst, samples, curve, curve_n);
    } else if (bps == 10) {
        lr_unpack10_scalar(row_src, row_dst, samples, curve, curve_n);
    } else {
        lr_unpack_generic(row_src, row_dst, samples, bps, curve, curve_n);
    }
    return (int64_t)samples;
}

/* ---- LJ92 predictor-1 kernel (matches decoder/ljpeg.blood) ---- */

typedef struct {
    const uint8_t *data;
    size_t end;
    size_t pos;
    uint64_t buf;
    uint32_t bits;
    int hit_marker;
} RbJpegBits;

static void lr_refill_slow(RbJpegBits *r) {
    while (r->bits <= 56) {
        uint8_t b, next;
        if (r->hit_marker || r->pos >= r->end) {
            r->bits = 64;
            return;
        }
        b = r->data[r->pos];
        if (b == 0xFF) {
            if (r->pos + 1 >= r->end) {
                r->hit_marker = 1;
                r->bits = 64;
                return;
            }
            next = r->data[r->pos + 1];
            if (next == 0x00) {
                r->pos += 2;
                r->buf |= (0xFFull << (56 - r->bits));
                r->bits += 8;
            } else if (next == 0xFF) {
                r->pos += 1;
            } else {
                r->hit_marker = 1;
                r->bits = 64;
                return;
            }
        } else {
            r->pos += 1;
            r->buf |= ((uint64_t)b << (56 - r->bits));
            r->bits += 8;
        }
    }
}

static void lr_refill(RbJpegBits *r) {
    if (!r->hit_marker && r->end >= 8 && r->pos <= r->end - 8) {
        uint64_t w = lr_load_u64_be(r->data, r->end, r->pos);
        uint64_t inv = w ^ 0xFFFFFFFFFFFFFFFFull;
        uint64_t has_ff = ((inv - 0x0101010101010101ull) & w & 0x8080808080808080ull);
        if (!has_ff) {
            uint32_t need_bytes = (64u - r->bits) >> 3;
            uint32_t shift_in = need_bytes << 3;
            uint32_t mask_shift = 64u - shift_in;
            uint64_t chunk = (w >> mask_shift) << (64u - r->bits - shift_in);
            r->buf |= chunk;
            r->bits += shift_in;
            r->pos += need_bytes;
            if (r->pos + 64 < r->end) LR_PREFETCH(r->data + r->pos + 64);
            return;
        }
    }
    lr_refill_slow(r);
}

static int32_t lr_extend(uint32_t v, uint32_t len) {
    uint32_t half = 1u << (len - 1u);
    if (v < half) return (int32_t)v - (int32_t)((1u << len) - 1u);
    return (int32_t)v;
}

/* Returns 1 on a fast LUT hit and writes *out. Returns 0 when the Blood
 * slow path is required so the caller can fall back without guessing. */
static int lr_decode_diff_fast(const int32_t *fast, RbJpegBits *r, int32_t *out) {
    uint32_t idx;
    int32_t entry;
    uint32_t total;
    if (r->bits < 24) lr_refill(r);
    idx = (uint32_t)(r->buf >> (64u - 11u));
    entry = fast[idx];
    if ((entry & 1) == 0) return 0;
    total = ((uint32_t)entry >> 1) & 31u;
    r->buf <<= total;
    r->bits -= total;
    *out = entry >> 6;
    return 1;
}

int lr_lj92_pred1_c1(const uint8_t *data, size_t data_n,
                     size_t scan_offset,
                     const int32_t *fast, size_t fast_n,
                     uint16_t *dst, size_t dst_n,
                     size_t dst_base, size_t dst_stride,
                     uint64_t width, uint64_t height,
                     uint64_t copy_w, uint64_t copy_h,
                     uint32_t precision) {
    RbJpegBits r;
    int32_t mask, initial, prev_first;
    uint64_t y;
    if (!data || !fast || !dst || fast_n < 2048 || precision < 2 || precision > 16) return -1;
    if (scan_offset > data_n) return -1;
    r.data = data;
    r.end = data_n;
    r.pos = scan_offset;
    r.buf = 0;
    r.bits = 0;
    r.hit_marker = 0;
    mask = (int32_t)((1u << precision) - 1u);
    initial = 1 << (precision - 1);
    prev_first = initial;
    for (y = 0; y < height; y++) {
        int32_t cur;
        uint64_t x;
        int32_t diff = 0;
        if (r.bits < 32) lr_refill(&r);
        if (!lr_decode_diff_fast(fast, &r, &diff)) return -1;
        cur = (prev_first + diff) & mask;
        prev_first = cur;
        if (y < copy_h) {
            size_t row_off = dst_base + (size_t)y * dst_stride;
            if (row_off + copy_w > dst_n) return -1;
            if (copy_w > 0) dst[row_off] = (uint16_t)cur;
            for (x = 1; x < copy_w; x++) {
                if (!lr_decode_diff_fast(fast, &r, &diff)) return -1;
                cur = (cur + diff) & mask;
                dst[row_off + x] = (uint16_t)cur;
            }
            for (; x < width; x++) {
                if (!lr_decode_diff_fast(fast, &r, &diff)) return -1;
                cur = (cur + diff) & mask;
            }
        } else {
            for (x = 1; x < width; x++) {
                if (!lr_decode_diff_fast(fast, &r, &diff)) return -1;
                cur = (cur + diff) & mask;
            }
        }
        if (y + 1 < height && dst_base + (size_t)(y + 1) * dst_stride < dst_n) {
            LR_PREFETCH(dst + dst_base + (size_t)(y + 1) * dst_stride);
        }
    }
    return 0;
}
