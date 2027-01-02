// SPDX-License-Identifier: LGPL-2.1-or-later
// Native burst correctness replay against checked-in numerical proof tables.
// No demosaicing, image output or timing claims.
#include "lamaraw.h"
#include "proof_input.h"
#include "proof_sha256.h"
#include <array>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using Row=std::map<std::string,std::string>;
static void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
static std::vector<std::string> split(const std::string& l){
    std::vector<std::string> fields;size_t pos=0;
    for(;;){auto end=l.find('\t',pos);fields.push_back(l.substr(pos,end-pos));if(end==std::string::npos)break;pos=end+1;}
    return fields;
}
static std::vector<Row> table(const std::string& path){
    std::ifstream f(path);std::string l;check(bool(std::getline(f,l)),"proof table missing");
    if(!l.empty()&&l.back()=='\r')l.pop_back();
    auto hdr=split(l);std::vector<Row> rows;
    while(std::getline(f,l)){
        if(!l.empty()&&l.back()=='\r')l.pop_back();
        check(!l.empty(),"empty proof row");auto fields=split(l);check(fields.size()==hdr.size(),"proof field count");
        Row row;for(size_t i=0;i<hdr.size();++i)check(row.emplace(hdr[i],fields[i]).second,"duplicate proof field");
        rows.push_back(std::move(row));
    }
    return rows;
}
static uint32_t number(const Row& r,const char* k){
    auto s=r.at(k);size_t pos=0;uint64_t n=std::stoull(s,&pos);
    check(pos==s.size()&&n<=UINT32_MAX,"proof numeric field");return uint32_t(n);
}
static std::string quad(const uint32_t* v){return std::to_string(v[0])+"/"+std::to_string(v[1])+"/"+std::to_string(v[2])+"/"+std::to_string(v[3]);}
static std::string fnv(const void* p,size_t n){
    uint64_t h=14695981039346656037ull;
    for(auto b=static_cast<const uint8_t*>(p);n;--n,++b){h^=*b;h*=1099511628211ull;}
    std::ostringstream s;s<<std::hex<<std::setw(16)<<std::setfill('0')<<h;return s.str();
}
int main(int argc,char** argv){
 try{
    check(argc==4,"usage: canon-cr3-burst-recheck CORPUS_DIR EVIDENCE_DIR TEST_COMMIT or --audit-tables EVIDENCE_DIR TEST_COMMIT");
    const uint16_t endian=1;check(*reinterpret_cast<const uint8_t*>(&endian)==1,"little-endian host required");
    proof::sha_selftest();std::string corpus=argv[1],ev=argv[2],commit=argv[3];
    check(commit.size()==40&&commit.find_first_not_of("0123456789abcdef")==std::string::npos,"source commit");
    auto pixels=table(ev+"/canon-cr3-r8-burst-native-frames-2027-01-01.tsv");
    auto more=table(ev+"/canon-cr3-r10-r7-native-frames-2027-01-01.tsv");pixels.insert(pixels.end(),more.begin(),more.end());
    auto calib=table(ev+"/canon-cr3-r8-burst-frame-calibration-observations-2027-01-01.tsv");
    more=table(ev+"/canon-cr3-r10-r7-frame-calibration-observations-2027-01-01.tsv");calib.insert(calib.end(),more.begin(),more.end());
    std::map<std::pair<std::string,uint32_t>,Row> truth;
    for(const auto& r:calib)check(truth.emplace(std::make_pair(r.at("input_sha256"),number(r,"frame")),r).second,"duplicate calibration row");
    check(pixels.size()==103&&truth.size()==103,"selected coverage");
    const std::map<std::string,uint32_t> pins{
        {"4c9a891177eca0ef24e5df1e2e6ef9c3d386ce76deac9c6c355e494599e2012d",11},
        {"6478f75c206e4e731ad3ace58d07f1f84bb57b42f82ae20af039bbfe96d4a0ee",26},
        {"ad3c93b86aebf13f7debc41dfa73e9c7578a1830d3a23dcb2852ed09db11fbe4",66}};
    if(corpus=="--audit-tables"){
        std::set<std::pair<std::string,uint32_t>> frames;std::map<std::string,std::set<std::string>> digests;
        for(const auto& r:pixels){
            auto sha=r.at("input_sha256");auto i=number(r,"frame_index");
            check(pins.count(sha)&&i<pins.at(sha)&&number(r,"frame_count")==pins.at(sha)&&frames.emplace(sha,i).second,"pinned frame identity");
            auto h=r.at("native_sha256");check(h.size()==64&&h==r.at("libraw0223_sha256")&&h==r.at("libraw023_sha256")&&digests[sha].insert(h).second,"recorded native agreement");
            const auto& c=truth.at({sha,i});check(c.at("fallback_black_rg_gb")==c.at("both_reference_native_black")&&c.at("native_wb_rg_gb")==c.at("both_reference_native_wb")&&c.at("normal_white")==c.at("both_reference_normal_white")&&c.at("specular_white")==c.at("both_reference_specular_white"),"recorded calibration agreement");
        }
        check(frames.size()==103&&fnv("abc",3)=="e71fa2190541574b","table completeness/FNV known answer");
        std::puts("103 pinned frame/calibration evidence rows audited; no physical replay");return 0;
    }
    std::puts("input_sha256\tframe\twidth\theight\tcoded_bits\tframe_count\tnative_fnv\tnative_sha256\tnative_black\tnative_wb\tnative_normal\tnative_specular\ttest_commit\texact");
    size_t total=0;
    // Keep source-table order to reproduce existing evidence; one active mapping.
    std::set<std::string> visited;
    for(const auto& first:pixels){
        auto sha=first.at("input_sha256");if(!visited.insert(sha).second)continue;
        check(pins.count(sha)!=0,"unrecognized input pin");
        proof::MappedInput in((corpus+"/"+sha+".CR3").c_str());auto bytes=in.view();
        check(proof::sha256(bytes.p,bytes.n)==sha,"input SHA-256");
        auto ctx=lamaraw_context_create(1,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);check(ctx!=0,"context");
        std::set<std::string> seen;std::set<uint32_t> indices;
        for(const auto& row:pixels){
            if(row.at("input_sha256")!=sha)continue;
            auto i=number(row,"frame_index");check(i<pins.at(sha)&&indices.insert(i).second,"frame index");
            uint32_t s[6]={0,0,0,0,0,0xcafe};
            check(lamaraw_cr3_memory_frame_info_v1(ctx,bytes.p,bytes.n,i,s,6)==0,"frame info");
            check(s[0]==number(row,"width")&&s[1]==number(row,"height")&&s[2]==1&&s[3]==number(row,"coded_bits")&&s[4]==pins.at(sha)&&s[4]==number(row,"frame_count")&&s[5]==0xcafe,"frame shape and canary");
            auto count=uint64_t(s[0])*s[1];check(count&&count<(SIZE_MAX/2)-1,"frame size");
            std::vector<uint16_t> out(size_t(count)+1);out[size_t(count)]=0xcafe;
            check(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,bytes.p,bytes.n,i,out.data(),out.size())==0&&out.back()==0xcafe&&!blood_last_trap_code(),"native frame data/canary");
            auto digest=proof::sha256(out.data(),size_t(count)*2),h=fnv(out.data(),size_t(count)*2);
            check(digest==row.at("native_sha256")&&digest==row.at("libraw0223_sha256")&&digest==row.at("libraw023_sha256")&&seen.insert(digest).second,"native SHA and uniqueness");
            check(h==row.at("native_fnv")&&h==row.at("libraw0223_fnv")&&h==row.at("libraw023_fnv"),"native FNV");
            std::array<uint32_t,13> v{};v.fill(0xcafe);
            check(lamaraw_cr3_memory_frame_calibration_v1(ctx,bytes.p,bytes.n,i,v.data(),v.size())==0&&v[0]==15&&v[11]==s[4]&&v[12]==0xcafe&&!blood_last_trap_code(),"calibration count/mask/canary");
            const auto& r=truth.at({sha,i});auto black=quad(v.data()+1),wb=quad(v.data()+5);
            check(black==r.at("fallback_black_rg_gb")&&black==r.at("both_reference_native_black"),"black");
            check(wb==r.at("native_wb_rg_gb")&&wb==r.at("both_reference_native_wb"),"WB");
            check(v[9]==number(r,"normal_white")&&v[9]==number(r,"both_reference_normal_white"),"normal white");
            check(v[10]==number(r,"specular_white")&&v[10]==number(r,"both_reference_specular_white"),"specular white");
            std::printf("%s\t%u\t%u\t%u\t%u\t%u\t%s\t%s\t%s\t%s\t%u\t%u\t%s\ttrue\n",sha.c_str(),i,s[0],s[1],s[3],s[4],h.c_str(),digest.c_str(),black.c_str(),wb.c_str(),v[9],v[10],commit.c_str());
            ++total;
        }
        check(indices.size()==pins.at(sha)&&lamaraw_context_destroy(ctx)==0,"roll completeness/context destroy");
    }
    check(visited.size()==pins.size()&&total==103,"joint proof count");
    return 0;
 }catch(const std::exception& e){std::fprintf(stderr,"burst replay failed: %s\n",e.what());return 2;}
}
