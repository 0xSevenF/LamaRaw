/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Separate public CR3 borrowed API shape vs native decode timing, requested
 * pool width, actual process task count and CPU time. No photo output.
 */
#define _POSIX_C_SOURCE 200809L
#include "lamaraw.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <sys/resource.h>
static double ms(clockid_t clock){struct timespec t;if(clock_gettime(clock,&t))exit(2);return 1000.0*t.tv_sec+t.tv_nsec/1000000.0;}
static unsigned threads(void){FILE*f=fopen("/proc/self/status","r");if(!f)return 0;char line[256];unsigned n=0;while(fgets(line,sizeof line,f))if(sscanf(line,"Threads: %u",&n)==1)break;fclose(f);return n;}
int main(int argc,char**argv){
 if(argc!=4)return 2;
 int generic=!strcmp(argv[2],"ordinary-primary");unsigned idx=0;if(!generic){if(!strcmp(argv[2],"indexed-primary"))idx=0;else if(!strcmp(argv[2],"indexed-secondary"))idx=1;else return 2;}
 char*end=NULL;unsigned long request=strtoul(argv[3],&end,10);if(!end||end==argv[3]||*end||request<1||request>64)return 2;
 const char*env=getenv("BLOOD_THREADS");if(!env||strtoul(env,NULL,10)!=request)return 2;
 FILE *f=fopen(argv[1],"rb");if(!f||fseek(f,0,SEEK_END))return 2;long sz=ftell(f);if(sz<=0||fseek(f,0,SEEK_SET))return 2;
 uint8_t*src=malloc((size_t)sz);if(!src||fread(src,1,(size_t)sz,f)!=(size_t)sz||fclose(f))return 2;
 lamaraw_context ctx=lamaraw_context_create((uint32_t)request,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!ctx)return 3;unsigned before=threads();
 uint32_t shape[5]={0};double start=ms(CLOCK_MONOTONIC);int rc=generic?lamaraw_memory_info_v1(ctx,src,(size_t)sz,shape,4):lamaraw_cr3_memory_image_info_v1(ctx,src,(size_t)sz,idx,shape,5);double info=ms(CLOCK_MONOTONIC)-start;
 if(rc||lamaraw_check_trap()||!shape[0]||!shape[1]||shape[2]!=1||(!generic&&shape[4]<=idx))return 4;
 uint64_t count=(uint64_t)shape[0]*shape[1];if(count>SIZE_MAX/2u-1u)return 4;
 double alloc_start=ms(CLOCK_MONOTONIC);uint16_t*out=malloc((count+1)*sizeof(*out));if(!out)return 5;out[count]=0xcafe;double alloc=ms(CLOCK_MONOTONIC)-alloc_start;
 double cpu=ms(CLOCK_PROCESS_CPUTIME_ID),wall=ms(CLOCK_MONOTONIC);
 rc=generic?lamaraw_decode_memory_u16_v1(ctx,src,(size_t)sz,out,count+1):lamaraw_decode_cr3_memory_image_u16_v1(ctx,src,(size_t)sz,idx,out,count+1);
 double decode=ms(CLOCK_MONOTONIC)-wall;cpu=ms(CLOCK_PROCESS_CPUTIME_ID)-cpu;
 if(rc||lamaraw_check_trap()||out[count]!=0xcafe)return 6;
 unsigned after=threads();uint64_t hash=14695981039346656037ull;for(uint64_t j=0;j<count;j++){uint16_t v=out[j];hash=(hash^(v&255u))*1099511628211ull;hash=(hash^(v>>8))*1099511628211ull;}
 struct rusage u;if(getrusage(RUSAGE_SELF,&u))return 7;
 printf("%.6f\t%.6f\t%.6f\t%.6f\t%u\t%u\t%ld\t%u\t%u\t%016llx\n",info,alloc,decode,cpu,before,after,u.ru_maxrss,shape[0],shape[1],(unsigned long long)hash);
 free(out);free(src);lamaraw_context_destroy(ctx);return 0;
}
