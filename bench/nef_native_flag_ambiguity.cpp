// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (c) 2027 Hazhir Ahmadzadeh. See LICENSE.
// Mutates only in-memory SHA-pinned public inputs. Optional observe mode
// records the prior runtime's behavior without claiming it rejects.
#include "lamaraw.h"
#include "proof_input.h"
#include "proof_sha256.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

using Bytes=std::vector<uint8_t>;
static void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
static uint32_t get(proof::View v,size_t at,unsigned n){return uint32_t(v.get(at,n,true));}
static void put(Bytes& a,size_t at,uint32_t x,unsigned n){
    check(n<=4&&at<=a.size()&&n<=a.size()-at,"mutation bounds");
    for(unsigned j=0;j<n;++j)a[at+j]=uint8_t(x>>(8*j));
}
static size_t entry(proof::View v,size_t dir,unsigned tag){
    unsigned n=get(v,dir,2);check(n<=4096,"IFD count");v.range(dir+2,12ull*n+4);
    size_t found=0;for(unsigned j=0;j<n;++j){auto e=dir+2+12ull*j;if(get(v,e,2)==tag){check(!found,"duplicate original tag");found=e;}}
    return found;
}
static size_t data(proof::View v,size_t ent,size_t base=0){
    check(ent!=0,"required original tag");auto type=get(v,ent+2,2),n=get(v,ent+4,4);
    unsigned unit=type==3?2:type==4?4:type==5?8:1;uint64_t bytes=uint64_t(unit)*n;
    size_t at=bytes<=4?ent+8:base+get(v,ent+8,4);check(bytes<=SIZE_MAX,"value size");v.range(at,size_t(bytes));return at;
}
static void set_entry(Bytes& a,size_t at,unsigned tag,unsigned type,uint32_t count,uint32_t value){
    put(a,at,tag,2);put(a,at+2,type,2);put(a,at+4,count,4);put(a,at+8,value,4);
}
static void block(Bytes& a,size_t at,unsigned flag){
    check(at<=a.size()&&24<=a.size()-at,"compression block bounds");
    std::fill_n(a.begin()+at,24,0);std::fill_n(a.begin()+at,8,uint8_t('0'));put(a,at+10,flag,2);
}
int main(int argc,char** argv){
 try{
    proof::sha_selftest();check(argc==5||argc==6,"usage: nef-native-flag-ambiguity input sha256 width height [observe]");
    bool observe=argc==6&&std::string(argv[5])=="observe";check(argc==5||observe,"mode");
    proof::MappedInput source(argv[1]);auto v=source.view();check(proof::sha256(v.p,v.n)==argv[2],"input SHA256");
    uint32_t w=std::stoul(argv[3]),h=std::stoul(argv[4]);check(w&&h&&uint64_t(w)*h<=SIZE_MAX/2-8,"shape bounds");size_t n=size_t(w)*h;
    check(v.n>=8&&v.p[0]=='I'&&v.p[1]=='I',"LE TIFF");
    size_t root=get(v,4,4),exif=get(v,data(v,entry(v,root,34665)),4),me=entry(v,exif,37500);
    size_t note=data(v,me),note_len=get(v,me+4,4);v.range(note,note_len);check(note_len>=18,"note length");
    size_t base=note+10,dir=base+get(v,base+4,4),end=dir+2+12ull*get(v,dir,2)+4;
    check(end<=note+note_len&&v.p[base]=='I'&&v.p[base+1]=='I',"LE MakerNote directory");
    size_t direct=entry(v,dir,0x93),indirect=entry(v,dir,0x51);bool use_block=!direct;
    check(!entry(v,dir,0x96),"original has no curve");
    size_t selected=use_block?indirect:direct;check(selected!=0,"original native flag");
    unsigned flag=use_block?get(v,data(v,selected,base)+10,2):get(v,data(v,selected,base),2);
    check(flag==6||flag==7||flag==10,"supported flag");
    check(use_block?(get(v,selected+2,2)==7&&get(v,selected+4,4)==24):(get(v,selected+2,2)==3&&get(v,selected+4,4)==1),"original flag shape");
    // Take two adjacent later records, so the valid original declaration
    // remains first in TIFF lookup order. Do not select a structural tag.
    size_t later=0;for(size_t e=selected+12;e+24<=end-4;e+=12){
        auto safe=[&](size_t x){auto tag=get(v,x,2);return tag!=0xc&&tag!=0x51&&tag!=0x93&&tag!=0x96&&tag!=330&&tag!=34665&&tag!=37500;};
        if(safe(e)&&safe(e+12)){later=e;break;}
    }check(later>selected,"need two later records");
    size_t tail=note+note_len-24;check(tail>=end,"need external data for competing block");
    Bytes original(v.p,v.p+v.n);
    auto verify=[&](const char* label,auto change){
        auto bad=original;change(bad);
        for(uint64_t budget:{uint64_t(0),uint64_t(256)*1024*1024}){
            auto ctx=lamaraw_context_create(4,budget,0,0,0,0);check(ctx&&!blood_last_trap_code(),"context");
            std::array<uint32_t,5> shape{};shape.fill(0xcafecafe);
            auto sr=lamaraw_memory_info_v1(ctx,bad.data(),bad.size(),shape.data(),shape.size());
            check(!blood_last_trap_code()&&sr!=LAMARAW_ERR_TRAP,"shape trap");
            auto f=lamaraw_open_memory(ctx,bad.data(),bad.size());check(!blood_last_trap_code(),"open trap");
            std::vector<uint16_t> out(n+8,0xcafe);auto rc=lamaraw_decode_memory_u16_v1(ctx,bad.data(),bad.size(),out.data()+4,n);
            check(!blood_last_trap_code()&&rc!=LAMARAW_ERR_TRAP&&lamaraw_last_error_code(ctx)!=LAMARAW_ERR_TRAP,"decode trap");
            for(unsigned k=0;k<4;++k)check(out[k]==0xcafe&&out[n+4+k]==0xcafe,"outer canary");
            bool untouched=std::all_of(out.begin(),out.end(),[](auto x){return x==0xcafe;});
            if(!observe)check(sr!=0&&!f&&rc!=0&&untouched,"ambiguous native packing accepted or wrote output");
            std::printf("%s\t%llu\t%s\tshape=%d\topen=%s\tdecode=%d\toutput=%s\n",argv[2],(unsigned long long)budget,label,sr,f?"accepted":"rejected",rc,untouched?"untouched":"written");
            if(f) check(lamaraw_file_destroy(f)==0,"file destroy");
            check(lamaraw_context_destroy(ctx)==0,"context destroy");
        }
    };
    verify("valid-first-conflicting-duplicate",[&](Bytes& a){
        if(use_block){block(a,tail,flag==6?10:6);set_entry(a,later,0x51,7,24,uint32_t(tail-base));}
        else set_entry(a,later,0x93,3,1,flag==7?6:7);
    });
    verify("valid-first-identical-duplicate",[&](Bytes& a){std::copy_n(a.begin()+selected,12,a.begin()+later);});
    verify("valid-first-curve",[&](Bytes& a){set_entry(a,later,0x96,7,1,1);});
    verify("valid-first-duplicate-curves",[&](Bytes& a){set_entry(a,later,0x96,7,1,1);set_entry(a,later+12,0x96,7,1,2);});
    verify("valid-first-competing-declaration",[&](Bytes& a){
        if(use_block)set_entry(a,later,0x93,3,1,flag==6?10:6);
        else{block(a,tail,flag);set_entry(a,later,0x51,7,24,uint32_t(tail-base));}
    });
    if(use_block){
        verify("valid-block-aliased-to-ifd-records",[&](Bytes& a){block(a,later,flag);put(a,selected+8,uint32_t(later-base),4);});
        verify("block-one-byte-outside-note",[&](Bytes& a){put(a,selected+8,uint32_t(note+note_len-base-23),4);});
    }
    return 0;
 }catch(const std::exception& e){std::fprintf(stderr,"native flag ambiguity proof: %s\n",e.what());return 2;}
}
