// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (c) 2027 Hazhir Ahmadzadeh. See LICENSE.
// Compare full and region public paths to independent stored RGB code dump.
// Inputs/dumps must be outside Git and SHA-pinned before invoking.
#include "lamaraw.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
static void req(bool b,const char*s){if(!b)throw std::runtime_error(s);}
static std::vector<uint8_t> read(const char*p){std::ifstream f(p,std::ios::binary|std::ios::ate);req(bool(f),"open");auto n=f.tellg();req(n>0,"size");f.seekg(0);std::vector<uint8_t> v(static_cast<size_t>(n));req(bool(f.read(reinterpret_cast<char*>(v.data()),n)),"read");return v;}
static bool all(const std::vector<uint16_t>&a){return std::all_of(a.begin(),a.end(),[](auto v){return v==0xcafe;});}
static uint32_t get(const std::vector<uint8_t>&d,size_t o,unsigned n){req(n>=1&&n<=4&&o<=d.size()&&n<=d.size()-o,"tag range");uint32_t x=0;for(unsigned i=0;i<n;i++)x|=uint32_t(d[o+i])<<(8*i);return x;}
static void put(std::vector<uint8_t>&d,size_t o,unsigned n,uint32_t v){req(n>=1&&n<=4&&o<=d.size()&&n<=d.size()-o,"mut range");for(unsigned i=0;i<n;i++)d[o+i]=uint8_t(v>>(8*i));}
static size_t tag(const std::vector<uint8_t>&d,size_t dir,uint16_t key){auto n=get(d,dir,2);req(n<=128,"IFD count");size_t result=0;for(unsigned j=0;j<n;j++){auto at=dir+2+12*j;if(get(d,at,2)==key){req(!result,"duplicate original tag");result=at;}}req(result!=0,"required tag");return result;}
int main(int argc,char**argv){try{
 req(argc==6,"usage <input> <stored-u16le> <width> <height> <bits>");const auto in=read(argv[1]);const auto bytes=read(argv[2]);unsigned w=std::stoul(argv[3]),h=std::stoul(argv[4]),bits=std::stoul(argv[5]);req((w==869&&h==593&&bits==8)||(w==818&&h==546&&bits==16),"known profile");size_t n=size_t(w)*h*3;req(bytes.size()==2*n,"stored shape");std::vector<uint16_t> ref(n);for(size_t j=0;j<n;j++)ref[j]=uint16_t(bytes[2*j])|uint16_t(bytes[2*j+1])<<8;
 auto dir=get(in,4,4),sub=get(in,tag(in,dir,330)+8,4);auto strip=get(in,tag(in,sub,273)+8,4);
 struct Mut{const char*name;size_t off;unsigned count;uint32_t value;};
 std::vector<Mut> changes{
  {"duplicate width as subfile",tag(in,sub,256),2,254}, {"false cpp4",tag(in,sub,277)+8,2,4},
  {"wrong compression",tag(in,sub,259)+8,2,7}, {"CFA claim",tag(in,sub,262)+8,2,32803},
  {"separate planes",tag(in,sub,284)+8,2,2}, {"strip rows",tag(in,sub,278)+8,4,h-1},
  {"short count",tag(in,sub,279)+8,4,get(in,tag(in,sub,279)+8,4)-1}, {"outside strip",tag(in,sub,273)+8,4,0xffffffff},
  {"ICC overlaps raw",tag(in,dir,34675)+8,4,strip}, {"wrong width",tag(in,sub,256)+8,4,w-1},
  {"duplicate root model",tag(in,dir,271),2,272}, {"BPS points into directory",tag(in,sub,258)+8,4,sub},
  {"preview overlaps raw",tag(in,dir,273)+8,4,strip}, {"Exif points into raw",tag(in,dir,34665)+8,4,strip},
  {"mixed coded precision",get(in,tag(in,sub,258)+8,4)+2,2,bits==8?16u:8u},
 };
 for(uint64_t lim:{uint64_t(0),uint64_t(256)*1024*1024}){
  auto c=lamaraw_context_create(8,lim,0,0,0,0);req(c!=0,"context");uint32_t identifiable=0,decodable=0;req(lamaraw_probe_memory(in.data(),in.size(),&identifiable,&decodable)==0&&identifiable==1&&decodable==1&&!blood_last_trap_code(),"positive probe");std::printf("probe budget=%llu identifiable=1 decodable=1\n",(unsigned long long)lim);auto f=lamaraw_open_memory(c,in.data(),in.size());req(f!=0,"open");
  req(lamaraw_file_width(f)==w&&lamaraw_file_height(f)==h&&lamaraw_file_cpp(f)==3&&lamaraw_file_bits(f)==bits,"file shape");req(lamaraw_file_white(f)==(bits==8?255u:65535u),"nominal code ceiling");
  uint32_t rows=99,cols=99;uint8_t cfa[4]={0xaa,0xaa,0xaa,0xaa},wb[16],matrix[36];std::fill(std::begin(wb),std::end(wb),0xaa);std::fill(std::begin(matrix),std::end(matrix),0xaa);
  req(lamaraw_file_cfa(f,&rows,&cols,cfa,4)==0&&rows==0&&cols==0&&std::all_of(std::begin(cfa),std::end(cfa),[](auto v){return v==0xaa;}),"no CFA");
  req(lamaraw_file_camera_wb_v1(f,wb,sizeof wb)==0&&std::all_of(std::begin(wb),std::end(wb),[](auto v){return v==0xaa;}),"no camera WB");
  req(lamaraw_file_matrix(f,matrix,sizeof matrix)==0&&std::all_of(std::begin(matrix),std::end(matrix),[](auto v){return v==0xaa;}),"no camera matrix");
  uint32_t shape[5]={0,0,0,0,0xcafecafe};req(lamaraw_memory_info_v1(c,in.data(),in.size(),shape,5)==0&&shape[0]==w&&shape[1]==h&&shape[2]==3&&shape[3]==bits&&shape[4]==0xcafecafe,"borrowed shape");
  auto full=[&](const char*name,bool typed,auto fn){std::vector<uint16_t> a(n+8,0xcafe);auto*p=a.data()+4;req(fn(p)==0,name);if(typed)req(std::equal(ref.begin(),ref.end(),p),"typed RGB differs");else req(std::equal(bytes.begin(),bytes.end(),reinterpret_cast<uint8_t*>(p)),"byte RGB differs");for(size_t j=0;j<4;j++)req(a[j]==0xcafe&&a[n+4+j]==0xcafe,"full canary");std::printf("%s budget=%llu exact\n",name,(unsigned long long)lim);};
  full("byte",false,[&](auto*p){return lamaraw_decode(f,0,0,0,0,reinterpret_cast<uint8_t*>(p),n*2);});
  full("byte strided",false,[&](auto*p){return lamaraw_decode_strided(f,0,0,0,0,w*3,reinterpret_cast<uint8_t*>(p),n*2);});
  full("typed",true,[&](auto*p){return lamaraw_decode_u16_v1(f,0,0,0,0,0,p,n);});
  full("borrowed typed",true,[&](auto*p){return lamaraw_decode_memory_u16_v1(c,in.data(),in.size(),p,n);});
  const unsigned x=7,y=9,rw=17,rh=11,row=rw*3;
  auto roi=[&](const char*name,bool typed,unsigned stride,auto fn){size_t count=stride*rh;std::vector<uint16_t>a(count+8,0xcafe);auto*p=a.data()+4;req(fn(p)==0,name);for(unsigned yy=0;yy<rh;yy++){size_t src=((yy+y)*w+x)*3;if(typed)req(std::equal(ref.begin()+src,ref.begin()+src+row,p+yy*stride),"typed ROI mismatch");else req(std::equal(bytes.begin()+2*src,bytes.begin()+2*(src+row),reinterpret_cast<uint8_t*>(p+yy*stride)),"byte ROI mismatch");for(unsigned j=row;j<stride;j++)req(p[yy*stride+j]==0xcafe,"ROI pitch guard");}for(size_t j=0;j<4;j++)req(a[j]==0xcafe&&a[count+4+j]==0xcafe,"ROI outer guard");std::printf("%s budget=%llu exact\n",name,(unsigned long long)lim);};
  roi("ROI byte",false,row,[&](auto*p){return lamaraw_decode(f,x,y,rw,rh,reinterpret_cast<uint8_t*>(p),2*row*rh);});
  roi("ROI byte strided",false,row+5,[&](auto*p){return lamaraw_decode_strided(f,x,y,rw,rh,row+5,reinterpret_cast<uint8_t*>(p),2*(row+5)*rh);});
  roi("ROI typed strided",true,row+5,[&](auto*p){return lamaraw_decode_u16_v1(f,x,y,rw,rh,row+5,p,(row+5)*rh);});
  req(lamaraw_file_destroy(f)==0,"close file");
  auto reject=[&](const char*label,const std::vector<uint8_t>&v){uint32_t id=99,dec=99;req(lamaraw_probe_memory(v.data(),v.size(),&id,&dec)==0&&dec==0&&!blood_last_trap_code(),"malformed probe");uint32_t sh[5]={0xcafe,0xcafe,0xcafe,0xcafe,0xcafe};auto rc=lamaraw_memory_info_v1(c,v.data(),v.size(),sh,5);req(rc!=0&&rc!=LAMARAW_ERR_TRAP&&std::all_of(std::begin(sh),std::end(sh),[](auto z){return z==0xcafe;}),label);auto bad=lamaraw_open_memory(c,v.data(),v.size());req(bad==0&&lamaraw_last_error_code(c)!=LAMARAW_ERR_TRAP,"malformed file open");std::vector<uint16_t>a(n+8,0xcafe);rc=lamaraw_decode_memory_u16_v1(c,v.data(),v.size(),a.data()+4,n);req(rc!=0&&rc!=LAMARAW_ERR_TRAP&&all(a),"malformed decode wrote buffer or trapped");std::printf("reject %s budget=%llu untouched\n",label,(unsigned long long)lim);};
  for(auto m:changes){auto bad=in;put(bad,m.off,m.count,m.value);reject(m.name,bad);}auto cut=in;cut.pop_back();reject("last-byte truncated",cut);
  std::vector<uint16_t> guard(n+8,0xcafe);int rc=lamaraw_decode_memory_u16_v1(c,in.data(),in.size(),guard.data()+4,n-1);req(rc!=0&&rc!=LAMARAW_ERR_TRAP&&all(guard),"short borrowed buffer");std::printf("short borrowed budget=%llu untouched\n",(unsigned long long)lim);
  req(lamaraw_context_destroy(c)==0,"context close");
 }
 // Public borrowed limit counts held input + output + 2 MiB scratch.
 {uint64_t exact=in.size()+2*n+2*1024*1024;for(uint64_t lim:{exact-1,exact}){auto c=lamaraw_context_create(8,lim,0,0,0,0);req(c!=0,"finite context");std::vector<uint16_t>a(n+8,0xcafe);auto rc=lamaraw_decode_memory_u16_v1(c,in.data(),in.size(),a.data()+4,n);if(lim==exact-1){req(rc==LAMARAW_ERR_LIMIT&&all(a),"one-below finite limit");std::printf("one-below finite=%llu untouched\n",(unsigned long long)lim);}else{req(rc==0&&std::equal(ref.begin(),ref.end(),a.begin()+4),"exact finite limit");std::printf("exact finite=%llu exact\n",(unsigned long long)lim);}req(lamaraw_context_destroy(c)==0,"finite close");}}
 return 0;
 }catch(const std::exception&e){std::fprintf(stderr,"scan proof: %s\n",e.what());return 1;}}
