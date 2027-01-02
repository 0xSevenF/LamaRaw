// SPDX-License-Identifier: LGPL-2.1-or-later
// Independent LibRaw native mosaic probe, no render or demosaic.
#include <libraw/libraw.h>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <vector>
int main(int argc,char**argv){
 if(argc!=3)return 2;
 LibRaw r;
 int x=r.open_file(argv[1]); if(x){printf("open=%d\n",x);return 3;}
 x=r.unpack(); if(x || !r.imgdata.rawdata.raw_image){printf("unpack=%d\n",x);return 4;}
 auto &s=r.imgdata.sizes;auto &c=r.imgdata.color;auto &im=r.imgdata.idata;
 printf("make=%s model=%s raw=%ux%u pitch=%u raw_bps=%u crop=%u,%u,%u,%u white=%u black=%u cblack=%u,%u,%u,%u linear_max=%d,%d,%d,%d cam_mul=%g,%g,%g,%g CFA=%d,%d,%d,%d\n",
 im.make,im.model,s.raw_width,s.raw_height,s.raw_pitch,c.raw_bps,s.left_margin,s.top_margin,s.width,s.height,c.maximum,c.black,c.cblack[0],c.cblack[1],c.cblack[2],c.cblack[3],c.linear_max[0],c.linear_max[1],c.linear_max[2],c.linear_max[3],c.cam_mul[0],c.cam_mul[1],c.cam_mul[2],c.cam_mul[3],r.COLOR(-s.top_margin,-s.left_margin),r.COLOR(-s.top_margin,1-s.left_margin),r.COLOR(1-s.top_margin,-s.left_margin),r.COLOR(1-s.top_margin,1-s.left_margin));
 FILE *f=fopen(argv[2],"wb");if(!f)return 5;
 uint64_t hash=14695981039346656037ull;
 std::vector<uint8_t> row(size_t(s.raw_width)*2);
 for(unsigned y=0;y<s.raw_height;++y){
  const auto*p=r.imgdata.rawdata.raw_image+y*(s.raw_pitch/2);
  for(unsigned j=0;j<s.raw_width;++j){auto a=p[j];row[2*j]=a&255;row[2*j+1]=a>>8;}
  for(auto a:row){hash^=a;hash*=1099511628211ull;}
  if(fwrite(row.data(),1,row.size(),f)!=row.size())return 6;
 }
 if(fclose(f))return 7;
 printf("fnv64=%016llx\n",(unsigned long long)hash);
}
