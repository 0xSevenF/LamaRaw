// Actual physical input diagnostic: only explicit selected field modified
// in memory, no input write. Preserve full output hash/guard observations.
#include "lamaraw.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
static std::vector<uint8_t> read(const char* path) {
 std::ifstream f(path,std::ios::binary|std::ios::ate);
 if(!f)throw std::runtime_error("read open");
 const auto n=f.tellg(); if(n<=0)throw std::runtime_error("read size");
 std::vector<uint8_t> b(static_cast<size_t>(n));f.seekg(0);
 if(!f.read(reinterpret_cast<char*>(b.data()),n))throw std::runtime_error("read failure");
 return b;
}
int main(int argc,char**argv) {
 if(argc!=7)return 2;
 auto in=read(argv[1]);const auto ref=read(argv[2]);
 const size_t offset=std::stoull(argv[3]);const unsigned old=std::stoul(argv[4],nullptr,0),replacement=std::stoul(argv[5],nullptr,0);
 const std::string label=argv[6];
 if(offset>=in.size()||old>255||replacement>255||in[offset]!=old||ref.size()%2)throw std::runtime_error("physical field mismatch");
 const size_t n=ref.size()/2;
 auto ctx=lamaraw_context_create(1,256ull*1024*1024,0,0,0,0);if(!ctx)throw std::runtime_error("ctx");
 for(bool modified:{false,true}) {
  in[offset]=uint8_t(modified?replacement:old);
  uint32_t shape[5]={0xcafecafeu,0xcafecafeu,0xcafecafeu,0xcafecafeu,0xcafecafeu};
  int shape_rc=lamaraw_memory_info_v1(ctx,in.data(),in.size(),shape,5);
  int shape_error=lamaraw_last_error_code(ctx);
  const bool shape_untouched=std::all_of(shape,shape+5,[](auto x){return x==0xcafecafeu;});
  const bool shape_guard=shape[4]==0xcafecafeu;
  const auto handle=lamaraw_open_memory(ctx,in.data(),in.size());
  const int open_error=lamaraw_last_error_code(ctx);
  if(handle&&lamaraw_file_destroy(handle)!=0)return 4;
  printf("shape rc=%d last=%d guard=%s output=%s open=%s last=%d\n",shape_rc,shape_error,shape_guard?"exact":"BAD",shape_untouched?"untouched":"written",handle?"accepted":"rejected",open_error);
  if(!shape_guard||shape_rc==LAMARAW_ERR_TRAP||shape_error==LAMARAW_ERR_TRAP||open_error==LAMARAW_ERR_TRAP)return 3;
  std::vector<uint16_t> out(n+8,0xcafe);
  const int rc=lamaraw_decode_memory_u16_v1(ctx,in.data(),in.size(),out.data()+4,n);
  bool guard=std::all_of(out.begin(),out.begin()+4,[](auto x){return x==0xcafe;})&&std::all_of(out.end()-4,out.end(),[](auto x){return x==0xcafe;});
  bool same=true,untouched=true;uint64_t hash=14695981039346656037ULL;
  for(size_t i=0;i<n;++i){uint16_t v=out[i+4];const uint8_t a=v&255,b=v>>8;
   same= same&&a==ref[i*2]&&b==ref[i*2+1];
   untouched=untouched&&v==0xcafe;
   hash=(hash^a)*1099511628211ULL;hash=(hash^b)*1099511628211ULL;
  }
  printf("%s %s offset=%zu old=%02x replacement=%02x rc=%d last=%d guard=%s output=%s fnv64=%016llx\n",label.c_str(),modified?"modified":"original",offset,old,replacement,rc,lamaraw_last_error_code(ctx),guard?"exact":"BAD",same?"reference-exact":untouched?"untouched":"different",(unsigned long long)hash);
  if(!guard||rc==LAMARAW_ERR_TRAP||lamaraw_last_error_code(ctx)==LAMARAW_ERR_TRAP||(!modified&&(rc!=0||!same)))return 3;
 }
 return lamaraw_context_destroy(ctx)==0?0:4;
}
