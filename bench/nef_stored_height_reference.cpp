// SPDX-License-Identifier: LGPL-2.1-or-later
// Explicit same-stage LibRaw native Nikon stored-height diagnostic.
// Never resize or render. The normal reference preserves effective height;
// this opt-in calls native unpack for independently recorded stored rows.
#include <libraw/libraw.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
int main(int argc,char**argv){
 if(argc!=5)return 2;
 unsigned w=std::strtoul(argv[3],nullptr,10),h=std::strtoul(argv[4],nullptr,10);
 LibRaw r;int rc=r.open_file(argv[1]);if(rc){std::printf("open=%d\n",rc);return 3;}
 auto &s=r.imgdata.sizes;
 std::printf("recorded_stored=%ux%u default_active=%ux%u margins=%u,%u\n",s.raw_width,s.raw_height,s.width,s.height,s.left_margin,s.top_margin);
 if(!w||!h||s.raw_width!=w||s.raw_height!=h||s.height>=h||s.top_margin!=0)return 4;
 // Explicit caller-verified stored-height stage, do not alter default
 // reference output or silently substitute effective active dimensions.
 s.height=s.raw_height;
 rc=r.unpack();if(rc||!r.imgdata.rawdata.raw_image){std::printf("unpack=%d\n",rc);return 5;}
 if(s.raw_width!=w||s.raw_height!=h||s.raw_pitch<2*w||s.raw_pitch%2)return 6;
 std::printf("explicit_native_stored=%ux%u pitch=%u active_height_override=%u\n",s.raw_width,s.raw_height,s.raw_pitch,s.height);
 FILE *out=std::fopen(argv[2],"wb");if(!out)return 7;
 uint64_t hash=UINT64_C(14695981039346656037);
 std::vector<uint8_t> row(2*w);
 for(unsigned y=0;y<h;++y){
  const uint16_t* t=r.imgdata.rawdata.raw_image+size_t(y)*(s.raw_pitch/2);
  for(unsigned x=0;x<w;++x){row[2*x]=uint8_t(t[x]);row[2*x+1]=uint8_t(t[x]>>8);}
  for(auto b:row)hash=(hash^b)*UINT64_C(1099511628211);
  if(std::fwrite(row.data(),1,row.size(),out)!=row.size()){std::fclose(out);return 8;}
 }
 if(std::fclose(out))return 9;
 std::printf("fnv64=%016llx\n",(unsigned long long)hash);return 0;
}
