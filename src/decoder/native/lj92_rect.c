/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 * One-component lossless JPEG predictor-1 native rectangle writer.
 * Consumes the existing validated canonical table; no alternate TIFF/JPEG
 * parser, copied tile, callback per row or synthetic bits at EOF.
 */
#include <stdint.h>
#include <stddef.h>
#include <string.h>

typedef struct {const uint8_t*p;size_t left;uint64_t buf;unsigned have,ended;} reader;
typedef struct {
    const int32_t*combo,*fast,*max,*offset;
    const uint8_t*sym;size_t count;
} huff;
#if defined(_MSC_VER)
#define LJ_INLINE static __forceinline
#else
#define LJ_INLINE static inline __attribute__((always_inline))
#endif
LJ_INLINE uint64_t load_be(const uint8_t*p){
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__
    uint64_t w;memcpy(&w,p,8);return __builtin_bswap64(w);
#else
    return ((uint64_t)p[0]<<56)|((uint64_t)p[1]<<48)|((uint64_t)p[2]<<40)|((uint64_t)p[3]<<32)|
        ((uint64_t)p[4]<<24)|((uint64_t)p[5]<<16)|((uint64_t)p[6]<<8)|p[7];
#endif
}
LJ_INLINE void refill(reader*r){
    if(!r->ended&&r->have<32&&r->left>=8){
        uint64_t w=load_be(r->p), inv=~w;
        if(!((inv-UINT64_C(0x0101010101010101))&w&UINT64_C(0x8080808080808080))){
            unsigned n=(64-r->have)/8,bits=n*8;
            /* Overlap the partial unconsumed byte; clear it before slow refill. */
            r->buf|=w>>r->have;
            r->have+=bits;r->p+=n;r->left-=n;return;
        }
    }
    r->buf=r->have?(r->buf>>(64-r->have))<<(64-r->have):0;
    while(!r->ended&&r->have<=56&&r->left){
        unsigned b=*r->p;
        if(b==255){
            if(r->left<2){r->ended=1;break;}
            unsigned next=r->p[1];
            if(next==0){r->p+=2;r->left-=2;}
            else if(next==255){++r->p;--r->left;continue;}
            else{r->ended=1;break;}
        }else{++r->p;--r->left;}
        r->buf|=(uint64_t)b<<(56-r->have);r->have+=8;
    }
}
LJ_INLINE int32_t extend(unsigned v,unsigned n){
    return v&(1u<<(n-1))?(int32_t)v:(int32_t)v-(int32_t)((1u<<n)-1u);
}
/* INT32_MIN is never a legal JPEG lossless difference. */
LJ_INLINE int32_t difference(reader*r,const huff*t){
    if(r->have<32)refill(r);
    unsigned idx=(unsigned)(r->buf>>53);
    int32_t packed=t->combo[idx];
    if(packed){
        unsigned total=(uint32_t)packed&31, rem=((uint32_t)packed>>5)&15;
        if(total>r->have)return INT32_MIN;
        int32_t diff=(packed>>9)+(int32_t)((r->buf>>(64-total))&((1u<<rem)-1));
        r->buf<<=total;r->have-=total;return diff;
    }
    int32_t e=t->fast[idx];
    unsigned len=((uint32_t)e>>1)&31;
    if(e&1){
        if(len>r->have)return INT32_MIN;
        r->buf<<=len;r->have-=len;
        /* Arithmetic right shift for the packed, signed difference. */
        return e>>6;
    }
    unsigned s;
    if(e){
        s=((uint32_t)e>>6)&255;

    }else{
        for(len=12;len<=16&&len<=r->have;++len){
            unsigned c=(unsigned)(r->buf>>(64-len));
            if(t->max[len]>=0&&c<=(unsigned)t->max[len])break;
        }
        if(len>16||len>r->have)return INT32_MIN;
        int64_t i=(int64_t)(r->buf>>(64-len))+t->offset[len];
        if(i<0||(uint64_t)i>=t->count)return INT32_MIN;
        s=t->sym[i];
    }
    if(s>16||len>r->have||((s>0&&s<16)&&s>r->have-len))return INT32_MIN;
    r->buf<<=len;r->have-=len;
    if(!s)return 0;
    if(s==16)return 32768;
    unsigned v=(unsigned)(r->buf>>(64-s));
    r->buf<<=s;r->have-=s;
    return extend(v,s);
}
struct lamaraw_lj92_borrow{uint16_t*data;size_t len;};
int32_t lamaraw_lj92_c1_rect(
    const uint8_t*src,size_t len,const int32_t*fast,size_t fastn,
    const int32_t*max,size_t maxn,const int32_t*offset,size_t offn,
    const uint8_t*syms,size_t count,const struct lamaraw_lj92_borrow*img,
    uint64_t base,uint64_t stride,uint64_t cw,uint64_t ch,
    uint64_t w,uint64_t h,uint64_t precision){
    if(!src||!len||len>PTRDIFF_MAX||!fast||fastn!=2048||!max||maxn!=17||
       !offset||offn!=17||!syms||!count||count>256||!img||!img->data||
       img->len>PTRDIFF_MAX/sizeof(uint16_t)||!w||!h||w>65535||h>65535||
       w*h>120000000||precision<2||precision>16||!cw||cw>w||!ch||ch>h||
       stride<cw||base>=img->len||(ch-1)>(img->len-1-base)/stride||
       cw>img->len-(base+(ch-1)*stride))return 0;
    reader r={src,len,0,0,0};
    /* One native lookup computes the known signed magnitude base from the
     * 11 prefix bits. The remaining low magnitude bits are added directly.
     * This avoids a branch between fully fused and code-only hits. */
    int32_t combo[2048];
    for(unsigned i=0;i<2048;++i){
        int32_t e=fast[i];unsigned l=((uint32_t)e>>1)&31,s=((uint32_t)e>>6)&255;
        combo[i]=0;
        if(!e)continue;
        if(!l||l>11)return 0;
        if(e&1){combo[i]=(int32_t)(((uint32_t)(e>>6)<<9)|l);continue;}
        if(s>16)return 0;
        if(!s||s==16){combo[i]=(int32_t)(((s==16?32768u:0u)<<9)|l);continue;}
        unsigned known=11-l;
        if(!known||known>=s)continue;
        unsigned rem=s-known;
        unsigned hi=(i&((1u<<known)-1u))<<rem;
        int32_t base=extend(hi,s);
        combo[i]=(int32_t)(((uint32_t)base<<9)|(rem<<5)|(l+s));
    }
    huff t={combo,fast,max,offset,syms,count};
    uint32_t mask=(1u<<(unsigned)precision)-1;
    uint32_t first=1u<<((unsigned)precision-1);
    uint16_t*row=img->data+(size_t)base;
    /* Full and cropped tiles decode the same entire entropy recurrence.
     * Only the requested output rectangle is ever written. */
    for(size_t y=0;y<h;++y){
        int32_t d=difference(&r,&t);if(d==INT32_MIN)return 0;
        uint32_t cur=(first+(uint32_t)d)&mask;first=cur;
        if(y<ch){
            row[0]=(uint16_t)cur;
            for(size_t x=1;x<cw;++x){
                d=difference(&r,&t);if(d==INT32_MIN)return 0;
                cur=(cur+(uint32_t)d)&mask;row[x]=(uint16_t)cur;
            }
            for(size_t x=cw;x<w;++x){
                d=difference(&r,&t);if(d==INT32_MIN)return 0;cur=(cur+(uint32_t)d)&mask;
            }
            if(y+1<ch)row+=(size_t)stride;
        }else{
            for(size_t x=1;x<w;++x){
                d=difference(&r,&t);if(d==INT32_MIN)return 0;cur=(cur+(uint32_t)d)&mask;
            }
        }
    }
    return 1;
}

/* Caller-owned slice variant: the FFI call owns the mutable slice for the
 * duration of the direct rectangle write, without a returned raw borrow. */
int32_t lamaraw_lj92_c1_slice(
    const uint8_t*src,size_t len,const int32_t*fast,size_t fastn,
    const int32_t*max,size_t maxn,const int32_t*offset,size_t offn,
    const uint8_t*syms,size_t count,uint16_t*dst,size_t dstn,
    uint64_t base,uint64_t stride,uint64_t cw,uint64_t ch,
    uint64_t w,uint64_t h,uint64_t precision){
    const struct lamaraw_lj92_borrow image={dst,dstn};
    return lamaraw_lj92_c1_rect(src,len,fast,fastn,max,maxn,offset,offn,syms,count,
        &image,base,stride,cw,ch,w,h,precision);
}
