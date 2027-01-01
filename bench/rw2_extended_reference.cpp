/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Optional independent RawSpeed oracle for tests/c/test_rw2_extended.c's
 * generated fixtures. Link existing pinned external RawSpeed; no vendored
 * source, camera files or camera database required. Not a general parser.
 */
#include "rawspeedconfig.h"
#include "common/RawImage.h"
#include "io/Buffer.h"
#include "io/ByteStream.h"
#include "io/Endianness.h"
#include "decompressors/PanasonicV5Decompressor.h"
#include "decompressors/PanasonicV6Decompressor.h"
#include "decompressors/PanasonicV7Decompressor.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
#include <cstdint>
int main(int argc,char**argv){
    if(argc!=2)return 2;
    std::ifstream in(argv[1],std::ios::binary);
    std::vector<uint8_t> d((std::istreambuf_iterator<char>(in)),{});
    if(d.size()<=512||d.size()>200000||d[0]!='I'||d[1]!='I'||d[2]!=85||d[4]!=24)return 2;
    auto v=[&](unsigned t){auto p=26+12*t+8;return unsigned(d[p])|(unsigned(d[p+1])<<8);};
    unsigned w=v(0),h=v(1),bits=v(3),mode=v(5),offset=v(7);
    if(offset!=512||!w||w>252||h!=16||(bits!=12&&bits!=14)||mode<5||mode>7||(mode==7&&bits!=14))return 2;
    try{
        using namespace rawspeed;
        auto r=RawImage::create(iPoint2D((int)w,(int)h));
        auto bs=ByteStream(DataBuffer(Buffer(d.data()+offset,(uint32_t)(d.size()-offset)),Endianness::little));
        if(mode==5){PanasonicV5Decompressor p(r,bs,bits);p.decompress();}
        else if(mode==6){PanasonicV6Decompressor p(r,bs,bits);p.decompress();}
        else{PanasonicV7Decompressor p(r,bs);p.decompress();}
        auto data=r->getU16DataAsUncroppedArray2DRef();
        uint64_t hash=14695981039346656037ULL;
        for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){
            uint16_t v=data((int)y,(int)x);
            hash=(hash^(v&255u))*1099511628211ULL;hash=(hash^(v>>8))*1099511628211ULL;
        }
        std::printf("mode=%u bits=%u %ux%u RawSpeed hash=%016llx\n",mode,bits,w,h,(unsigned long long)hash);
        return 0;
    }catch(const std::exception&e){std::fprintf(stderr,"reference: %s\n",e.what());return 1;}
}
