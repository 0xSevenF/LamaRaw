// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (c) 2027 Hazhir Ahmadzadeh. See LICENSE.
// Full native 12-bit NEF sample and guarded ROI/typed/byte comparison.
#include "lamaraw.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>
#include <cstdint>
#include <cstring>
#include <string>
#include <stdexcept>
static void require(bool b,const char* why){if(!b)throw std::runtime_error(why);}
static std::vector<uint8_t> read(const char*path){
    std::ifstream f(path,std::ios::binary|std::ios::ate);require(bool(f),"open");
    auto end=f.tellg();require(end>0,"file size");
    size_t n=size_t(end);f.seekg(0);std::vector<uint8_t> v(n);
    require(bool(f.read(reinterpret_cast<char*>(v.data()),n)),"read");return v;
}
int main(int argc,char**argv){
    if(argc<5||argc>7){std::fprintf(stderr,"usage: %s <input> <reference-u16le> <width> <height> [nominal-white [coded-bits]]\n",argv[0]);return 2;}
    auto input=read(argv[1]),ref=read(argv[2]);uint32_t w=std::stoul(argv[3]),h=std::stoul(argv[4]);size_t n=size_t(w)*h;
    uint32_t bits=argc==7?std::stoul(argv[6]):12;
    require(w>24&&h>20&&ref.size()==n*2,"reference shape");
    for(uint64_t budget:{uint64_t(0),uint64_t(256)*1024*1024}){
        auto ctx=lamaraw_context_create(8,budget,0,0,0,0);require(ctx!=0,"ctx");
        auto f=lamaraw_open_memory(ctx,input.data(),input.size());require(f!=0,"file");
        require(lamaraw_file_width(f)==w&&lamaraw_file_height(f)==h&&lamaraw_file_cpp(f)==1&&lamaraw_file_bits(f)==bits,"file shape");
        if(argc>=6){
            require(lamaraw_file_white(f)==std::stoul(argv[5]),"nominal output white");
            require(lamaraw_file_black(f,0)==0,"unavailable native black");
        }
        uint32_t rows=0,cols=0;uint8_t cfa[4]={};uint32_t gains[4]={};
        int cf=lamaraw_file_cfa(f,&rows,&cols,cfa,4);
        int wb=lamaraw_file_camera_wb_v1(f,reinterpret_cast<uint8_t*>(gains),sizeof gains);
        printf("metadata budget=%llu shape=%ux%u CFA=%d,%u,%u,%u,%u WB=%d,%u,%u,%u,%u\n",(unsigned long long)budget,w,h,cf,cfa[0],cfa[1],cfa[2],cfa[3],wb,gains[0],gains[1],gains[2],gains[3]);
        auto test=[&](const char*name,auto fn){
            std::vector<uint16_t> out(n+8,0xcafe);auto*p=out.data()+4;
            require(fn(p)==0,name);require(memcmp(p,ref.data(),n*2)==0,"full mismatch");
            for(unsigned k=0;k<4;++k)require(out[k]==0xcafe&&out[n+4+k]==0xcafe,"canary");
            printf("%s %llu exact\n",name,(unsigned long long)budget);
        };
        test("byte",[&](uint16_t*p){return lamaraw_decode(f,0,0,0,0,reinterpret_cast<uint8_t*>(p),n*2);});
        test("byte_strided_full",[&](uint16_t*p){return lamaraw_decode_strided(f,0,0,0,0,w,reinterpret_cast<uint8_t*>(p),n*2);});
        test("typed",[&](uint16_t*p){return lamaraw_decode_u16_v1(f,0,0,0,0,0,p,n);});
        uint32_t shape[5]={0,0,0,0,0xcafecafe};require(lamaraw_memory_info_v1(ctx,input.data(),input.size(),shape,5)==0&&shape[0]==w&&shape[1]==h&&shape[2]==1&&shape[3]==bits&&shape[4]==0xcafecafe,"borrowed shape");
        test("borrowed_typed",[&](uint16_t*p){return lamaraw_decode_memory_u16_v1(ctx,input.data(),input.size(),p,n);});
        constexpr unsigned x=7,y=9,rw=17,rh=11,pitch=23;
        auto roi=[&](const char*name,unsigned stride,auto fn){
            size_t sz=stride*rh;std::vector<uint16_t>out(sz+8,0xcafe);auto*p=out.data()+4;
            require(fn(p)==0,name);
            for(unsigned yy=0;yy<rh;++yy){
                require(memcmp(p+yy*stride,ref.data()+2*((yy+y)*w+x),2*rw)==0,"ROI mismatch");
                for(unsigned xx=rw;xx<stride;++xx)require(p[yy*stride+xx]==0xcafe,"ROI padding");
            }
            for(unsigned k=0;k<4;++k)require(out[k]==0xcafe&&out[sz+4+k]==0xcafe,"ROI canary");
            printf("%s %llu exact\n",name,(unsigned long long)budget);
        };
        roi("roi_byte",rw,[&](uint16_t*p){return lamaraw_decode(f,x,y,rw,rh,reinterpret_cast<uint8_t*>(p),2*rw*rh);});
        roi("roi_byte_strided",pitch,[&](uint16_t*p){return lamaraw_decode_strided(f,x,y,rw,rh,pitch,reinterpret_cast<uint8_t*>(p),2*pitch*rh);});
        roi("roi_typed_strided",pitch,[&](uint16_t*p){return lamaraw_decode_u16_v1(f,x,y,rw,rh,pitch,p,pitch*rh);});
        require(lamaraw_file_destroy(f)==0&&lamaraw_context_destroy(ctx)==0,"close");
    }
}
