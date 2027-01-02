/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Explicit headerless CHDK public-corpus proof/benchmark. No file identity
 * heuristic. Supply only an authorized local fixture and known geometry.
 * Dump is packed u16 LE for comparison against an independent reference. */
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "lamaraw.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

static double now_ms(void) {
#ifdef _WIN32
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t); QueryPerformanceFrequency(&f);
    return 1000.0 * (double)t.QuadPart / (double)f.QuadPart;
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return 1000.0 * (double)t.tv_sec + (double)t.tv_nsec / 1000000.0;
#endif
}
static uint8_t *read_all(const char *p, size_t *n) {
    FILE *f=fopen(p,"rb");
    if(!f)return NULL;
    if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}
    long sz=ftell(f);
    if(sz<=0||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}
    uint8_t *data=malloc((size_t)sz);
    if(!data||fread(data,1,(size_t)sz,f)!=(size_t)sz){free(data);fclose(f);return NULL;}
    fclose(f); *n=(size_t)sz; return data;
}
static int cmp_double(const void *a,const void *b) {
    double x=*(const double*)a,y=*(const double*)b;
    return (x>y)-(x<y);
}
static uint64_t hash_le(const uint16_t *p,size_t w,size_t h,size_t stride) {
    uint64_t hash=UINT64_C(14695981039346656037);
    for(size_t y=0;y<h;++y)for(size_t x=0;x<w;++x) {
        uint16_t v=p[y*stride+x];
        hash=(hash^(v&255u))*UINT64_C(1099511628211);
        hash=(hash^(v>>8))*UINT64_C(1099511628211);
    }
    return hash;
}
static int dump_le(const char *path,const uint16_t *p,size_t w,size_t h,size_t stride) {
    FILE *f=fopen(path,"wb");
    if(!f)return 0;
    uint8_t block[8192]; size_t n=0; int ok=1;
    for(size_t y=0;y<h && ok;++y)for(size_t x=0;x<w;++x) {
        uint16_t v=p[y*stride+x];
        block[n++]=(uint8_t)v; block[n++]=(uint8_t)(v>>8);
        if(n==sizeof(block)){ok=fwrite(block,1,n,f)==n;n=0;if(!ok)break;}
    }
    if(ok&&n)ok=fwrite(block,1,n,f)==n;
    if(fclose(f))ok=0;
    return ok;
}
int main(int argc,char **argv) {
    if(argc!=8 && argc!=9){
        fprintf(stderr,"usage: %s PUBLIC_RAW width height [10|12] parallel|serial|finite|strided expected_fnv_hex runs dump_or_dash\n",argv[0]);
        return 2;
    }
    char *end=NULL;
    unsigned long w=strtoul(argv[2],&end,10);if(!end||*end||!w||w>100000)return 2;
    unsigned long h=strtoul(argv[3],&end,10);if(!end||*end||!h||h>100000)return 2;
    unsigned long bits=10;int atarg=4;
    if(argc==9){bits=strtoul(argv[atarg++],&end,10);if(!end||*end)return 2;}
    if((bits!=10 && bits!=12)||w%(bits==10?8u:4u))return 2;
    uint32_t packing=bits==10?LAMARAW_HEADERLESS_CHDK10_LE16_MSB:LAMARAW_HEADERLESS_CHDK12_LE16_MSB;
    const char *mode=argv[atarg++];int serial=!strcmp(mode,"serial"),finite=!strcmp(mode,"finite"),strided=!strcmp(mode,"strided");
    if(!serial&&!finite&&!strided&&strcmp(mode,"parallel"))return 2;
    uint64_t expected=strtoull(argv[atarg++],&end,16);if(!end||*end)return 2;
    unsigned long runs=strtoul(argv[atarg++],&end,10);if(!end||*end||!runs||runs>31)return 2;
    uint64_t n64=(uint64_t)w*h, stride=(uint64_t)w+(strided?7u:0), span=(h-1)*stride+w;
    uint64_t in_stride=(uint64_t)w*bits/8u;
    if(span>(SIZE_MAX/2u)-16u||n64>UINT64_C(1600000000))return 2;
    size_t input_len=0;uint8_t *input=read_all(argv[1],&input_len);
    if(!input||input_len!=in_stride*h){free(input);return 1;}
    size_t capacity=(size_t)span+16u;
    uint16_t *out=malloc(capacity*sizeof(uint16_t));
    if(!out){free(input);return 1;}
    for(size_t i=0;i<capacity;++i)out[i]=0xa5a5u;
    uint64_t budget=finite?input_len+span*2u:0;
    lamaraw_context ctx=lamaraw_context_create(serial||finite?1u:0u,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!ctx){free(out);free(input);return 1;}
    double durations[31]; int ok=1;
    for(unsigned long i=0;i<=runs;++i){
        double t=now_ms();
        int32_t rc=lamaraw_decode_headerless_u16_v1(ctx,input,input_len,packing,
            (uint32_t)w,(uint32_t)h,in_stride,stride,out,capacity);
        double elapsed=now_ms()-t;
        if(rc||blood_last_trap_code()){fprintf(stderr,"decode rc=%d trap=%d\n",rc,blood_last_trap_code());ok=0;break;}
        if(i)durations[i-1]=elapsed;
    }
    uint64_t hash=hash_le(out,w,h,(size_t)stride);
    if(hash!=expected)ok=0;
    for(size_t y=0;y+1<h;++y)for(size_t x=w;x<stride;++x)if(out[y*stride+x]!=0xa5a5u)ok=0;
    for(size_t x=(size_t)span;x<capacity;++x)if(out[x]!=0xa5a5u)ok=0;
    if(ok&&strcmp(argv[atarg],"-")&&!dump_le(argv[atarg],out,w,h,(size_t)stride))ok=0;
    if(ok){
        qsort(durations,runs,sizeof(double),cmp_double);
        double median=(runs&1)?durations[runs/2]:(durations[runs/2-1]+durations[runs/2])*0.5;
        printf("width=%lu height=%lu bits=%lu mode=%s fnv=%016" PRIx64 " samples=%" PRIu64 " budget=%" PRIu64 " median_ms=%.3f min_ms=%.3f runs=%lu\n",
            w,h,bits,mode,hash,n64,budget,median,durations[0],runs);
    }else fprintf(stderr,"headerless proof failed: observed=%016" PRIx64 " expected=%016" PRIx64 "\n",hash,expected);
    lamaraw_context_destroy(ctx);free(out);free(input);return ok?0:1;
}
