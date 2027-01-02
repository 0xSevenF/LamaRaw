// SPDX-License-Identifier: LGPL-2.1-or-later
// SPDX-License-Identifier: LGPL-2.1-or-later
// Explicit supplied-profile ABI on SHA-pinned physical headerless input.
#include "lamaraw.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
static void req(bool x,const char*s){if(!x)throw std::runtime_error(s);}
int main(int argc,char**argv){try{req(argc==4,"input width height");uint32_t w=std::stoul(argv[2]),h=std::stoul(argv[3]);req((w==4784&&h==3516)||(w==5632&&h==3710),"scope");size_t n=size_t(w)*h;size_t pitch=size_t(w)*12/8, len=pitch*h;std::ifstream f(argv[1],std::ios::binary|std::ios::ate);req(bool(f)&&size_t(f.tellg())==len,"expected encoded extent");f.seekg(0);std::vector<uint8_t>d(len+1,0);req(bool(f.read(reinterpret_cast<char*>(d.data()),len)),"read");std::vector<uint16_t>out(n+8,0xcafe);const uint32_t packing=LAMARAW_HEADERLESS_CHDK12_LE16_MSB;const uint64_t exact=len+2*n;
 for(uint64_t budget:{uint64_t(0),exact}){auto c=lamaraw_context_create(1,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);req(c!=0&&!blood_last_trap_code(),"context");
 struct Case{const char*label;size_t bytes;uint32_t p,w,h;uint64_t in,out;size_t capacity;};
 Case bad[]={
 {"truncated-final-byte",len-1,packing,w,h,pitch,w,n}, {"trailing-byte",len+1,packing,w,h,pitch,w,n},
 {"unknown-packing",len,0xffffffffu,w,h,pitch,w,n}, {"fractional-group",len,packing,w-1,h,pitch,w,n},
 {"zero-height",len,packing,w,0,pitch,w,n},{"wrong-height",len,packing,w,h-1,pitch,w,n},
 {"short-input-pitch",len,packing,w,h,pitch-1,w,n},{"short-output-pitch",len,packing,w,h,pitch,w-1,n},
 {"short-output",len,packing,w,h,pitch,w,n-1},{"input-pitch-overflow",len,packing,w,h,UINT64_MAX,w,n},
 {"output-pitch-overflow",len,packing,w,h,pitch,UINT64_MAX,n},
 };
 for(const auto&a:bad){auto rc=lamaraw_decode_headerless_u16_v1(c,d.data(),a.bytes,a.p,a.w,a.h,a.in,a.out,out.data()+4,a.capacity);req(rc!=0&&rc!=LAMARAW_ERR_TRAP&&!blood_last_trap_code(),a.label);req(std::all_of(out.begin(),out.end(),[](uint16_t x){return x==0xcafe;}),"invalid output modified");std::printf("%s budget=%llu rc=%d all_output_untouched\n",a.label,(unsigned long long)budget,rc);}
 req(lamaraw_context_destroy(c)==0,"destroy");}
 auto c=lamaraw_context_create(1,exact-1,0,0,0,LAMARAW_FLAG_SAFE_MODE);req(c!=0,"limit context");int rc=lamaraw_decode_headerless_u16_v1(c,d.data(),len,packing,w,h,pitch,w,out.data()+4,n);req(rc==LAMARAW_ERR_LIMIT&&!blood_last_trap_code()&&std::all_of(out.begin(),out.end(),[](uint16_t x){return x==0xcafe;}),"one-below finite");std::printf("exact-limit-minus-one=%llu rc=%d all_output_untouched\n",(unsigned long long)(exact-1),rc);req(lamaraw_context_destroy(c)==0,"destroy finite");return 0;}catch(const std::exception&e){std::fprintf(stderr,"guard: %s\n",e.what());return 1;}}
