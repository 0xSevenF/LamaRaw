/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Explicit CR3 burst frame proof: no demosaic or guessed secondary metadata.
 */
#include "lamaraw.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
int main(int argc,char **argv){
 if(argc!=4)return 2;
 char *end=NULL;unsigned long idx=strtoul(argv[3],&end,10);if(!end||end==argv[3]||*end||idx>4095)return 2;
 FILE *fp=fopen(argv[1],"rb");if(!fp)return 2;
 if(fseek(fp,0,SEEK_END)){fclose(fp);return 2;}long n=ftell(fp);
 if(n<=0||fseek(fp,0,SEEK_SET)){fclose(fp);return 2;}
 uint8_t *src=malloc((size_t)n);if(!src||fread(src,1,(size_t)n,fp)!=(size_t)n||fclose(fp))return 2;
 lamaraw_context ctx=lamaraw_context_create(1,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!ctx)return 3;
 uint32_t shape[6]={0,0,0,0,0,0xcafe};
 int rc=lamaraw_cr3_memory_frame_info_v1(ctx,src,(size_t)n,(uint32_t)idx,shape,6);
 if(rc||lamaraw_check_trap()){fprintf(stderr,"frame info failed:%d\n",rc);return 4;}
 uint64_t count=(uint64_t)shape[0]*shape[1];
 if(!count||shape[2]!=1||count>1600000000u||count>SIZE_MAX/2u-1u||shape[4]<=idx||shape[5]!=0xcafe)return 5;
 uint32_t rejected[5]={0};
 if(lamaraw_cr3_memory_frame_info_v1(ctx,src,(size_t)n,shape[4],rejected,5)==LAMARAW_OK)return 6;
 uint16_t *out=malloc((count+1)*sizeof(*out));if(!out)return 7;out[count]=0xcafe;
 rc=lamaraw_decode_cr3_memory_frame_u16_v1(ctx,src,(size_t)n,(uint32_t)idx,out,count-1);
 if(rc==LAMARAW_OK||out[count]!=0xcafe)return 8;
 rc=lamaraw_decode_cr3_memory_frame_u16_v1(ctx,src,(size_t)n,(uint32_t)idx,out,count+1);
 if(rc||lamaraw_check_trap()||out[count]!=0xcafe){fprintf(stderr,"frame decode failed:%d\n",rc);return 9;}
 uint64_t hash=14695981039346656037ull;
 uint8_t *row=malloc((size_t)shape[0]*2u);if(!row)return 7;
 fp=fopen(argv[2],"wb");if(!fp)return 2;
 for(uint32_t y=0;y<shape[1];y++){
  for(uint32_t x=0;x<shape[0];x++){
   uint16_t v=out[(size_t)y*shape[0]+x];row[2u*x]=(uint8_t)v;row[2u*x+1]=(uint8_t)(v>>8);
   hash=(hash^row[2u*x])*1099511628211ull;hash=(hash^row[2u*x+1])*1099511628211ull;
  }
  if(fwrite(row,2,shape[0],fp)!=shape[0])return 10;
 }
 if(fclose(fp))return 10;
 printf("%u\t%u\t%u\t%016llx\t%u\t%u\n",shape[0],shape[1],shape[2],(unsigned long long)hash,shape[3],shape[4]);
 free(row);free(out);free(src);lamaraw_context_destroy(ctx);return 0;
}
