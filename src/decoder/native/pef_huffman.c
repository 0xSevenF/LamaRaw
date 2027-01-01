/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 * Pentax delta predictor layout based on LibRaw pentax_load_raw
 * (Copyright (C) 2008-2026 LibRaw LLC, LGPL-2.1 / CDDL-1.0) and
 * RawSpeed PentaxDecompressor.cpp (Copyright (C) 2009-2014 Klaus Post,
 * 2015 Pedro Corte-Real, 2017 Axel Waggershauser, LGPL-2.1-or-later).
 * Bounded actual-bit-count reader; no speculative full-frame scratch.
 */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef struct {const uint8_t*p;size_t left;uint64_t buf;unsigned have;} reader;
static inline uint64_t load_be(const uint8_t*p){
    uint64_t w;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__
    memcpy(&w,p,8);return __builtin_bswap64(w);
#elif defined(_MSC_VER)
    return ((uint64_t)p[0]<<56)|((uint64_t)p[1]<<48)|((uint64_t)p[2]<<40)|((uint64_t)p[3]<<32)|
        ((uint64_t)p[4]<<24)|((uint64_t)p[5]<<16)|((uint64_t)p[6]<<8)|p[7];
#else
    (void)w;return ((uint64_t)p[0]<<56)|((uint64_t)p[1]<<48)|((uint64_t)p[2]<<40)|((uint64_t)p[3]<<32)|
        ((uint64_t)p[4]<<24)|((uint64_t)p[5]<<16)|((uint64_t)p[6]<<8)|p[7];
#endif
}
static inline void refill(reader*r){
    if(r->have<32 && r->left>=8){
        unsigned n=(64-r->have)/8, bits=n*8;
        uint64_t w=load_be(r->p);
        r->buf|=(w>>(64-bits))<<(64-r->have-bits);
        r->p+=n;r->left-=n;r->have+=bits;
    }else while(r->have<=56&&r->left){
        r->buf|=(uint64_t)*r->p++<<(56-r->have);r->have+=8;--r->left;
    }
}
struct lamaraw_pef_borrow{uint16_t*data;size_t len;};
int32_t lamaraw_pef_decode_huffman(const uint8_t*src,size_t len,
    const uint16_t*table,size_t count,const struct lamaraw_pef_borrow*dst,
    uint64_t w,uint64_t h){
    if(!src||!len||len>PTRDIFF_MAX||!table||count!=4096||!dst||!dst->data||
       !w||!h||w%2||w>8384||h>6208||h>dst->len/w||dst->len>PTRDIFF_MAX/sizeof(uint16_t))
        return 0;
    reader r={src,len,0,0};
    uint16_t*out=dst->data;
    for(size_t y=0;y<h;++y){
        int32_t pred[2]={0,0};
        if(y>=2){pred[0]=out[(y-2)*w];pred[1]=out[(y-2)*w+1];}
        for(size_t x=0;x<w;++x){
            if(r.have<32)refill(&r);
            unsigned e=table[r.buf>>52],clen=e>>8,n=e&255;
            if(clen==0||clen>12||n>14||clen+n>r.have)return 0;
            r.buf<<=clen;r.have-=clen;
            int32_t diff=0;
            if(n){
                unsigned v=(unsigned)(r.buf>>(64-n));
                r.buf<<=n;r.have-=n;
                diff=(v&(1u<<(n-1)))?(int32_t)v:(int32_t)v-(int32_t)((1u<<n)-1u);
            }
            int32_t value=pred[x&1]+diff;
            if((unsigned)value>65535u)return 0;
            pred[x&1]=value;out[y*w+x]=(uint16_t)value;
        }
    }
    return 1;
}
