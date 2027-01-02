/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Physical public Canon indexed CR3 proof harness; no demosaicing.
 */
#include <libraw/libraw.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
int main(int argc,char **argv){
 if(argc==2 && !strcmp(argv[1],"--version")){puts(LibRaw::version());return 0;}
 if(argc!=4)return 2;
 char *end=nullptr; unsigned long idx=strtoul(argv[3],&end,10); if(!end||end==argv[3]||*end||idx>255)return 2;
 LibRaw r; r.imgdata.rawparams.shot_select=(unsigned)idx; int e=r.open_file(argv[1]); if(e){fprintf(stderr,"open failed:%d\n",e);return 3;}
 if(idx>=r.imgdata.idata.raw_count){fprintf(stderr,"invalid raw index: %lu of %u\n",idx,r.imgdata.idata.raw_count);return 10;}
 e=r.unpack();if(e||!r.imgdata.rawdata.raw_image){fprintf(stderr,"unpack failed:%d\n",e);return 4;}
 const auto&s=r.imgdata.sizes; auto&col=r.imgdata.color;
 uint32_t w=s.raw_width,h=s.raw_height,pitch=s.raw_pitch;
 if(!w||!h||pitch<2*w||pitch%2)return 5;
 FILE*f=fopen(argv[2],"wb");if(!f)return 6;
 auto row=(uint8_t*)malloc((size_t)w*2);if(!row)return 7;
 uint64_t hash=14695981039346656037ull;
 for(uint32_t y=0;y<h;y++){
  auto p=r.imgdata.rawdata.raw_image+(size_t)y*(pitch/2);
  for(uint32_t x=0;x<w;x++){
   row[2*x]=(uint8_t)p[x];row[2*x+1]=(uint8_t)(p[x]>>8);
   hash=(hash^row[2*x])*1099511628211ull;hash=(hash^row[2*x+1])*1099511628211ull;
  }
  if(fwrite(row,2,w,f)!=w)return 8;
 }
 free(row);if(fclose(f))return 9;
 printf("%u\t%u\t%u\t%016llx\t%u\t%u\t%u\t%u\t%d\t%u\t%u\t%s\t%u\t%u\n",w,h,pitch,(unsigned long long)hash,s.left_margin,s.top_margin,s.width,s.height,s.flip,col.maximum,col.black,r.imgdata.idata.cdesc,r.imgdata.idata.filters,r.imgdata.idata.raw_count);
}
