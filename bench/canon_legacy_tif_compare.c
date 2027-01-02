/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Physical public Canon legacy TIFF proof harness; no demosaicing.
 */
#include "lamaraw.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
int main(int argc,char **argv){
 if(argc!=3)return 2;FILE*in=fopen(argv[1],"rb");if(!in)return 2;
 if(fseek(in,0,SEEK_END))return 2;long n=ftell(in);if(n<=0||fseek(in,0,SEEK_SET))return 2;
 uint8_t*src=malloc((size_t)n);if(!src||fread(src,1,(size_t)n,in)!=(size_t)n||fclose(in))return 2;
 lamaraw_context c=lamaraw_context_create(1,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
 lamaraw_file f=lamaraw_open_memory(c,src,(size_t)n);if(!f){fprintf(stderr,"open_memory failed: status=%d trap=%d\n",lamaraw_last_error_code(c),lamaraw_check_trap());return 3;}
 uint32_t w=lamaraw_file_width(f),h=lamaraw_file_height(f),cpp=lamaraw_file_cpp(f),cx=0,cy=0,cw=0,ch=0;
 uint64_t count=(uint64_t)w*h;
 if(!count||cpp!=1||count>1600000000u)return 4;
 uint8_t*bytes=malloc(count*2u+2);uint16_t*typed=malloc(count*2u+2);
 if(!bytes||!typed)return 5;
 bytes[count*2u]=0xca;bytes[count*2u+1]=0xfe;typed[count]=0xcafe;
 int a=lamaraw_decode(f,0,0,0,0,bytes,count*2u),ta=lamaraw_check_trap();if(a||ta){fprintf(stderr,"byte decode failed: status=%d trap=%d\n",a,ta);return 6;}
 int b=lamaraw_decode_u16_v1(f,0,0,0,0,0,typed,count),tb=lamaraw_check_trap();if(b||tb){fprintf(stderr,"typed decode failed: status=%d trap=%d\n",b,tb);return 6;}
 uint64_t hash=14695981039346656037ull;
 for(uint64_t j=0;j<count;j++){
  if(typed[j]!=(uint16_t)(bytes[j*2u]|(bytes[j*2u+1]<<8)))return 7;
  hash=(hash^bytes[j*2u])*1099511628211ull;hash=(hash^bytes[j*2u+1])*1099511628211ull;
 }
 if(bytes[count*2u]!=0xca||bytes[count*2u+1]!=0xfe||typed[count]!=0xcafe)return 7;
 uint32_t shape[5]={0,0,0,0,0xcafe};
 if(lamaraw_memory_info_v1(c,src,(size_t)n,shape,5)||shape[0]!=w||shape[1]!=h||shape[2]!=1||shape[4]!=0xcafe||lamaraw_check_trap())return 10;
 memset(typed,0,count*2u);
 int t=lamaraw_decode_memory_u16_v1(c,src,(size_t)n,typed,count);
 if(t||lamaraw_check_trap()){fprintf(stderr,"borrowed decode failed: status=%d trap=%d\n",t,lamaraw_check_trap());return 11;}
 for(uint64_t j=0;j<count;j++)if(typed[j]!=(uint16_t)(bytes[j*2u]|(bytes[j*2u+1]<<8)))return 12;
 if(typed[count]!=0xcafe)return 13;
 FILE*out=fopen(argv[2],"wb");if(!out)return 8;if(fwrite(bytes,2,count,out)!=count||fclose(out))return 9;
 int crop=lamaraw_file_crop(f,&cx,&cy,&cw,&ch);uint8_t cfa[4],wb[16],mask[16];uint32_t rows=0,cols=0;
 int cf=lamaraw_file_cfa(f,&rows,&cols,cfa,sizeof cfa);
 int wn=lamaraw_file_camera_wb_v1(f,wb,sizeof wb),mo=lamaraw_file_optical_black_v1(f,mask,sizeof mask);
 printf("%u\t%u\t%u\t%016llx\t%u\t%u\t%u\t%u\t%d\t%u\t%u\t%u\t%d\t%u\t%u\t%u\t%u\t%u\t%u\t%d\t%d\n",w,h,cpp,(unsigned long long)hash,cx,cy,cw,ch,crop,lamaraw_file_bits(f),lamaraw_file_orientation(f),lamaraw_file_white(f),cf,rows,cols,cfa[0],cfa[1],cfa[2],cfa[3],wn,mo);
 free(bytes);free(typed);free(src);lamaraw_file_destroy(f);lamaraw_context_destroy(c);return 0;
}
