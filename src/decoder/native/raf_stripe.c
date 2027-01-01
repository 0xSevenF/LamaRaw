/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 * Fujifilm compressed stripe decoder, ported from the Blood version in
 * decoder/formats/raf_compressed.blood (itself from RAWmakase fuji_compressed.rs, MIT,
 * and LibRaw fuji_compressed.cpp, LGPL-2.1 / CDDL-1.0).
 */
#include <stdint.h>
#include <stddef.h>
#include <string.h>

static const uint8_t rb_xt[36] = {
    1,1,0,1,1,2, 1,1,2,1,1,0, 2,0,1,0,2,1,
    1,1,2,1,1,0, 1,1,0,1,1,2, 0,2,1,2,0,1
};

#if defined(_MSC_VER)
#include <intrin.h>
static inline uint32_t rb_clz32(uint32_t v) { unsigned long i; _BitScanReverse(&i, v); return 31u - (uint32_t)i; }
static inline uint32_t rb_clz64(uint64_t v) { unsigned long i; _BitScanReverse64(&i, v); return 63u - (uint32_t)i; }
#define RB_LIKELY(x)   (x)
#define RB_UNLIKELY(x) (x)
#else
#define rb_clz32(v) ((uint32_t)__builtin_clz(v))
#define rb_clz64(v) ((uint32_t)__builtin_clzll(v))
#define RB_LIKELY(x)   __builtin_expect(!!(x), 1)
#define RB_UNLIKELY(x) __builtin_expect(!!(x), 0)
#endif

static inline uint64_t rb_ld64(const uint8_t *p) {
    uint64_t v;
    memcpy(&v, p, 8);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    return __builtin_bswap64(v);
#elif defined(_MSC_VER)
    return _byteswap_uint64(v);
#else
    return ((uint64_t)p[0]<<56)|((uint64_t)p[1]<<48)|((uint64_t)p[2]<<40)|((uint64_t)p[3]<<32)
          |((uint64_t)p[4]<<24)|((uint64_t)p[5]<<16)|((uint64_t)p[6]<<8)|p[7];
#endif
}

typedef struct { uint32_t sum; uint32_t cnt; } rb_stat;
typedef struct { uint32_t q; uint32_t range; uint32_t escape_bits; uint32_t limit; } rb_quant;

static inline rb_quant rb_quant_new(uint32_t q, uint32_t max, uint32_t bits) {
    rb_quant r;
    r.q = q;
    r.range = (max + 2u * q) / (2u * q + 1u) + 1u;
    uint32_t v = r.range - 1u;
    r.escape_bits = v ? (32u - rb_clz32(v)) : 0u;
    r.limit = 4u * bits - r.escape_bits - 1u;
    return r;
}

static inline int32_t rb_iabs32(int32_t v) { return v < 0 ? -v : v; }

static inline int32_t rb_bucket0(int32_t v) {
    int32_t a = v < 0 ? -v : v;
    int32_t b = (a > 0) + (a >= 18) + (a >= 67) + (a >= 276);
    return v < 0 ? -b : b;
}

static inline int32_t rb_bucket_q(int32_t v, int32_t q, int32_t t1, int32_t t2, int32_t t3) {
    int32_t a = v < 0 ? -v : v;
    int32_t b = (a > q) + (a >= t1) + (a >= t2) + (a >= t3);
    return v < 0 ? -b : b;
}

static inline uint32_t rb_stats_k32(uint32_t sum, uint32_t cnt) {
    if (sum <= cnt) return 0u;
    uint32_t k = rb_clz32(cnt) - rb_clz32(sum - 1u);
    return k + ((cnt << k) < sum);
}

static const uint8_t rb_coded[12] = {10, 15, 15, 10, 14, 10, 15, 11, 11, 15, 10, 14};

/* Register-cached bitstream macros: bbuf (uint64_t), bcnt (uint32_t), bptr, bsafe, bend. */
#define RB_REFILL() do { \
    if (bcnt < 32u) { \
        if (RB_LIKELY((size_t)(bend - bptr) >= 8u)) { \
            bbuf |= rb_ld64(bptr) >> bcnt; \
            uint32_t _add = (64u - bcnt) & ~7u; \
            bcnt += _add; \
            bptr += _add >> 3; \
        } else { \
            while (bcnt <= 56u && bptr < bend) { \
                bbuf |= (uint64_t)(*bptr++) << (56u - bcnt); \
                bcnt += 8u; \
            } \
        } \
    } \
} while (0)

/* Read one Golomb-Rice / escape error into out_e; goto fail_label on corrupt/EOF. */
#define RB_READ_ERR(k_val, qt_range, qt_esc, qt_lim, out_e, fail_label) do { \
    RB_REFILL(); \
    uint32_t _zeros; \
    uint32_t _hi = (uint32_t)(bbuf >> 32); \
    if (RB_LIKELY(_hi != 0u)) { \
        uint32_t _z = rb_clz32(_hi); \
        if (RB_UNLIKELY(_z + 1u > bcnt)) goto fail_label; \
        bbuf <<= (_z + 1u); \
        bcnt -= (_z + 1u); \
        _zeros = _z; \
    } else { \
        _zeros = 0u; \
        for (;;) { \
            if (RB_UNLIKELY(bcnt < 32u)) goto fail_label; \
            bbuf <<= 32; \
            bcnt -= 32u; \
            _zeros += 32u; \
            if (_zeros > (qt_lim)) break; \
            RB_REFILL(); \
            uint32_t _hi2 = (uint32_t)(bbuf >> 32); \
            if (_hi2 != 0u) { \
                uint32_t _z2 = rb_clz32(_hi2); \
                if (RB_UNLIKELY(_z2 + 1u > bcnt)) goto fail_label; \
                bbuf <<= (_z2 + 1u); \
                bcnt -= (_z2 + 1u); \
                _zeros += _z2; \
                break; \
            } \
        } \
    } \
    if (RB_UNLIKELY(_zeros > (qt_lim))) goto fail_label; \
    uint64_t _code; \
    if (RB_UNLIKELY(_zeros == (qt_lim))) { \
        uint32_t _n = (qt_esc), _v = 0u; \
        if (_n) { \
            if (RB_UNLIKELY(bcnt < _n)) { RB_REFILL(); if (RB_UNLIKELY(bcnt < _n)) goto fail_label; } \
            _v = (uint32_t)(bbuf >> (64u - _n)); \
            bbuf <<= _n; \
            bcnt -= _n; \
        } \
        _code = _v + 1u; \
    } else { \
        uint32_t _k = (k_val), _v = 0u; if (_k > 31u) goto fail_label; \
        if (_k) { \
            if (RB_UNLIKELY(bcnt < _k)) { RB_REFILL(); if (RB_UNLIKELY(bcnt < _k)) goto fail_label; } \
            _v = (uint32_t)(bbuf >> (64u - _k)); \
            bbuf <<= _k; \
            bcnt -= _k; \
        } \
        _code = ((uint64_t)_zeros << _k) | _v; \
    } \
    if (RB_UNLIKELY(_code > (qt_range))) goto fail_label; \
    (out_e) = (int32_t)(_code >> 1) ^ -(int32_t)(_code & 1u); \
} while (0)

static inline void rb_emit_bayer_group(uint16_t *out, uint64_t dst_stride, uint64_t x0, uint64_t sw,
                                       uint64_t group, uint16_t *L[3][8]) {
    uint64_t pairs = sw >> 1;
    uint64_t tail = sw & 1u;
    for (uint64_t y = 0; y < 6; y++) {
        uint16_t *orow = out + (group * 6 + y) * dst_stride + x0;
        const uint16_t *p0, *p1;
        if ((y & 1u) == 0u) {
            p0 = L[0][2 + (y >> 1)] + 1;
            p1 = L[1][2 + y] + 1;
        } else {
            p0 = L[1][2 + y] + 1;
            p1 = L[2][2 + (y >> 1)] + 1;
        }
        for (uint64_t i = 0; i < pairs; i++) {
            orow[2 * i]     = p0[i];
            orow[2 * i + 1] = p1[i];
        }
        if (tail) orow[2 * pairs] = p0[pairs];
    }
}

static inline void rb_emit_xtrans_group(uint16_t *out, uint64_t dst_stride, uint64_t x0, uint64_t sw,
                                        uint64_t group, uint16_t *L[3][8]) {
    uint64_t blocks = sw / 6u;
    uint64_t rem = sw - blocks * 6u;
    for (uint64_t y = 0; y < 6; y++) {
        uint16_t *orow = out + (group * 6 + y) * dst_stride + x0;
        const uint16_t *pl[3];
        pl[0] = L[0][2 + (y >> 1)] + 1;
        pl[1] = L[1][2 + y] + 1;
        pl[2] = L[2][2 + (y >> 1)] + 1;
        const uint16_t *c0 = pl[rb_xt[y * 6 + 0]];
        const uint16_t *c1 = pl[rb_xt[y * 6 + 1]];
        const uint16_t *c2 = pl[rb_xt[y * 6 + 2]];
        const uint16_t *c3 = pl[rb_xt[y * 6 + 3]];
        const uint16_t *c4 = pl[rb_xt[y * 6 + 4]];
        const uint16_t *c5 = pl[rb_xt[y * 6 + 5]];
        uint64_t s = 0;
        uint16_t *dst = orow;
        for (uint64_t b = 0; b < blocks; b++, s += 4, dst += 6) {
            dst[0] = c0[s + 0];
            dst[1] = c1[s + 1];
            dst[2] = c2[s + 1];
            dst[3] = c3[s + 2];
            dst[4] = c4[s + 3];
            dst[5] = c5[s + 3];
        }
        if (rem) {
            if (rem > 0) dst[0] = c0[s + 0];
            if (rem > 1) dst[1] = c1[s + 1];
            if (rem > 2) dst[2] = c2[s + 1];
            if (rem > 3) dst[3] = c3[s + 2];
            if (rem > 4) dst[4] = c4[s + 3];
        }
    }
}

/* ---- Specialized Lossless Bayer (size = 384, q = 0, all pixels coded) ---- */
static uint64_t rb_decode_stripe_lossless_bayer(
    const uint8_t *src, uint64_t data_len, uint32_t bits, uint64_t sw, uint64_t groups,
    uint16_t *out, uint64_t dst_stride, uint64_t x0)
{
    enum { SIZE = 384, ST = 386 };
    uint16_t store[18 * ST];
    memset(store, 0, sizeof(store));
    uint16_t *L[3][8];
    const uint64_t count[3] = {3, 6, 3};
    const uint64_t baseoff[3] = {0, 5 * ST, 13 * ST};
    for (int c = 0; c < 3; c++)
        for (uint64_t j = 0; j < 2 + count[c]; j++)
            L[c][j] = store + baseoff[c] + j * ST;

    const uint32_t max = (1u << bits) - 1u;
    const rb_quant quant = rb_quant_new(0u, max, bits);
    const uint32_t qrange = quant.range;
    const uint32_t qesc = quant.escape_bits;
    const uint32_t qlim = quant.limit;
    uint32_t initv = (qrange + 32u) >> 6;
    if (initv < 2u) initv = 2u;

    rb_stat stats[3 * 2 * 41];
    for (int i = 0; i < 3 * 2 * 41; i++) { stats[i].sum = initv; stats[i].cnt = 1u; }

    const uint8_t *bptr = src;
    const uint8_t *const bend = src + data_len;
    uint64_t bbuf = 0;
    uint32_t bcnt = 0;

#define DO_EVEN_BAYER(which_idx, pos_val) do { \
    uint16_t *rw = row[(which_idx)], *u1 = up1[(which_idx)], *u2 = up2[(which_idx)]; \
    uint32_t x = (pos_val) + 1u; \
    int32_t nw = u1[x - 1], n = u1[x], ne = u1[x + 1], nn = u2[x]; \
    int32_t a = rb_iabs32(nw - n), bb = rb_iabs32(ne - n), cc = rb_iabs32(nn - n); \
    int32_t ps = (a > bb && a > cc) ? (ne + nn) : ((bb > a && bb > cc) ? (nw + nn) : (nw + ne)); \
    int32_t pred = (ps + 2 * n) >> 2; \
    int32_t ctx = 9 * rb_bucket0(n - nn) + rb_bucket0(nw - n); \
    uint32_t actx = (uint32_t)(ctx < 0 ? -ctx : ctx); \
    rb_stat s = st_even[actx]; \
    uint32_t k = rb_stats_k32(s.sum, s.cnt); \
    int32_t e; \
    RB_READ_ERR(k, qrange, qesc, qlim, e, fail); \
    s.sum += (uint32_t)rb_iabs32(e); \
    if (s.cnt == 64u) { s.sum >>= 1; s.cnt = 32u; } \
    s.cnt++; \
    st_even[actx] = s; \
    if (ctx < 0) e = -e; \
    rw[x] = (uint16_t)((uint32_t)(pred + e) & max); \
} while (0)

#define DO_ODD_BAYER(which_idx, pos_val) do { \
    uint16_t *rw = row[(which_idx)], *u1 = up1[(which_idx)]; \
    uint32_t x = (pos_val) + 1u; \
    int32_t nw = u1[x - 1], n = u1[x], ne = u1[x + 1]; \
    int32_t west = rw[x - 1], east = rw[x + 1]; \
    int32_t lo = nw < ne ? nw : ne, hi = nw > ne ? nw : ne; \
    int32_t pred = (n >= lo && n <= hi) ? ((west + east) >> 1) : ((west + east + 2 * n) >> 2); \
    int32_t ctx = 9 * rb_bucket0(n - nw) + rb_bucket0(nw - west); \
    uint32_t actx = (uint32_t)(ctx < 0 ? -ctx : ctx); \
    rb_stat s = st_odd[actx]; \
    uint32_t k = rb_stats_k32(s.sum, s.cnt); \
    int32_t e; \
    RB_READ_ERR(k, qrange, qesc, qlim, e, fail); \
    s.sum += (uint32_t)rb_iabs32(e); \
    if (s.cnt == 64u) { s.sum >>= 1; s.cnt = 32u; } \
    s.cnt++; \
    st_odd[actx] = s; \
    if (ctx < 0) e = -e; \
    rw[x] = (uint16_t)((uint32_t)(pred + e) & max); \
} while (0)

    for (uint64_t group = 0; group < groups; group++) {
        for (int c = 0; c < 3; c++) {
            uint64_t n = 2 + count[c];
            uint16_t *t0 = L[c][0], *t1 = L[c][1];
            L[c][0] = L[c][n - 2]; L[c][n - 2] = t0;
            L[c][1] = L[c][n - 1]; L[c][n - 1] = t1;
        }
        uint64_t started[3] = {0, 0, 0};
        for (uint32_t pair = 0; pair < 6; pair++) {
            int c0 = (pair & 1u) == 0u ? 0 : 1;
            int c1 = (pair & 1u) == 0u ? 1 : 2;
            uint64_t y0 = 2 + started[c0]++;
            uint64_t y1 = 2 + started[c1]++;
            uint16_t *row[2] = { L[c0][y0],     L[c1][y1] };
            uint16_t *up1[2] = { L[c0][y0 - 1], L[c1][y1 - 1] };
            uint16_t *up2[2] = { L[c0][y0 - 2], L[c1][y1 - 2] };
            row[0][0] = up1[0][1]; row[0][SIZE + 1] = up1[0][SIZE];
            row[1][0] = up1[1][1]; row[1][SIZE + 1] = up1[1][SIZE];

            rb_stat *st_even = &stats[(pair % 3u) * 82u];
            rb_stat *st_odd  = st_even + 41u;

            for (uint32_t even = 0; even < 8; even += 2) {
                DO_EVEN_BAYER(0, even);
                DO_EVEN_BAYER(1, even);
            }
            for (uint32_t even = 8; even < SIZE; even += 2) {
                DO_EVEN_BAYER(0, even);
                DO_EVEN_BAYER(1, even);
                DO_ODD_BAYER(0, even - 7u);
                DO_ODD_BAYER(1, even - 7u);
            }
            for (uint32_t odd_pos = SIZE - 7u; odd_pos < SIZE; odd_pos += 2) {
                DO_ODD_BAYER(0, odd_pos);
                DO_ODD_BAYER(1, odd_pos);
            }
        }
        rb_emit_bayer_group(out, dst_stride, x0, sw, group, L);
    }
#undef DO_EVEN_BAYER
#undef DO_ODD_BAYER
    return 0;
fail:
    return 1;
}

/* ---- Specialized Lossless X-Trans (size = 512, q = 0) ---- */
static uint64_t rb_decode_stripe_lossless_xtrans(
    const uint8_t *src, uint64_t data_len, uint32_t bits, uint64_t sw, uint64_t groups,
    uint16_t *out, uint64_t dst_stride, uint64_t x0)
{
    enum { SIZE = 512, ST = 514 };
    uint16_t store[18 * ST];
    memset(store, 0, sizeof(store));
    uint16_t *L[3][8];
    const uint64_t count[3] = {3, 6, 3};
    const uint64_t baseoff[3] = {0, 5 * ST, 13 * ST};
    for (int c = 0; c < 3; c++)
        for (uint64_t j = 0; j < 2 + count[c]; j++)
            L[c][j] = store + baseoff[c] + j * ST;

    const uint32_t max = (1u << bits) - 1u;
    const rb_quant quant = rb_quant_new(0u, max, bits);
    const uint32_t qrange = quant.range;
    const uint32_t qesc = quant.escape_bits;
    const uint32_t qlim = quant.limit;
    uint32_t initv = (qrange + 32u) >> 6;
    if (initv < 2u) initv = 2u;

    rb_stat stats[3 * 2 * 41];
    for (int i = 0; i < 3 * 2 * 41; i++) { stats[i].sum = initv; stats[i].cnt = 1u; }

    const uint8_t *bptr = src;
    const uint8_t *const bend = src + data_len;
    uint64_t bbuf = 0;
    uint32_t bcnt = 0;

#define DO_EVEN_XT(which_idx, pos_val, mask_val) do { \
    uint16_t *rw = row[(which_idx)], *u1 = up1[(which_idx)], *u2 = up2[(which_idx)]; \
    uint32_t x = (pos_val) + 1u; \
    int32_t nw = u1[x - 1], n = u1[x], ne = u1[x + 1], nn = u2[x]; \
    int32_t a = rb_iabs32(nw - n), bb = rb_iabs32(ne - n), cc = rb_iabs32(nn - n); \
    int32_t ps = (a > bb && a > cc) ? (ne + nn) : ((bb > a && bb > cc) ? (nw + nn) : (nw + ne)); \
    int32_t pred = (ps + 2 * n) >> 2; \
    if (((mask_val) >> ((pos_val) & 3u)) & 1u) { \
        int32_t ctx = 9 * rb_bucket0(n - nn) + rb_bucket0(nw - n); \
        uint32_t actx = (uint32_t)(ctx < 0 ? -ctx : ctx); \
        rb_stat s = st_even[actx]; \
        uint32_t k = rb_stats_k32(s.sum, s.cnt); \
        int32_t e; \
        RB_READ_ERR(k, qrange, qesc, qlim, e, fail); \
        s.sum += (uint32_t)rb_iabs32(e); \
        if (s.cnt == 64u) { s.sum >>= 1; s.cnt = 32u; } \
        s.cnt++; \
        st_even[actx] = s; \
        if (ctx < 0) e = -e; \
        rw[x] = (uint16_t)((uint32_t)(pred + e) & max); \
    } else { \
        rw[x] = (uint16_t)pred; \
    } \
} while (0)

#define DO_ODD_XT(which_idx, pos_val, mask_val) do { \
    uint16_t *rw = row[(which_idx)], *u1 = up1[(which_idx)]; \
    uint32_t x = (pos_val) + 1u; \
    int32_t nw = u1[x - 1], n = u1[x], ne = u1[x + 1]; \
    int32_t west = rw[x - 1], east = rw[x + 1]; \
    int32_t lo = nw < ne ? nw : ne, hi = nw > ne ? nw : ne; \
    int32_t pred = (n >= lo && n <= hi) ? ((west + east) >> 1) : ((west + east + 2 * n) >> 2); \
    if (((mask_val) >> ((pos_val) & 3u)) & 1u) { \
        int32_t ctx = 9 * rb_bucket0(n - nw) + rb_bucket0(nw - west); \
        uint32_t actx = (uint32_t)(ctx < 0 ? -ctx : ctx); \
        rb_stat s = st_odd[actx]; \
        uint32_t k = rb_stats_k32(s.sum, s.cnt); \
        int32_t e; \
        RB_READ_ERR(k, qrange, qesc, qlim, e, fail); \
        s.sum += (uint32_t)rb_iabs32(e); \
        if (s.cnt == 64u) { s.sum >>= 1; s.cnt = 32u; } \
        s.cnt++; \
        st_odd[actx] = s; \
        if (ctx < 0) e = -e; \
        rw[x] = (uint16_t)((uint32_t)(pred + e) & max); \
    } else { \
        rw[x] = (uint16_t)pred; \
    } \
} while (0)

    for (uint64_t group = 0; group < groups; group++) {
        for (int c = 0; c < 3; c++) {
            uint64_t n = 2 + count[c];
            uint16_t *t0 = L[c][0], *t1 = L[c][1];
            L[c][0] = L[c][n - 2]; L[c][n - 2] = t0;
            L[c][1] = L[c][n - 1]; L[c][n - 1] = t1;
        }
        uint64_t started[3] = {0, 0, 0};
        for (uint32_t pair = 0; pair < 6; pair++) {
            int c0 = (pair & 1u) == 0u ? 0 : 1;
            int c1 = (pair & 1u) == 0u ? 1 : 2;
            uint64_t y0 = 2 + started[c0]++;
            uint64_t y1 = 2 + started[c1]++;
            uint16_t *row[2] = { L[c0][y0],     L[c1][y1] };
            uint16_t *up1[2] = { L[c0][y0 - 1], L[c1][y1 - 1] };
            uint16_t *up2[2] = { L[c0][y0 - 2], L[c1][y1 - 2] };
            row[0][0] = up1[0][1]; row[0][SIZE + 1] = up1[0][SIZE];
            row[1][0] = up1[1][1]; row[1][SIZE + 1] = up1[1][SIZE];

            uint32_t m0 = rb_coded[pair * 2u + 0u];
            uint32_t m1 = rb_coded[pair * 2u + 1u];
            rb_stat *st_even = &stats[(pair % 3u) * 82u];
            rb_stat *st_odd  = st_even + 41u;

            for (uint32_t even = 0; even < 8; even += 2) {
                DO_EVEN_XT(0, even, m0);
                DO_EVEN_XT(1, even, m1);
            }
            for (uint32_t even = 8; even < SIZE; even += 2) {
                DO_EVEN_XT(0, even, m0);
                DO_EVEN_XT(1, even, m1);
                DO_ODD_XT(0, even - 7u, m0);
                DO_ODD_XT(1, even - 7u, m1);
            }
            for (uint32_t odd_pos = SIZE - 7u; odd_pos < SIZE; odd_pos += 2) {
                DO_ODD_XT(0, odd_pos, m0);
                DO_ODD_XT(1, odd_pos, m1);
            }
        }
        rb_emit_xtrans_group(out, dst_stride, x0, sw, group, L);
    }
#undef DO_EVEN_XT
#undef DO_ODD_XT
    return 0;
fail:
    return 1;
}

/* ---- General Lossy Stripe Decoder ---- */
static uint64_t rb_decode_stripe_lossy(
    const uint8_t *src, uint64_t data_len, const uint8_t *quants,
    uint64_t xtrans, uint32_t bits, uint64_t sw, uint64_t groups,
    uint16_t *out, uint64_t dst_stride, uint64_t x0)
{
    uint32_t size = xtrans ? 512u : 384u;
    uint32_t st = size + 2u;
    uint16_t store[18 * 514];
    memset(store, 0, sizeof(uint16_t) * 18u * st);
    uint16_t *L[3][8];
    const uint64_t count[3] = {3, 6, 3};
    const uint64_t baseoff[3] = {0, 5 * st, 13 * st};
    for (int c = 0; c < 3; c++)
        for (uint64_t j = 0; j < 2 + count[c]; j++)
            L[c][j] = store + baseoff[c] + j * st;

    const uint32_t max = (1u << bits) - 1u;
    rb_quant fine_q[3];
    rb_stat fstats[3 * 3 * 2 * 5];
    for (uint32_t p = 0; p < 3; p++) {
        fine_q[p] = rb_quant_new(p, max, bits);
        uint32_t v = (fine_q[p].range + 32u) >> 6;
        if (v < 2u) v = 2u;
        for (int i = 0; i < 30; i++) {
            fstats[p * 30u + i].sum = v;
            fstats[p * 30u + i].cnt = 1u;
        }
    }
    rb_stat sstats[3 * 2 * 41];

    const uint8_t *bptr = src;
    const uint8_t *const bend = src + data_len;
    uint64_t bbuf = 0;
    uint32_t bcnt = 0;
    int32_t current = -1;
    rb_quant quant = rb_quant_new(0u, max, bits);

    for (uint64_t group = 0; group < groups; group++) {
        uint32_t q = quants[group];
        if (current != (int32_t)q) {
            quant = rb_quant_new(q, max, bits);
            uint32_t v = (quant.range + 32u) >> 6;
            if (v < 2u) v = 2u;
            for (int i = 0; i < 3 * 2 * 41; i++) { sstats[i].sum = v; sstats[i].cnt = 1u; }
            current = (int32_t)q;
        }
        int32_t iq = (int32_t)q;
        int32_t t1 = 18 + 3 * iq, t2 = 67 + 5 * iq, t3 = 276 + 7 * iq;
        for (int c = 0; c < 3; c++) {
            uint64_t n = 2 + count[c];
            uint16_t *t0 = L[c][0], *t1p = L[c][1];
            L[c][0] = L[c][n - 2]; L[c][n - 2] = t0;
            L[c][1] = L[c][n - 1]; L[c][n - 1] = t1p;
        }
        uint64_t started[3] = {0, 0, 0};
        for (uint32_t pair = 0; pair < 6; pair++) {
            int c0 = (pair & 1u) == 0u ? 0 : 1;
            int c1 = (pair & 1u) == 0u ? 1 : 2;
            uint64_t y0 = 2 + started[c0]++;
            uint64_t y1 = 2 + started[c1]++;
            uint16_t *row[2] = { L[c0][y0],     L[c1][y1] };
            uint16_t *up1[2] = { L[c0][y0 - 1], L[c1][y1 - 1] };
            uint16_t *up2[2] = { L[c0][y0 - 2], L[c1][y1 - 2] };
            row[0][0] = up1[0][1]; row[0][size + 1] = up1[0][size];
            row[1][0] = up1[1][1]; row[1][size + 1] = up1[1][size];

            for (uint32_t even = 0; even < size + 8u; even += 2u) {
                for (uint32_t odd = 0; odd < 2u; odd++) {
                    if (odd == 1u && even < 7u) continue;
                    uint32_t pos = odd ? (even - 7u) : even;
                    if (pos >= size) continue;
                    uint32_t x = pos + 1u;
                    for (int which = 0; which < 2; which++) {
                        uint16_t *rw = row[which], *u1 = up1[which], *u2 = up2[which];
                        int32_t nw = u1[x - 1], n = u1[x], ne = u1[x + 1], nn = u2[x];
                        int32_t west = rw[x - 1], east = rw[x + 1];
                        int32_t pred, g1, g2;
                        if (odd == 0u) {
                            int32_t a = rb_iabs32(nw - n), bb = rb_iabs32(ne - n), cc = rb_iabs32(nn - n);
                            int32_t ps = (a > bb && a > cc) ? (ne + nn) : ((bb > a && bb > cc) ? (nw + nn) : (nw + ne));
                            pred = (ps + 2 * n) >> 2;
                            g1 = n - nn;
                            g2 = nw - n;
                        } else {
                            int32_t lo = nw < ne ? nw : ne, hi = nw > ne ? nw : ne;
                            pred = (n >= lo && n <= hi) ? ((west + east) >> 1) : ((west + east + 2 * n) >> 2);
                            g1 = n - nw;
                            g2 = nw - west;
                        }
                        int coded = !xtrans || (((rb_coded[pair * 2u + which] >> (pos & 3u)) & 1u) != 0u);
                        int32_t value = pred;
                        if (coded) {
                            uint32_t ag1 = (uint32_t)rb_iabs32(g1), ag2 = (uint32_t)rb_iabs32(g2);
                            uint32_t contrast = ag1 + ag2;
                            uint32_t precision;
                            if (contrast <= 5u) precision = 0u;
                            else if (contrast == 6u) precision = q < 1u ? q : 1u;
                            else if (contrast == 7u) precision = q < 2u ? q : 2u;
                            else precision = q;

                            int32_t sign, e;
                            rb_quant used;
                            rb_stat *stp;
                            if (precision < q) {
                                int32_t s1 = ag1 <= precision ? 0 : (g1 < 0 ? -1 : 1);
                                int32_t s2 = ag2 <= precision ? 0 : (g2 < 0 ? -1 : 1);
                                int32_t ctx = 3 * s1 + s2;
                                sign = ctx;
                                uint32_t si = ((precision * 3u + (pair % 3u)) * 2u + odd) * 5u + (uint32_t)rb_iabs32(ctx);
                                stp = &fstats[si];
                                used = fine_q[precision];
                            } else {
                                int32_t ctx = 9 * rb_bucket_q(g1, iq, t1, t2, t3) + rb_bucket_q(g2, iq, t1, t2, t3);
                                sign = ctx;
                                uint32_t si = ((pair % 3u) * 2u + odd) * 41u + (uint32_t)rb_iabs32(ctx);
                                stp = &sstats[si];
                                used = quant;
                            }
                            rb_stat s = *stp;
                            uint32_t k = rb_stats_k32(s.sum, s.cnt);
                            RB_READ_ERR(k, used.range, used.escape_bits, used.limit, e, fail);
                            s.sum += (uint32_t)rb_iabs32(e);
                            if (s.cnt == 64u) { s.sum >>= 1; s.cnt = 32u; }
                            s.cnt++;
                            *stp = s;
                            if (sign < 0) e = -e;
                            int64_t step = (int64_t)(2u * used.q + 1u);
                            int64_t v = (int64_t)pred + (int64_t)e * step;
                            int64_t rspan = (int64_t)used.range * step;
                            if (v < -(int64_t)used.q) v += rspan;
                            else if (v > (int64_t)(max + used.q)) v -= rspan;
                            if (v < 0) v = 0;
                            else if (v > (int64_t)max) v = (int64_t)max;
                            value = (int32_t)v;
                        }
                        rw[x] = (uint16_t)value;
                    }
                }
            }
        }
        if (xtrans) rb_emit_xtrans_group(out, dst_stride, x0, sw, group, L);
        else rb_emit_bayer_group(out, dst_stride, x0, sw, group, L);
    }
    return 0;
fail:
    return 1;
}

/* Borrowed caller or mapped output. The task group owns disjoint stripe
 * columns until all workers join. No integer-address conversion or global. */
struct lamaraw_raf_borrow { uint16_t *data; size_t len; };
int32_t lamaraw_raf_decode_stripe(const uint8_t *src, size_t slen,
    const uint8_t *quants, size_t qlen, const struct lamaraw_raf_borrow *image,
    uint64_t lossless, uint64_t xtrans, uint64_t bits,
    uint64_t w, uint64_t h, uint64_t x0) {
    if (!image || !image->data || !src || slen < 8u || slen > PTRDIFF_MAX ||
        lossless > 1 || xtrans > 1 || (bits != 12 && bits != 14 && bits != 16) ||
        !w || !h || w > 65535 || h > 65535 || h % 6 || x0 >= w || x0 % 768)
        return 0;
    if (h > image->len / w) return 0;
    uint64_t groups = h / 6, sw = w - x0;
    if (sw > 768) sw = 768;
    if ((!lossless && (!quants || qlen != groups)) || (lossless && qlen))
        return 0;
    /* At least one bit per coded sensor position. Even partial final stripes
       encode a complete 768-column predictor lattice. */
    if (slen < groups * 576) return 0;
    uint64_t rc;
    if (lossless && xtrans)
        rc = rb_decode_stripe_lossless_xtrans(src, slen, (uint32_t)bits, sw, groups, image->data, w, x0);
    else if (lossless)
        rc = rb_decode_stripe_lossless_bayer(src, slen, (uint32_t)bits, sw, groups, image->data, w, x0);
    else
        rc = rb_decode_stripe_lossy(src, slen, quants, xtrans, (uint32_t)bits, sw, groups, image->data, w, x0);
    return rc == 0;
}
