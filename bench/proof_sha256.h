// SPDX-License-Identifier: LGPL-2.1-or-later
// Independent correctness-proof SHA-256, not a decoder kernel or benchmark.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>

namespace proof {
class Sha256 {
    std::array<uint32_t,8> h_{0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,
        0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
    std::array<uint8_t,64> buf_{};
    uint64_t size_=0;
    size_t used_=0;
    static constexpr uint32_t rotr(uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));}
    void block(const uint8_t* p) {
        static constexpr uint32_t k[64]={
            0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
            0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
            0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
            0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
            0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
            0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
            0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
            0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u};
        uint32_t w[64]{};
        for(unsigned i=0;i<16;++i) {
            for(unsigned j=0;j<4;++j)w[i]=(w[i]<<8)|p[i*4+j];
        }
        for(unsigned i=16;i<64;++i) {
            const auto x=w[i-15], y=w[i-2];
            w[i]=w[i-16]+(rotr(x,7)^rotr(x,18)^(x>>3))+w[i-7]+(rotr(y,17)^rotr(y,19)^(y>>10));
        }
        auto a=h_[0],b=h_[1],c=h_[2],d=h_[3],e=h_[4],f=h_[5],g=h_[6],h=h_[7];
        for(unsigned i=0;i<64;++i) {
            const auto t1=h+(rotr(e,6)^rotr(e,11)^rotr(e,25))+((e&f)^((~e)&g))+k[i]+w[i];
            const auto t2=(rotr(a,2)^rotr(a,13)^rotr(a,22))+((a&b)^(a&c)^(b&c));
            h=g;g=f;f=e;e=d+t1;d=c;c=b;b=a;a=t1+t2;
        }
        h_[0]+=a;h_[1]+=b;h_[2]+=c;h_[3]+=d;h_[4]+=e;h_[5]+=f;h_[6]+=g;h_[7]+=h;
    }
public:
    void update(const void* ptr,size_t n) {
        if(n>(UINT64_MAX/8)-size_)throw std::runtime_error("SHA-256 size overflow");
        if(!n)return;
        if(!ptr)throw std::runtime_error("SHA-256 null input");
        size_+=n;const auto* p=static_cast<const uint8_t*>(ptr);
        if(used_) {
            size_t take=(n<64-used_?n:64-used_);
            std::memcpy(buf_.data()+used_,p,take);used_+=take;p+=take;n-=take;
            if(used_==64){block(buf_.data());used_=0;}
        }
        while(n>=64){block(p);p+=64;n-=64;}
        if(n){std::memcpy(buf_.data(),p,n);used_=n;}
    }
    std::string finish() {
        const auto bits=size_*8;
        buf_[used_++]=0x80;
        if(used_>56){while(used_<64)buf_[used_++]=0;block(buf_.data());used_=0;}
        while(used_<56)buf_[used_++]=0;
        for(unsigned i=0;i<8;++i)buf_[56+i]=uint8_t(bits>>(56-8*i));
        block(buf_.data());
        std::string out;out.reserve(64);
        const char* hex="0123456789abcdef";
        for(auto v:h_)for(int shift=28;shift>=0;shift-=4)out.push_back(hex[(v>>shift)&15]);
        return out;
    }
};
inline std::string sha256(const void* p,size_t n){Sha256 s;s.update(p,n);return s.finish();}
inline void sha_selftest(){
    if(sha256(nullptr,0)!="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855" ||
       sha256("abc",3)!="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")
        throw std::runtime_error("SHA-256 known answer mismatch");
    Sha256 s;for(size_t i=0;i<1000;++i){std::array<uint8_t,1000> a{};a.fill('a');s.update(a.data(),a.size());}
    if(s.finish()!="cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0")
        throw std::runtime_error("SHA-256 long known answer mismatch");
}
}
