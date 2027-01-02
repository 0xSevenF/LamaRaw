// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (c) 2027 Hazhir Ahmadzadeh. See LICENSE.
// Independent strict classic-TIFF scan data-plane extractor and public LibRaw API comparator.
// This proof is deliberately limited to the two observed Nikon RGB scanner structures.
#include <cstdint>
#include <cinttypes>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include <array>
#include <algorithm>
using U=uint64_t;
void insist(bool x,const char*s){if(!x)throw std::runtime_error(s);}
struct Tiff {
 std::vector<uint8_t> v;
 bool le;
 U get(U off,U count) const {insist(count<=4&&off<=v.size()&&count<=v.size()-off,"range");U a=0;for(U i=0;i<count;i++) a=(a<<8)|v[off+(le?count-1-i:i)];return a;}
 struct Entry{U type,count,slot;};
 using IFD=std::map<U,Entry>;
 const Entry &one(const IFD&i,U tag)const{auto p=i.find(tag);insist(p!=i.end(),"mandatory tag");return p->second;}
 U offset(const Entry&e)const{U widths[]={0,1,1,2,4,8,1,1,2,4,4,4,8};insist(e.type>0&&e.type<13,"type");auto width=widths[e.type];insist(e.count<=v.size()/width,"count");U bytes=e.count*width, o=bytes<=4?e.slot:get(e.slot,4);insist(o<=v.size()&&bytes<=v.size()-o,"entry range");return o;}
 std::vector<U> vals(const IFD&i,U tag)const{const auto&e=one(i,tag);insist(e.type==3||e.type==4,"numeric type");insist(e.count>0&&e.count<=4096,"numeric count");U o=offset(e),w=e.type==3?2:4;std::vector<U> a;for(U j=0;j<e.count;j++)a.push_back(get(o+j*w,w));return a;}
 U scalar(const IFD&i,U tag)const{auto a=vals(i,tag);insist(a.size()==1,"scalar count");return a[0];}
 std::string ascii(const IFD&i,U tag)const{const auto&e=one(i,tag);insist(e.type==2&&e.count>0&&e.count<256,"ascii");U o=offset(e);insist(v[o+e.count-1]==0,"missing terminator");return std::string(reinterpret_cast<const char*>(v.data()+o),e.count-1);}
 IFD ifd(U off)const{U n=get(off,2);insist(n>0&&n<=4096&&off<=v.size()&&2+n*12+4<=v.size()-off,"IFD bounds");IFD map;for(U j=0;j<n;j++){U p=off+2+j*12;auto tag=get(p,2);insist(map.emplace(tag,Entry{get(p+2,2),get(p+4,4),p+8}).second,"duplicate tag");}return map;}
 explicit Tiff(const char*p){std::ifstream f(p,std::ios::binary);insist(bool(f),"open");v.assign(std::istreambuf_iterator<char>(f),{});insist(v.size()>=8,"header");insist((v[0]=='I'&&v[1]=='I')||(v[0]=='M'&&v[1]=='M'),"byte order");le=v[0]=='I';insist(get(2,2)==42,"classic TIFF");}
};
U fnv=14695981039346656037ull;
void feed(U&h,uint16_t z){for(unsigned n=0;n<2;n++){h=(h^(z&255))*1099511628211ull;z>>=8;}}
void dump(const char*p,const std::vector<uint16_t>&v){std::ofstream f(p,std::ios::binary);insist(bool(f),"output");for(auto z:v){f.put(char(z&255));f.put(char(z>>8));}insist(bool(f),"output write");}
int main(int argc,char **argv){try{insist(argc==3,"usage input scratch-output");Tiff t(argv[1]);auto root=t.ifd(t.get(4,4));auto make=t.ascii(root,271),model=t.ascii(root,272);insist(make=="Nikon"&&(model=="Nikon COOLSCAN IV ED"||model=="Nikon COOLSCAN V ED"),"model");auto subs=t.vals(root,330);auto&icc=t.one(root,34675);U icco=t.offset(icc);insist(icc.type==7||icc.type==1,"ICC type");std::cout<<"model="<<model<<" endian="<<(t.le?"LE":"BE")<<" ICC_bytes="<<icc.count<<" ICC_off="<<icco<<"\n";
 std::vector<Tiff::IFD> raw;for(auto o:subs){auto a=t.ifd(o); if(a.count(254)&&t.scalar(a,254)==0)raw.push_back(std::move(a));}insist(raw.size()==1,"exactly one full resolution SubIFD");auto&r=raw[0];U w=t.scalar(r,256),h=t.scalar(r,257),cpp=t.scalar(r,277),bits=t.vals(r,258).at(0);auto bps=t.vals(r,258);insist(w&&h&&w<=10000&&h<=10000&&cpp==3&&bps==std::vector<U>(3,bits)&&(bits==8||bits==16),"RGB shape/precision");insist(t.scalar(r,262)==2&&t.scalar(r,259)==1&&t.scalar(r,284)==1,"RGB chunky uncompressed");U rows=t.scalar(r,278);insist(rows&&rows<=h,"strip rows");auto offsets=t.vals(r,273),counts=t.vals(r,279);insist(offsets.size()==counts.size()&&offsets.size()==(h+rows-1)/rows,"strip count");std::vector<std::pair<U,U>> intervals;for(size_t i=0;i<offsets.size();i++){U start=i*rows, nr=std::min(rows,h-start),n=nr*w*cpp*(bits/8),o=offsets[i];insist(n==counts[i]&&o<=t.v.size()&&n<=t.v.size()-o,"strip payload bounds");intervals.emplace_back(o,o+n);}auto sorted=intervals;std::sort(sorted.begin(),sorted.end());for(size_t i=1;i<sorted.size();i++)insist(sorted[i-1].second<=sorted[i].first,"strip overlap");
 std::vector<uint16_t> native;native.reserve(w*h*cpp);for(auto p:intervals)for(U o=p.first;o<p.second;o+=bits/8)native.push_back(t.get(o,bits/8));insist(native.size()==w*h*cpp,"native count");auto h3=fnv;for(auto x:native)feed(h3,x);std::printf("stored=%" PRIu64 "x%" PRIu64 " cpp=%" PRIu64 " bits=%" PRIu64 " strips=%zu row=%" PRIu64 " o0=%" PRIu64 " len0=%" PRIu64 " FNV=%016" PRIx64 " min=%u max=%u\n",w,h,cpp,bits,intervals.size(),rows,offsets[0],counts[0],h3,unsigned(*std::min_element(native.begin(),native.end())),unsigned(*std::max_element(native.begin(),native.end())));dump(argv[2],native);
 return 0;}catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
