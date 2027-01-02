/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Physical native finite frame proof, no photo payload emitted. */
#include "lamaraw.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void fill(uint16_t*out,size_t n){for(size_t i=0;i<n;i++)out[i]=0xcafe;}
static int unchanged(const uint16_t*out,size_t n){for(size_t i=0;i<n;i++)if(out[i]!=0xcafe)return 0;return 1;}
static uint64_t fnv(const uint16_t*out,size_t n){uint64_t h=UINT64_C(14695981039346656037);for(size_t i=0;i<n;i++){h=(h^(out[i]&255u))*UINT64_C(1099511628211);h=(h^(out[i]>>8))*UINT64_C(1099511628211);}return h;}
static int compare_ref(const uint16_t*out,size_t count,const char*path){FILE*f=fopen(path,"rb");if(!f)return 0;uint8_t row[2*6188];for(size_t y=0;y<4120;y++){if(fread(row,1,sizeof(row),f)!=sizeof(row)){fclose(f);return 0;}for(size_t x=0;x<6188;x++)if(out[y*6188+x]!=(uint16_t)(row[2*x]|(uint16_t)row[2*x+1]<<8)){fclose(f);return 0;}}int ok=fgetc(f)==EOF&&count==6188u*4120u;fclose(f);return ok;}
int main(int argc,char**argv){if(argc!=3)return 2;FILE*f=fopen(argv[1],"rb");if(!f||fseek(f,0,SEEK_END))return 2;long n=ftell(f);if(n!=161309192||fseek(f,0,SEEK_SET))return 2;uint8_t*src=malloc(n);if(!src||fread(src,1,n,f)!=(size_t)n||fclose(f))return 2;size_t count=(size_t)6188*4120;uint16_t*out=malloc((count+1)*2);if(!out)return 2;
 uint64_t exact=(uint64_t)n+count*2+UINT64_C(26318112);assert(exact==238616424);
 const uint64_t limits[]={exact-1,exact,UINT64_C(256)*1024*1024};const unsigned ids[]={0,5,10};const uint64_t expect[]={UINT64_C(0x6ef41f198c66e485),UINT64_C(0x322c4564bf425fde),UINT64_C(0x47aa28c69682a70c)};
 printf("frame\tlimit\trc\tfnv\tfull_ref_compare\tguard\n");
 for(size_t b=0;b<3;b++){lamaraw_context ctx=lamaraw_context_create(1,limits[b],0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!ctx)return 3;for(size_t i=0;i<3;i++){fill(out,count+1);uint32_t shape[6]={0,0,0,0,0,0xcafe};if(lamaraw_cr3_memory_frame_info_v1(ctx,src,n,ids[i],shape,6)||shape[0]!=6188||shape[1]!=4120||shape[2]!=1||shape[3]!=14||shape[4]!=11||shape[5]!=0xcafe)return 4;int rc=lamaraw_decode_cr3_memory_frame_u16_v1(ctx,src,n,ids[i],out,count+1);if(lamaraw_check_trap()||out[count]!=0xcafe)return 5;if(!b){if(rc!=LAMARAW_ERR_LIMIT||!unchanged(out,count+1))return 6;printf("%u\t%llu\t%d\t-\t-\tall_unchanged\n",ids[i],(unsigned long long)limits[b],rc);}else{char p[2048];if(snprintf(p,sizeof(p),"%s/frame-%u-ref0223.u16le",argv[2],ids[i])>=(int)sizeof(p))return 7;uint64_t h=fnv(out,count);if(rc||h!=expect[i]||!compare_ref(out,count,p))return 8;printf("%u\t%llu\t%d\t%016llx\ttrue\ttail_unchanged\n",ids[i],(unsigned long long)limits[b],rc,(unsigned long long)h);}}
  if(lamaraw_context_destroy(ctx)||lamaraw_check_trap())return 9;
 }
 free(out);free(src);return 0;
}
