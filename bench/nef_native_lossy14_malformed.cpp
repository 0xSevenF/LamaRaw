// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (c) 2027 Hazhir Ahmadzadeh. See LICENSE.
// In-memory mutations of SHA-verified 12- or 14-bit lossy compressed NEF fixtures.
// Only malformed control fields are changed; original files stay untouched.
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
    const std::vector<uint8_t>& b;bool le;
    uint32_t get(size_t at,unsigned n)const{
        require(n>=1&&n<=4&&at<=b.size()&&n<=b.size()-at,"get bounds");
        uint32_t x=0;for(unsigned i=0;i<n;++i)x=(x<<8)|b[at+(le?n-1-i:i)];return x;
    }
    void put(std::vector<uint8_t>&a,size_t at,uint32_t x,unsigned n)const{
        require(at<=a.size()&&n<=a.size()-at,"put bounds");
        for(unsigned i=0;i<n;++i)a[at+(le?i:n-1-i)]=uint8_t(x>>(8*i));
    }
    size_t entry(size_t ifd,uint16_t tag)const{
        unsigned n=get(ifd,2);require(n<=1024,"entry count");
        for(unsigned i=0;i<n;++i){size_t e=ifd+2+size_t(i)*12;if(get(e,2)==tag)return e;}
        return 0;
    }
    size_t data(size_t e,size_t base=0)const{
        require(e!=0,"entry missing");
        auto type=get(e+2,2),n=get(e+4,4);
        size_t unit=type==3?2:type==4?4:type==5?8:1;
        return uint64_t(unit)*n<=4?e+8:base+get(e+8,4);
    }
};
int main(int argc,char**argv){
    if(argc<4||argc>8){std::fprintf(stderr,"usage: %s <input> <width> <height> [12|14 [split_row [structural|modern|modern-generic|coded10|settings10 [observe]]]]\n",argv[0]);return 2;}
    const unsigned bits=argc>=5?std::stoul(argv[4]):14;require(bits==12||bits==14,"coded bits");
    const unsigned split=argc>=6?std::stoul(argv[5]):0;
    const bool structural=argc>=7 && std::string(argv[6])=="structural";
    const bool generic_modern=argc>=7 && std::string(argv[6])=="modern-generic";
    const bool settings10=argc>=7 && std::string(argv[6])=="settings10";
    const bool coded10=(argc>=7 && std::string(argv[6])=="coded10")||settings10;
    const bool modern=(argc>=7 && std::string(argv[6])=="modern")||generic_modern||coded10;
    const bool observe=argc==8 && std::string(argv[7])=="observe";
    require((argc<7||structural||modern)&&(argc<8||(structural&&observe)),"mutation scope");
    auto input=read(argv[1]);uint32_t w=std::stoul(argv[2]),h=std::stoul(argv[3]);size_t n=size_t(w)*h;
    View t{input,input[0]=='I'};size_t root=t.get(4,4);
    auto ex=t.entry(root,34665);auto exif=t.get(t.data(ex),4);
    auto ne=t.entry(exif,37500);size_t note=t.data(ne);
    bool legacy=input[note]!='N'; size_t base=legacy?0:note+10;
    View mn{input,legacy?t.le:input[base]=='I'};size_t first=legacy?note:base+mn.get(base+4,4);
    auto ce=mn.entry(first,legacy?0x8c:0x96),fe=mn.entry(first,settings10?0x51:0x93);
    require(ce&&fe,"selected mode tags");
    if(settings10)require(mn.get(fe+2,2)==7&&mn.get(fe+4,4)==24&&!mn.entry(first,0x93),"unique settings declaration");
    const size_t extra=legacy?2110:0;
    size_t curve=mn.data(ce,base),flag_block=mn.data(fe,base),flag=flag_block+(settings10?10:0);
    auto si=t.entry(root,330);auto count=t.get(si+4,4);auto sub=t.data(si);size_t raw=0;
    for(unsigned i=0;i<count;++i){size_t p=t.get(sub+4*i,4);auto co=t.entry(p,259);if(co&&t.get(t.data(co),2)==34713){raw=p;break;}if(co&&t.get(co+2,2)==4&&t.get(t.data(co),4)==34713){raw=p;break;}}
    require(raw!=0,"raw IFD");
    auto ce_raw=t.entry(raw,279);require(t.get(ce_raw+4,4)==1,"single compressed strip");
    size_t count_raw=t.data(ce_raw);
    require(curve+12<input.size()&&flag+2<input.size(),"native block ranges");
    uint8_t version0=input[curve],version1=input[curve+1];
    require(!legacy && version0==0x44 && version1==(coded10?0x40:0x20) && mn.get(curve+10,2)==257 && mn.get(curve+562,2)==split && split<h,"lossy interpolated actual profile");
    auto we=t.entry(raw,256),be=t.entry(raw,258);
    require(we&&be&&t.get(be+2,2)==3&&t.get(t.data(be),2)==bits,"actual width and bit field");
    unsigned width_type=t.get(we+2,2);
    require(width_type==3||width_type==4,"width field");
    struct Mutation{const char*label;size_t at;uint32_t value;unsigned n;bool little,require_untouched;};
    std::vector<Mutation> tests{
        {"MakerNote-version",legacy?note:note+7,255,1,t.le,true},
        {"raw-width",t.data(we),w+1,width_type==3?2u:4u,t.le,true},
        {"model",t.data(t.entry(root,272)),88,1,t.le,true},
        {"compression-flag",flag,7,2,mn.le,true},
        {"curve-version",curve+1,255,1,mn.le,true},
        {coded10?"alternate-unverified-curve-minor":"alternate-generic-coded12-version",curve+1,coded10?0x50u:0x40u,1,mn.le,true},
        {"alternate-generic-identity-family",curve,mn.le?0x0046u:0x4600u,2,mn.le,true},
        {"missing-native-flag",fe,0x7ffe,2,mn.le,true},
        {"native-flag-type",fe+2,4,2,mn.le,true},
        {"native-curve-type",ce+2,1,2,mn.le,true},
        {"MakerNote-type",ne+2,1,2,t.le,true},
        {"curve-count",curve+10+extra,1,2,mn.le,true},
        {"predictor-range",curve+2+extra,65535,2,mn.le,true},
        {"curve-offset",ce+8,0xffffffffu,4,mn.le,true},
        {"curve-length",ce+4,11,4,mn.le,true},
        {"curve-overlaps-IFD",ce+8,uint32_t(first-base),4,mn.le,true},
        {"curve-outside-note",ce+8,uint32_t(note+t.get(ne+4,4)-base),4,mn.le,true},
        {"entropy-short",count_raw,t.get(count_raw,4)/2,4,t.le,false},
    };
    if(version0==0x44)tests.push_back({"curve-monotonic",curve+12+extra+20*2,0,2,mn.le,true});
    if(version0==0x44&&(version1==0x20||coded10)){
        if(split==0&&!structural)tests.push_back({"unexpected-split",curve+562,1,2,mn.le,true});
        else if(structural)tests.push_back({"split-beyond-height",curve+562,h+1,2,mn.le,true});
        else {
            tests.push_back({"split-at-height",curve+562,h,2,mn.le,true});
            tests.push_back({"split-beyond-height",curve+562,h+1,2,mn.le,true});
            tests.push_back({"split-maximum",curve+562,65535,2,mn.le,true});
        }
    }
    // Generic entropy parsing accepts different valid model labels and table
    // declarations; the structural scope tests only demonstrably malformed
    // bounds, data and ambiguous records, not valid alternate identities.
    if(structural)tests.erase(std::remove_if(tests.begin(),tests.end(),[](const Mutation&m){
        const std::string s=m.label;return s=="raw-width"||s=="model"||s=="compression-flag"||
          s=="alternate-generic-identity-family"||s=="missing-native-flag"||s=="native-flag-type"||
          s=="native-curve-type"||s=="MakerNote-type";
    }),tests.end());
    if(modern){
        tests.erase(std::remove_if(tests.begin(),tests.end(),[](const Mutation&m){return std::string(m.label)=="model";}),tests.end());
        auto re=t.entry(raw,278);require(re!=0,"recorded strip rows");
        const auto rt=t.get(re+2,2);require(rt==3||rt==4,"strip rows field");
        if(t.le&&!generic_modern)tests.push_back({"alternate-original-note",note+7,16,1,t.le,true});
        else tests.push_back({"alternate-unverified-legacy-note",note+7,0,1,t.le,true});
        tests.push_back({"inconsistent-strip-rows",t.data(re),1,rt==3?2u:4u,t.le,true});
        if(settings10){
            require(flag_block+24<=input.size()&&mn.get(flag,2)==4&&mn.get(flag_block+16,2)==12,"settings mode contents");
            tests.push_back({"settings-version",flag_block,255,1,mn.le,true});
            tests.push_back({"settings-nominal-bits",flag_block+16,14,2,mn.le,true});
            tests.push_back({"settings-length",fe+4,23,4,mn.le,true});
            tests.push_back({"settings-offset",fe+8,0xffffffffu,4,mn.le,true});
            tests.push_back({"settings-overlaps-IFD",fe+8,uint32_t(first-base),4,mn.le,true});
            tests.push_back({"settings-overlaps-curve",fe+8,uint32_t(curve-base),4,mn.le,true});
        }
        if(coded10){
            tests.push_back({"coded-domain-boundary",curve+2,1024,2,mn.le,true});
            tests.push_back({"nominal-bit-depth",t.data(be),14,2,t.le,true});
        }
    }
    auto ctx=lamaraw_context_create(8,256ull*1024*1024,0,0,0,0);require(ctx!=0,"ctx");
    for(auto m:tests){
        auto bad=input;View v{input,m.little};v.put(bad,m.at,m.value,m.n);
        std::vector<uint16_t> out(n+8,0xcafe);auto*p=out.data()+4;
        auto rc=lamaraw_decode_memory_u16_v1(ctx,bad.data(),bad.size(),p,n);
        require(rc!=0&&rc!=LAMARAW_ERR_TRAP&&lamaraw_last_error_code(ctx)!=LAMARAW_ERR_TRAP,m.label);
        for(unsigned k=0;k<4;++k)require(out[k]==0xcafe&&out[n+4+k]==0xcafe,"outer canary");
        if(m.require_untouched)require(std::all_of(out.begin()+4,out.end()-4,[](auto x){return x==0xcafe;}),"metadata mutation wrote output");
        printf("%s rc=%d guard=exact output=%s\n",m.label,rc,m.require_untouched?"untouched":"discard-on-error");
    }
    for(auto selected:{ce,fe}){
        size_t slot=0;size_t table_end=first+2+size_t(mn.get(first,2))*12;
        for(size_t e=selected+12;e<table_end;e+=12){
            const auto tag=mn.get(e,2);
            if(tag!=0x8c&&tag!=0x96&&tag!=0x93&&(!settings10||tag!=0x51)){slot=e;break;}
        }
        auto bad=input;
        if(slot==0){
            for(size_t e=first+2;e<selected;e+=12){
                const auto tag=mn.get(e,2);
                if(tag!=0x8c&&tag!=0x96&&tag!=0x93&&(!settings10||tag!=0x51)){slot=e;break;}
            }
            require(slot!=0,"duplicate-test earlier slot");
            std::copy_n(input.begin()+selected,12,bad.begin()+slot);
            slot=selected;
        }else std::copy_n(input.begin()+selected,12,bad.begin()+slot);
        if(selected==ce)mn.put(bad,slot+8,0xffffffffu,4);
        else mn.put(bad,slot+8,7,2);
        std::vector<uint16_t> out(n+8,0xcafe);
        auto rc=lamaraw_decode_memory_u16_v1(ctx,bad.data(),bad.size(),out.data()+4,n);
        if(observe&&rc==0){
            for(unsigned k=0;k<4;++k)require(out[k]==0xcafe&&out[n+4+k]==0xcafe,"outer canary");
            printf("duplicate-valid-first-%s rc=0 ACCEPTED (baseline defect)\n",selected==ce?"curve":"flag");
            continue;
        }
        require(rc!=0&&rc!=LAMARAW_ERR_TRAP&&lamaraw_last_error_code(ctx)!=LAMARAW_ERR_TRAP,"duplicate conflicting selected tag");
        require(std::all_of(out.begin(),out.end(),[](auto x){return x==0xcafe;}),"duplicate selected tag wrote output");
        printf("duplicate-valid-first-%s rc=%d guard=exact output=untouched\n",selected==ce?"curve":"flag",rc);
    }
    if(settings10){
        auto bad=input;size_t end=first+2+size_t(mn.get(first,2))*12;size_t slot=0;
        for(size_t e=first+2;e<end;e+=12){auto tag=mn.get(e,2);if(tag!=0x51&&tag!=0x96&&tag!=0x93){slot=e;break;}}
        require(slot!=0,"settings conflict slot");
        mn.put(bad,slot,0x93,2);mn.put(bad,slot+2,3,2);mn.put(bad,slot+4,1,4);mn.put(bad,slot+8,4,2);
        std::vector<uint16_t> out(n+8,0xcafe);auto rc=lamaraw_decode_memory_u16_v1(ctx,bad.data(),bad.size(),out.data()+4,n);
        require(rc!=0&&rc!=LAMARAW_ERR_TRAP&&std::all_of(out.begin(),out.end(),[](auto x){return x==0xcafe;}),"conflicting settings and SHORT flag");
        printf("settings-conflicting-short-flag rc=%d guard=exact output=untouched\n",rc);
    }
    // BE 4992x3292 is independently observed with both MakerNote 2/16
    // and 2/17. Changing only that compatible declaration is valid.
    if(modern&&!t.le&&w==4992&&h==3292){
        require(input[note+7]==16||input[note+7]==17,"compatible observed note version");
        auto alt=input;alt[note+7]=input[note+7]==16?17:16;
        std::vector<uint16_t> original(n+8,0xcafe),alternate(n+8,0xcafe);
        require(lamaraw_decode_memory_u16_v1(ctx,input.data(),input.size(),original.data()+4,n)==0,"original decode");
        require(lamaraw_decode_memory_u16_v1(ctx,alt.data(),alt.size(),alternate.data()+4,n)==0,"compatible alternate note decode");
        require(original==alternate,"compatible note switch pixel/guard mismatch");
        for(unsigned k=0;k<4;++k)require(original[k]==0xcafe&&original[n+4+k]==0xcafe,"outer canary");
        std::puts("compatible-BE-note-switch exact full native bytes and guards");
    }
    require(lamaraw_context_destroy(ctx)==0,"close");
    ctx=lamaraw_context_create(1,1024,0,0,0,0);require(ctx!=0,"finite ctx");
    std::vector<uint16_t> out(n+8,0xcafe);
    auto rc=lamaraw_decode_memory_u16_v1(ctx,input.data(),input.size(),out.data()+4,n);
    require(rc==LAMARAW_ERR_LIMIT&&std::all_of(out.begin(),out.end(),[](auto x){return x==0xcafe;}),"finite limit");
    require(lamaraw_context_destroy(ctx)==0,"finite close");printf("finite-underbudget rc=%d guard=exact output=untouched\n",rc);
}
