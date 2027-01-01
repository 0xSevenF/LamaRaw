/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Native RAF stripe boundary and entropy mutation tests. Input fixtures are
 * deterministic generated sensor lattices; test_raf_synth materializes them.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct lamaraw_raf_borrow { uint16_t *data; size_t len; };
int32_t lamaraw_raf_decode_stripe(const uint8_t*,size_t,const uint8_t*,size_t,
    const struct lamaraw_raf_borrow*,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
static uint32_t rng=UINT32_C(0x3de341a1);
static uint32_t next(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static uint32_t be16(const uint8_t*p){return ((uint32_t)p[0]<<8)|p[1];}
static uint32_t be32(const uint8_t*p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
static uint32_t le32(const uint8_t*p){return ((uint32_t)p[3]<<24)|((uint32_t)p[2]<<16)|((uint32_t)p[1]<<8)|p[0];}
static size_t align16(size_t n){return (n+15u)&~(size_t)15u;}
static int canary(const uint16_t*p,size_t n,uint32_t w,uint32_t x0){
    for(size_t i=0;i<n;++i)if((i%w<x0||i%w>=x0+768u)&&p[i]!=0xcafeu)return 0;
    return p[n]==0xcafeu;
}
static int invalid(const uint16_t*p,size_t n){for(size_t i=0;i<=n;++i)if(p[i]!=0xcafeu)return 0;return 1;}
static void reset(uint16_t*p,size_t n){for(size_t i=0;i<=n;++i)p[i]=0xcafeu;}
static unsigned cases;
static int exercise(const char*name){
    char path[128];snprintf(path,sizeof(path),"build/raf-compressed-%s.raf",name);
    FILE *f=fopen(path,"rb");if(!f)return 0;
    uint8_t file[65536];size_t len=fread(file,1,sizeof file,f);fclose(f);
    if(len<320)return 0;size_t t=be32(file+100);
    if(t>len-92||le32(file+t+72)!=92)return 0;
    const uint8_t *s=file+t+92;
    size_t payload=len-t-92, count=s[13], groups=be16(s+14);
    uint32_t w=be16(s+9),h=be16(s+5),bits=s[4],lossless=s[2],xt=s[3]!=0;
    if(!w||!h||!count||count>85||!groups)return 0;
    size_t table=align16(16+4*count),qstride=align16(groups);
    size_t pos=table+(lossless?0:qstride*count),n=(size_t)w*h;
    uint16_t *out=malloc((n+1)*sizeof *out);
    if(!out)return 0;
    struct lamaraw_raf_borrow image={out,n};
    for(size_t i=0;i<count;++i){
        size_t slen=be32(s+16+4*i),x0=768*i,qlen=lossless?0:groups;
        const uint8_t *q=lossless?NULL:s+table+i*qstride;
        if(pos>payload||slen>payload-pos||slen<8){free(out);return 0;}
        reset(out,n);
        if(!lamaraw_raf_decode_stripe(s+pos,slen,q,qlen,&image,lossless,xt,bits,w,h,x0)||
            !canary(out,n,w,(uint32_t)x0)){free(out);return 0;}
        // Refuse invalid descriptor, length, precision and unaligned stripe columns
        // before writing a single sample.
        struct lamaraw_raf_borrow short_image={out,n-1};
        reset(out,n);
        if(lamaraw_raf_decode_stripe(s+pos,slen,q,qlen,&short_image,lossless,xt,bits,w,h,x0)||
           lamaraw_raf_decode_stripe(s+pos,7,q,qlen,&image,lossless,xt,bits,w,h,x0)||
           lamaraw_raf_decode_stripe(s+pos,slen,q,qlen,&image,lossless,xt,32,w,h,x0)||
           lamaraw_raf_decode_stripe(s+pos,slen,q,qlen,&image,lossless,xt,bits,w,h,1)||
           !invalid(out,n)){free(out);return 0;}
        cases+=5;
        for(unsigned j=0;j<64;++j){
            // Allocate precisely the mutated length so a native sanitizer detects
            // reads beyond the supplied stripe even if it is in the original file.
            size_t nsrc=j%2?next()%slen:slen;
            uint8_t *mut=malloc(nsrc?nsrc:1);if(!mut){free(out);return 0;}
            memcpy(mut,s+pos,nsrc);
            if(nsrc&&j%2==0)mut[next()%nsrc]^=(uint8_t)(1u<<(next()%8u));
            reset(out,n);
            (void)lamaraw_raf_decode_stripe(mut,nsrc,q,qlen,&image,lossless,xt,bits,w,h,x0);
            free(mut);
            if(!canary(out,n,w,(uint32_t)x0)){free(out);return 0;}
            ++cases;
        }
        if(!lossless){
            uint8_t *mutq=malloc(qlen);if(!mutq){free(out);return 0;}
            memset(mutq,255u,qlen);reset(out,n);
            (void)lamaraw_raf_decode_stripe(s+pos,slen,mutq,qlen,&image,0,xt,bits,w,h,x0);
            free(mutq);if(!canary(out,n,w,(uint32_t)x0)){free(out);return 0;}++cases;
        }
        pos+=slen;
    }
    free(out);return 1;
}
int main(void){
    const char *names[]={"xt_lossless_14","bayer_lossless_14","xt_lossy_14","bayer_lossy_12","xt_lossless_16","bayer_lossless_16"};
    for(size_t i=0;i<sizeof names/sizeof names[0];++i)if(!exercise(names[i])){
        fprintf(stderr,"RAF native stripe boundary test failed: %s\n",names[i]);return 1;
    }
    printf("RAF native: %u stripe boundary/mutation cases; disjoint columns and canaries intact\n",cases);
    return 0;
}
