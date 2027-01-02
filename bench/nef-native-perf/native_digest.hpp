// SPDX-License-Identifier: LGPL-2.1-or-later
// Identical full native u16 LE verification for both benchmark engines.
// No decoded raster leaves process memory; the checksum is outside timing.
#pragma once
#include <openssl/evp.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>

struct NativeDigest {
    uint64_t fnv=UINT64_C(14695981039346656037);
    char sha[65]{};
};
static bool digest_mosaic(const uint16_t *p,size_t width,size_t height,size_t pitch,
                          NativeDigest &out){
    if(!p||!width||!height||pitch<width||
       (height-1)>(SIZE_MAX-width)/pitch)return false;
    using Ctx=std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)>;
    Ctx c(EVP_MD_CTX_new(),EVP_MD_CTX_free);
    if(!c||EVP_DigestInit_ex(c.get(),EVP_sha256(),nullptr)!=1)return false;
    std::array<uint8_t,8192> buf{};
    out.fnv=UINT64_C(14695981039346656037);
    size_t n=0;
    for(size_t y=0;y<height;y++){
        const auto *row=p+y*pitch;
        for(size_t x=0;x<width;x++){
            const uint16_t v=row[x];
            const uint8_t a=uint8_t(v),b=uint8_t(v>>8);
            out.fnv=(out.fnv^a)*UINT64_C(1099511628211);
            out.fnv=(out.fnv^b)*UINT64_C(1099511628211);
            buf[n++]=a;buf[n++]=b;
            if(n==buf.size()){
                if(EVP_DigestUpdate(c.get(),buf.data(),n)!=1)return false;
                n=0;
            }
        }
    }
    if(n&&EVP_DigestUpdate(c.get(),buf.data(),n)!=1)return false;
    unsigned char hash[EVP_MAX_MD_SIZE];unsigned len=0;
    if(EVP_DigestFinal_ex(c.get(),hash,&len)!=1||len!=32)return false;
    for(unsigned i=0;i<len;i++)std::snprintf(out.sha+2*i,3,"%02x",unsigned(hash[i]));
    return true;
}
