/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Observe LibRaw effective calibration and independently hash stored JPEG ranges.
 */
#include <libraw/libraw.h>
#include <cstdio>
#include <cstdint>
int main(int argc,char**argv){
 if(argc!=2)return 2;
 LibRaw r;if(r.open_file(argv[1]))return 3;
 auto &t=r.imgdata.thumbs_list;
 if(t.thumbcount<0||t.thumbcount>LIBRAW_THUMBNAIL_MAXCOUNT)return 4;
 FILE *f=fopen(argv[1],"rb");if(!f||fseek(f,0,SEEK_END))return 5;
 const long size=ftell(f);if(size<0)return 5;
 printf("thumbcount\t%d\n",t.thumbcount);
 for(int i=0;i<t.thumbcount;i++){
  const auto &p=t.thumblist[i];uint64_t hash=14695981039346656037ull;
  if(p.toffset<0||p.toffset>size||p.tlength>(uint64_t)size-(uint64_t)p.toffset)return 6;
  if(fseek(f,(long)p.toffset,SEEK_SET))return 7;
  uint8_t b[4096];unsigned rem=p.tlength;int jpeg=0;
  bool first=true;
  while(rem){
   unsigned chunk=rem>sizeof b?sizeof b:rem;
   if(fread(b,1,chunk,f)!=chunk)return 8;
   if(first){jpeg=chunk>=2&&b[0]==255&&b[1]==216;first=false;}
   for(unsigned j=0;j<chunk;j++)hash=(hash^b[j])*1099511628211ull;
   rem-=chunk;
  }
  printf("thumb\t%d\t%d\t%u\t%u\t%lld\t%u\t%016llx\t%d\n",i,(int)p.tformat,p.twidth,p.theight,(long long)p.toffset,p.tlength,(unsigned long long)hash,jpeg);
 }
 fclose(f);
 if(r.unpack())return 9;
 auto &s=r.imgdata.sizes;auto&c=r.imgdata.color;
 printf("effective\t%u/%u/%u/%u\t%d\t%u\t%u\t%u/%u/%u/%u\t%.9g/%.9g/%.9g/%.9g\t%u\t%s\n",
 s.left_margin,s.top_margin,s.width,s.height,s.flip,c.maximum,c.black,c.cblack[0],c.cblack[1],c.cblack[2],c.cblack[3],
 c.cam_mul[0],c.cam_mul[1],c.cam_mul[2],c.cam_mul[3],r.imgdata.idata.filters,r.imgdata.idata.cdesc);
 return 0;
}
