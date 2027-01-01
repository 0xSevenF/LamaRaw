/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Windows C ABI benchmark for current owned-handle u16 versus borrowed
 * read-only encoded mapping. Setup/shape outside timing, each decode
 * includes fresh demand-zero output and compares every pixel hash.
 * No private path or image is embedded.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "lamaraw.h"
#include <stdint.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct {lamaraw_file file;const uint8_t *map;size_t len;} Input;
static int map_readonly(Input *in,const char *path){
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path,-1,NULL,0);
    if(n<=0)return 0;
    wchar_t *wide=(wchar_t*)malloc((size_t)n*sizeof *wide);
    if(!wide)return 0;
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path,-1,wide,n)){free(wide);return 0;}
    HANDLE f=CreateFileW(wide,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    free(wide);if(f==INVALID_HANDLE_VALUE)return 0;
    LARGE_INTEGER size;
    if(!GetFileSizeEx(f,&size)||size.QuadPart<=0||(uint64_t)size.QuadPart>SIZE_MAX){CloseHandle(f);return 0;}
    HANDLE m=CreateFileMappingW(f,NULL,PAGE_READONLY,0,0,NULL);CloseHandle(f);
    if(!m)return 0;
    in->map=(const uint8_t*)MapViewOfFile(m,FILE_MAP_READ,0,0,0);CloseHandle(m);
    if(!in->map)return 0;
    in->len=(size_t)size.QuadPart;return 1;
}
static void close_input(Input *in){if(in->map)UnmapViewOfFile(in->map);if(in->file)lamaraw_file_destroy(in->file);}
static uint64_t fnv(const uint8_t*p,size_t n){uint64_t h=UINT64_C(14695981039346656037);for(size_t i=0;i<n;++i)h=(h^p[i])*UINT64_C(1099511628211);return h;}
static int cmp(const void*a,const void*b){double x=*(const double*)a,y=*(const double*)b;return (x>y)-(x<y);}
int main(int argc,char **argv){
    if(argc!=5||(strcmp(argv[1],"u16")&&strcmp(argv[1],"borrowed")))return 2;
    int borrowed=!strcmp(argv[1],"borrowed");char *end=NULL;
    uint64_t truth=strtoull(argv[3],&end,16);if(*end)return 2;
    unsigned long nr=strtoul(argv[4],&end,10);if(*end||nr<1||nr>101)return 2;
    lamaraw_context ctx=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!ctx)return 3;
    Input in={0};uint32_t shape[4]={0};int rc=3;
    if(borrowed){
        if(!map_readonly(&in,argv[2])||lamaraw_memory_info_v1(ctx,in.map,in.len,shape,4)!=LAMARAW_OK||lamaraw_check_trap())goto done;
    }else{
        in.file=lamaraw_open_path(ctx,argv[2]);if(!in.file||lamaraw_check_trap())goto done;
        shape[0]=lamaraw_file_width(in.file);shape[1]=lamaraw_file_height(in.file);
        shape[2]=lamaraw_file_cpp(in.file);shape[3]=lamaraw_file_bits(in.file);
    }
    size_t w=shape[0],h=shape[1],cpp=shape[2];
    rc=4;if(!w||!h||!cpp||w>SIZE_MAX/h||w*h>SIZE_MAX/cpp||w*h*cpp>SIZE_MAX/2)goto done;
    size_t samples=w*h*cpp,bytes=samples*2;
    LARGE_INTEGER frequency;if(!QueryPerformanceFrequency(&frequency))goto done;
    double times[101];
    for(unsigned long i=0;i<nr;++i){
        LARGE_INTEGER t0,t1;QueryPerformanceCounter(&t0);
        uint16_t*out=(uint16_t*)VirtualAlloc(NULL,bytes,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
        if(!out){rc=5;goto done;}
        int32_t st=borrowed?lamaraw_decode_memory_u16_v1(ctx,in.map,in.len,out,samples):
                             lamaraw_decode_u16_v1(in.file,0,0,0,0,0,out,samples);
        QueryPerformanceCounter(&t1);
        if(st!=LAMARAW_OK||lamaraw_check_trap()||fnv((uint8_t*)out,bytes)!=truth){
            fprintf(stderr,"typed exact decode failed: %d\n",st);VirtualFree(out,0,MEM_RELEASE);rc=6;goto done;
        }
        times[i]=(double)(t1.QuadPart-t0.QuadPart)*1000.0/(double)frequency.QuadPart;
        VirtualFree(out,0,MEM_RELEASE);
    }
    qsort(times,nr,sizeof *times,cmp);
    printf("mode\twidth\theight\tcpp\thash\tmedian_ms\n%s\t%zu\t%zu\t%zu\t%016" PRIx64 "\t%.4f\n",argv[1],w,h,cpp,truth,times[nr/2]);
    rc=0;
done:
    close_input(&in);lamaraw_context_destroy(ctx);return rc;
}
