// Independent native borrowed decode timing consumer.
// Timing excludes file read and output hash; warmup and 7 checked runs.
#include "lamaraw.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <vector>
#include <sys/resource.h>
static uint64_t fnv(const uint16_t*p,size_t n){uint64_t h=UINT64_C(14695981039346656037);for(size_t i=0;i<n;i++){h=(h^(p[i]&255))*UINT64_C(1099511628211);h=(h^(p[i]>>8))*UINT64_C(1099511628211);}return h;}
int main(int argc,char**argv){
 if(argc!=4)return 2;unsigned mode=std::strtoul(argv[2],nullptr,10),runs=std::strtoul(argv[3],nullptr,10);
 if(mode>2||runs!=7)return 2;
#ifdef BASELINE
 if(mode!=0)return 2;
#endif
 std::ifstream f(argv[1],std::ios::binary|std::ios::ate);
 auto n=f.tellg();if(n!=61940429)return 2;std::vector<uint8_t>d(static_cast<size_t>(n));f.seekg(0);f.read(reinterpret_cast<char*>(d.data()),n);if(!f)return 2;
 const auto ctx=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!ctx||blood_last_trap_code())return 1;
 const size_t count=6880ULL*4544;const uint64_t expected=mode==2?UINT64_C(0x01cd172c138c0a11):UINT64_C(0xf62ee9b96976b2cf);
 std::vector<uint16_t> out(count);std::vector<double> times;
 for(unsigned i=0;i<=runs;i++){
   auto start=std::chrono::steady_clock::now();
   int rc;
#ifdef BASELINE
   rc=lamaraw_decode_memory_u16_v1(ctx,d.data(),d.size(),out.data(),out.size());
#else
   rc=mode==0?lamaraw_decode_memory_u16_v1(ctx,d.data(),d.size(),out.data(),out.size()):
      lamaraw_decode_cr2_memory_image_u16_v1(ctx,d.data(),d.size(),mode-1,out.data(),out.size());
#endif
   auto end=std::chrono::steady_clock::now();
   if(rc||blood_last_trap_code()||fnv(out.data(),out.size())!=expected)return 1;
   if(i)times.push_back(std::chrono::duration<double,std::milli>(end-start).count());
 }
 if(lamaraw_context_destroy(ctx)||blood_last_trap_code())return 1;
 std::sort(times.begin(),times.end());rusage r{};if(getrusage(RUSAGE_SELF,&r))return 1;
 printf("%u\t%.6f\t%ld\t%016llx\n",mode,times[times.size()/2],r.ru_maxrss,(unsigned long long)expected);
}
