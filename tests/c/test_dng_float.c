/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 * Independent tiled CFA DNG fixture and stored-block zlib generator.
 */
#include "lamaraw.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define W 5u
#define H 3u
#define TW 4u
#define TH 2u
#define N (W*H)
#define TILES 4u
#define TAGS 14u
#define IFD_END (8u+2u+12u*TAGS+4u)
#define OFFSETS IFD_END
#define COUNTS (OFFSETS+4u*TILES)
#define FIRST (COUNTS+4u*TILES)
#define CAP 1024u
#define CANARY UINT32_C(0xfacecc77)

static const uint32_t src16[]={0,0x8000,0x3c00,0xbc00,0x0001,0x03ff,0x0400,0x7bff,0x7c00,0xfc00,0x7e01,0xfe01};
static const uint32_t exp16[]={0,0x80000000,0x3f800000,0xbf800000,0x33800000,0x387fc000,0x38800000,0x477fe000,0x7f800000,0xff800000,0x7fc02000,0xffc02000};
static const uint32_t src24[]={0,0x800000,0x3f0000,0xbf0000,0x000001,0x00ffff,0x010000,0x7effff,0x7f0000,0xff0000,0x7f8001,0xff8001};
static const uint32_t exp24[]={0,0x80000000,0x3f800000,0xbf800000,0x18800000,0x207fff00,0x20800000,0x5f7fff80,0x7f800000,0xff800000,0x7fc00080,0xffc00080};
static const uint32_t src32[]={0,0x80000000,0x3f800000,0xbf800000,1,0x007fffff,0x00800000,0x7f7fffff,0x7f800000,0xff800000,0x7fc01234,0xffc05678};

static void wr16(uint8_t *p,uint16_t v,int little) {
    p[little?0:1]=(uint8_t)v; p[little?1:0]=(uint8_t)(v>>8);
}
static void wr32(uint8_t *p,uint32_t v,int little) {
    for (unsigned i=0;i<4;i++) p[little?i:3-i]=(uint8_t)(v>>(8*i));
}
static size_t tag(uint8_t *f,size_t off,uint16_t id,uint16_t type,uint32_t count,uint32_t v,int little) {
    wr16(f+off,id,little); wr16(f+off+2,type,little); wr32(f+off+4,count,little);
    if(type==3 && count==1) wr16(f+off+8,(uint16_t)v,little);
    else wr32(f+off+8,v,little);
    return off+12;
}
static size_t stored_zlib(uint8_t *out,const uint8_t *src,size_t len) {
    assert(len<=UINT16_MAX);
    out[0]=0x78;out[1]=0x01;out[2]=1;
    wr16(out+3,(uint16_t)len,1);wr16(out+5,(uint16_t)~len,1);
    memcpy(out+7,src,len);
    unsigned a=1,b=0;
    for(size_t i=0;i<len;i++){a=(a+src[i])%65521u;b=(b+a)%65521u;}
    wr32(out+7+len,(b<<16)|a,0);
    return len+11;
}
static size_t fixture(uint8_t f[CAP],unsigned bits,int compressed,int little) {
    const uint32_t *source=bits==16?src16:bits==24?src24:src32;
    unsigned nb=bits/8;memset(f,0,CAP);f[0]=f[1]=little?'I':'M';
    wr16(f+2,42,little);wr32(f+4,8,little);wr16(f+8,TAGS,little);
    size_t off=10;
    off=tag(f,off,256,4,1,W,little);off=tag(f,off,257,4,1,H,little);
    off=tag(f,off,258,3,1,bits,little);off=tag(f,off,259,3,1,compressed?8:1,little);
    off=tag(f,off,262,3,1,32803,little);off=tag(f,off,277,3,1,1,little);
    off=tag(f,off,284,3,1,1,little);off=tag(f,off,317,3,1,compressed?34894:1,little);
    off=tag(f,off,322,4,1,TW,little);off=tag(f,off,323,4,1,TH,little);
    off=tag(f,off,324,4,TILES,OFFSETS,little);off=tag(f,off,325,4,TILES,COUNTS,little);
    off=tag(f,off,339,3,1,3,little);off=tag(f,off,50706,1,4,0,little);f[off-4]=1;f[off-3]=4;
    assert(off+4==IFD_END);
    size_t pos=FIRST;
    for(unsigned t=0;t<TILES;t++){
        uint8_t tile[TW*TH*4]={0};
        for(unsigned y=0;y<TH;y++)for(unsigned x=0;x<TW;x++){
            unsigned px=(t%2)*TW+x,py=(t/2)*TH+y;
            uint32_t v=source[(py*W+px)%12];
            for(unsigned k=0;k<nb;k++){
                uint8_t b=(uint8_t)(v>>(8*k));
                size_t at=compressed?y*TW*nb+(nb-1-k)*TW+x:(y*TW+x)*nb+(little?k:nb-1-k);
                tile[at]=b;
            }
        }
        size_t bytes=TW*TH*nb;
        if(compressed){
            for(unsigned y=0;y<TH;y++)for(unsigned x=TW*nb-1;x>=2;x--){size_t i=y*TW*nb+x;tile[i]=(uint8_t)(tile[i]-tile[i-2]);}
        }
        size_t n=compressed?stored_zlib(f+pos,tile,bytes):bytes;
        if(!compressed)memcpy(f+pos,tile,bytes);
        wr32(f+OFFSETS+4*t,(uint32_t)pos,little);wr32(f+COUNTS+4*t,(uint32_t)n,little);pos+=n;
    }
    assert(pos<CAP);return pos;
}
static void fill(uint32_t *p,size_t n){for(size_t i=0;i<n;i++)p[i]=CANARY;}
static void unchanged(const uint32_t *p,size_t n){for(size_t i=0;i<n;i++)assert(p[i]==CANARY);}
static int32_t checked(int32_t code){assert(blood_last_trap_code()==0);return code;}
static lamaraw_context ctx(uint64_t budget,uint32_t width,uint64_t samples){
    lamaraw_context c=lamaraw_context_create(0,budget,width,0,samples,0);assert(c&&blood_last_trap_code()==0);return c;
}
static void verify_ok(lamaraw_context c,const uint8_t *f,size_t n,unsigned bits){
    const uint32_t *expected=bits==16?exp16:bits==24?exp24:src32;
    uint32_t shape[6],out[N+2];fill(shape,6);fill(out,N+2);
    assert(checked(lamaraw_dng_float_info_v1(c,f,n,shape,6))==0);
    assert(shape[0]==W&&shape[1]==H&&shape[2]==1&&shape[3]==bits);unchanged(shape+4,2);
    assert(checked(lamaraw_decode_dng_float_bits_v1(c,f,n,out,N+2))==0);
    for(unsigned i=0;i<N;i++){if(out[i]!=expected[i%12])fprintf(stderr,"bits %u sample %u: %08x != %08x\n",bits,i,out[i],expected[i%12]);assert(out[i]==expected[i%12]);}
    unchanged(out+N,2);
}
int main(void){
    lamaraw_context unlimited=ctx(0,0,0), finite=ctx(16u*1024u*1024u,0,0), tight=ctx(8u*1024u*1024u+2048u,0,0), narrow=ctx(0,W-1,0), few=ctx(0,0,N-1);
    unsigned attacks=0, cases=0;
    for(unsigned bits=16;bits<=32;bits+=8)for(int comp=0;comp<=1;comp++)for(int little=0;little<=1;little++){
        uint8_t f[CAP],bad[CAP];size_t n=fixture(f,bits,comp,little);
        uint32_t shape[4],out[N+2],id=0,dec=1;uint16_t u16[N]={0};
        assert(checked(lamaraw_probe_memory(f,n,&id,&dec))==0&&id==1&&dec==0);
        verify_ok(unlimited,f,n,bits);verify_ok(finite,f,n,bits);cases++;
        assert(checked(lamaraw_decode_memory_u16_v1(unlimited,f,n,u16,N))==3);
        fill(shape,4);assert(checked(lamaraw_dng_float_info_v1(unlimited,f,n,shape,3))==1);unchanged(shape,4);
        fill(out,N+2);assert(checked(lamaraw_decode_dng_float_bits_v1(unlimited,f,n,out,N-1))==1);unchanged(out,N+2);
        assert(checked(lamaraw_decode_dng_float_bits_v1(tight,f,n,out,N))==5);unchanged(out,N+2);
        assert(checked(lamaraw_dng_float_info_v1(narrow,f,n,shape,4))==5);
        assert(checked(lamaraw_dng_float_info_v1(few,f,n,shape,4))==5);
        memcpy(bad,f,n);wr32(bad+OFFSETS,UINT32_MAX,little);
        assert(checked(lamaraw_decode_dng_float_bits_v1(unlimited,bad,n,out,N))==4);unchanged(out,N+2);
        memcpy(bad,f,n);wr32(bad+COUNTS,UINT32_MAX,little);
        assert(checked(lamaraw_decode_dng_float_bits_v1(unlimited,bad,n,out,N))==4);unchanged(out,N+2);
        memcpy(bad,f,n);wr32(bad+10+8,UINT32_MAX,little);
        assert(checked(lamaraw_dng_float_info_v1(unlimited,bad,n,shape,4))==5);
        memcpy(bad,f,n);wr32(bad+10+8*12+8,0,little);
        assert(checked(lamaraw_dng_float_info_v1(unlimited,bad,n,shape,4))==4);
        memcpy(bad,f,n);wr16(bad+10+7*12+8,2,little);
        assert(checked(lamaraw_dng_float_info_v1(unlimited,bad,n,shape,4))==3);
        if(comp){memcpy(bad,f,n);bad[FIRST+3]^=1;assert(checked(lamaraw_decode_dng_float_bits_v1(unlimited,bad,n,out,N))==4);unchanged(out+N,2);}
        for(size_t len=0;len<n;len++){
            fill(out,N+2);assert(checked(lamaraw_decode_dng_float_bits_v1(unlimited,f,len,out,N))!=0);unchanged(out+N,2);attacks++;
        }
        uint32_t rng=0x9e3779b9u;
        for(unsigned k=0;k<200;k++){
            memcpy(bad,f,n);rng=rng*1664525u+1013904223u;bad[rng%n]^=(uint8_t)(1u<<(rng%8));
            fill(out,N+2);int32_t code=checked(lamaraw_decode_dng_float_bits_v1(unlimited,bad,n,out,N));assert(code>=0&&code<=7);unchanged(out+N,2);attacks++;
        }
    }
    assert(checked(lamaraw_context_destroy(unlimited))==0);assert(checked(lamaraw_context_destroy(finite))==0);assert(checked(lamaraw_context_destroy(tight))==0);assert(checked(lamaraw_context_destroy(narrow))==0);assert(checked(lamaraw_context_destroy(few))==0);
    printf("native float DNG: %u exact synthetic layouts in parallel/finite, %u truncations/mutations, guards/canaries ok\n",cases,attacks);
    return 0;
}
