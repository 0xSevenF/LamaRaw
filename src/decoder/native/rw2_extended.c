/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 * Panasonic V5/V6/V7 packet layouts based on LibRaw decoders_libraw.cpp
 * (Copyright (C) 2008-2026 LibRaw LLC, LGPL-2.1 / CDDL-1.0) and RawSpeed:
 * V5 Copyright (C) 2018 Alexey Danilchenko, Stefan Hoffmeister, Roman Lebedev;
 * V6 Copyright (C) 2019 LibRaw LLC, 2020 Roman Lebedev;
 * V7 Copyright (C) 2022 LibRaw LLC, Jordan Neumeyer (LGPL-2.1-or-later).
 * Strict single-mosaic layouts; no legacy guesses or whole-frame staging.
 */
#include <stdint.h>
#include <stddef.h>
#include <string.h>

enum { CHUNK=16384, ROT=8184, SPLIT=8200, PACKETS=1024 };
static inline uint64_t load_le64(const uint8_t *p) {
#if (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__) || defined(_WIN32)
    uint64_t v; memcpy(&v,p,sizeof v); return v;
#else
    return (uint64_t)p[0] | ((uint64_t)p[1]<<8) | ((uint64_t)p[2]<<16) |
        ((uint64_t)p[3]<<24) | ((uint64_t)p[4]<<32) | ((uint64_t)p[5]<<40) |
        ((uint64_t)p[6]<<48) | ((uint64_t)p[7]<<56);
#endif
}
static inline uint64_t rotated_word(const uint8_t *p,unsigned lg){
    return load_le64(p+(lg<SPLIT?lg+ROT:lg-SPLIT));
}
static inline unsigned lsb(uint64_t lo,uint64_t hi,unsigned pos,unsigned n){
    uint64_t v=pos>=64?hi>>(pos-64):pos+n<=64?lo>>pos:(lo>>pos)|(hi<<(64-pos));
    return (unsigned)(v&((1u<<n)-1u));
}
static inline unsigned msb(uint64_t hi,uint64_t lo,unsigned pos,unsigned n){
    uint64_t v=pos==0?hi:pos<64?(hi<<pos)|(lo>>(64-pos)):pos==64?lo:lo<<(pos-64);
    return (unsigned)(v>>(64-n));
}
static inline void unpack(uint64_t lo,uint64_t hi,unsigned bits,unsigned pps,uint16_t *out){
    for(unsigned i=0;i<pps;++i)out[i]=(uint16_t)lsb(lo,hi,bits*i,bits);
}
/* The V6 rule differs from V4, including a zero residual on a seeded site.
 * Both pinned reference implementations subtract 15 and preserve values
 * through the wider predictor range; the reference saturation branch
 * yields zero for epixel<15 and the nominal bit mask above the wider range.
 */
static inline void v6(uint64_t lo,uint64_t hi,unsigned bits,unsigned pps,uint16_t *out){
    unsigned residual=bits==12?8:10,half=1u<<(residual-1);
    unsigned pos=0,base=0,mul=0,seeded[2]={0,0},previous[2]={0,0};
    unsigned threshold=1u<<(bits-1),spix_max=(1u<<(bits+2))-1u,mask=(1u<<bits)-1u;
    for(unsigned i=0;i<pps;++i){
        unsigned q=i&1;
        if(i%3==2){
            unsigned scale=msb(hi,lo,pos,2);pos+=2;
            if(scale==3)scale=4;
            mul=1u<<scale;base=half*mul;
        }
        unsigned n=i<2?bits:residual;
        unsigned v=msb(hi,lo,pos,n);pos+=n;
        if(seeded[q]){
            v*=mul;
            if(base<threshold && previous[q]>base)v+=previous[q]-base;
            previous[q]=v;
        }else{
            seeded[q]=v!=0;
            if(v)previous[q]=v;
            else v=previous[q];
        }
        out[i]=(uint16_t)(v<15?0:v-15>spix_max?mask:v-15);
    }
}
struct lamaraw_rw2_extended_borrow{uint16_t *data;size_t len;};
/* V5: complete 16 KiB blocks, possibly partial valid final packet group.
 * V6/V7: complete, unrotated 16-byte packets. All calls are whole packet
 * ranges, and joined tasks write only their disjoint output range. */
int32_t lamaraw_rw2_decode_extended(const uint8_t *src,size_t len,
        const struct lamaraw_rw2_extended_borrow *img,uint64_t start,
        uint64_t mode,uint64_t bits){
    if(!src||!img||!img->data||!len||len>PTRDIFF_MAX||
       img->len>PTRDIFF_MAX/sizeof(uint16_t)||start>img->len||
       (bits!=12&&bits!=14)||(mode!=5&&mode!=6&&mode!=7)||(mode==7&&bits!=14))
        return 0;
    unsigned pps=mode==6?(bits==12?14:11):(bits==12?10:9);
    size_t remaining=img->len-(size_t)start;
    if(!remaining||remaining%pps||start%pps)return 0;
    uint16_t*out=img->data+(size_t)start;
    if(mode==5){
        unsigned samples=pps*PACKETS;
        if(len%CHUNK||start%samples||
           len/CHUNK-1>=remaining/samples+(remaining%samples!=0))return 0;
        for(size_t c=0;c<len;c+=CHUNK){
            const uint8_t*p=src+c;
            unsigned packets=remaining<samples?(unsigned)(remaining/pps):PACKETS;
            for(unsigned k=0;k<packets;++k){
                unsigned lg=k*16;
                unpack(rotated_word(p,lg),rotated_word(p,lg+8),(unsigned)bits,pps,out);
                out+=pps;remaining-=pps;
            }
        }
    }else{
        if(len%16||len/16>remaining/pps)return 0;
        for(size_t p=0;p<len;p+=16){
            uint64_t lo=load_le64(src+p),hi=load_le64(src+p+8);
            if(mode==6)v6(lo,hi,(unsigned)bits,pps,out);
            else unpack(lo,hi,(unsigned)bits,pps,out);
            out+=pps;
        }
    }
    return 1;
}
