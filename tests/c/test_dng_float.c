/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 * Independent tiled CFA DNG fixture and stored-block zlib generator.
 */
#include "lamaraw.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "fixture_dng_float.h"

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
