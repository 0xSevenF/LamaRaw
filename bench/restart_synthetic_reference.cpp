/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independent pinned RawSpeed LJpegDecoder oracle for restarted synthetic
 * DNG fixtures produced by tests/c/test_restart_synth.c. Not a DNG parser.
 */
#include "rawspeedconfig.h"
#include "common/RawImage.h"
#include "io/Buffer.h"
#include "io/ByteStream.h"
#include "io/Endianness.h"
#include "decompressors/LJpegDecoder.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
#include <cstdint>
static std::vector<uint8_t> read(const char *p){
    std::ifstream in(p,std::ios::binary);
    return {(std::istreambuf_iterator<char>(in)),{}};
}
int main(int argc,char**argv){
    if(argc!=3)return 2;
    const auto d=read(argv[1]),truth=read(argv[2]);
    if(d.size()<=256||d.size()>1000000||d[0]!='I'||d[1]!='I')return 2;
    auto u16=[&](unsigned p){return unsigned(d[p])|(unsigned(d[p+1])<<8);};
    auto u32=[&](unsigned p){return u16(p)|(u16(p+2)<<16);};
    unsigned w=u32(10+12+8),h=u32(10+24+8),raw=u32(10+6*12+8),size=u32(10+9*12+8);
    if(u16(8)!=14||!w||!h||w>1000||h>1000||raw!=256||size!=d.size()-raw||truth.size()!=w*h*2)return 2;
    try{
        using namespace rawspeed;
        auto r=RawImage::create(iPoint2D(w,h));
        auto bs=ByteStream(DataBuffer(Buffer(d.data()+raw,size),Endianness::little));
        LJpegDecoder dec(bs,r);dec.decode(0,0,w,h,iPoint2D(w,h),false);
        auto out=r->getU16DataAsUncroppedArray2DRef();uint64_t hash=14695981039346656037ULL;
        for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){
            uint16_t v=out(y,x);size_t i=(size_t(y)*w+x)*2;
            if(v!=(unsigned(truth[i])|(unsigned(truth[i+1])<<8))){
                std::fprintf(stderr,"reference mismatch at %u,%u\n",x,y);return 1;
            }
            hash=(hash^(v&255u))*1099511628211ULL;hash=(hash^(v>>8))*1099511628211ULL;
        }
        std::printf("RawSpeed direct restarted LJpeg exact %u x %u %016llx\n",w,h,(unsigned long long)hash);
        return 0;
    }catch(const std::exception&e){std::fprintf(stderr,"reference: %s\n",e.what());return 1;}
}
