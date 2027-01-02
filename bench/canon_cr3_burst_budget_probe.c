/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Actual selected burst native-frame memory-budget and output guard probe.
 * The input is a separately SHA-pinned public file; only hashes are emitted.
 */
#include "lamaraw.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
int main(int argc,char **argv){
 if(argc!=2)return 2;
 FILE *fp=fopen(argv[1],"rb"); if(!fp||fseek(fp,0,SEEK_END))return 2;
 long n=ftell(fp);if(n!=161309192||fseek(fp,0,SEEK_SET))return 2;
 uint8_t *src=malloc((size_t)n);if(!src||fread(src,1,(size_t)n,fp)!=(size_t)n||fclose(fp))return 2;
 const uint64_t count=UINT64_C(6188)*4120;
 uint16_t *out=malloc((count+1)*sizeof(*out));if(!out)return 3;
 const uint32_t ids[]={0,5,10};const uint64_t expect[]={UINT64_C(0x6ef41f198c66e485),UINT64_C(0x322c4564bf425fde),UINT64_C(0x47aa28c69682a70c)};
 const uint64_t budgets[]={UINT64_C(256)*1024*1024,UINT64_C(512)*1024*1024};
 for(unsigned b=0;b<2;b++){
  lamaraw_context c=lamaraw_context_create(1,budgets[b],0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!c)return 3;
  for(unsigned i=0;i<3;i++){
   for(uint64_t j=0;j<=count;j++) out[j]=0xcafe;
   int32_t rc=lamaraw_decode_cr3_memory_frame_u16_v1(c,src,(size_t)n,ids[i],out,count+1);
   if(lamaraw_check_trap()||out[count]!=0xcafe)return 4;
   if(b==0){if(rc!=LAMARAW_ERR_LIMIT)return 5;for(uint64_t j=0;j<count;j++)if(out[j]!=0xcafe)return 6;printf("%u\t%llu\t%d\t-\tall_unchanged\n",ids[i],(unsigned long long)budgets[b],rc);}
   else{if(rc)return 7;uint64_t h=UINT64_C(14695981039346656037);for(uint64_t j=0;j<count;j++){h=(h^(out[j]&255u))*UINT64_C(1099511628211);h=(h^(out[j]>>8))*UINT64_C(1099511628211);}if(h!=expect[i])return 8;printf("%u\t%llu\t%d\t%016llx\ttail_unchanged\n",ids[i],(unsigned long long)budgets[b],rc,(unsigned long long)h);}
  }
  if(lamaraw_context_destroy(c)||lamaraw_check_trap())return 9;
 }
 free(src);free(out);return 0;
}
