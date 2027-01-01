/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independent entropy and rectangle tests for native LJ92 predictor 1.
 * Generated values only. Include FF stuffing, long code and magnitude,
 * category 16, shortened stream and destination canaries.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
enum {W=31,H=17,N=W*H,STRIDE=40,CW=23,CH=11,BASE=17,OUT=STRIDE*H+32};
struct lamaraw_lj92_borrow{uint16_t*data;size_t len;};
extern int32_t lamaraw_lj92_c1_rect(const uint8_t*,size_t,const int32_t*,size_t,
 const int32_t*,size_t,const int32_t*,size_t,const uint8_t*,size_t,
 const struct lamaraw_lj92_borrow*,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
static const unsigned codes[]={0,2,6,14,3840},lens[]={1,2,3,4,12};
static const uint8_t syms[]={11,1,16,0,15};
static int32_t signext(unsigned v,unsigned n){return v&(1u<<(n-1))?(int32_t)v:(int32_t)v-(int32_t)((1u<<n)-1u);}
static void table(int32_t*fast,int32_t*max,int32_t*offset){
    memset(fast,0,2048*sizeof(*fast));
    for(unsigned i=0;i<17;++i){max[i]=-1;offset[i]=0;}
    for(unsigned i=0;i<5;++i){
        unsigned l=lens[i],s=syms[i];max[l]=(int32_t)codes[i];offset[l]=(int32_t)i-(int32_t)codes[i];
        if(l>11)continue;
        unsigned base=codes[i]<<(11-l),span=1u<<(11-l);
        for(unsigned j=0;j<span;++j){
            if(!s||s==16){unsigned diff=s==16?32768:0;fast[base+j]=(int32_t)((diff<<6)|(l<<1)|1u);}
            else if(l+s<=11){unsigned raw=(j>>(11-l-s))&((1u<<s)-1);fast[base+j]=(int32_t)(((uint32_t)signext(raw,s)<<6)|((l+s)<<1)|1u);}
            else fast[base+j]=(int32_t)((s<<6)|(l<<1));
        }
    }
}
static void put(uint8_t*d,size_t*p,unsigned v,unsigned n){for(unsigned i=0;i<n;++i,++*p)if(v>>(n-1-i)&1u)d[*p/8]|=(uint8_t)(1u<<(7-*p%8));}
static size_t fixture(uint8_t*src,uint16_t*expect,unsigned precision){
    uint8_t raw[3*N+32]={0};size_t p=0;
    uint32_t mask=(1u<<precision)-1,first=1u<<(precision-1);
    for(unsigned y=0;y<H;++y){uint32_t v=first;
        for(unsigned x=0;x<W;++x){
            unsigned j=(x+y*W)%9;unsigned code=0,mag=0;int32_t diff=0;
            switch(j){
            case 0:mag=2047;diff=2047;break;
            case 1:mag=0;diff=-2047;break;
            case 2:mag=1024;diff=1024;break;
            case 3:mag=1023;diff=-1024;break;
            case 4:code=1;mag=1;diff=1;break;
            case 5:code=1;mag=0;diff=-1;break;
            case 6:code=2;diff=32768;break;
            case 7:code=3;diff=0;break;
            default:code=4;mag=32767;diff=32767;break;
            }
            put(raw,&p,codes[code],lens[code]);if(syms[code]>0&&syms[code]<16)put(raw,&p,mag,syms[code]);
            v=(v+(uint32_t)diff)&mask;if(x==0)first=v;
            expect[y*W+x]=(uint16_t)v;
        }
    }
    while(p%8)put(raw,&p,1,1);
    size_t n=0;
    for(size_t j=0;j<p/8;++j){src[n++]=raw[j];if(raw[j]==255)src[n++]=0;}
    src[n++]=255;src[n++]=217;
    return n;
}
static int canary(const uint16_t*out){
    for(unsigned i=0;i<OUT;++i){int inside=i>=BASE&&i-BASE<STRIDE*CH&&(i-BASE)%STRIDE<CW;
        if(!inside&&out[i]!=0xcafe)return 0;
    }
    return 1;
}
int main(void){
    int32_t fast[2048],max[17],offset[17];table(fast,max,offset);
    uint8_t src[6*N+64];uint16_t expect[N],out[OUT],full[N+2];
    struct lamaraw_lj92_borrow b={out,OUT},f={full,N+2};
    unsigned mutations=0;
    for(unsigned prec=12;prec<=16;prec+=4){
        size_t n=fixture(src,expect,prec);
        for(unsigned i=0;i<OUT;++i)out[i]=0xcafe;
        full[0]=full[N+1]=0xcafe;
        if(!lamaraw_lj92_c1_rect(src,n,fast,2048,max,17,offset,17,syms,5,&b,BASE,STRIDE,CW,CH,W,H,prec)||
           !lamaraw_lj92_c1_rect(src,n,fast,2048,max,17,offset,17,syms,5,&f,1,W,W,H,W,H,prec))return 1;
        if(memcmp(full+1,expect,2*N)||full[0]!=0xcafe||full[N+1]!=0xcafe||!canary(out))return 1;
        for(unsigned y=0;y<CH;++y)for(unsigned x=0;x<CW;++x)if(out[BASE+y*STRIDE+x]!=expect[y*W+x])return 1;
        if(lamaraw_lj92_c1_rect(src,n-5,fast,2048,max,17,offset,17,syms,5,&b,BASE,STRIDE,CW,CH,W,H,prec)||
           lamaraw_lj92_c1_rect(src,n,fast,2047,max,17,offset,17,syms,5,&b,BASE,STRIDE,CW,CH,W,H,prec)||
           lamaraw_lj92_c1_rect(src,n,fast,2048,max,17,offset,17,syms,5,&b,OUT-1,STRIDE,CW,CH,W,H,prec)||
           lamaraw_lj92_c1_rect(src,n,fast,2048,max,17,offset,17,syms,5,&b,BASE,STRIDE,CW,CH,W,H,1))return 1;
        uint8_t a=src[0],c=src[1];src[0]=255;src[1]=217;
        if(lamaraw_lj92_c1_rect(src,n,fast,2048,max,17,offset,17,syms,5,&b,BASE,STRIDE,CW,CH,W,H,prec))return 1;
        src[0]=a;src[1]=c;
        for(unsigned i=0;i<750;++i){size_t at=(i*7919u+8180)%n;
            src[at]^=(uint8_t)(1u<<(i%8));
            (void)lamaraw_lj92_c1_rect(src,n,fast,2048,max,17,offset,17,syms,5,&b,BASE,STRIDE,CW,CH,W,H,prec);
            if(!canary(out))return 1;
            src[at]^=(uint8_t)(1u<<(i%8));++mutations;
        }
    }
    printf("LJ92 native: full and cropped 12/16-bit exact; actual-tail rejection, %u mutated streams and canaries intact\n",mutations);
    return 0;
}
