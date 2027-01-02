// Pinned native LibRaw shot-select timing (no processing, no fallback).
// Encoded input resident before timing; open+unpack and unpack-only medians.
#include <libraw/libraw.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>
#include <sys/resource.h>
static uint64_t fnv(const uint16_t*p,size_t n){uint64_t h=UINT64_C(14695981039346656037);for(size_t i=0;i<n;i++){h=(h^(p[i]&255))*UINT64_C(1099511628211);h=(h^(p[i]>>8))*UINT64_C(1099511628211);}return h;}
int main(int argc,char**argv){
 if(argc!=4)return 2;unsigned shot=std::strtoul(argv[2],nullptr,10),runs=std::strtoul(argv[3],nullptr,10);
 if(shot>1||runs!=7)return 2;
 std::ifstream f(argv[1],std::ios::binary|std::ios::ate);
 auto n=f.tellg();if(n!=61940429)return 2;std::vector<uint8_t>d(static_cast<size_t>(n));f.seekg(0);f.read(reinterpret_cast<char*>(d.data()),n);if(!f)return 2;
 const size_t count=6880ULL*4544;const uint64_t expected=shot?UINT64_C(0x01cd172c138c0a11):UINT64_C(0xf62ee9b96976b2cf);
 std::vector<double> total,unpack;
 for(unsigned i=0;i<=runs;i++){
   auto start=std::chrono::steady_clock::now();
   LibRaw raw;raw.imgdata.rawparams.use_rawspeed=0;raw.imgdata.rawparams.shot_select=shot;
   if(raw.open_buffer(d.data(),d.size())||raw.imgdata.idata.raw_count!=2)return 1;
   auto mid=std::chrono::steady_clock::now();
   if(raw.unpack())return 1;
   auto end=std::chrono::steady_clock::now();
   auto &r=raw.imgdata.rawdata;auto s=r.sizes;
   if(!r.raw_image||s.raw_width!=6880||s.raw_height!=4544||s.raw_pitch!=13760||fnv(r.raw_image,count)!=expected)return 1;
   if(i){total.push_back(std::chrono::duration<double,std::milli>(end-start).count());unpack.push_back(std::chrono::duration<double,std::milli>(end-mid).count());}
 }
 std::sort(total.begin(),total.end());std::sort(unpack.begin(),unpack.end());rusage r{};if(getrusage(RUSAGE_SELF,&r))return 1;
 printf("%u\t%.6f\t%.6f\t%ld\t%016llx\n",shot,total[total.size()/2],unpack[unpack.size()/2],r.ru_maxrss,(unsigned long long)expected);
}
