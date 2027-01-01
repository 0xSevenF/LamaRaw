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
int main(void){
    for(int p=0;p<2;++p)for(int x=0;x<2;++x){
        if(one(p,x,0)||one(p,x,3u*1024u*1024u)){fprintf(stderr,"RAF ABI fixture %d/%d failed\n",p,x);return 1;}
    }
    puts("RAF ABI: four independent synthetic layouts, both output buffers and memory budgets exact");
    return 0;
}
