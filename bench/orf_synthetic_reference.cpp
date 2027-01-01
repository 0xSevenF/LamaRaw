/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Optional exact oracle for the independently generated ORF fixtures.
 * Direct reference entropy decoder, not an ORF container parser.
 */
#include "rawspeedconfig.h"
#include "common/RawImage.h"
#include "io/Buffer.h"
#include "io/ByteStream.h"
#include "io/Endianness.h"
#include "decompressors/OlympusDecompressor.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
#include <cstdint>
int main(int argc,char**argv){
    if(argc!=2)return 2;
    std::ifstream in(argv[1],std::ios::binary);
    std::vector<uint8_t>d((std::istreambuf_iterator<char>(in)),{});
    if(d.size()<=519||d.size()>4096||d[0]!=d[1]||(d[0]!='I'&&d[0]!='M'))return 2;
    bool le=d[0]=='I';
    auto u16=[&](unsigned p){return unsigned(d[p+(le?0:1)])|(unsigned(d[p+(le?1:0)])<<8);};
    auto u32=[&](unsigned p){return le?u16(p)|(u16(p+2)<<16):u16(p+2)|(u16(p)<<16);};
    unsigned n=u16(8),w=u32(18),h=u32(30),raw=u32(10+7*12+8),size=u32(10+10*12+8);
    if(n!=13||w!=64||h!=16||raw!=512||size!=d.size()-raw)return 2;
    try{
        using namespace rawspeed;
        auto r=RawImage::create(iPoint2D(w,h));
        auto bs=ByteStream(DataBuffer(Buffer(d.data()+raw+7,size-7),Endianness::little));
        OlympusDecompressor o(r);o.decompress(bs);
        auto data=r->getU16DataAsUncroppedArray2DRef();uint64_t hash=14695981039346656037ULL;
        for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){
            uint16_t v=data(y,x);hash=(hash^(v&255u))*1099511628211ULL;hash=(hash^(v>>8))*1099511628211ULL;
        }
        std::printf("ORF II=%d RawSpeed hash=%016llx\n",le,(unsigned long long)hash);
        return 0;
    }catch(const std::exception&e){std::fprintf(stderr,"reference: %s\n",e.what());return 1;}
}
