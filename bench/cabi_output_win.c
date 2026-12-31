/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Windows C ABI caller-owned-output benchmark. File open/read is outside
 * timing. Each decode includes a fresh demand-zero VirtualAlloc destination;
 * both paths use the same DLL, input handle, and pixel truth. No photos or
 * private local paths are embedded here.
 *
 * clang -O2 -std=c11 -I include bench/cabi_output_win.c build/lamaraw_util.obj build/lamaraw.lib -o build/cabi_output_win.exe
 * build/cabi_output_win.exe byte|u16 <public-file> <expected-fnv-hex> <runs>
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "lamaraw.h"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t fnv(const uint8_t *p, size_t n) {
    uint64_t h=UINT64_C(14695981039346656037);
    for(size_t i=0;i<n;++i) h=(h^p[i])*UINT64_C(1099511628211);
    return h;
}
static int cmp_double(const void *a,const void *b) {
    const double x=*(const double*)a,y=*(const double*)b;
    return (x>y)-(x<y);
}
int main(int argc,char **argv) {
    if(argc!=5 || (strcmp(argv[1],"byte") && strcmp(argv[1],"u16"))) return 2;
    int typed=!strcmp(argv[1],"u16");
    char *end;
    uint64_t truth=strtoull(argv[3],&end,16);
    if(*end) return 2;
    unsigned long nr=strtoul(argv[4],&end,10);
    if(*end || nr<1 || nr>101) return 2;
    lamaraw_context ctx=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!ctx) return 3;
    lamaraw_file f=lamaraw_open_path(ctx,argv[2]);
    if(!f || lamaraw_check_trap()!=0){lamaraw_context_destroy(ctx);return 3;}
    uint64_t w=lamaraw_file_width(f),h=lamaraw_file_height(f),cpp=lamaraw_file_cpp(f);
    if(!w || !h || !cpp || w>SIZE_MAX/h || w*h>SIZE_MAX/cpp || w*h*cpp>SIZE_MAX/2){
        lamaraw_file_destroy(f);lamaraw_context_destroy(ctx);return 4;
    }
    size_t samples=(size_t)(w*h*cpp),bytes=samples*2;
    LARGE_INTEGER frequency;
    if(!QueryPerformanceFrequency(&frequency)){lamaraw_file_destroy(f);lamaraw_context_destroy(ctx);return 4;}
    double timings[101];
    for(unsigned long i=0;i<nr;++i){
        LARGE_INTEGER t0,t1;
        QueryPerformanceCounter(&t0);
        void *out=VirtualAlloc(NULL,bytes,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
        if(!out){lamaraw_file_destroy(f);lamaraw_context_destroy(ctx);return 5;}
        int32_t rc=typed?lamaraw_decode_u16_v1(f,0,0,0,0,0,(uint16_t*)out,samples):
                         lamaraw_decode(f,0,0,0,0,(uint8_t*)out,bytes);
        QueryPerformanceCounter(&t1);
        if(rc!=LAMARAW_OK || lamaraw_check_trap()!=0 || fnv((const uint8_t*)out,bytes)!=truth){
            VirtualFree(out,0,MEM_RELEASE);lamaraw_file_destroy(f);lamaraw_context_destroy(ctx);
            return 6;
        }
        timings[i]=(double)(t1.QuadPart-t0.QuadPart)*1000.0/(double)frequency.QuadPart;
        VirtualFree(out,0,MEM_RELEASE);
    }
    qsort(timings,nr,sizeof(double),cmp_double);
    printf("mode\twidth\theight\tcpp\thash\tmedian_ms\n%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%016" PRIx64 "\t%.4f\n",
           argv[1],w,h,cpp,truth,timings[nr/2]);
    lamaraw_file_destroy(f);lamaraw_context_destroy(ctx);
    return 0;
}
