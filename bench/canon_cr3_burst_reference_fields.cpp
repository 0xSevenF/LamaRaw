/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Observe only whitelisted numeric native/effective fields of selected CR3
 * frames; no raw output, private identifiers, image content or free text.
 */
#include <libraw/libraw.h>
#include <cstdio>
#include <cstdlib>
int main(int argc,char **argv){
 if(argc!=2&&argc!=3)return 2;
 char *end=nullptr;unsigned long total=argc==3?strtoul(argv[2],&end,10):11ul;
 if((argc==3&&(!end||end==argv[2]||*end))||total<2||total>4096)return 2;
 for(unsigned index=0;index<total;index++){
  LibRaw r;r.imgdata.rawparams.shot_select=index;
  if(r.open_file(argv[1])||r.imgdata.idata.raw_count!=total)return 3;
  auto &c=r.imgdata.makernotes.canon;auto&p=r.imgdata.color;auto&s=r.imgdata.sizes;auto&o=r.imgdata.other;
  printf("%u\t%u\t%d\t%d\t%d\t%d/%d/%d/%d\t%.9g/%.9g/%.9g/%.9g\t%u\t%u\t%u/%u/%u/%u\t%.9g\t%.9g\t%.9g\t%.9g\n",index,r.imgdata.idata.raw_count,c.ColorDataSubVer,c.NormalWhiteLevel,c.SpecularWhiteLevel,c.ChannelBlackLevel[0],c.ChannelBlackLevel[1],c.ChannelBlackLevel[3],c.ChannelBlackLevel[2],p.cam_mul[0],p.cam_mul[1],p.cam_mul[3],p.cam_mul[2],p.maximum,p.black,s.left_margin,s.top_margin,s.width,s.height,o.iso_speed,o.shutter,o.aperture,o.focal_len);
 }
}
