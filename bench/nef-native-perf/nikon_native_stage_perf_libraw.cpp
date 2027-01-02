// SPDX-License-Identifier: LGPL-2.1-or-later
// Pinned direct LibRaw native raw_image stage, no rendering or dithering.
#include <libraw/libraw.h>
#include "native_digest.hpp"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <sys/resource.h>
#include <vector>
using Clock=std::chrono::steady_clock;
int main(int argc,char**argv){
    if(argc!=7)return 2;
    const auto w=std::strtoul(argv[2],nullptr,10),h=std::strtoul(argv[3],nullptr,10);
    const auto bits=std::strtoul(argv[4],nullptr,10);
    const auto expected=std::strtoull(argv[5],nullptr,16);
    if(!w||!h||w>UINT32_MAX||h>UINT32_MAX||bits!=12||strlen(argv[6])!=64||
       h>SIZE_MAX/w||size_t(w)*h>(SIZE_MAX/2)-2)return 2;
    std::ifstream f(argv[1],std::ios::binary|std::ios::ate);
    auto len=f.tellg();if(len<=0||len>536870912)return 2;
    std::vector<uint8_t>input(static_cast<size_t>(len));f.seekg(0);
    f.read(reinterpret_cast<char*>(input.data()),len);if(!f)return 2;
    LibRaw raw;raw.imgdata.rawparams.use_rawspeed=0;
    const auto start=Clock::now();
    if(raw.open_buffer(input.data(),input.size())||raw.imgdata.idata.raw_count!=1)return 3;
    const auto opened=Clock::now();
    if(raw.unpack()||!raw.imgdata.rawdata.raw_image)return 4;
    const auto end=Clock::now();
    const auto &s=raw.imgdata.sizes;
    if(s.raw_width!=w||s.raw_height!=h||s.raw_pitch<2*w||s.raw_pitch%2)return 5;
    rusage rss{};if(getrusage(RUSAGE_SELF,&rss))return 7;
    NativeDigest d;
    if(!digest_mosaic(raw.imgdata.rawdata.raw_image,w,h,s.raw_pitch/2,d)||
       d.fnv!=expected||std::strcmp(d.sha,argv[6]))return 8;
    const auto ms=std::chrono::duration<double,std::milli>(end-start).count();
    const auto unpack=std::chrono::duration<double,std::milli>(end-opened).count();
    std::printf("%.6f\t%.6f\t%ld\t%u\t%u\t%lu\t%016llx\t%s\n",
      ms,unpack,rss.ru_maxrss,s.raw_width,s.raw_height,bits,(unsigned long long)d.fnv,d.sha);
}
