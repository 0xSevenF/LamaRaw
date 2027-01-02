// Timing consumer for explicit native packed reduced CR2 ABI.
// Input already resident; output preallocated; full FNV after each run.
#include "lamaraw.h"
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
 if(argc!=8)return 2;
 const uint32_t w=std::strtoul(argv[2],nullptr,10),h=std::strtoul(argv[3],nullptr,10),v=std::strtoul(argv[4],nullptr,10);
 const uint64_t expected=std::strtoull(argv[5],nullptr,16);const unsigned runs=std::strtoul(argv[6],nullptr,10);
 const uint64_t budget=std::strtoull(argv[7],nullptr,10);
 if(!w||!h||(v!=0&&v!=1&&v!=2)||runs!=7)return 2;
 std::ifstream f(argv[1],std::ios::binary|std::ios::ate);auto len=f.tellg();if(len<=0||len>500000000)return 2;
 std::vector<uint8_t>d(static_cast<size_t>(len));f.seekg(0);f.read(reinterpret_cast<char*>(d.data()),len);if(!f)return 2;
 const auto ctx=lamaraw_context_create(budget?1:0,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!ctx||blood_last_trap_code())return 1;
 const size_t n=v?(size_t(w)/2)*(h/v)*(2*v+2):size_t(w)*h;
 if(v){
    uint64_t shape[14]={0};if(lamaraw_cr2_reduced_memory_info_v1(ctx,d.data(),d.size(),shape,14)||blood_last_trap_code())return 1;
    if(shape[0]!=w||shape[1]!=h||shape[4]!=15||shape[5]!=2||shape[6]!=v||shape[7]!=2*v+2||shape[8]!=n)return 1;
 }else{
    uint32_t shape[4]={0};if(lamaraw_memory_info_v1(ctx,d.data(),d.size(),shape,4)||blood_last_trap_code())return 1;
    if(shape[0]!=w||shape[1]!=h||shape[2]!=1)return 1;
 }
 std::vector<uint16_t>out(n);std::vector<double> times;
 for(unsigned i=0;i<=runs;i++){
    const auto start=std::chrono::steady_clock::now();
    const int rc=v?lamaraw_decode_cr2_reduced_memory_u16_v1(ctx,d.data(),d.size(),out.data(),out.size()):lamaraw_decode_memory_u16_v1(ctx,d.data(),d.size(),out.data(),out.size());
    const auto end=std::chrono::steady_clock::now();
    if(rc||blood_last_trap_code()||fnv(out.data(),n)!=expected)return 1;
    if(i)times.push_back(std::chrono::duration<double,std::milli>(end-start).count());
 }
 if(lamaraw_context_destroy(ctx)||blood_last_trap_code())return 1;
 std::sort(times.begin(),times.end());rusage r{};if(getrusage(RUSAGE_SELF,&r))return 1;
 std::printf("%.6f\t%ld\t%016llx\n",times[times.size()/2],r.ru_maxrss,(unsigned long long)expected);
}
