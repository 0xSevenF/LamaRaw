/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Mixed native C ABI operations on independent host-thread contexts.
 * The fixture builders are shared with the format-specific regression tests.
 */
#include "lamaraw.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>

namespace reduced {
#include "fixture_cr2_reduced.hpp"
}
namespace indexed {
#include "fixture_cr2_indexed.hpp"
}
namespace floating {
#include "fixture_dng_float.h"
constexpr unsigned width=W,height=H,count=N,capacity=CAP;
#undef W
#undef H
#undef TW
#undef TH
#undef N
#undef TILES
#undef TAGS
#undef IFD_END
#undef OFFSETS
#undef COUNTS
#undef FIRST
#undef CAP
#undef CANARY
}
namespace cr3 {
#include "fixture_cr3_tracks.h"
}

using Bytes=std::vector<uint8_t>;
constexpr uint16_t guard16=0xface;
constexpr uint32_t guard32=0xfacecc77u;
constexpr uint64_t guard64=UINT64_C(0xfacecc77deadbeef);
constexpr unsigned workers=8, cases=10, rounds=2*cases;
static bool ok(int32_t result,int32_t expected=LAMARAW_OK){
    return result==expected&&blood_last_trap_code()==0;
}
template<typename T> static bool all(const std::vector<T> &v,T value){
    return std::all_of(v.begin(),v.end(),[=](T x){return x==value;});
}
static bool same(const uint16_t *out,const Bytes &reference){
    for(size_t i=0;i<reference.size()/2;i++)
        if(out[i]!=(uint16_t(reference[2*i])|(uint16_t(reference[2*i+1])<<8)))return false;
    return true;
}
struct Headerless {
    static constexpr unsigned w=16,h=5;
    unsigned bits;
    Bytes data;
    std::array<uint16_t,w*h> reference{};
    explicit Headerless(unsigned b):bits(b),data(w*h*b/8,0){
        for(unsigned y=0;y<h;y++){
            unsigned bit=0;
            for(unsigned x=0;x<w;x++){
                const auto v=uint16_t((x*341u+y*997u)&((1u<<bits)-1u));
                reference[y*w+x]=v;
                for(unsigned k=bits;k>0;k--,bit++){
                    const unsigned within=15u-(bit%16u);
                    const size_t i=y*w*bits/8+2*(bit/16)+within/8;
                    data[i]|=uint8_t(((v>>(k-1))&1u)<<(within%8));
                }
            }
        }
    }
};
struct Fixtures {
    const reduced::Fixture r422=reduced::synth(1,false,true);
    const reduced::Fixture r420=reduced::synth(2,true,false);
    const Bytes dp=indexed::synth();
    const Headerless chdk10{10},chdk12{12};
    Bytes fp,dual;
    Fixtures(){
        uint8_t f[floating::capacity];
        const size_t len=floating::fixture(f,32,1,1);
        fp.assign(f,f+len);
        using namespace cr3;
        n=0;
        const size_t brand=begin(0x66747970);put32(0x63727820);put32(0);put32(0x63727820);end(brand);
        const size_t moov=begin(0x6d6f6f76),o0=track(),o1=track();end(moov);
        const size_t md=begin(0x6d646174);
        patch32(o0,uint32_t(n));sample();patch32(o1,uint32_t(n));sample();end(md);
        dual.assign(blob,blob+n);
    }
};
static bool check_reduced(lamaraw_context c,lamaraw_context tiny,const reduced::Fixture &f){
    const auto *d=f.file.data();const size_t len=f.file.size(),count=size_t(f.shape[8]);
    std::vector<uint64_t>s(16,guard64);
    std::vector<uint16_t>out(count+2,guard16);
    if(!ok(lamaraw_cr2_reduced_memory_info_v1(c,d,len,s.data()+1,13),LAMARAW_ERR_INVALID_ARG)||!all(s,guard64)||
       !ok(lamaraw_decode_cr2_reduced_memory_u16_v1(c,d,len,out.data()+1,count-1),LAMARAW_ERR_INVALID_ARG)||!all(out,guard16))return false;
    const int32_t last=lamaraw_last_error_code(c);
    if(!ok(lamaraw_decode_cr2_reduced_memory_u16_v1(tiny,d,len,out.data()+1,count),LAMARAW_ERR_LIMIT)||!all(out,guard16)||
       lamaraw_last_error_code(c)!=last)return false;
    return ok(lamaraw_cr2_reduced_memory_info_v1(c,d,len,s.data()+1,15))&&
      std::equal(f.shape.begin(),f.shape.end(),s.data()+1)&&s.front()==guard64&&s.back()==guard64&&
      ok(lamaraw_decode_cr2_reduced_memory_u16_v1(c,d,len,out.data()+1,count+1))&&
      same(out.data()+1,f.ref)&&out.front()==guard16&&out.back()==guard16;
}
static bool check_mosaic(lamaraw_context c,lamaraw_context tiny,const Bytes &d,bool is_cr3,bool ordinary,unsigned index){
    using Info=int32_t (*)(lamaraw_context,const uint8_t*,size_t,uint32_t,uint32_t*,size_t);
    using Decode=int32_t (*)(lamaraw_context,const uint8_t*,size_t,uint32_t,uint16_t*,size_t);
    const Info info=is_cr3?lamaraw_cr3_memory_image_info_v1:lamaraw_cr2_memory_image_info_v1;
    const Decode decode=is_cr3?lamaraw_decode_cr3_memory_image_u16_v1:lamaraw_decode_cr2_memory_image_u16_v1;
    const uint32_t w=is_cr3?4u:8u,h=is_cr3?4u:2u;
    const uint16_t expected=is_cr3||index==1?8193:8192;
    std::vector<uint32_t>s(7,guard32);
    std::vector<uint16_t>out(18,guard16);
    const auto *p=d.data();const size_t len=d.size();
    if(ordinary){
        if(!ok(lamaraw_memory_info_v1(c,p,len,s.data()+1,3),LAMARAW_ERR_INVALID_ARG)||!all(s,guard32)||
           !ok(lamaraw_decode_memory_u16_v1(c,p,len,out.data()+1,15),LAMARAW_ERR_INVALID_ARG)||!all(out,guard16))return false;
    }else if(!ok(info(c,p,len,2,s.data()+1,5),is_cr3?LAMARAW_ERR_CORRUPT:LAMARAW_ERR_INVALID_ARG)||!all(s,guard32)||
             !ok(decode(c,p,len,index,out.data()+1,15),LAMARAW_ERR_INVALID_ARG)||!all(out,guard16))return false;
    const int32_t last=lamaraw_last_error_code(c);
    const auto limit=ordinary?lamaraw_decode_memory_u16_v1(tiny,p,len,out.data()+1,16):decode(tiny,p,len,index,out.data()+1,16);
    if(!ok(limit,LAMARAW_ERR_LIMIT)||!all(out,guard16)||lamaraw_last_error_code(c)!=last)return false;
    const auto queried=ordinary?lamaraw_memory_info_v1(c,p,len,s.data()+1,6):info(c,p,len,index,s.data()+1,6);
    if(!ok(queried)||s[0]!=guard32||s[1]!=w||s[2]!=h||s[3]!=1||s[4]!=14||
       s[5]!=(ordinary?guard32:2)||s[6]!=guard32)return false;
    const auto decoded=ordinary?lamaraw_decode_memory_u16_v1(c,p,len,out.data()+1,17):decode(c,p,len,index,out.data()+1,17);
    return ok(decoded)&&out.front()==guard16&&out.back()==guard16&&
      std::all_of(out.begin()+1,out.end()-1,[=](uint16_t v){return v==expected;});
}
static bool check_chdk(lamaraw_context c,lamaraw_context tiny,const Headerless &f){
    constexpr unsigned w=Headerless::w,h=Headerless::h,stride=w+3;
    const uint32_t packing=f.bits==10?LAMARAW_HEADERLESS_CHDK10_LE16_MSB:LAMARAW_HEADERLESS_CHDK12_LE16_MSB;
    const size_t span=(h-1)*stride+w;
    std::vector<uint16_t>out(span+2,guard16);
    const auto invoke=[&](lamaraw_context ctx,uint32_t pk,size_t capacity){
        return lamaraw_decode_headerless_u16_v1(ctx,f.data.data(),f.data.size(),pk,w,h,w*f.bits/8,stride,out.data()+1,capacity);
    };
    if(!ok(invoke(c,99,span),LAMARAW_ERR_UNSUPPORTED)||!all(out,guard16)||
       !ok(invoke(c,packing,span-1),LAMARAW_ERR_INVALID_ARG)||!all(out,guard16))return false;
    const int32_t last=lamaraw_last_error_code(c);
    if(!ok(invoke(tiny,packing,span),LAMARAW_ERR_LIMIT)||!all(out,guard16)||lamaraw_last_error_code(c)!=last||
       !ok(invoke(c,packing,span+1))||out.front()!=guard16||out.back()!=guard16)return false;
    for(unsigned y=0;y<h;y++)for(unsigned x=0;x<(y+1==h?w:stride);x++)
        if(out[1+y*stride+x]!=(x<w?f.reference[y*w+x]:guard16))return false;
    return true;
}
static bool check_float(lamaraw_context c,lamaraw_context tiny,const Bytes &d){
    const size_t count=floating::count;
    std::vector<uint32_t>s(6,guard32),out(count+2,guard32);
    const auto *p=d.data();const size_t len=d.size();
    if(!ok(lamaraw_dng_float_info_v1(c,p,len,s.data()+1,3),LAMARAW_ERR_INVALID_ARG)||!all(s,guard32)||
       !ok(lamaraw_decode_dng_float_bits_v1(c,p,len,out.data()+1,count-1),LAMARAW_ERR_INVALID_ARG)||!all(out,guard32))return false;
    const int32_t last=lamaraw_last_error_code(c);
    if(!ok(lamaraw_decode_dng_float_bits_v1(tiny,p,len,out.data()+1,count),LAMARAW_ERR_LIMIT)||!all(out,guard32)||
       lamaraw_last_error_code(c)!=last||!ok(lamaraw_dng_float_info_v1(c,p,len,s.data()+1,5))||
       s[0]!=guard32||s[1]!=floating::width||s[2]!=floating::height||s[3]!=1||s[4]!=32||s[5]!=guard32||
       !ok(lamaraw_decode_dng_float_bits_v1(c,p,len,out.data()+1,count+1))||out.front()!=guard32||out.back()!=guard32)return false;
    for(size_t i=0;i<count;i++)if(out[i+1]!=floating::src32[i%12])return false;
    return true;
}
static bool check(unsigned which,lamaraw_context c,lamaraw_context tiny,const Fixtures &f){
    switch(which){
    case 0:return check_reduced(c,tiny,f.r422);
    case 1:return check_reduced(c,tiny,f.r420);
    case 2:return check_mosaic(c,tiny,f.dp,false,false,0);
    case 3:return check_mosaic(c,tiny,f.dp,false,false,1);
    case 4:return check_chdk(c,tiny,f.chdk10);
    case 5:return check_chdk(c,tiny,f.chdk12);
    case 6:return check_float(c,tiny,f.fp);
    case 7:return check_mosaic(c,tiny,f.dp,false,true,0);
    case 8:return check_mosaic(c,tiny,f.dual,true,true,0);
    case 9:return check_mosaic(c,tiny,f.dual,true,false,1);
    default:return false;
    }
}
int main(){
    const Fixtures f;
    std::array<std::atomic<unsigned>,rounds> barrier{};
    std::array<std::atomic<unsigned>,cases> passed{};
    // C++17 atomics are explicitly initialized before worker launch.
    for(auto &b:barrier)b.store(0,std::memory_order_relaxed);
    for(auto &p:passed)p.store(0,std::memory_order_relaxed);
    std::atomic<bool> good{true};
    auto run=[&](unsigned worker){
        const bool entered=blood_thread_enter()==0;
        const auto create=[&](uint32_t threads,uint64_t bytes){
            return entered?lamaraw_context_create(threads,bytes,0,0,0,LAMARAW_FLAG_SAFE_MODE):0;
        };
        const auto normal=create(0,0),finite=create(1,64u*1024u*1024u),tiny=create(1,1);
        if(!normal||!finite||!tiny)good=false;
        for(unsigned r=0;r<rounds;r++){
            const unsigned which=(worker+r)%cases;
            auto &gate=barrier[r];gate.fetch_add(1,std::memory_order_acq_rel);
            while(gate.load(std::memory_order_acquire)!=workers)std::this_thread::yield();
            // A worker keeps its own three contexts for the full run; no
            // handle is used concurrently or shared between workers.
            if(normal&&finite&&tiny&&check(which,r<cases?normal:finite,tiny,f))++passed[which];
            else {std::fprintf(stderr,"mixed contexts: worker %u round %u case %u failed\n",worker,r,which);good=false;}
        }
        for(auto c:{normal,finite,tiny})if(c&&!ok(lamaraw_context_destroy(c)))good=false;
        if(entered)blood_thread_leave();
    };
    std::vector<std::thread> threads;
    for(unsigned i=0;i<workers;i++)threads.emplace_back(run,i);
    for(auto &t:threads)t.join();
    unsigned total=0;
    for(auto &p:passed){total+=p.load();if(p.load()!=2*workers)good=false;}
    std::printf("Mixed independent contexts: %u/%u exact native cases (%u workers, %u cases, unlimited/64MiB, invalid/limit/isolation/guards)\n",
       total,workers*rounds,workers,cases);
    return good?0:1;
}
