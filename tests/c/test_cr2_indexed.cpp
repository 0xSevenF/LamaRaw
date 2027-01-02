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

using Bytes=std::vector<uint8_t>;
static void put16(Bytes &d,size_t p,uint16_t x){d.at(p)=uint8_t(x);d.at(p+1)=uint8_t(x>>8);}
static void put32(Bytes &d,size_t p,uint32_t x){put16(d,p,uint16_t(x));put16(d,p+2,uint16_t(x>>16));}
static void entry(Bytes &d,size_t p,uint16_t t,uint16_t ty,uint32_t n,uint32_t v){
    put16(d,p,t);put16(d,p+2,ty);put32(d,p+4,n);put32(d,p+8,v);
}
static Bytes jpeg(bool secondary){
    Bytes j={255,216,255,195,0,20,14,0,2,0,2,4,1,17,0,2,17,0,3,17,0,4,17,0,
        255,196,0,21,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
        255,218,0,14,4,1,0,2,0,3,0,4,0,1,0,0};
    if(secondary)j.insert(j.end(),{182,208,0});
    else j.insert(j.end(),{0,0});
    j.insert(j.end(),{255,217});
    return j;
}
static Bytes synth(){
    const Bytes a=jpeg(false),b=jpeg(true);
    const size_t p=1024,q=p+a.size();
    Bytes d(q+b.size(),0);
    d[0]=73;d[1]=73;d[2]=42;d[8]=67;d[9]=82;d[10]=2;put32(d,4,16);put32(d,12,128);
    put16(d,16,2);entry(d,18,271,2,6,64);entry(d,30,272,2,21,80);put32(d,42,128);
    std::memcpy(d.data()+64,"Canon",5);std::memcpy(d.data()+80,"Canon EOS 5D Mark IV",20);
    for(unsigned i=0;i<2;i++){
        const size_t at=i?256:128,n=i?10:9,slice=i?382:242;
        put16(d,at,uint16_t(n));
        const uint16_t tags[]={256,257,259,273,279,50648,50656,50752,50885};
        const uint16_t types[]={3,3,3,4,4,4,4,3,4};
        const uint32_t vals[]={8,2,6,uint32_t(i?q:p),uint32_t(i?b.size():a.size()),1,1,uint32_t(slice),1};
        for(unsigned k=0;k<9;k++)entry(d,at+2+12*k,tags[k],types[k],k==7?3:1,vals[k]);
        if(i)entry(d,at+2+12*9,50909,3,256,400);
        put32(d,at+2+12*n,i?0:256);
        put16(d,slice,1);put16(d,slice+2,4);put16(d,slice+4,4);
    }
    std::copy(a.begin(),a.end(),d.begin()+p);std::copy(b.begin(),b.end(),d.begin()+q);
    return d;
}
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
