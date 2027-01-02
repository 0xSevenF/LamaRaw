// SPDX-License-Identifier: LGPL-2.1-or-later
// Independent direct CTMD color data proof; no private fields or output images.
#include "proof_input.h"
#include "proof_sha256.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
using proof::View;
static void check(bool b,const char* s){if(!b)throw std::runtime_error(s);}
struct Box{uint32_t tag;size_t start,end;};
static constexpr uint32_t tag(const char* s){return uint32_t(uint8_t(s[0]))<<24|uint32_t(uint8_t(s[1]))<<16|uint32_t(uint8_t(s[2]))<<8|uint8_t(s[3]);}
static std::vector<Box> boxes(View v,size_t start,size_t end){
    check(start<=end&&end<=v.n,"box extent");std::vector<Box> out;
    while(start<end){
        check(end-start>=8,"box header");auto n=v.get(start,4);auto t=uint32_t(v.get(start+4,4));size_t h=8;
        if(n==1){check(end-start>=16,"large box header");n=v.get(start+8,8);h=16;}
        if(!n)n=end-start;
        if(t==tag("uuid"))h+=16;
        check(n>=h&&n<=end-start,"box range");out.push_back({t,start+h,start+size_t(n)});start+=size_t(n);
    }
    return out;
}
static Box one(const std::vector<Box>& b,const char* name){
    Box out{};size_t n=0;for(auto x:b)if(x.tag==tag(name)){out=x;++n;}check(n==1,"unique box required");return out;
}
static Box child(View v,Box b,const char* name){return one(boxes(v,b.start,b.end),name);}
static uint64_t le(View v,size_t at,unsigned len){return v.get(at,len,true);}
static std::vector<uint16_t> color(View v){
    std::vector<uint16_t> out;size_t found=0;
    for(size_t p=0;p<v.n;){
        check(v.n-p>=6,"CTMD entry header");auto n=le(v,p,4),kind=le(v,p+4,2);
        check(n>=6&&n<=v.n-p,"CTMD entry extent");auto end=p+size_t(n);
        if((kind==7||kind==8)&&n>=12){
            for(size_t i=p+12;i<end;){
                check(end-i>=8,"CTMD item header");auto nn=le(v,i,4),type=le(v,i+4,4);
                check(nn>=8&&nn<=end-i,"CTMD item extent");
                if(type==0x927c&&nn>16){
                    auto w=v.sub(i+8,size_t(nn)-8);auto order=w.get(0,2);
                    check(order==0x4949||order==0x4d4d,"MakerNote byte order");bool little=order==0x4949;
                    check(w.get(2,2,little)==42,"classic MakerNote TIFF");
                    auto at=w.get(4,4,little),count=w.get(size_t(at),2,little);
                    check(count<=4096,"MakerNote directory count");w.range(size_t(at)+2,size_t(count)*12);
                    for(size_t k=0;k<count;++k){
                        auto q=size_t(at)+2+k*12;
                        if(w.get(q,2,little)==0x4001){
                            check(w.get(q+2,2,little)==3,"ColorData type");
                            auto ct=w.get(q+4,4,little),data=w.get(q+8,4,little);
                            check(ct>0&&ct<=10000,"ColorData count");w.range(size_t(data),size_t(ct)*2);
                            check(++found==1,"ambiguous ColorData");out.resize(size_t(ct));
                            for(size_t j=0;j<ct;++j)out[j]=uint16_t(w.get(size_t(data)+2*j,2,little));
                        }
                    }
                }
                i+=size_t(nn);
            }
        }
        p=end;
    }
    check(found==1,"missing ColorData");return out;
}
struct Pin{uint64_t bytes;size_t frames,ctmd;};
static const std::map<std::string,Pin> pins{
 {"4c9a891177eca0ef24e5df1e2e6ef9c3d386ce76deac9c6c355e494599e2012d",{161309192,11,120466}},
 {"6478f75c206e4e731ad3ace58d07f1f84bb57b42f82ae20af039bbfe96d4a0ee",{196768520,26,117082}},
 {"ad3c93b86aebf13f7debc41dfa73e9c7578a1830d3a23dcb2852ed09db11fbe4",{1158930168,66,117082}}
};
static std::string quad(const std::vector<uint16_t>& v,size_t start){return std::to_string(v[start])+"/"+std::to_string(v[start+1])+"/"+std::to_string(v[start+2])+"/"+std::to_string(v[start+3]);}
int main(int argc,char** argv){
 try{
    check(argc==2,"usage: canon-cr3-burst-ctmd-probe SHA-pinned-input or --selftest");proof::sha_selftest();
    if(std::string(argv[1])=="--selftest"){
        std::vector<uint8_t> v(12+8+26+3778*2);
        auto put=[&](size_t at,uint32_t x,unsigned n){for(unsigned j=0;j<n;++j)v.at(at+j)=uint8_t(x>>(8*j));};
        put(0,uint32_t(v.size()),4);put(4,7,2);put(12,uint32_t(v.size()-12),4);put(16,0x927c,4);
        put(20,0x4949,2);put(22,42,2);put(24,8,4);put(28,1,2);put(30,0x4001,2);put(32,3,2);put(34,3778,4);put(38,26,4);
        put(46,48,2);put(46+2*0x69,2005,2);put(46+2*0x16b,2048,2);put(46+2*0x280,12735,2);
        auto decoded=color({v.data(),v.size()});check(decoded.size()==3778&&decoded[0]==48&&decoded[0x69]==2005&&decoded[0x16b]==2048&&decoded[0x280]==12735,"synthetic CTMD fields");
        put(38,0xffffffffu,4);bool rejected=false;try{(void)color({v.data(),v.size()});}catch(const std::runtime_error&){rejected=true;}
        check(rejected,"synthetic CTMD bounds");std::puts("CTMD proof selftest: exact synthetic fields, out-of-range record rejected; SHA known answers passed");return 0;
    }
    proof::MappedInput input(argv[1]);auto d=input.view();auto sha=proof::sha256(d.p,d.n);
    auto it=pins.find(sha);check(it!=pins.end()&&d.n==it->second.bytes,"input pin");auto pin=it->second;
    auto top=boxes(d,0,d.n);auto moov=one(top,"moov");std::vector<std::pair<size_t,size_t>> ctmd;
    for(auto t:boxes(d,moov.start,moov.end)){
        if(t.tag!=tag("trak"))continue;
        auto stbl=child(d,child(d,child(d,t,"mdia"),"minf"),"stbl");auto b=boxes(d,stbl.start,stbl.end);
        auto sd=one(b,"stsd");check(sd.end-sd.start>=8,"sample entry header");
        auto entries=boxes(d,sd.start+8,sd.end);
        check(d.get(sd.start+4,4)==1&&entries.size()==1,"single sample entry");
        if(entries[0].tag!=tag("CTMD"))continue;
        auto sz=one(b,"stsz"),sc=one(b,"stsc");
        bool wide=std::any_of(b.begin(),b.end(),[](auto x){return x.tag==tag("co64");});
        auto off=one(b,wide?"co64":"stco");size_t w=wide?8:4;
        check(sc.end-sc.start>=20&&sz.end-sz.start>=12&&off.end-off.start>=8,"table headers");
        check(d.get(sc.start+4,4)==1&&d.get(sc.start+8,4)==1&&d.get(sc.start+12,4)==1&&d.get(sc.start+16,4)==1,"one sample per chunk");
        auto n=d.get(sz.start+8,4),size=d.get(sz.start+4,4);
        check(n==pin.frames&&size==pin.ctmd&&n==d.get(off.start+4,4)&&off.end-off.start==8+w*n,"CTMD table geometry");
        for(size_t i=0;i<n;++i){
            auto pos=d.get(off.start+8+w*i,unsigned(w));check(pos<=d.n&&size<=d.n-pos,"CTMD physical range");
            check(std::any_of(top.begin(),top.end(),[&](auto x){return x.tag==tag("mdat")&&x.start<=pos&&pos+size<=x.end;}),"CTMD mdat range");
            if(!ctmd.empty())check(ctmd.back().first+ctmd.back().second<=pos,"disjoint CTMDs");
            ctmd.emplace_back(size_t(pos),size_t(size));
        }
    }
    check(ctmd.size()==pin.frames,"CTMD frame count");
    std::puts("frame\tctmd_offset\tctmd_size\tcolordata_count\tcolordata_version\tnative_wb_rg_gb\tprimary_black_rg_gb\tfallback_black_rg_gb\tnormal_white\tspecular_white");
    for(size_t i=0;i<ctmd.size();++i){
        auto [p,n]=ctmd[i];auto v=color(d.sub(p,n));check(v.size()==3778&&v[0]==48,"explicit version/count");
        std::printf("%zu\t%zu\t%zu\t%zu\t%u\t%s\t%s\t%s\t%u\t%u\n",i,p,n,v.size(),v[0],quad(v,0x69).c_str(),quad(v,0x27c).c_str(),quad(v,0x16b).c_str(),v[0x280],v[0x281]);
    }
    return 0;
 }catch(const std::exception& e){std::fprintf(stderr,"CTMD proof failed: %s\n",e.what());return 2;}
}
