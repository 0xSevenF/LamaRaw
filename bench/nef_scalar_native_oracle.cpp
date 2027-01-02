// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (c) 2027 Hazhir Ahmadzadeh. See LICENSE.
// Independent verification oracle, not the runtime decoder. Uses canonical codebook
// constants from LamaRaw nef_huffman.blood; follows mathematical observed
// curve/dither semantics for comparison to independently pinned LibRaw and Rawler.
// Rawler 0.9.0 commit 1da3b500, LGPL-2.1-or-later, bits.rs LookupTable and
// decoders/nef.rs do_decode: dither comparison only, not default decode behavior.
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <vector>
#include <string>
#include <array>
#include <algorithm>
#include <stdexcept>
#include <limits>
#include <iostream>
// Standalone slow oracle. Canonical codebook constants are existing LamaRaw
// format tables; implementation uses per-bit code matching, not fast LUTs.
static const int counts[2][16]={{0,1,5,1,1,1,1,1,1,2},{0,1,4,2,3,1,2}};
static const int symbols[2][16]={{5,4,3,6,2,7,1,0,8,9,11,10,12},{5,4,6,3,7,2,8,1,9,0,10,11,12}};
struct BoundedBits{
 const std::vector<uint8_t>& bytes;uint64_t cursor=0;
 uint32_t take(unsigned n){uint32_t val=0;while(n--){if(cursor>=bytes.size()*8)throw std::runtime_error("entropy exhausted");val=val*2+((bytes[cursor/8]>>(7-cursor%8))&1u);++cursor;}return val;}
};
struct Code{unsigned n,code,symbol;};
std::vector<Code> canonical(int tree){
 std::vector<Code> out;unsigned c=0,k=0;
 for(unsigned l=1;l<=16;++l){for(int i=0;i<counts[tree][l-1];++i){out.push_back({l,c++,unsigned(symbols[tree][k++])});}c*=2;}
 return out;
}
int residual(BoundedBits& r,const std::vector<Code>& table){
 unsigned x=0;
 for(unsigned n=1;n<=16;++n){
  x=x*2+r.take(1);
  for(auto a:table){if(a.n==n&&a.code==x){
   unsigned b=a.symbol;if(!b)return 0;
   unsigned v=r.take(b);
   return (v&(1u<<(b-1)))?int(v):int(v)-int((1u<<b)-1);
  }}
 }
 throw std::runtime_error("bad canonical code");
}
void word(FILE*f,uint16_t x){if(fputc(x&255,f)==EOF||fputc(x>>8,f)==EOF)throw std::runtime_error("write error");}
int main(int argc,char**argv){
 // file entropy_off entropy_len meta_off meta_len w h le_or_be output_prefix
 if(argc!=10)return 2;
 auto num=[&](int i){return std::stoull(argv[i]);};
 std::ifstream in(argv[1],std::ios::binary);
 auto read=[&](uint64_t off,uint64_t len){std::vector<uint8_t> v(len);in.seekg(off);if(!in.read(reinterpret_cast<char*>(v.data()),len))throw std::runtime_error("read bounds");return v;};
 auto src=read(num(2),num(3)),meta=read(num(4),num(5));unsigned w=num(6),h=num(7);bool le=std::string(argv[8])=="le";
 auto u16=[&](size_t o){if(o+2>meta.size())throw std::runtime_error("meta bound");return le?unsigned(meta[o])+256u*meta[o+1]:unsigned(meta[o])*256u+meta[o+1];};
 bool identity=meta[0]==0x46;
 bool regular=meta[0]==0x44&&meta[1]==0x20;
 unsigned n=u16(10);std::vector<uint16_t> curve;
 if(identity){for(unsigned x=0;x<4096;++x)curve.push_back(x);}
 else if(regular){
  if(n<2||4096%(n-1)!=0)throw std::runtime_error("grid invalid");
  unsigned step=4096/(n-1);if(u16(562)!=0)throw std::runtime_error("split unsupported oracle");
  for(unsigned x=0;x<4096;++x){unsigned k=x/step,r=x%step;curve.push_back((u16(12+2*k)*(step-r)+u16(14+2*k)*r)/step);}
 }else if(meta[0]==0x44&&meta[1]==0x10){for(unsigned x=0;x<n;++x)curve.push_back(u16(12+2*x));}
 else throw std::runtime_error("unsupported oracle metadata");
 auto table=canonical(identity?1:0);
 BoundedBits r{src};int init[2][2]={{int(u16(2)),int(u16(4))},{int(u16(6)),int(u16(8))}};
 std::string prefix=argv[9];FILE*codes=fopen((prefix+".codes.u16le").c_str(),"wb"),*direct=fopen((prefix+".direct.u16le").c_str(),"wb"),*dither=fopen((prefix+".dither.u16le").c_str(),"wb");
 if(!codes||!direct||!dither)return 3;
 // Published Rawler dither semantics reproduced independently for analysis:
 // first 24 stream bits initialize state, 16-bit multiplicative recurrence.
 uint32_t state=(unsigned(src[0])<<16)+(unsigned(src[1])<<8)+src[2];
 int mincode=99999,maxcode=-1;unsigned last_rows_nonzero=0;
 try{
  for(unsigned y=0;y<h;++y){
   int prev[2]={0,0};
   for(unsigned x=0;x<w;++x){
    int parity=x%2;int val=residual(r,table)+(x<2?init[y%2][parity]:prev[parity]);
    if(x<2){init[y%2][parity]=val;}
    prev[parity]=val;
    mincode=std::min(mincode,val);maxcode=std::max(maxcode,val);
    if(val<0 || unsigned(val)>=curve.size())throw std::runtime_error("predictor outside direct curve");
    unsigned i=unsigned(val),c=curve[i],lo=curve[i?i-1:0],hi=curve[std::min<size_t>(i+1,curve.size()-1)];
    unsigned span=hi>=lo?hi-lo:0,quarter=(span+2)/4,base=c>=quarter?c-quarter:0;
    unsigned adjusted=base+((span*(state&2047u)+1024u)/4096u);
    state=15700u*(state%65536u)+state/65536u;
    word(codes,i);word(direct,c);word(dither,std::min(adjusted,65535u));
    if(y>=h-2 && c!=0)++last_rows_nonzero;
   }
   if(y==h-3)std::cerr<<"bit_cursor_before_final2="<<r.cursor<<" total="<<src.size()*8<<"\n";
  }
 }catch(const std::exception&e){std::cerr<<e.what()<<" cursor="<<r.cursor<<" total="<<src.size()*8<<" min/max code="<<mincode<<"/"<<maxcode<<"\n";return 4;}
 if(fclose(codes)||fclose(direct)||fclose(dither))return 5;
 std::cout<<"entropy_bits_used="<<r.cursor<<" total="<<src.size()*8<<" min_code="<<mincode<<" max_code="<<maxcode<<" last_two_rows_nonzero="<<last_rows_nonzero<<"\n";
}
