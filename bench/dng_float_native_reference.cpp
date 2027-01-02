// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
// Compare the native binary32 sample stage with pinned external LibRaw.
// Input is read once; time decoder/allocation, not file I/O or hashing.
#include "lamaraw.h"
#include <libraw/libraw.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using clock_type=std::chrono::steady_clock;
static uint64_t hash_bits(const uint8_t *p,size_t width,size_t height,size_t pitch){
    uint64_t h=UINT64_C(14695981039346656037);
    for(size_t y=0;y<height;y++)for(size_t x=0;x<width;x++){
        uint32_t v;std::memcpy(&v,p+y*pitch+4*x,4);
        for(unsigned k=0;k<4;k++)h=(h^(uint8_t)(v>>(8*k)))*UINT64_C(1099511628211);
    }
    return h;
}
int main(int argc,char **argv){
    if(argc!=4){std::fprintf(stderr,"usage: %s <libraw|parallel|finite> <file> <runs>\n",argv[0]);return 2;}
    std::string mode=argv[1];int runs=std::atoi(argv[3]);if(runs<1||runs>100)return 2;
    if(mode!="libraw"&&mode!="parallel"&&mode!="finite")return 2;
    FILE *f=std::fopen(argv[2],"rb");if(!f)return 1;
    if(std::fseek(f,0,SEEK_END)){std::fclose(f);return 1;}long len=std::ftell(f);
    if(len<=0||std::fseek(f,0,SEEK_SET)){std::fclose(f);return 1;}
    std::vector<uint8_t> in((size_t)len);if(std::fread(in.data(),1,in.size(),f)!=in.size()){std::fclose(f);return 1;}std::fclose(f);
    uint32_t shape[4]={};lamaraw_context ctx=lamaraw_context_create(0,0,0,0,0,0);
    if(!ctx||lamaraw_dng_float_info_v1(ctx,in.data(),in.size(),shape,4))return 1;
    size_t count=(size_t)shape[0]*shape[1];uint64_t budget=0;
    if(mode=="finite"){
        lamaraw_context_destroy(ctx);budget=in.size()+count*4+16*1024*1024;
        ctx=lamaraw_context_create(0,budget,0,0,0,0);if(!ctx)return 1;
    }
    uint64_t expected=0;std::vector<double> times;
    for(int i=0;i<runs;i++){
        uint64_t h;double ms;
        if(mode=="libraw"){
            LibRaw r;if(r.open_buffer(in.data(),in.size()))return 1;
            r.imgdata.rawparams.options&=~LIBRAW_RAWOPTIONS_CONVERTFLOAT_TO_INT;
            auto start=clock_type::now();int rc=r.unpack();auto stop=clock_type::now();
            if(rc||!r.imgdata.rawdata.float_image)return 1;
            const auto &s=r.imgdata.sizes;if(s.raw_width!=shape[0]||s.raw_height!=shape[1]||s.raw_pitch/4<s.raw_width)return 1;
            h=hash_bits(reinterpret_cast<const uint8_t*>(r.imgdata.rawdata.float_image),s.raw_width,s.raw_height,s.raw_pitch);
            ms=std::chrono::duration<double,std::milli>(stop-start).count();
        }else{
            auto start=clock_type::now();uint32_t *out=static_cast<uint32_t*>(std::malloc(count*4));if(!out)return 1;
            int rc=lamaraw_decode_dng_float_bits_v1(ctx,in.data(),in.size(),out,count);auto stop=clock_type::now();
            if(rc){std::free(out);return 1;}
            h=hash_bits(reinterpret_cast<const uint8_t*>(out),shape[0],shape[1],(size_t)shape[0]*4);
            ms=std::chrono::duration<double,std::milli>(stop-start).count();std::free(out);
        }
        if(i==0)expected=h;else if(expected!=h)return 1;times.push_back(ms);
    }
    std::sort(times.begin(),times.end());double median=(times[(runs-1)/2]+times[runs/2])/2;
    lamaraw_context_destroy(ctx);
    std::printf("%s\t%u\t%u\t%u\t%016llx\t%.3f\t%.3f\t%llu\t%d\n",mode.c_str(),shape[0],shape[1],shape[3],(unsigned long long)expected,median,times.front(),(unsigned long long)budget,runs);
}
