/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independent RAF container and pixel oracle; only generated test data.
 */
#define _CRT_SECURE_NO_WARNINGS
#include "lamaraw.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { W=32,H=16,N=W*H,SENSOR=352 };
static void le16(uint8_t*b,size_t p,uint16_t x){b[p]=(uint8_t)x;b[p+1]=(uint8_t)(x>>8);}
static void le32(uint8_t*b,size_t p,uint32_t x){le16(b,p,(uint16_t)x);le16(b,p+2,(uint16_t)(x>>16));}
static void be32(uint8_t*b,size_t p,uint32_t x){for(unsigned i=0;i<4;++i)b[p+i]=(uint8_t)(x>>(24-8*i));}
static void entry(uint8_t*b,size_t p,uint16_t tag,uint32_t value){
    le16(b,p,tag);le16(b,p+2,4);le32(b,p+4,1);le32(b,p+8,value);
}
static unsigned pixel(unsigned i){return (i*37u+11u)%4096u;}
static size_t fixture(uint8_t*b,int packed,int xt){
    memset(b,0,SENSOR+2*N);
    size_t bytes=packed?3*N/2:2*N;
    memcpy(b,"FUJIFILMCCD-RAW ",16);memcpy(b+28,"TEST",4);
    be32(b,92,116);be32(b,96,xt?44:4);be32(b,100,192);be32(b,104,(uint32_t)(160+bytes));
    if(xt){
        be32(b,116,1);b[120]=1;b[121]=0x31;b[123]=36;
        for(unsigned i=0;i<36;++i)b[124+i]=(uint8_t)((35-i)%3);
    }
    b[192]=b[193]='I';le16(b,194,42);le32(b,196,8);le16(b,200,1);
    entry(b,202,0xf000,32);le16(b,224,8);
    entry(b,226,0xf001,W);entry(b,238,0xf002,H);entry(b,250,0xf003,packed?12:14);
    entry(b,262,0xf005,0);entry(b,274,0xf006,0);entry(b,286,0xf007,160);
    entry(b,298,0xf008,(uint32_t)bytes);entry(b,310,0xf009,1);
    if(packed){
        for(unsigned i=0;i<N/2;++i){unsigned a=pixel(2*i),c=pixel(2*i+1);size_t p=SENSOR+3*i;
            b[p]=(uint8_t)a;b[p+1]=(uint8_t)((a>>8)|((c&15)<<4));b[p+2]=(uint8_t)(c>>4);}
    }else for(unsigned i=0;i<N;++i)le16(b,SENSOR+2*i,(uint16_t)pixel(i));
    return SENSOR+bytes;
}
static int one(int packed,int xt,uint64_t budget){
    uint8_t src[SENSOR+2*N],bytes[2*N],cfa[36];
    uint16_t typed[N];uint32_t rows=0,cols=0;
    size_t n=fixture(src,packed,xt);
    if(!budget){
        char path[64];snprintf(path,sizeof(path),"build/raf-synthetic-%d-%d.raf",packed,xt);
        FILE *fp=fopen(path,"wb");if(!fp)return 1;
        size_t written=fwrite(src,1,n,fp);int closed=fclose(fp);
        if(written!=n||closed)return 1;
    }
    lamaraw_context ctx=lamaraw_context_create(0,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file file=ctx?lamaraw_open_memory(ctx,src,n):0;
    int result=1;
    if(!file||lamaraw_file_width(file)!=W||lamaraw_file_height(file)!=H||lamaraw_file_cpp(file)!=1)goto done;
    if(lamaraw_file_cfa(file,&rows,&cols,cfa,sizeof cfa)||rows!=(xt?6u:2u)||cols!=rows)goto done;
    if(xt){for(unsigned i=0;i<36;++i)if(cfa[i]!=i%3)goto done;}
    else if(cfa[0]!=1||cfa[1]!=0||cfa[2]!=2||cfa[3]!=1)goto done;
    if(lamaraw_decode(file,0,0,0,0,bytes,sizeof bytes)!=LAMARAW_OK||
        lamaraw_decode_u16_v1(file,0,0,0,0,0,typed,N)!=LAMARAW_OK||lamaraw_check_trap())goto done;
    for(unsigned i=0;i<N;++i){
        if(typed[i]!=pixel(i)||((uint32_t)bytes[2*i]|((uint32_t)bytes[2*i+1]<<8))!=pixel(i))goto done;
    }
    if(lamaraw_decode_u16_v1(file,0,0,0,0,0,typed,N-1)==LAMARAW_OK||lamaraw_check_trap())goto done;
    result=0;
done:
    if(file)lamaraw_file_destroy(file);
    if(ctx)lamaraw_context_destroy(ctx);
    return result;
}

// Earlier RawBlood deterministic encoder fixtures. The textual fixtures are
// synthetic predictor lattices, not photographs or camera dumps.
static int nibble(int c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;return -1;}
static uint64_t fnv_bytes(const uint8_t*b,size_t n){
    uint64_t h=UINT64_C(14695981039346656037);
    for(size_t i=0;i<n;++i)h=(h^b[i])*UINT64_C(1099511628211);
    return h;
}
static uint64_t fnv_samples(const uint16_t*b,size_t n){
    uint64_t h=UINT64_C(14695981039346656037);
    for(size_t i=0;i<n;++i){h=(h^(b[i]&255u))*UINT64_C(1099511628211);h=(h^(b[i]>>8))*UINT64_C(1099511628211);}
    return h;
}
static int compressed(const char *name,uint32_t w,uint32_t h,uint64_t expect,uint64_t budget){
    char path[128];snprintf(path,sizeof(path),"tests/synthetic/raf/%s.hex",name);
    FILE *fp=fopen(path,"rb");
    if(!fp)return 1;
    uint8_t *src=malloc(65536u), *bytes=NULL;uint16_t *typed=NULL;
    size_t n=0;
    int result=1, hi,lo;
    lamaraw_context ctx=0;lamaraw_file file=0;
    if(!src)goto done;
    while((hi=fgetc(fp))!=EOF && hi!='\r' && hi!='\n'){
        lo=fgetc(fp);if(n>=65536u||nibble(hi)<0||nibble(lo)<0)goto done;
        src[n++]=(uint8_t)((nibble(hi)<<4)|nibble(lo));
    }
    if(!budget){
        char outpath[128];snprintf(outpath,sizeof(outpath),"build/raf-compressed-%s.raf",name);
        FILE *out=fopen(outpath,"wb");if(!out)goto done;
        size_t wr=fwrite(src,1,n,out);int close=fclose(out);if(wr!=n||close)goto done;
    }
    ctx=lamaraw_context_create(0,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    file=ctx?lamaraw_open_memory(ctx,src,n):0;
    if(!file||lamaraw_file_width(file)!=w||lamaraw_file_height(file)!=h||lamaraw_file_cpp(file)!=1)goto done;
    size_t samples=(size_t)w*h;
    bytes=malloc(2*samples);typed=malloc(2*samples);
    if(!bytes||!typed)goto done;
    if(lamaraw_decode(file,0,0,0,0,bytes,2*samples)!=LAMARAW_OK||
        lamaraw_decode_u16_v1(file,0,0,0,0,0,typed,samples)!=LAMARAW_OK||lamaraw_check_trap())goto done;
    if(fnv_bytes(bytes,2*samples)!=expect||fnv_samples(typed,samples)!=expect)goto done;
    if(lamaraw_decode_u16_v1(file,0,0,0,0,0,typed,samples-1)==LAMARAW_OK||lamaraw_check_trap())goto done;
    result=0;
done:
    if(file)lamaraw_file_destroy(file);
    if(ctx)lamaraw_context_destroy(ctx);
    free(typed);free(bytes);free(src);fclose(fp);
    return result;
}
static int compressed_all(void){
    static const struct {const char *name;uint32_t w,h;uint64_t hash;} f[]={
        {"xt_lossless_14",1700,30,UINT64_C(0x8f47926df274b63e)},
        {"bayer_lossless_14",1600,24,UINT64_C(0xb1f04ebb4a9a7017)},
        {"xt_lossy_14",1500,36,UINT64_C(0x625d8700cb6b4934)},
        {"bayer_lossy_12",800,18,UINT64_C(0xce49f8517d6578b3)},
        {"xt_lossless_16",768,12,UINT64_C(0xb2492fd7e0a6ce85)},
        {"bayer_lossless_16",769,18,UINT64_C(0x8edacaad10376cbc)}
    };
    for(size_t i=0;i<sizeof f/sizeof f[0];i++){
        if(compressed(f[i].name,f[i].w,f[i].h,f[i].hash,0)||
            compressed(f[i].name,f[i].w,f[i].h,f[i].hash,3u*1024u*1024u)){
            fprintf(stderr,"RAF compressed synthetic fixture %s failed\n",f[i].name);return 1;
        }
    }
    puts("RAF ABI: six compressed Bayer/X-Trans lossless/lossy fixtures, both output paths and budgets exact");
    return 0;
}

int main(void){
    for(int p=0;p<2;++p)for(int x=0;x<2;++x){
        if(one(p,x,0)||one(p,x,3u*1024u*1024u)){fprintf(stderr,"RAF ABI fixture %d/%d failed\n",p,x);return 1;}
    }
    puts("RAF ABI: four independent synthetic layouts, both output buffers and memory budgets exact");
    return compressed_all();
}
