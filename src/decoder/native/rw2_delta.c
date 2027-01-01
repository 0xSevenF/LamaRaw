/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 * Panasonic V4 delta packets, ported from the user's RawBlood RW2 decoder.
 * Based on LibRaw src/decoders/decoders_dcraw.cpp (panasonic_load_raw,
 * pana_data), Copyright (C) 2008-2026 LibRaw LLC (LGPL-2.1 / CDDL-1.0),
 * and RawSpeed PanasonicV4Decompressor.cpp, Copyright (C) 2009-2014
 * Klaus Post, 2014 Pedro Corte-Real, 2017-2018 Roman Lebedev (LGPL-2.1-or-later).
 */
#include <stdint.h>
#include <stddef.h>
#include <string.h>

enum { CHUNK = 16384, ROTATION = 8184, SPLIT = 8200,
       PACKETS = 1024, PPS = 14, SAMPLES = PACKETS * PPS };

static inline uint64_t load_le64(const uint8_t *p) {
#if (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__) || defined(_WIN32)
    uint64_t v; memcpy(&v, p, sizeof v); return v;
#else
    return (uint64_t)p[0] | ((uint64_t)p[1]<<8) | ((uint64_t)p[2]<<16) |
        ((uint64_t)p[3]<<24) | ((uint64_t)p[4]<<32) | ((uint64_t)p[5]<<40) |
        ((uint64_t)p[6]<<48) | ((uint64_t)p[7]<<56);
#endif
}

/* Both words are read from exactly the stored chunk, including the one
 * packet whose low/high words straddle the rotation wrap. */
static inline uint64_t logical_word(const uint8_t *p, unsigned lg) {
    return load_le64(p + (lg < SPLIT ? lg + ROTATION : lg - SPLIT));
}

/* All packets contain exactly 128 real bits. Maximum consumption:
 * fourteen 8-bit symbols, four 2-bit shift codes, and two 4-bit seed tails. */
static inline unsigned take(uint64_t hi, uint64_t lo, unsigned *pos, unsigned n) {
    unsigned p = *pos;
    *pos += n;
    uint64_t top = p == 0 ? hi : p < 64 ? (hi << p) | (lo >> (64-p)) :
                   p == 64 ? lo : lo << (p-64);
    return (unsigned)(top >> (64-n));
}

/* With both initial 8-bit seed prefixes nonzero, all remaining symbols
 * have fixed positions. Decode the two interleaved predictor chains
 * directly from the registers. Zero-prefix packets use the general path. */
static inline unsigned at(uint64_t hi,uint64_t lo,unsigned p,unsigned n) {
    uint64_t top=p==0?hi:p<64?(hi<<p)|(lo>>(64-p)):p==64?lo:lo<<(p-64);
    return (unsigned)(top>>(64-n));
}
static inline unsigned delta(unsigned prev,unsigned j,unsigned sh) {
    if (!j) return prev;
    int t=(int)prev-(int)(128u<<sh);
    unsigned base=t<0 || sh==4 ? (unsigned)t&((1u<<sh)-1u) : (unsigned)t;
    return base+(j<<sh);
}
static inline void seeded_packet(uint64_t hi,uint64_t lo,uint16_t *out) {
    unsigned a=at(hi,lo,0,12), b=at(hi,lo,12,12);
    unsigned s=4u>>(3-at(hi,lo,24,2));
    out[0]=(uint16_t)a;out[1]=(uint16_t)b;
    a=delta(a,at(hi,lo,26,8),s);out[2]=(uint16_t)a;
    b=delta(b,at(hi,lo,34,8),s);out[3]=(uint16_t)b;
    a=delta(a,at(hi,lo,42,8),s);out[4]=(uint16_t)a;
    s=4u>>(3-at(hi,lo,50,2));
    b=delta(b,at(hi,lo,52,8),s);out[5]=(uint16_t)b;
    a=delta(a,at(hi,lo,60,8),s);out[6]=(uint16_t)a;
    b=delta(b,at(hi,lo,68,8),s);out[7]=(uint16_t)b;
    s=4u>>(3-at(hi,lo,76,2));
    a=delta(a,at(hi,lo,78,8),s);out[8]=(uint16_t)a;
    b=delta(b,at(hi,lo,86,8),s);out[9]=(uint16_t)b;
    a=delta(a,at(hi,lo,94,8),s);out[10]=(uint16_t)a;
    s=4u>>(3-at(hi,lo,102,2));
    b=delta(b,at(hi,lo,104,8),s);out[11]=(uint16_t)b;
    a=delta(a,at(hi,lo,112,8),s);out[12]=(uint16_t)a;
    b=delta(b,at(hi,lo,120,8),s);out[13]=(uint16_t)b;
}
static inline int packet(uint64_t hi, uint64_t lo, uint16_t *out) {
    if ((hi>>56) && ((hi>>44)&255u)) {
        seeded_packet(hi,lo,out);
        return 1;
    }
    unsigned pos=0, shift=0;
    int pred[2] = {0,0};
    unsigned seeded[2] = {0,0};
    for (unsigned i=0; i<PPS; ++i) {
        if (i%3==2) shift=4u>>(3-take(hi,lo,&pos,2));
        unsigned j=take(hi,lo,&pos,8), q=i&1;
        int v=pred[q];
        if (seeded[q]) {
            if (j) {
                int t=v-(int)(128u<<shift);
                if (t<0 || shift==4) t=(int)((unsigned)t & ((1u<<shift)-1u));
                v=t+(int)(j<<shift);
            }
        } else if (j || i>11) {
            v=(int)((j<<4)|take(hi,lo,&pos,4));
            seeded[q]=1;
        }
        /* V4 predictors can exceed the nominal 12-bit white level. Preserve
         * the actual decoded value (LibRaw/RAWmakase convention). At most
         * twelve bounded residuals follow two 12-bit seeds. */
        if ((unsigned)v>UINT16_MAX) return 0;
        pred[q]=v;
        out[i]=(uint16_t)v;
    }
    return 1;
}

struct lamaraw_rw2_borrow { uint16_t *data; size_t len; };
/* Bounded groups, output range is disjoint between joined worker tasks. */
int32_t lamaraw_rw2_decode_chunks(const uint8_t *src, size_t len,
        const struct lamaraw_rw2_borrow *image, uint64_t start) {
    if (!src || !image || !image->data || !len || len%CHUNK ||
        len>PTRDIFF_MAX || image->len>PTRDIFF_MAX/sizeof(uint16_t) || start>image->len || start%SAMPLES ||
        image->len%PPS || (len/CHUNK-1)>=(image->len-start)/SAMPLES+((image->len-start)%SAMPLES!=0))
        return 0;
    uint16_t *out=image->data+(size_t)start;
    size_t remaining=image->len-(size_t)start;
    for (size_t c=0;c<len;c+=CHUNK) {
        const uint8_t *p=src+c;
        unsigned packets=remaining<SAMPLES?(unsigned)(remaining/PPS):PACKETS;
        for (unsigned k=0;k<packets;++k) {
            unsigned lg=16*k;
            if (!packet(logical_word(p,lg+8),logical_word(p,lg),out)) return 0;
            out+=PPS;
            remaining-=PPS;
        }
    }
    return 1;
}
