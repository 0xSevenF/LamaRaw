/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Direct LibRaw 0.22.3 lossless JPEG loader oracle for generated legacy Canon
 * TIFF envelopes. It checks scan/row semantics only, NOT physical TIFF parsing.
 * No LibRaw code is copied into LamaRaw; this optional harness links separately.
 */
#define LIBRAW_LIBRARY_BUILD
#include "libraw/libraw.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <vector>

class SyntheticReference : public LibRaw {
public:
    bool decode(const std::vector<unsigned char>& b,unsigned w,unsigned h,std::vector<uint16_t>& out) {
        constexpr size_t synthetic_jpeg_offset=60000;
        if(b.size()<=synthetic_jpeg_offset||!w||!h||out.size()!=size_t(w)*h)return false;
        LibRaw_buffer_datastream stream(b.data()+synthetic_jpeg_offset,b.size()-synthetic_jpeg_offset);
        libraw_internal_data.internal_data.input=&stream;
        imgdata.sizes.raw_width=imgdata.sizes.width=w;
        imgdata.sizes.raw_height=imgdata.sizes.height=h;
        imgdata.rawdata.raw_image=out.data();
        for(unsigned i=0;i<65536;i++)imgdata.color.curve[i]=uint16_t(i);
        bool ok=true;
        try {
            lossless_jpeg_load_raw();
            ok=error_count()==0;
        } catch(...) { ok=false; }
        imgdata.rawdata.raw_image=nullptr;
        libraw_internal_data.internal_data.input=nullptr;
        return ok;
    }
};
int main(int argc,char **argv){
    if(argc!=4)return 2;
    unsigned w=unsigned(std::strtoul(argv[2],nullptr,10)),h=unsigned(std::strtoul(argv[3],nullptr,10));
    if(!((w==2496&&h==1662)||(w==4082&&h==2718)))return 2;
    std::ifstream f(argv[1],std::ios::binary);
    if(!f)return 1;
    std::vector<unsigned char>b((std::istreambuf_iterator<char>(f)),{});
    std::vector<uint16_t>out(size_t(w)*h,65535);
    SyntheticReference ref;
    if(!ref.decode(b,w,h,out))return 1;
    uint64_t hash=UINT64_C(14695981039346656037);
    for(size_t i=0;i<out.size();i++){
        unsigned row=unsigned(i/(size_t(w)*2)),x=unsigned(i%(size_t(w)*2)/2),c=unsigned(i%2);
        unsigned expect=256u+(row*3u+x*5u)%3100u+c*70u;
        if(out[i]!=expect){std::fprintf(stderr,"Reference mismatch at %zu: %u != %u\n",i,out[i],expect);return 1;}
        hash=(hash^(out[i]&255u))*UINT64_C(1099511628211);hash=(hash^(out[i]>>8))*UINT64_C(1099511628211);
    }
    std::printf("LibRaw %s direct SOF3 oracle %ux%u %016llx, all %zu samples match synthetic truth\n",LibRaw::version(),w,h,(unsigned long long)hash,out.size());
}
