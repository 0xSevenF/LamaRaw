// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (c) 2027 Hazhir Ahmadzadeh. See LICENSE.
// In-memory mutation checks for scoped Nikon flag-six and MSB32 packed modes.
#include "lamaraw.h"
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <vector>
#include <stdexcept>
#include <string>
#include <algorithm>
static void require(bool b,const char* why){if(!b)throw std::runtime_error(why);}
static std::vector<uint8_t> read(const char*path){
    std::ifstream f(path,std::ios::binary|std::ios::ate);require(bool(f),"open");
    auto end=f.tellg();require(end>0,"file size");size_t n=size_t(end);f.seekg(0);
    std::vector<uint8_t> v(n);require(bool(f.read(reinterpret_cast<char*>(v.data()),n)),"read");return v;
}
struct View{
    const std::vector<uint8_t>& b;
    uint32_t get(size_t at,unsigned n)const{
        require(n>=1&&n<=4&&at<=b.size()&&n<=b.size()-at,"get bounds");
        uint32_t x=0;for(unsigned i=0;i<n;++i)x=(x<<8)|b[at+n-1-i];return x;
    }
    void put(std::vector<uint8_t>&a,size_t at,uint32_t x,unsigned n)const{
        require(at<=a.size()&&n<=a.size()-at,"put bounds");
        for(unsigned i=0;i<n;++i)a[at+i]=uint8_t(x>>(8*i));
    }
    size_t entry(size_t ifd,uint16_t tag)const{
        unsigned n=get(ifd,2);require(n<=1024,"entry count");
        for(unsigned i=0;i<n;++i){size_t e=ifd+2+size_t(i)*12;if(get(e,2)==tag)return e;}
        return 0;
    }
    size_t unit(size_t e)const{auto t=get(e+2,2);return t==3?2:t==4?4:t==5?8:1;}
    size_t data(size_t e,size_t base=0)const{
        require(e!=0,"entry missing");
        auto n=get(e+4,4);
        return uint64_t(unit(e))*n<=4?e+8:base+get(e+8,4);
    }
    uint32_t scalar(size_t i,uint16_t tag)const{
        auto e=entry(i,tag);return e&&get(e+4,4)==1?get(data(e),unit(e)):0;
    }
};
int main(int argc,char**argv){
    if(argc!=4){std::fprintf(stderr,"usage: %s <input> <width> <height>\n",argv[0]);return 2;}
    auto input=read(argv[1]);uint32_t w=std::stoul(argv[2]),h=std::stoul(argv[3]);size_t n=size_t(w)*h;
    require(input[0]=='I'&&input[1]=='I',"expected LE container");
    View t{input};size_t root=t.get(4,4),raw=0;auto s=t.entry(root,330);
    std::vector<size_t> dirs{root};
    if(s){for(unsigned j=0;j<t.get(s+4,4);++j)dirs.push_back(t.get(t.data(s)+4*j,4));}
    for(auto i:dirs)if(t.scalar(i,262)==32803&&t.scalar(i,256)==w&&t.scalar(i,257)==h){raw=i;break;}
    require(raw!=0,"raw IFD");
    uint32_t comp=t.scalar(raw,259);
    auto oe=t.entry(raw,273),ce=t.entry(raw,279),re=t.entry(raw,278),we=t.entry(raw,256);
    require(t.get(oe+4,4)==1&&t.get(ce+4,4)==1,"single strip");
    size_t off=t.data(oe),count=t.data(ce);
    struct Mutation{const char*label;size_t at;uint32_t value;unsigned n;};
    std::vector<Mutation> tests{
        {"strip-truncated-byte-count",count,t.get(count,t.unit(ce))-1,unsigned(t.unit(ce))},
        {"strip-outside",off,0xffffffffu,unsigned(t.unit(oe))},
        {"strip-row-count",t.data(re),h-1,unsigned(t.unit(re))},
        {"different-width",t.data(we),w-2,unsigned(t.unit(we))},
        {"strip-count-table",ce+4,2,4},
    };
    if(comp==34713){
        auto exif=t.scalar(root,34665);auto note=t.data(t.entry(exif,37500));size_t base=note+10;
        require(input[base]=='I'&&input[base+1]=='I',"expected LE note");
        auto first=base+t.get(base+4,4);auto flag=t.entry(first,0x93);
        auto flag_at=t.data(flag,base);
        tests.push_back({"native-flag",flag_at,t.get(flag_at,2)==7?6u:7u,2});
        tests.push_back({"note-version",note+7,16,1});
        tests.push_back({"model",t.data(t.entry(root,272)),88,1});
        tests.push_back({"note-overlap",t.data(t.entry(exif,37500)),t.get(off,t.unit(oe)),4});
        // Mutate the actual MakerNote entry offset rather than its data.
        tests.back().at=t.entry(exif,37500)+8;
    }
    auto ctx=lamaraw_context_create(8,256ull*1024*1024,0,0,0,0);require(ctx!=0,"ctx");
    for(auto m:tests){
        auto bad=input;t.put(bad,m.at,m.value,m.n);
        std::vector<uint16_t> out(n+8,0xcafe);
        auto rc=lamaraw_decode_memory_u16_v1(ctx,bad.data(),bad.size(),out.data()+4,n);
        require(rc!=0&&rc!=LAMARAW_ERR_TRAP&&lamaraw_last_error_code(ctx)!=LAMARAW_ERR_TRAP,m.label);
        require(std::all_of(out.begin(),out.end(),[](auto x){return x==0xcafe;}),"metadata wrote output");
        printf("%s rc=%d guard=exact output=untouched\n",m.label,rc);
    }
    require(lamaraw_context_destroy(ctx)==0,"close");
    ctx=lamaraw_context_create(1,1024,0,0,0,0);require(ctx!=0,"finite ctx");
    std::vector<uint16_t> out(n+8,0xcafe);
    auto rc=lamaraw_decode_memory_u16_v1(ctx,input.data(),input.size(),out.data()+4,n);
    require(rc==LAMARAW_ERR_LIMIT&&std::all_of(out.begin(),out.end(),[](auto x){return x==0xcafe;}),"finite limit");
    require(lamaraw_context_destroy(ctx)==0,"finite close");printf("finite-underbudget rc=%d guard=exact output=untouched\n",rc);
}
