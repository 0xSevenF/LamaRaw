/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 * Olympus adaptive residual and spatial predictor based on RawSpeed
 * OlympusDecompressor.cpp (Copyright (C) 2009-2014 Klaus Post,
 * 2014-2015 Pedro Corte-Real, 2017-2024 Roman Lebedev, LGPL-2.1-or-later).
 * Actual-bit-count reader; output itself supplies the two previous rows.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
typedef struct {const uint8_t *p;size_t left;uint64_t buf;unsigned have;} reader;
static inline uint64_t load_be(const uint8_t *p){
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__
    uint64_t w;memcpy(&w,p,8);return __builtin_bswap64(w);
#else
    return ((uint64_t)p[0]<<56)|((uint64_t)p[1]<<48)|((uint64_t)p[2]<<40)|
           ((uint64_t)p[3]<<32)|((uint64_t)p[4]<<24)|((uint64_t)p[5]<<16)|
           ((uint64_t)p[6]<<8)|p[7];
#endif
}
static inline void refill(reader *r){
    if(r->have<32&&r->left>=8){
        unsigned n=(64-r->have)/8,bits=8*n;
        r->buf|=(load_be(r->p)>>(64-bits))<<(64-r->have-bits);
        r->p+=n;r->left-=n;r->have+=bits;
    }else while(r->have<=56&&r->left){
        r->buf|=(uint64_t)*r->p++<<(56-r->have);r->have+=8;--r->left;
    }
}
static inline unsigned active(unsigned v){
#if defined(__GNUC__) || defined(__clang__)
    return v?32u-(unsigned)__builtin_clz(v):0u;
#else
    unsigned n=0;while(v){++n;v>>=1;}return n;
#endif
}
typedef struct {unsigned mag,small;int avg;} carry;
static inline int residual(reader *r,carry *c,int *out){
    if(r->have<32)refill(r);
    unsigned bias=c->small<3?2:0;
    int n=(int)active(c->mag)-(int)bias;
    if(n<(int)(2+bias))n=(int)(2+bias);
    if(n>14||r->have<4)return 0;
    unsigned prefix=(unsigned)(r->buf>>49),sign=prefix>>14,low=(prefix>>12)&3;
    unsigned zeros=12-active(prefix&4095u),high,used;
    if(zeros!=12){high=zeros;used=4+zeros;}
    else{
        unsigned highbits=15u-(unsigned)n;
        used=16+highbits;
        if(r->have<used+(unsigned)n)return 0;
        high=(unsigned)((r->buf<<15)>>(64-highbits));
    }
    unsigned total=used+(unsigned)n;
    if(total>r->have)return 0;
    unsigned mag=(high<<(unsigned)n)|
        (unsigned)((r->buf<<used)>>(64-(unsigned)n));
    if(mag>=32768u)return 0;
    r->buf<<=total;r->have-=total;
    int diff=(sign?-(int)mag-1:(int)mag)+c->avg;
    int a=diff*3+c->avg;
    c->avg=a>=0?a/32:-((-a+31)/32);
    c->mag=mag;c->small=mag>16?0:c->small+1;
    *out=diff*4+(int)low;return 1;
}
struct lamaraw_orf_borrow{uint16_t *data;size_t len;};
int32_t lamaraw_orf_decode(const uint8_t *src,size_t len,
    const struct lamaraw_orf_borrow *dst,uint64_t w,uint64_t h){
    if(!src||!len||len>PTRDIFF_MAX||!dst||!dst->data||
       !w||!h||w%2||w>10400||h>7796||h>dst->len/w||
       dst->len>PTRDIFF_MAX/sizeof(uint16_t))return 0;
    reader r={src,len,0,0};
    for(size_t y=0;y<h;++y){
        carry c[2]={{0,0,0},{0,0,0}};
        uint16_t *row=dst->data+y*w;
        const uint16_t *up=y>=2?row-2*w:NULL;
        for(size_t x=0;x<w;++x){
            int d,pred=0;
            if(!residual(&r,&c[x&1],&d))return 0;
            if(!up){if(x>=2)pred=row[x-2];}
            else if(x<2)pred=up[x];
            else{
                int l=row[x-2],u=up[x],nw=up[x-2],dl=l-nw,du=u-nw;
                int al=abs(dl),au=abs(du);
                if((dl<0&&du>0)||(dl>0&&du<0))
                    pred=al>32||au>32?l+du:(l+u)/2;
                else pred=al>au?l:u;
            }
            int value=pred+d;
            if((unsigned)value>4095u)return 0;
            row[x]=(uint16_t)value;
        }
    }
    return 1;
}
