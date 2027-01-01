/* SPDX-License-Identifier: LGPL-2.1-or-later */
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <vector>
#include "libraw/libraw.h"
int main(int argc,char**argv){
 if(argc!=2)return 2;
 std::ifstream input(argv[1],std::ios::binary|std::ios::ate); if(!input)return 2;
 auto n=input.tellg(); if(n<=0)return 2;
 std::vector<unsigned char> file(static_cast<size_t>(n)); input.seekg(0); input.read(reinterpret_cast<char*>(file.data()),n); if(!input)return 2;
 std::vector<double> ms; uint64_t w=0,h=0,hash=0;
 using clk=std::chrono::steady_clock;
 for(int run=0;run<8;++run){
   const auto start=clk::now(); libraw_data_t *r=libraw_init(0); if(!r)return 2;
   int rc=libraw_open_buffer(r,file.data(),file.size()); if(!rc)rc=libraw_unpack(r);
   const auto stop=clk::now();
   if(rc||!r->rawdata.raw_image)return 3;
   w=r->sizes.raw_width;h=r->sizes.raw_height;
   uint64_t fnv=14695981039346656037ull;
   for(uint64_t i=0;i<w*h;++i){auto v=r->rawdata.raw_image[i];fnv=(fnv^(v&255u))*1099511628211ull;fnv=(fnv^(v>>8))*1099511628211ull;}
   if(run && fnv!=hash)return 4; hash=fnv;
   if(run)ms.push_back(std::chrono::duration<double,std::milli>(stop-start).count());
   libraw_close(r);
 }
 std::sort(ms.begin(),ms.end());
 printf("%llu\t%llu\t%016llx\t%.4f\n",(unsigned long long)w,(unsigned long long)h,(unsigned long long)hash,ms[3]); return 0;
}
