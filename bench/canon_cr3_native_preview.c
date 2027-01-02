/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Observe exact native metadata and stored preview bytes; never export photo data.
 */
#include "lamaraw.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static uint32_t le(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t fnv(const uint8_t*p,size_t n){uint64_t h=14695981039346656037ull;for(size_t i=0;i<n;i++)h=(h^p[i])*1099511628211ull;return h;}
int main(int argc,char**argv){
 if(argc!=2)return 2;
 lamaraw_context ctx=lamaraw_context_create(1,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
 if(!ctx)return 3;
 lamaraw_file f=lamaraw_open_path(ctx,argv[1]);if(!f){fprintf(stderr,"open failed:%d trap=%d\n",lamaraw_last_error_code(ctx),lamaraw_check_trap());return 4;}
 uint32_t x=0,y=0,w=0,h=0,rows=0,cols=0;uint8_t cfa[4]={0},wb[16]={0},mask[16]={0};
 int crop=lamaraw_file_crop(f,&x,&y,&w,&h),cf=lamaraw_file_cfa(f,&rows,&cols,cfa,sizeof cfa);
 int nw=lamaraw_file_camera_wb_v1(f,wb,sizeof wb),nm=lamaraw_file_optical_black_v1(f,mask,sizeof mask);
 if(lamaraw_check_trap())return 5;
 uint32_t count=lamaraw_preview_count(f);if(lamaraw_check_trap()||count>256)return 6;
 printf("metadata\t%u\t%u\t%u\t%u\t%d\t%u/%u/%u/%u\t%d\t%u/%u\t%u/%u/%u/%u\t%u/%u/%u/%u\t%d\t%u/%u/%u/%u\t%d\t%u/%u/%u/%u\t%u\n",
   lamaraw_file_bits(f),lamaraw_file_orientation(f),lamaraw_file_white(f),lamaraw_file_cpp(f),crop,x,y,w,h,cf,rows,cols,cfa[0],cfa[1],cfa[2],cfa[3],
   lamaraw_file_black(f,0),lamaraw_file_black(f,1),lamaraw_file_black(f,2),lamaraw_file_black(f,3),nw,le(wb),le(wb+4),le(wb+8),le(wb+12),nm,le(mask),le(mask+4),le(mask+8),le(mask+12),count);
 uint32_t pw=0,ph=0,comp=0,len=0;
 uint8_t canary[16];memset(canary,0xa5,sizeof canary);
 int invalid=lamaraw_preview_info(f,count,&pw,&ph,&comp,&len);
 if(invalid==LAMARAW_OK||lamaraw_check_trap())return 7;
 if(lamaraw_preview_extract(f,count,canary,sizeof canary)==LAMARAW_OK||lamaraw_check_trap())return 8;
 for(size_t j=0;j<sizeof canary;j++)if(canary[j]!=0xa5)return 9;
 for(uint32_t i=0;i<count;i++){
  if(lamaraw_preview_info(f,i,&pw,&ph,&comp,&len)||lamaraw_check_trap()||!len||len>256u*1024u*1024u)return 10;
  uint8_t*p=malloc((size_t)len+1);if(!p)return 11;memset(p,0xa5,(size_t)len+1);
  if(lamaraw_preview_extract(f,i,p,len-1)==LAMARAW_OK||lamaraw_check_trap())return 12;
  for(size_t j=0;j<(size_t)len+1;j++)if(p[j]!=0xa5)return 13;
  if(lamaraw_preview_extract(f,i,p,len)||lamaraw_check_trap()||p[len]!=0xa5)return 14;
  printf("preview\t%u\t%u\t%u\t%u\t%u\t%016llx\t%d\n",i,pw,ph,comp,len,(unsigned long long)fnv(p,len),(len>=2&&p[0]==255&&p[1]==216));
  free(p);
 }
 puts("preview_bounds\tpass");
 lamaraw_file_destroy(f);lamaraw_context_destroy(ctx);return 0;
}
