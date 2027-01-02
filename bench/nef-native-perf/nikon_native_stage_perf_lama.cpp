// SPDX-License-Identifier: LGPL-2.1-or-later
// Caller-owned full deterministic Nikon native mosaic, no rendering.
#include "lamaraw.h"
#include "native_digest.hpp"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <new>
#include <sys/resource.h>
#include <vector>
using Clock=std::chrono::steady_clock;
int main(int argc,char**argv){
    if(argc!=8)return 2;
    const auto w=std::strtoul(argv[2],nullptr,10),h=std::strtoul(argv[3],nullptr,10);
    const auto bits=std::strtoul(argv[4],nullptr,10);
    const auto expected=std::strtoull(argv[5],nullptr,16);
    const uint64_t budget=std::strtoull(argv[7],nullptr,10);
    if(!w||!h||w>UINT32_MAX||h>UINT32_MAX||bits!=12||strlen(argv[6])!=64||
       h>SIZE_MAX/w||size_t(w)*h>(SIZE_MAX/2)-2)return 2;
    std::ifstream f(argv[1],std::ios::binary|std::ios::ate);
    auto len=f.tellg();if(len<=0||len>536870912)return 2;
    std::vector<uint8_t>input(static_cast<size_t>(len));f.seekg(0);
    f.read(reinterpret_cast<char*>(input.data()),len);if(!f)return 2;
    const auto ctx=lamaraw_context_create(1,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!ctx||blood_last_trap_code())return 3;
    const auto start=Clock::now();
    uint32_t shape[5]={0,0,0,0,0xcafeu};
    const auto queried=lamaraw_memory_info_v1(ctx,input.data(),input.size(),shape,5);
    if(queried||blood_last_trap_code()||shape[0]!=w||shape[1]!=h||
       shape[2]!=1||shape[3]!=bits||shape[4]!=0xcafeu)return 4;
    const size_t n=size_t(w)*h;
    std::unique_ptr<uint16_t[]>out(new(std::nothrow) uint16_t[n+2]);
    if(!out)return 5;
    out[0]=out[n+1]=0xcafeu;
    const auto decoded=lamaraw_decode_memory_u16_v1(ctx,input.data(),input.size(),out.get()+1,n+1);
    const auto end=Clock::now();
    if(decoded||blood_last_trap_code()||out[0]!=0xcafeu||out[n+1]!=0xcafeu)return 6;
    // Measure process peak at the end of decoding, before the identical
    // post-timing digest verifier allocates its small fixed-size buffer.
    rusage rss{};if(getrusage(RUSAGE_SELF,&rss))return 7;
    NativeDigest d;
    if(!digest_mosaic(out.get()+1,w,h,w,d)||d.fnv!=expected||std::strcmp(d.sha,argv[6]))return 8;
    if(lamaraw_context_destroy(ctx)||blood_last_trap_code())return 9;
    const auto ms=std::chrono::duration<double,std::milli>(end-start).count();
    std::printf("%.6f\tNA\t%ld\t%u\t%u\t%u\t%016llx\t%s\n",
      ms,rss.ru_maxrss,shape[0],shape[1],shape[3],(unsigned long long)d.fnv,d.sha);
}
