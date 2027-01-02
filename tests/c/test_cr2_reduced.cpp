/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independently encoded native CR2 reduced synthetic groups and explicit
 * C ABI consumer. Optional actual input + full reference + shape args.
 */
#include "lamaraw.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <thread>
#include <vector>

#include "fixture_cr2_reduced.hpp"

static Bytes read(const char *path){
    std::ifstream f(path,std::ios::binary|std::ios::ate);const auto n=f.tellg();
    if(n<=0||n>500000000)return {};
    Bytes b(static_cast<size_t>(n));f.seekg(0);f.read(reinterpret_cast<char*>(b.data()),n);if(!f)return {};return b;
}
static bool ok(int32_t code,int32_t expected=LAMARAW_OK){return code==expected&&blood_last_trap_code()==0;}
static bool error(int32_t code){return code!=LAMARAW_OK&&blood_last_trap_code()==0;}
static bool equal(const uint16_t*p,size_t n,const Bytes &ref){
    if(ref.size()!=n*2)return false;
    for(size_t i=0;i<n;i++)if(p[i]!=(uint16_t(ref[2*i])|(uint16_t(ref[2*i+1])<<8)))return false;
    return true;
}
static uint64_t fnv(const Bytes &b){uint64_t h=UINT64_C(14695981039346656037);for(auto x:b)h=(h^x)*UINT64_C(1099511628211);return h;}
static bool decode(lamaraw_context c,const Bytes &d,const Bytes &ref,const Shape &expected){
    uint64_t s[15]={0};s[14]=UINT64_C(0xdeadbeef);
    if(!ok(lamaraw_cr2_reduced_memory_info_v1(c,d.data(),d.size(),s,15))||
       !std::equal(expected.begin(),expected.end(),s)||s[14]!=UINT64_C(0xdeadbeef))return false;
    const size_t n=size_t(s[8]);std::vector<uint16_t>out(n+2,0xdead);
    return ok(lamaraw_decode_cr2_reduced_memory_u16_v1(c,d.data(),d.size(),out.data()+1,n+1))&&
        out.front()==0xdead&&out.back()==0xdead&&equal(out.data()+1,n,ref);
}
static bool verify(const Bytes &d,const Bytes &ref,const Shape &shape,bool verbose=true){
    if(d.empty()||ref.size()!=2*shape[8])return false;
    const size_t n=size_t(shape[8]);
    const auto c=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!c||blood_last_trap_code())return false;
    bool good=decode(c,d,ref,shape);
    uint32_t ordinary[4]={0,0,0,0};
    good=good&&error(lamaraw_memory_info_v1(c,d.data(),d.size(),ordinary,4));
    uint64_t short_shape[15];std::fill(std::begin(short_shape),std::end(short_shape),77);
    std::vector<uint16_t> guard(n+2,0xdead);
    good=good&&ok(lamaraw_cr2_reduced_memory_info_v1(c,d.data(),d.size(),short_shape,13),LAMARAW_ERR_INVALID_ARG)&&
      std::all_of(std::begin(short_shape),std::end(short_shape),[](uint64_t x){return x==77;})&&
      ok(lamaraw_decode_cr2_reduced_memory_u16_v1(c,d.data(),d.size(),guard.data()+1,n-1),LAMARAW_ERR_INVALID_ARG)&&
      std::all_of(guard.begin(),guard.end(),[](uint16_t x){return x==0xdead;});
    good=ok(lamaraw_context_destroy(c))&&good;
    const auto finite=lamaraw_context_create(0,d.size()+n*2+16ULL*1024*1024,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    good=good&&finite&&decode(finite,d,ref,shape);
    if(finite)good=ok(lamaraw_context_destroy(finite))&&good;
    const auto tiny=lamaraw_context_create(0,d.size()+n*2,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    good=good&&tiny&&ok(lamaraw_decode_cr2_reduced_memory_u16_v1(tiny,d.data(),d.size(),guard.data()+1,n),LAMARAW_ERR_LIMIT)&&
      std::all_of(guard.begin(),guard.end(),[](uint16_t x){return x==0xdead;});
    if(tiny)good=ok(lamaraw_context_destroy(tiny))&&good;
    const auto too_small=lamaraw_context_create(0,0,uint32_t(shape[0]),uint32_t(shape[1]),shape[8]-1,LAMARAW_FLAG_SAFE_MODE);
    good=good&&too_small&&ok(lamaraw_cr2_reduced_memory_info_v1(too_small,d.data(),d.size(),short_shape,15),LAMARAW_ERR_LIMIT);
    if(too_small)good=ok(lamaraw_context_destroy(too_small))&&good;
    std::atomic<unsigned> ready{0};std::atomic<bool> go{false},pass{true};
    auto work=[&]{
        const bool entered=blood_thread_enter()==0;
        const auto x=entered?lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE):0;
        ++ready;while(!go.load(std::memory_order_acquire))std::this_thread::yield();
        if(!x||!decode(x,d,ref,shape))pass=false;
        if(x&&!ok(lamaraw_context_destroy(x)))pass=false;
        if(entered)blood_thread_leave();
    };
    std::thread a(work),b(work);
    while(ready.load(std::memory_order_acquire)!=2)std::this_thread::yield();
    go.store(true,std::memory_order_release);a.join();b.join();
    good=good&&pass.load();
    if(good&&verbose)std::printf("CR2 native reduced %llux%llu SOF %llux%llu group 2x%llu words=%llu FNV=%016llx all bytes exact; guards/budget/concurrent passed\n",
        (unsigned long long)shape[0],(unsigned long long)shape[1],(unsigned long long)shape[2],(unsigned long long)shape[3],
        (unsigned long long)shape[6],(unsigned long long)shape[8],(unsigned long long)fnv(ref));
    return good;
}
static bool malformed(const Fixture &f){
    const auto ctx=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!ctx)return false;
    const size_t n=size_t(f.shape[8]);std::vector<uint16_t> out(n+2,0xdead);
    auto rejects=[&](Bytes b){
        std::fill(out.begin(),out.end(),0xdead);
        const bool bad=error(lamaraw_decode_cr2_reduced_memory_u16_v1(ctx,b.data(),b.size(),out.data()+1,n));
        return bad&&out.front()==0xdead&&out.back()==0xdead;
    };
    bool pass=true;
    auto b=f.file;put32(b,12,0);pass=pass&&rejects(b);
    b=f.file;put16(b,f.slice,65535);pass=pass&&rejects(b);
    b=f.file;put16(b,f.slice+2,1);pass=pass&&rejects(b);
    if(f.recorded_width){b=f.file;put16(b,f.recorded_width,12);pass=pass&&rejects(b);}
    b=f.file;put32(b,f.len_field,1);pass=pass&&rejects(b);
    b=f.file;b[f.sof_width]=3;pass=pass&&rejects(b);
    b=f.file;b[f.sos_first_id]=3;pass=pass&&rejects(b);
    b=f.file;b[f.entropy]=255;b[f.entropy+1]=208;pass=pass&&rejects(b);
    b=f.file;b.pop_back();pass=pass&&rejects(b);
    b=f.file;b[b.size()-2]=0;b[b.size()-1]=255;b.push_back(217);
    put32(b,f.len_field,uint32_t(b.size()-f.strip));pass=pass&&rejects(b);
    pass=pass&&rejects(synth(unsigned(f.shape[6]),true,true,true).file);
    return ok(lamaraw_context_destroy(ctx))&&pass;
}
static bool alias_and_overflow(const Fixture &f){
    const auto c=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!c)return false;
    const size_t n=size_t(f.shape[8]);
    std::vector<uint64_t> storage((f.file.size()+7)/8+32,0);
    auto *input=reinterpret_cast<uint8_t*>(storage.data());
    std::memcpy(input,f.file.data(),f.file.size());
    const auto original=storage;
    auto *u16=reinterpret_cast<uint16_t*>(input);
    auto *in_middle=reinterpret_cast<uint16_t*>(input+8);
    bool pass=ok(lamaraw_decode_cr2_reduced_memory_u16_v1(c,input,f.file.size(),u16,n),LAMARAW_ERR_INVALID_ARG)&&
        storage==original&&
        ok(lamaraw_decode_cr2_reduced_memory_u16_v1(c,input,f.file.size(),in_middle,n),LAMARAW_ERR_INVALID_ARG)&&
        storage==original&&
        ok(lamaraw_cr2_reduced_memory_info_v1(c,input,f.file.size(),storage.data(),14),LAMARAW_ERR_INVALID_ARG)&&
        storage==original;
    std::vector<uint16_t> out(n+2,0xdead);
    uint64_t words[14]={0};
    pass=pass&&ok(lamaraw_decode_cr2_reduced_memory_u16_v1(c,nullptr,f.file.size(),out.data(),n),LAMARAW_ERR_INVALID_ARG)&&
        ok(lamaraw_decode_cr2_reduced_memory_u16_v1(c,f.file.data(),f.file.size(),nullptr,n),LAMARAW_ERR_INVALID_ARG)&&
        ok(lamaraw_cr2_reduced_memory_info_v1(c,nullptr,f.file.size(),words,14),LAMARAW_ERR_INVALID_ARG)&&
        ok(lamaraw_cr2_reduced_memory_info_v1(c,f.file.data(),f.file.size(),nullptr,14),LAMARAW_ERR_INVALID_ARG)&&
        ok(lamaraw_decode_cr2_reduced_memory_u16_v1(c,f.file.data(),SIZE_MAX,out.data(),n),LAMARAW_ERR_INVALID_ARG)&&
        ok(lamaraw_decode_cr2_reduced_memory_u16_v1(c,f.file.data(),f.file.size(),out.data(),SIZE_MAX/2+1),LAMARAW_ERR_INVALID_ARG)&&
        ok(lamaraw_cr2_reduced_memory_info_v1(c,f.file.data(),f.file.size(),words,SIZE_MAX/8+1),LAMARAW_ERR_INVALID_ARG);
    // Last test targets possible misalignment; use a guaranteed odd offset.
    const size_t end=(f.file.size()+7)&~size_t(7);
    pass=pass&&ok(lamaraw_decode_cr2_reduced_memory_u16_v1(c,input,f.file.size(),reinterpret_cast<uint16_t*>(input+end+1),n),LAMARAW_ERR_INVALID_ARG)&&
        ok(lamaraw_cr2_reduced_memory_info_v1(c,input,f.file.size(),reinterpret_cast<uint64_t*>(input+end+1),14),LAMARAW_ERR_INVALID_ARG)&&
        storage==original&&std::all_of(out.begin(),out.end(),[](uint16_t x){return x==0xdead;});
    // A separate naturally aligned region in the same allocation is allowed.
    auto *separate=reinterpret_cast<uint16_t*>(input+end);
    pass=pass&&ok(lamaraw_decode_cr2_reduced_memory_u16_v1(c,input,f.file.size(),separate,n))&&equal(separate,n,f.ref)&&
        std::memcmp(input,f.file.data(),f.file.size())==0;
    return ok(lamaraw_context_destroy(c))&&pass;
}
static bool mutate(const Fixture &f){
    const size_t n=size_t(f.shape[8]);std::vector<uint16_t> out(n+2,0xdead);
    const auto c=lamaraw_context_create(0,f.file.size()+n*2+16ULL*1024*1024,64,64,256,LAMARAW_FLAG_SAFE_MODE);
    if(!c)return false;
    uint32_t state=0x51c0a97bU;
    auto next=[&](){state^=state<<13;state^=state>>17;state^=state<<5;return state;};
    bool pass=true;
    for(unsigned trial=0;trial<512;trial++){
        auto bytes=f.file;
        for(unsigned k=0;k<1+trial%4;k++)bytes[next()%bytes.size()]^=uint8_t(1u<<(next()%8));
        if(trial%13==0)bytes.resize(next()%bytes.size());
        std::fill(out.begin(),out.end(),0xdead);
        (void)lamaraw_decode_cr2_reduced_memory_u16_v1(c,bytes.data(),bytes.size(),out.data()+1,n);
        if(blood_last_trap_code()||out.front()!=0xdead||out.back()!=0xdead){pass=false;break;}
    }
    return ok(lamaraw_context_destroy(c))&&pass;
}
int main(int argc,char **argv){
    if(argc==11){
        const Bytes data=read(argv[1]),ref=read(argv[2]);
        auto arg=[&](unsigned i){return std::strtoull(argv[i],nullptr,10);};
        const uint64_t w=arg(3),h=arg(4),sw=arg(5),sh=arg(6),v=arg(7),rw=arg(8),rh=arg(9),compat=arg(10);
        const Shape shape={w,h,sw,sh,15,2,v,2*v+2,ref.size()/2,rw,rh,compat,compat?h:0,v};
        return verify(data,ref,shape)?0:1;
    }
    if(argc!=1)return 2;
    for(unsigned v:{1u,2u})for(bool eq:{false,true})for(bool rec:{false,true}){
        const auto f=synth(v,eq,rec);if(!verify(f.file,f.ref,f.shape)||!malformed(f)){
            std::fprintf(stderr,"native reduced synthetic failure v=%u equal=%d recorded=%d\n",v,eq,rec);return 1;
        }
    }
    if(!alias_and_overflow(synth(1,false,true))||!alias_and_overflow(synth(2,false,true)))return 1;
    std::puts("CR2 native reduced raw-pointer alias/null/alignment/overflow rejected; disjoint adjacent borrow exact");
    if(!mutate(synth(1,false,true))||!mutate(synth(2,false,true)))return 1;
    std::puts("CR2 native reduced 1024 deterministic mutations returned without trap, guards intact");
    return 0;
}
