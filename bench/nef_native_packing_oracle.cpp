// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (c) 2027 Hazhir Ahmadzadeh. See LICENSE.
// Independent per-bit packed native sample comparator; no library decoder LUT.
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <algorithm>
int main(int argc,char**argv){
 if(argc!=9){fprintf(stderr,"usage: input offset length w h bits mode reference-u16le\n");return 2;}
 auto n=[&](int i){return std::stoull(argv[i]);};
 uint64_t off=n(2),len=n(3),w=n(4),h=n(5),bits=n(6);
 if(!w||!h||len%h||bits<12||bits>16)return 2;
 std::ifstream in(argv[1],std::ios::binary);in.seekg(off);std::vector<uint8_t>src(len);
 if(!in.read(reinterpret_cast<char*>(src.data()),src.size()))return 3;
 std::ifstream ref(argv[8],std::ios::binary);std::vector<uint8_t>out(w*h*2);
 if(!ref.read(reinterpret_cast<char*>(out.data()),out.size()))return 4;
 std::string mode=argv[7];uint64_t stride=len/h,diffs=0,minv=65535,maxv=0;uint64_t first=~0ull;
 if(mode!="le"&&mode!="be"&&mode!="msb32"&&mode!="wordle"&&mode!="wordbe"&&mode!="wordle-left"&&mode!="wordbe-left")return 2;
 if(mode=="msb32"&&stride%4)return 2;
 bool words=mode.find("word")==0,le=mode=="le"||mode.find("wordle")==0;
 unsigned shift=mode.find("left")!=std::string::npos?16-bits:0;
 if((words?2*w:(w*bits+7)/8)>stride)return 5;
 unsigned pad_nonzero=0;uint64_t row_used=words?2*w:(w*bits+7)/8;
 uint64_t nonzero_low_alignment=0,nonzero_above_coded_width=0;
 for(uint64_t y=0;y<h;++y){
  const uint8_t*p=src.data()+y*stride;
  for(uint64_t x=0;x<w;++x){
   uint32_t v=0;
   if(words){
    v=le?unsigned(p[2*x])+256u*p[2*x+1]:unsigned(p[2*x])*256u+p[2*x+1];
    if((v&((1u<<(16-bits))-1u))!=0)++nonzero_low_alignment;
    if((v>>bits)!=0)++nonzero_above_coded_width;
    v>>=shift;
   }
   else{
    for(uint64_t j=0;j<bits;++j){auto q=x*bits+j;auto byte=q/8;if(mode=="msb32")byte=(byte/4)*4+3-byte%4;auto b=(p[byte]>>(le?q%8:7-q%8))&1u;if(le)v|=b<<j;else v=v*2+b;}
   }
   uint64_t k=y*w+x;uint32_t expected=unsigned(out[2*k])+256u*out[2*k+1];
   if(v!=expected){++diffs;if(first==~0ull)first=k;}
   minv=std::min(minv,uint64_t(v));maxv=std::max(maxv,uint64_t(v));
  }
  for(uint64_t k=row_used;k<stride;++k)if(p[k])++pad_nonzero;
 }
 printf("mode=%s stride=%llu row_payload=%llu diff=%llu first=%llu min=%llu max=%llu nonzero_padding=%u nonzero_low_alignment=%llu nonzero_above_coded_width=%llu\n",mode.c_str(),(unsigned long long)stride,(unsigned long long)row_used,(unsigned long long)diffs,(unsigned long long)first,(unsigned long long)minv,(unsigned long long)maxv,pad_nonzero,(unsigned long long)nonzero_low_alignment,(unsigned long long)nonzero_above_coded_width);
 return diffs?1:0;
}
