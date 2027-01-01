/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independent generated V5/V6/V7 container and pixel oracle; no camera data.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef RW2_NATIVE_ONLY
#include "lamaraw.h"
#endif
enum { START=512, CHUNK=16384, PACKETS=1024, SM_H=16, LG_H=528 };
static void le16(uint8_t*d,size_t p,uint16_t v){d[p]=(uint8_t)v;d[p+1]=(uint8_t)(v>>8);}
static void le32(uint8_t*d,size_t p,uint32_t v){le16(d,p,(uint16_t)v);le16(d,p+2,(uint16_t)(v>>16));}
static void entry(uint8_t*d,size_t p,uint16_t tag,uint16_t ty,uint32_t count,uint32_t v){
    le16(d,p,tag);le16(d,p+2,ty);le32(d,p+4,count);le32(d,p+8,v);
}
static unsigned pps(unsigned mode,unsigned bits){return mode==6?(bits==12?14:11):(bits==12?10:9);}
static uint64_t fnv(const uint16_t*a,size_t n){
    uint64_t h=14695981039346656037ULL;
    for(size_t i=0;i<n;++i){h=(h^(a[i]&255u))*1099511628211ULL;h=(h^(a[i]>>8))*1099511628211ULL;}
    return h;
}
/* Independent LSB bit writer, including application of V5 rotation by
 * logical byte (not the production split-word load). Padding bits remain
 * all ones; their nonzero values must not leak into samples. */
static void packed(uint8_t*base,unsigned mode,unsigned bits,unsigned packet,unsigned count,uint16_t*expect){
    unsigned mask=(1u<<bits)-1;
    for(unsigned i=0;i<count;++i){
        unsigned v=(packet*2039u+i*1171u+(packet%5)*i*i)&mask;
        if(expect)expect[i]=(uint16_t)v;
        for(unsigned j=0;j<bits;++j){
            unsigned p=i*bits+j,logical=16*(mode==5?packet%1024:packet)+p/8;
            unsigned at=mode==5?(logical+8184)%CHUNK:logical;
            uint8_t *d=base+(mode==5?packet/1024*CHUNK:0)+at;
            unsigned m=1u<<(p%8);
            *d=(uint8_t)((*d&~m)|((v>>j&1u)*m));
        }
    }
}
/* V6 fields are written bit-at-a-time in reverse byte order. Predictor
 * oracle uses signed arithmetic, separately from the production bitreader
 * and unsigned reference implementation. Exercise all scales, zero seeds,
 * zero residuals, above-white predictors and negative output clamps. */
static void msb(uint8_t*p,unsigned *pos,unsigned v,unsigned n){
    for(unsigned j=0;j<n;++j,++*pos){
        unsigned off=15-(*pos/8),m=1u<<(7-*pos%8);
        if(v>>(n-1-j)&1u)p[off]|=(uint8_t)m;
        else p[off]&=(uint8_t)~m;
    }
}
static void v6(uint8_t*p,unsigned bits,unsigned packet,unsigned count,uint16_t*expect){
    unsigned pos=0,res=bits==12?8:10;
    int nominal=(1<<bits)-1,limit=(1<<(bits+2))-1,mid=1<<(res-1);
    int prev[2]={0,0},seen[2]={0,0},mul=0,base=0;
    for(unsigned i=0;i<count;++i){
        unsigned q=i%2;
        if(i%3==2){unsigned g=(i-2)/3;unsigned code=(packet+g)%4;msb(p,&pos,code,2);mul=code==3?16:1<<code;base=mid*mul;}
        unsigned width=i<2?bits:res;
        unsigned v=i<2?(packet%7==0|| (packet%7==1&&q==0)?0u:
            packet%7==2?(unsigned)nominal:(packet*179u+i*917u+4u)&(unsigned)nominal)
            :((packet+i)%6==0?0u:(packet*127u+i*31u)&((1u<<res)-1u));
        msb(p,&pos,v,width);
        int decoded;
        if(!seen[q]){decoded=(int)v;if(decoded){seen[q]=1;prev[q]=decoded;}}
        else{int correction=base<(1<<(bits-1))&&prev[q]>base?prev[q]-base:0;decoded=correction+(int)v*mul;prev[q]=decoded;}
        int value=decoded-15;if(value<0)value=0;else if(value>limit)value=nominal;
        expect[i]=(uint16_t)value;
    }
    if(pos!=(bits==12?128u:124u)){fprintf(stderr,"invalid fixture bit count\n");exit(2);}
}
static size_t fixture(uint8_t*d,uint16_t*expect,unsigned mode,unsigned bits,unsigned h){
    unsigned count=pps(mode,bits),w=count*18,packets=18*h;
    size_t payload=mode==5?(packets+1023u)/1024u*CHUNK:packets*16u;
    memset(d,0,START);
    memset(d+START,255,payload);
    d[0]=d[1]='I';le16(d,2,85);le32(d,4,24);le16(d,24,21);
    unsigned tags[]={2,3,9,10,11,45,271,0x118,0x1c,0x1d,0x1e,0x24,0x25,0x26,0x2f,0x30,0x31,0x32,0x0e,0x0f,0x10};
    unsigned tys[]={3,3,3,3,3,3,2,4,3,3,3,3,3,3,3,3,3,3,3,3,3};
    unsigned counts[]={1,1,1,1,1,1,10,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
    unsigned vals[]={w,h,1,bits,34316,mode,300,START,128,128,128,607,256,416,4,8,h-4,w-8,999,999,999};
    for(unsigned t=0;t<21;++t)entry(d,26+t*12,(uint16_t)tags[t],(uint16_t)tys[t],counts[t],vals[t]);
    memcpy(d+300,"Panasonic",9);
    for(unsigned p=0;p<packets;++p){
        if(mode==6)v6(d+START+16*p,bits,p,count,expect+p*count);
        else packed(d+START,mode,bits,p,count,expect+p*count);
    }
    return START+payload;
}
#ifdef RW2_NATIVE_ONLY
struct lamaraw_rw2_extended_borrow{uint16_t *data;size_t len;};
extern int32_t lamaraw_rw2_decode_extended(const uint8_t*,size_t,const struct lamaraw_rw2_extended_borrow*,uint64_t,uint64_t,uint64_t);
static int native(unsigned mode,unsigned bits){
    unsigned count=pps(mode,bits),n=18*LG_H*count;
    uint8_t*d=malloc(START+CHUNK*10);uint16_t*expect=malloc(n*2),*out=malloc((n+2)*2);
    if(!d||!expect||!out)return 1;
    size_t len=fixture(d,expect,mode,bits,LG_H)-START;
    struct lamaraw_rw2_extended_borrow b={out+1,n};
    out[0]=out[n+1]=0xcafe;
    if(!lamaraw_rw2_decode_extended(d+START,len,&b,0,mode,bits)||memcmp(out+1,expect,n*2))return 1;
    if(lamaraw_rw2_decode_extended(d+START,len-1,&b,0,mode,bits)||
       lamaraw_rw2_decode_extended(d+START,16,&b,n,mode,bits)||
       lamaraw_rw2_decode_extended(d+START,16,&b,1,mode,bits)||
       lamaraw_rw2_decode_extended(d+START,16,&b,0,8,bits))return 1;
    unsigned unit=mode==5?CHUNK:16;
    for(unsigned i=0;i<300;++i){unsigned at=(i*7919+8180)%unit;d[START+at]^=(uint8_t)(1u<<(i%8));
        if(!lamaraw_rw2_decode_extended(d+START,unit,&b,0,mode,bits)||out[0]!=0xcafe||out[n+1]!=0xcafe)return 1;
        d[START+at]^=(uint8_t)(1u<<(i%8));
    }
    printf("mode=%u bits=%u native exact hash=%016llx 300 mutations\n",mode,bits,(unsigned long long)fnv(expect,n));
    free(d);free(expect);free(out);return 0;
}
int main(void){
    for(unsigned mode=5;mode<=7;++mode)for(unsigned bits=12;bits<=14;bits+=2){
        if(mode==7&&bits==12)continue;
        if(native(mode,bits))return 1;
    }
    puts("Panasonic V5/V6/V7 native: 1500 mutations, exact packed/seeded output, bounded ranges and canaries");
    return 0;
}
#else
static int one(unsigned mode,unsigned bits,unsigned h,uint64_t budget){
    unsigned count=pps(mode,bits),w=18*count,n=w*h;
    uint8_t*d=malloc(START+CHUNK*10),*bytes=malloc(n*2+2);
    uint16_t*expect=malloc(n*2),*typed=malloc(n*2+2);
    if(!d||!bytes||!expect||!typed)return 1;
    size_t length=fixture(d,expect,mode,bits,h);
    if(!budget&&h==SM_H){
        char path[80];snprintf(path,sizeof path,"build/rw2-v%u-%u.rw2",mode,bits);
        FILE*fp=fopen(path,"wb");if(!fp)return 1;size_t wr=fwrite(d,1,length,fp);int cl=fclose(fp);if(wr!=length||cl)return 1;
    }
    lamaraw_context ctx=lamaraw_context_create(0,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=ctx?lamaraw_open_memory(ctx,d,length):0;int fail=1;
    if(!f||lamaraw_file_width(f)!=w||lamaraw_file_height(f)!=h||lamaraw_file_cpp(f)!=1||
       lamaraw_file_bits(f)!=bits||lamaraw_file_white(f)!=(1u<<bits)-1||lamaraw_file_black(f,0)!=128)goto done;
    uint32_t x=0,y=0,cw=0,ch=0;
    if(lamaraw_file_crop(f,&x,&y,&cw,&ch)||x!=8||y!=4||cw!=w-16||ch!=h-8)goto done;
    typed[n]=0xcafe;bytes[2*n]=0xca;bytes[2*n+1]=0xfe;
    if(lamaraw_decode(f,0,0,0,0,bytes,n*2+2)!=LAMARAW_OK||
       lamaraw_decode_u16_v1(f,0,0,0,0,0,typed,n+1)!=LAMARAW_OK||lamaraw_check_trap())goto done;
    if(memcmp(typed,expect,n*2)||typed[n]!=0xcafe||bytes[2*n]!=0xca||bytes[2*n+1]!=0xfe)goto done;
    for(unsigned i=0;i<n;++i)if(((unsigned)bytes[2*i]|(unsigned)bytes[2*i+1]<<8)!=expect[i])goto done;
    if(lamaraw_decode_u16_v1(f,0,0,0,0,0,typed,n-1)==LAMARAW_OK||lamaraw_check_trap())goto done;
    lamaraw_file_destroy(f);f=0;
    f=lamaraw_open_memory(ctx,d,length-1);if(f||lamaraw_check_trap())goto done;
    le32(d,26+7*12+8,START-400);
    f=lamaraw_open_memory(ctx,d,length);if(f||lamaraw_check_trap())goto done;
    le32(d,26+7*12+8,START);le16(d,26+5*12+8,8);
    f=lamaraw_open_memory(ctx,d,length);if(f||lamaraw_check_trap())goto done;
    if(!budget&&h==SM_H)printf("mode=%u bits=%u ABI exact hash=%016llx\n",mode,bits,(unsigned long long)fnv(expect,n));
    fail=0;
done:
    if(f)lamaraw_file_destroy(f);
    if(ctx)lamaraw_context_destroy(ctx);
    free(d);free(bytes);free(expect);free(typed);return fail;
}
int main(void){
    for(unsigned mode=5;mode<=7;++mode)for(unsigned bits=12;bits<=14;bits+=2){
        if(mode==7&&bits==12)continue;
        for(unsigned h=0;h<2;++h)for(unsigned b=0;b<2;++b)
            if(one(mode,bits,h?LG_H:SM_H,b?4u*1024u*1024u:0)){
                fprintf(stderr,"V%u %u-bit ABI failure large=%u budget=%u\n",mode,bits,h,b);return 1;
            }
    }
    puts("Panasonic V5/V6/V7 ABI: five layouts, full/partial groups, both outputs and budgets exact");
    return 0;
}
#endif
