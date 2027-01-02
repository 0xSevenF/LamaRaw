// SPDX-License-Identifier: LGPL-2.1-or-later
// Independent C ABI WB correctness and in-memory mutation checks.
// Only SHA-pinned public inputs; no photo or mutated output files written.
#include "lamaraw.h"
#include "proof_sha256.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

using Bytes=std::vector<uint8_t>;
using Quad=std::array<uint32_t,4>;
static void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
static Bytes read(const char* path){
    std::ifstream f(path,std::ios::binary|std::ios::ate);check(bool(f),"open");
    auto n=f.tellg();check(n>0&&n<=512*1024*1024,"bounded input size");
    Bytes a(static_cast<size_t>(n));f.seekg(0);
    check(bool(f.read(reinterpret_cast<char*>(a.data()),n)),"read");return a;
}
struct Pin{Quad wb;bool modern;bool absent=false;bool d100=false;bool strict_plain=false;bool nonunity_green=false;};
static const std::map<std::string,Pin> pins{
 {"8c8cf431f5807e2d216318f8a42e30a4d4f8561e325eb6495d9aa0e466ef53fe",{{1110,512,512,807},true}},
 {"b0c7a24a4efd41a45ce03bac7eae3056bc5f8fc9dfbd9bdb08b569ab42734205",{{884,512,512,684},true}},
 {"4c75e683bd4e751615c93842f519579cde8e0e7fbee3cc58ba7f6a1a23f060dc",{{884,512,512,684},true}},
 {"7cd1caa3fbf7f19348ea3cc3dd31927a4bc1b105a4a90dab36a46e7693eacff1",{{1110,512,512,807},true}},
 {"13c1ec5c2d020b3038d9cb660bc0e0b5a52cb9fe12561dec9ba0e9919e9cbee2",{{609,512,512,1085},true}},
 {"b4cdb8ecf8a971ec023dd242251c6cbfb19966914e37c2311dc9813a7ab5e15f",{{609,512,512,1086},true}},
 {"b2166f9ac7a9f348da74f51055b8e1a03a3bcac7bff8d0863a74618c1b402765",{{996,512,512,588},true}},
 {"33a6a4838bc9d80fa1cb2e7c2011e52ca9f4965a26e67b604412c69928d37c45",{{994,512,512,589},true}},
 {"90a8fe82c2ca66cb925590370187a16773b455fb655671967443fcc423bf0351",{{519,256,256,371},false,false,false,true}},
 {"23aa2dd3c409b3cbbfeea3e3f7b6752180efa15430d6e059e87404e969875cd7",{{521,256,256,371},false,false,false,true}},
 {"a175d5892304e79282add07eacf4bdc498ca3f050af48cf989c080355b4735ec",{{365,256,257,463},false,false,false,true,true}},
 {"0755e3703df5a5f9c7f132f49a40b94e09c71a62a8b8faea50e83175cbd84228",{{4630,2048,2048,3663},true}},
 {"d31b3213a1aa4dd1bbbd59015bcc5459b7b6e968a96a5eff55099ae914c2ee8e",{{578,256,256,322},false,false,false,true}},
 {"9b4edd03bbb17d66eacc2a72b30f044969e67666446f3f1ed25e88bb947d4f8a",{{455,256,256,482},false,false,false,true}},
 {"13191560a6a9d9ed4156ec5d20863277c9618916aaba934758c5ae2be6654f6a",{{4870,2048,2048,2798},false,false,false,true}},
 {"9498d65c876d3d548c2361191ec0b64bc999abd78cea67f28e2a7c7d01890676",{{4528,2048,2048,3668},false,false,false,true}},
 {"f15d7a8abd777678e1a148e4ad4a177e9cd51cdd82184219eb0640f466b265d4",{{859,512,512,715},true}},
 {"ef046d37ffb11807648dd0b55589c02825f98c2c99416f4a7a74ae965a8eeb72",{{859,512,512,717},true}},
 {"6330d1ab9adaa65de609c2c6cb29948b85579be215de71385db63520825d0db8",{{436,256,256,399},false,false,false,true}},
 {"a7dea59999273727cb73d3a7854aa01162c30f06d7fbb5c826dd61a54ba07934",{{400,256,256,335},false,false,false,true}},
 {"44a45eb60cde6904894b0191590256f90692474ee90de451822c29d46a927667",{{463,256,256,340},false,false,false,true}},
 {"38ea7aba6b7e0cdbd338fe6703d3c98291f4a9a28b0d1a81bfb1f77b21712c63",{{518,256,256,379},false,false,false,true}},
 {"b3240362af7342d23afe69e5947b34c6ba7cfc46d49aae767c286f493ecc24d0",{{508,256,256,385},false,false,false,true}},
 {"19519ee6c6b713a1afe45daf5ce9be4054aa6fae3b5db9df915b4b30be63126b",{{553,256,256,303},true}},
 {"75625771c154c3636f9e475fb3694ae517be74c464570750d6c628c9a5eaba77",{{462,256,256,375},true}},
 {"e096d28a860f8b7afe3abde4ccc5cec5bcda229d137b4919cd821a2fc9bf87b2",{{555,256,256,341},false,false,false,true}},
 {"fb438957983d72567a740bcb93365feb1bbcd75db629eb9626f31fa548a24484",{{3892,2048,2048,2817},true}},
 {"5d8a476f33d350cc90fcb3e3df7c012ddea8e3ab6a81a89c5368fa632a3d04c9",{{553,256,256,303},false,false,false,true}},
 {"fd34b869e799fa6b1a4940ddcd60cd74b1624b6244e923caf1dbdbe7866d9eac",{{561,256,256,343},false,false,false,true}},
 {"4559b9614ab6d558192d9d30e1db4a4ec44752553e45b2bd26c1569c1820441a",{{560,256,256,309},false,false,false,true}},
 {"e88c7c0582917fba69967eed6705b3bf9f74431d9a6c1429956e8497c9560738",{{460,256,256,379},false,false,false,true}},
 {"ce1fb927aca4f0ac3a1fa5caded0d7859560988e500f71177287310fd1a3d845",{{3892,2048,2048,2817},false,false,false,true}},
 {"d468895b0b30a60d05a7f6468d69f2f15830dd49b2d82698b34245072a22e747",{{442,256,256,367},false,false,false,true}},
 {"9ea1c3d5d6c8a11f33239079559f1f0c86bbdb9440a2c7d2578368647abf7ea4",{{611,256,256,325},false}},
 {"9fabb93479b17c6de96ec5e5247de3b0a0a6e90101a8c8fc03356937af5d7014",{{601,256,256,292},false}},
 {"1889abfd1ed64048c90b0c3384e1e0be9bbb021692249427e90848d5d1e9c8f0",{{744,256,256,368},false,false,true}},
 {"4a9bc7214e5eee808f46bc64cfa7d50d830e094f92253b52bb30a6abee684a78",{{},false,true}},
 {"84ca3fd7f6e684f1469bd02f1d715b4ccb0716ce0bd42200aeda32ef5b9c8562",{{},false,true}},
 {"bd1efee38aab8daf79c199e076785125ece01eb8f5ef6741121b0f313ee4ac04",{{432,256,256,378},false}},
 {"1e0ff56bba6561182c80cff3cca5b912746990523ea777123b4860c42a7f080a",{{425,256,256,345},false}},
};
struct Tiff {
    const Bytes& a;bool le;
    uint32_t get(size_t at,unsigned n)const{
        check(n<=4&&at<=a.size()&&n<=a.size()-at,"TIFF read bounds");
        uint32_t v=0;for(unsigned i=0;i<n;++i)v=(v<<8)|a[at+(le?n-1-i:i)];return v;
    }
    void range(size_t at,size_t n)const{check(at<=a.size()&&n<=a.size()-at,"TIFF value bounds");}
    size_t entry(size_t dir,uint16_t tag)const{
        unsigned n=get(dir,2);check(n<=4096,"TIFF entry bound");range(dir+2,12ull*n+4);
        size_t found=0;for(unsigned i=0;i<n;++i){auto e=dir+2+12ull*i;if(get(e,2)==tag){check(!found,"duplicate input tag");found=e;}}
        return found;
    }
    size_t data(size_t e,size_t base=0)const{
        check(e!=0,"required TIFF tag missing");
        auto t=get(e+2,2),n=get(e+4,4);unsigned unit=t==3?2:t==4?4:t==5?8:1;
        size_t count=size_t(unit)*n;auto pos=count<=4?e+8:base+get(e+8,4);
        range(pos,count);return pos;
    }
};
struct Mut{std::string label;size_t at;uint32_t val;unsigned n;bool may_reject;};
static void put(Bytes& a,size_t at,uint32_t v,unsigned n,bool le){
    check(n<=4&&at<=a.size()&&n<=a.size()-at,"mutation bounds");
    for(unsigned i=0;i<n;++i)a[at+(le?i:n-1-i)]=uint8_t(v>>(8*i));
}
static std::string run(lamaraw_context ctx,Bytes& a,const Quad* expected,bool may_reject){
    auto f=lamaraw_open_memory(ctx,a.data(),a.size());check(!blood_last_trap_code(),"open trap");
    if(!f){check(!expected&&may_reject&&lamaraw_last_error_code(ctx)!=LAMARAW_ERR_TRAP,"unexpected open failure");return "structural_reject";}
    std::array<uint8_t,24> out{};out.fill(0xca);
    auto n=lamaraw_file_camera_wb_v1(f,out.data()+4,16);
    check(!blood_last_trap_code(),"WB trap");
    if(expected){
        check(n==4&&std::all_of(out.begin(),out.begin()+4,[](auto x){return x==0xca;})&&
              std::all_of(out.end()-4,out.end(),[](auto x){return x==0xca;}),"WB count/canaries");
        Quad v{};for(size_t i=0;i<4;++i)for(unsigned j=0;j<4;++j)v[i]|=uint32_t(out[4+4*i+j])<<(8*j);
        check(v==*expected,"WB original mismatch");
    }else check(n==0&&std::all_of(out.begin(),out.end(),[](auto x){return x==0xca;}),"absent WB/canaries");
    check(lamaraw_file_destroy(f)==0,"file destroy");return expected?"WB_exact":"WB_absent_untouched";
}
int main(int argc,char** argv){
 try{
    proof::sha_selftest();check(argc>1,"usage: nikon-native-wb-test input...");
    std::puts("input_sha256\tbudget\tcase\tresult");
    for(int f=1;f<argc;++f){
        auto a=read(argv[f]);auto sha=proof::sha256(a.data(),a.size());auto it=pins.find(sha);
        check(it!=pins.end(),"input SHA-256 not pinned");const auto& pin=it->second;
        std::vector<Mut> mods;bool note_le=false;
        if(!pin.absent){
            check(a.size()>=8,"short TIFF");bool le=a[0]=='I'&&a[1]=='I';
            check(le||(a[0]=='M'&&a[1]=='M'),"TIFF order");Tiff t{a,le};
            auto first=t.get(4,4);auto exif=t.get(t.data(t.entry(first,34665)),4);
            auto note=t.data(t.entry(exif,37500));size_t base=0,dir=note;
            t.range(note,18);
            if(std::memcmp(a.data()+note,"Nikon\0",6)==0){
                base=note+10;note_le=a[base]=='I'&&a[base+1]=='I';
                check(note_le||(a[base]=='M'&&a[base+1]=='M'),"MakerNote endian");
                Tiff nt{a,note_le};dir=base+nt.get(base+4,4);
                if(pin.modern)check(note_le&&a[note+6]==2&&a[note+7]==17,"modern note");
            }else note_le=le;
            Tiff nt{a,note_le};auto e=nt.entry(dir,pin.d100?0x97:0xc),pos=nt.data(e,base);
            auto count=nt.get(e+4,4);
            if(pin.d100){
                check(nt.get(e+2,2)==7&&count==156,"D100 native WB shape");
                check(Quad{nt.get(pos+72,2),nt.get(pos+76,2),nt.get(pos+78,2),nt.get(pos+74,2)}==pin.wb,"D100 recorded WB");
            }else{
                check(nt.get(e+2,2)==5&&count==4,"rational WB shape");
                auto d=nt.get(pos+4,4);
                check(d==nt.get(pos+12,4)&&d==nt.get(pos+20,4)&&d==nt.get(pos+28,4),"raw common denominator");
                auto g1=nt.get(pos+16,4),g2=nt.get(pos+24,4);
                check(pin.nonunity_green||(g1==d&&g2==d),"unity green unless independently recorded otherwise");
                check(Quad{nt.get(pos,4),g1,g2,nt.get(pos+8,4)}==pin.wb,"recorded WB");
            }
            const bool legacy=!pin.modern&&!pin.strict_plain;
            mods={{"wrong_count",e+4,count-1,4,legacy},{"wrong_type",e+2,2,2,legacy},
                  {"outside_note",e+8,0xffffffffu,4,legacy},{"inside_tiff_header",e+8,0,4,legacy}};
            if(pin.d100){
                mods.push_back({"wrong_version",pos,'X',1,true});
                mods.push_back({"zero_green",pos+76,0,2,true});
            }else{
                auto den=nt.get(pos+4,4);
                mods.push_back({"zero_denom",pos+4,0,4,legacy});
                mods.push_back({"different_denom",pos+12,den-1,4,legacy});
                if(pin.modern||pin.strict_plain){
                    auto other=nt.entry(dir,0x3d);
                    if(!other)other=nt.entry(dir,0x1);
                    check(other!=0,"independent tag for duplicate/flag control");
                    mods.push_back({"inside_note_ifd",e+8,uint32_t(dir-base),4,false});
                    mods.push_back({pin.nonunity_green?"zero_green":"green_not_unity",pos+16,pin.nonunity_green?0u:den-1,4,false});
                    mods.push_back({"duplicate_WB",other,0xc,2,false});
                    mods.push_back({pin.modern?"duplicate_flag":"unexpected_flag",other,nt.entry(dir,0x51)?0x51u:0x93u,2,pin.modern});
                }
            }
        }
        for(uint64_t budget:{uint64_t(0),uint64_t(256)*1024*1024}){
            auto ctx=lamaraw_context_create(8,budget,0,0,0,0);check(ctx&&!blood_last_trap_code(),"context");
            auto report=[&](const std::string& label,const std::string& result){std::printf("%s\t%llu\t%s\t%s\n",sha.c_str(),(unsigned long long)budget,label.c_str(),result.c_str());};
            report("original",run(ctx,a,pin.absent?nullptr:&pin.wb,false));
            for(const auto&m:mods){
                check(m.n<=4&&m.at<=a.size()&&m.n<=a.size()-m.at,"mutation original bounds");
                std::array<uint8_t,4> old{};std::copy_n(a.data()+m.at,m.n,old.data());
                put(a,m.at,m.val,m.n,note_le);auto result=run(ctx,a,nullptr,m.may_reject);
                std::copy_n(old.data(),m.n,a.data()+m.at);report(m.label,result);
            }
            check(lamaraw_context_destroy(ctx)==0,"context destroy");
            check(proof::sha256(a.data(),a.size())==sha,"input mutation restore");
        }
    }
    return 0;
 }catch(const std::exception& e){std::fprintf(stderr,"WB proof failed: %s\n",e.what());return 2;}
}
