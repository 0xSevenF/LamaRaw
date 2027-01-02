/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independent native CR2 indexed ABI consumer; synthetic two-plane fixture.
 * Optional physical args: input.cr2 primary.u16le secondary.u16le.
 */
#include "lamaraw.h"
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <thread>
#include <vector>

#include "fixture_cr2_indexed.hpp"

static Bytes read(const char *path){
    std::ifstream f(path,std::ios::binary|std::ios::ate);
    const auto n=f.tellg();if(n<=0||n>500000000)return {};
    Bytes b(static_cast<size_t>(n));f.seekg(0);f.read(reinterpret_cast<char*>(b.data()),n);
    if(!f)return {};
    return b;
}
static bool ok(int32_t code,int32_t expected=LAMARAW_OK){
    return code==expected && blood_last_trap_code()==0;
}
static bool equal(const uint16_t *p,size_t n,const Bytes &ref){
    if(ref.size()!=n*2)return false;
    for(size_t i=0;i<n;i++)if(p[i]!=(uint16_t(ref[2*i])|(uint16_t(ref[2*i+1])<<8)))return false;
    return true;
}
static uint64_t fnv(const Bytes &ref){
    uint64_t h=UINT64_C(14695981039346656037);
    for(auto x:ref)h=(h^x)*UINT64_C(1099511628211);
    return h;
}
static bool plane(lamaraw_context ctx,const Bytes &d,unsigned idx,const Bytes &ref,uint32_t w,uint32_t h){
    uint32_t s[6]={0,0,0,0,0,0xdeadbeefU};
    if(!ok(lamaraw_cr2_memory_image_info_v1(ctx,d.data(),d.size(),idx,s,6))||
        s[0]!=w||s[1]!=h||s[2]!=1||s[3]!=14||s[4]!=2||s[5]!=0xdeadbeefU)return false;
    const size_t n=size_t(w)*h;
    std::vector<uint16_t> out(n+2,0xdead);
    return ok(lamaraw_decode_cr2_memory_image_u16_v1(ctx,d.data(),d.size(),idx,out.data()+1,n+1))&&
        out.front()==0xdead&&out.back()==0xdead&&equal(out.data()+1,n,ref);
}
static bool verify(const Bytes &d,const Bytes &a,const Bytes &b,uint32_t w,uint32_t h){
    const size_t n=size_t(w)*h;
    const auto ctx=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!ctx||blood_last_trap_code())return false;
    bool good=plane(ctx,d,0,a,w,h)&&plane(ctx,d,1,b,w,h);
    uint32_t s[6]={7,7,7,7,7,7};
    std::vector<uint16_t> out(n+2,0xdead);
    good=good&&ok(lamaraw_decode_memory_u16_v1(ctx,d.data(),d.size(),out.data()+1,n))&&
        equal(out.data()+1,n,a)&&out.front()==0xdead&&out.back()==0xdead;
    std::fill(out.begin(),out.end(),0xdead);
    good=good&&ok(lamaraw_cr2_memory_image_info_v1(ctx,d.data(),d.size(),2,s,6),LAMARAW_ERR_INVALID_ARG)&&
        ok(lamaraw_cr2_memory_image_info_v1(ctx,d.data(),d.size(),1,s,4),LAMARAW_ERR_INVALID_ARG)&&
        std::all_of(std::begin(s),std::end(s),[](uint32_t x){return x==7;})&&
        ok(lamaraw_decode_cr2_memory_image_u16_v1(ctx,d.data(),d.size(),2,out.data()+1,n),LAMARAW_ERR_INVALID_ARG)&&
        ok(lamaraw_decode_cr2_memory_image_u16_v1(ctx,d.data(),d.size(),1,out.data()+1,n-1),LAMARAW_ERR_INVALID_ARG)&&
        std::all_of(out.begin(),out.end(),[](uint16_t x){return x==0xdead;});
    good=ok(lamaraw_context_destroy(ctx))&&good;
    // Shape's finite budget includes borrowed input and output; decode
    // additionally bounds the existing scratch and selects serial.
    const auto finite=lamaraw_context_create(0,d.size()+n*2+64ULL*1024*1024,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    good=good&&finite&&plane(finite,d,0,a,w,h)&&plane(finite,d,1,b,w,h);
    if(finite)good=ok(lamaraw_context_destroy(finite))&&good;
    const auto tiny=lamaraw_context_create(0,d.size()+n*2,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    good=good&&tiny&&ok(lamaraw_decode_cr2_memory_image_u16_v1(tiny,d.data(),d.size(),1,out.data()+1,n),LAMARAW_ERR_LIMIT)&&
        std::all_of(out.begin(),out.end(),[](uint16_t x){return x==0xdead;});
    if(tiny)good=ok(lamaraw_context_destroy(tiny))&&good;
    const auto no_scratch=lamaraw_context_create(0,d.size()+n*2+16ULL*1024*1024,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    good=good&&no_scratch&&ok(lamaraw_cr2_memory_image_info_v1(no_scratch,d.data(),d.size(),1,s,5))&&
        ok(lamaraw_decode_cr2_memory_image_u16_v1(no_scratch,d.data(),d.size(),1,out.data()+1,n),LAMARAW_ERR_LIMIT)&&
        std::all_of(out.begin(),out.end(),[](uint16_t x){return x==0xdead;});
    if(no_scratch)good=ok(lamaraw_context_destroy(no_scratch))&&good;
    const auto too_narrow=lamaraw_context_create(0,0,w-1,h,n,LAMARAW_FLAG_SAFE_MODE);
    good=good&&too_narrow&&ok(lamaraw_cr2_memory_image_info_v1(too_narrow,d.data(),d.size(),1,s,5),LAMARAW_ERR_LIMIT);
    if(too_narrow)good=ok(lamaraw_context_destroy(too_narrow))&&good;
    std::atomic<unsigned> ready{0};std::atomic<bool> go{false};std::atomic<bool> pass{true};
    auto worker=[&](unsigned i,const Bytes &ref){
        bool local=blood_thread_enter()==0;
        const auto c=local?lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE):0;
        ++ready;while(!go.load(std::memory_order_acquire))std::this_thread::yield();
        const bool worked=c&&plane(c,d,i,ref,w,h);
        if(!worked)pass=false;
        if(c&&!ok(lamaraw_context_destroy(c)))pass=false;
        if(local)blood_thread_leave();
    };
    std::thread t0(worker,0,std::cref(a)),t1(worker,1,std::cref(b));
    while(ready.load(std::memory_order_acquire)!=2)std::this_thread::yield();
    go.store(true,std::memory_order_release);t0.join();t1.join();
    good=good&&pass.load();
    if(good)std::printf("CR2 indexed %ux%u count=2 primary=%016llx secondary=%016llx all bytes exact; guards/budgets/concurrent passed\n",w,h,
        (unsigned long long)fnv(a),(unsigned long long)fnv(b));
    return good;
}
int main(int argc,char **argv){
    if(argc==4){
        const Bytes d=read(argv[1]),a=read(argv[2]),b=read(argv[3]);
        if(d.size()!=61940429||fnv(a)!=UINT64_C(0xf62ee9b96976b2cf)||fnv(b)!=UINT64_C(0x01cd172c138c0a11))return 2;
        return verify(d,a,b,6880,4544)?0:1;
    }
    if(argc!=1)return 2;
    const Bytes d=synth();
    Bytes a(32),b(32);for(size_t i=0;i<16;i++){put16(a,i*2,8192);put16(b,i*2,8193);}
    if(!verify(d,a,b,8,2))return 1;
    auto single=d;put32(single,238,0);
    const auto ctx=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!ctx)return 1;
    uint32_t s[5]={0};bool pass=ok(lamaraw_cr2_memory_image_info_v1(ctx,single.data(),single.size(),0,s,5))&&s[4]==1&&
        ok(lamaraw_cr2_memory_image_info_v1(ctx,single.data(),single.size(),1,s,5),LAMARAW_ERR_UNSUPPORTED);
    auto bad=d;put32(bad,374,128); // Opaque secondary record overlaps metadata.
    pass=pass&&ok(lamaraw_cr2_memory_image_info_v1(ctx,bad.data(),bad.size(),1,s,5),LAMARAW_ERR_CORRUPT);
    uint16_t legacy[16]={0};
    pass=pass&&ok(lamaraw_decode_memory_u16_v1(ctx,bad.data(),bad.size(),legacy,16))&&equal(legacy,16,a);
    pass=ok(lamaraw_context_destroy(ctx))&&pass;
    return pass?0:1;
}
