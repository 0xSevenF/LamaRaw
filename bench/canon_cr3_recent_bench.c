/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Paired in-memory indexed CR3 native parse+decode benchmark; no demosaic.
 */
#define _POSIX_C_SOURCE 200809L
#include "lamaraw.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <sys/resource.h>
static double ms(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))exit(2);return 1000.0*t.tv_sec+t.tv_nsec/1000000.0;}
int main(int argc,char **argv){
 if(argc!=4)return 2;
 int ordinary=argv[2][0]=='o'&&argv[2][1]==0;
 char *end=NULL;unsigned long idx=ordinary?0:strtoul(argv[2],&end,10);if(!ordinary&&(!end||end==argv[2]||*end||idx>255))return 2;
 uint64_t expected=strtoull(argv[3],&end,16);if(!end||end==argv[3]||*end)return 2;
 FILE *f=fopen(argv[1],"rb");if(!f||fseek(f,0,SEEK_END))return 2;
 long sz=ftell(f);if(sz<=0||fseek(f,0,SEEK_SET))return 2;
 uint8_t *input=malloc((size_t)sz);if(!input||fread(input,1,sz,f)!=(size_t)sz||fclose(f))return 2;
 lamaraw_context c=lamaraw_context_create(1,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!c)return 3;
 double start=ms();uint32_t shape[5]={0};
 int status=ordinary?lamaraw_memory_info_v1(c,input,(size_t)sz,shape,4):lamaraw_cr3_memory_image_info_v1(c,input,(size_t)sz,(uint32_t)idx,shape,5);
 if(status||lamaraw_check_trap()||!shape[0]||!shape[1]||shape[2]!=1||(!ordinary&&shape[4]<=idx))return 4;
 uint64_t count=(uint64_t)shape[0]*shape[1];
 if(count>SIZE_MAX/2u-1u)return 5;
 uint16_t *out=malloc(((size_t)count+1u)*2);if(!out)return 5;out[count]=0xcafe;
 status=ordinary?lamaraw_decode_memory_u16_v1(c,input,(size_t)sz,out,count+1):lamaraw_decode_cr3_memory_image_u16_v1(c,input,(size_t)sz,(uint32_t)idx,out,count+1);
 double elapsed=ms()-start;if(status||lamaraw_check_trap()||out[count]!=0xcafe)return 6;
 uint64_t hash=14695981039346656037ull;
 for(uint64_t j=0;j<count;j++){uint16_t v=out[j];hash=(hash^(v&255))*1099511628211ull;hash=(hash^(v>>8))*1099511628211ull;}
 if(hash!=expected)return 8;
 struct rusage u;if(getrusage(RUSAGE_SELF,&u))return 7;
 printf("%.6f\t%ld\t%u\t%u\t%016llx\t%u\n",elapsed,u.ru_maxrss,shape[0],shape[1],(unsigned long long)hash,ordinary?0:shape[4]);
 free(out);free(input);lamaraw_context_destroy(c);return 0;
}
