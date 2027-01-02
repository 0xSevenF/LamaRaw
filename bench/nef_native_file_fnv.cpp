// SPDX-License-Identifier: LGPL-2.1-or-later
// Independent streaming FNV-1a of a serialized native u16LE raster.
// Reads exactly the caller's expected byte count; no raw decoder involved.
#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
int main(int argc,char**argv){
 if(argc!=3)return 2;
 const uint64_t want=std::stoull(argv[2]);if(!want||want%2)return 3;
 std::ifstream f(argv[1],std::ios::binary);if(!f)return 4;
 std::array<char,65536> b{};uint64_t n=0,h=UINT64_C(14695981039346656037);
 while(f){f.read(b.data(),b.size());auto k=f.gcount();
  if(k<0||uint64_t(k)>want-n)return 5;
  for(std::streamsize i=0;i<k;++i){h=(h^static_cast<uint8_t>(b[size_t(i)]))*UINT64_C(1099511628211);}
  n+=uint64_t(k);
 }
 if(f.bad()||n!=want)return 6;
 std::printf("%016llx\n",(unsigned long long)h);return 0;
}
