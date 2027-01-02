// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
// Independent public LibRaw API reference, native mosaic and calibration.
#include <libraw/libraw.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static void area(const char *label,const libraw_area_t &a){
    std::printf("%s=%d/%d/%d/%d ",label,a.l,a.t,a.r,a.b);
}
static void fields(LibRaw &r,const char *phase){
    const auto &s=r.imgdata.sizes;const auto &c=r.imgdata.color;const auto &m=r.imgdata.makernotes.canon;
    std::printf("phase=%s raw_shape=%u/%u pitch=%u raw_count=%u bits=%u effective_crop=%u/%u/%u/%u flip=%d ",phase,s.raw_width,s.raw_height,s.raw_pitch,r.imgdata.idata.raw_count,c.raw_bps,s.left_margin,s.top_margin,s.width,s.height,s.flip);
    // LibRaw RGBG channel order -> RGGB sensor gain order; don't call this CFA order.
    std::printf("native_sensor=%d/%d colordata_ver=%d/%d native_black_rggb=%d/%d/%d/%d native_white=%d normal_white=%d native_average_black=%d ",m.SensorWidth,m.SensorHeight,m.ColorDataVer,m.ColorDataSubVer,m.ChannelBlackLevel[0],m.ChannelBlackLevel[1],m.ChannelBlackLevel[3],m.ChannelBlackLevel[2],m.SpecularWhiteLevel,m.NormalWhiteLevel,m.AverageBlackLevel);
    area("native_crop_ltrb",m.DefaultCropAbsolute);area("native_optical_ltrb",m.LeftOpticalBlack);
    std::printf("cam_mul_rggb=%.9g/%.9g/%.9g/%.9g effective_black=%u effective_cblack_rggb=%u/%u/%u/%u effective_black_grid=%u/%u effective_white=%u linear_max_rggb=%lld/%lld/%lld/%lld ",c.cam_mul[0],c.cam_mul[1],c.cam_mul[3],c.cam_mul[2],c.black,c.cblack[0],c.cblack[1],c.cblack[3],c.cblack[2],c.cblack[4],c.cblack[5],c.maximum,(long long)c.linear_max[0],(long long)c.linear_max[1],(long long)c.linear_max[3],(long long)c.linear_max[2]);
    if(r.imgdata.idata.filters>1000){
        std::printf("effective_active_cfa=");for(int y=0;y<2;y++)for(int x=0;x<2;x++)std::putchar(r.imgdata.idata.cdesc[r.COLOR(y,x)]);
        std::printf(" raw_origin_cfa=");for(int y=0;y<2;y++)for(int x=0;x<2;x++)std::putchar(r.imgdata.idata.cdesc[r.COLOR((y+int(s.top_margin))&1,(x+int(s.left_margin))&1)]);
    }
    std::putchar('\n');
}
int main(int argc,char **argv){
    if(argc!=4){std::fprintf(stderr,"usage: %s <input> <u16le-output|-> <runs>\n",argv[0]);return 2;}
    int runs=std::atoi(argv[3]);if(runs<1||runs>100)return 2;
    FILE *f=std::fopen(argv[1],"rb");if(!f)return 1;
    if(std::fseek(f,0,SEEK_END)){std::fclose(f);return 1;}long len=std::ftell(f);if(len<=0||std::fseek(f,0,SEEK_SET)){std::fclose(f);return 1;}
    std::vector<uint8_t> in((size_t)len);if(std::fread(in.data(),1,in.size(),f)!=in.size()){std::fclose(f);return 1;}std::fclose(f);
    std::vector<double> times;uint64_t expected=0,ns=0;
    for(int k=0;k<runs;k++){
        LibRaw r;r.imgdata.rawparams.use_rawspeed=0;if(r.open_buffer(in.data(),in.size()))return 1;
        if(k==0)fields(r,"open");
        auto start=std::chrono::steady_clock::now();int rc=r.unpack();auto stop=std::chrono::steady_clock::now();if(rc||!r.imgdata.rawdata.raw_image)return 1;
        if(k==0)fields(r,"unpack");
        auto s=r.imgdata.rawdata.sizes;const auto *raw=r.imgdata.rawdata.raw_image;
        if(!s.raw_width||!s.raw_height||s.raw_pitch/2<s.raw_width)return 1;
        FILE *out=k==0&&std::strcmp(argv[2],"-")?std::fopen(argv[2],"wb"):nullptr;if(k==0&&std::strcmp(argv[2],"-")&&!out)return 1;
        uint64_t h=UINT64_C(14695981039346656037);ns=(uint64_t)s.raw_width*s.raw_height;
        for(unsigned y=0;y<s.raw_height;y++)for(unsigned x=0;x<s.raw_width;x++){
            uint16_t v=raw[y*(s.raw_pitch/2)+x];uint8_t b[2]={(uint8_t)v,(uint8_t)(v>>8)};
            for(auto z:b)h=(h^z)*UINT64_C(1099511628211);
            if(out&&std::fwrite(b,1,2,out)!=2){std::fclose(out);return 1;}
        }
        if(out&&std::fclose(out))return 1;
        if(k==0)expected=h;else if(expected!=h)return 1;
        times.push_back(std::chrono::duration<double,std::milli>(stop-start).count());
    }
    std::sort(times.begin(),times.end());std::printf("samples=%llu fnv=%016llx median_ms=%.3f min_ms=%.3f runs=%d\n",(unsigned long long)ns,(unsigned long long)expected,(times[(runs-1)/2]+times[runs/2])/2,times.front(),runs);
}
