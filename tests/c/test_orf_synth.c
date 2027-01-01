/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independently encoded synthetic Olympus adaptive mosaics. Known sample
 * arrays are encoded backwards from the spatial predictor; no camera files.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef ORF_NATIVE_ONLY
#include "lamaraw.h"
#endif
enum {W=64,H=16,N=W*H,RAW=512,MAX=4096,ENTROPY=RAW+7};
static void put(uint8_t*d,size_t p,uint32_t v,unsigned count,int le){
    for(unsigned j=0;j<count;++j)d[p+j]=(uint8_t)(v>>(8*(le?j:count-1-j)));
}
static void entry(uint8_t*d,size_t p,uint16_t tag,uint16_t type,uint32_t count,uint32_t v,int le){
    put(d,p,tag,2,le);put(d,p+2,type,2,le);put(d,p+4,count,4,le);
    put(d,p+8,v,type==3&&count==1?2:4,le);
}
static void bits(uint8_t*d,size_t*p,unsigned v,unsigned n){
    for(unsigned i=0;i<n;++i,++*p)if(v>>(n-1-i)&1u)d[*p/8]|=(uint8_t)(1u<<(7-*p%8));
}
static unsigned active(unsigned v){unsigned n=0;while(v){v/=2;++n;}return n;}
static int floor_div(int x,int y){return x<0?(x+1)/y-1:x/y;}
static int prediction(const uint16_t*a,unsigned y,unsigned x){
    if(y<2)return x<2?0:a[y*W+x-2];
    int u=a[(y-2)*W+x];if(x<2)return u;
    int l=a[y*W+x-2],corner=a[(y-2)*W+x-2];
    if((l<corner&&u>corner)||(u<corner&&l>corner)){
        if(abs(l-corner)>32||abs(u-corner)>32)return l+u-corner;
        return (l+u)/2;
    }
    return abs(l-corner)>abs(u-corner)?l:u;
}
static size_t fixture(uint8_t*d,uint16_t*a,int mode,int le){
    memset(d,0,MAX);size_t p=ENTROPY*8;d[RAW+4]=1;
    unsigned escapes=0,negative=0;
    for(unsigned y=0;y<H;++y){
        unsigned mag[2]={0,0},small[2]={0,0};int avg[2]={0,0};
        for(unsigned x=0;x<W;++x){
            int value=mode?832+(int)(x/2)*3+(int)(y/2)*4+(int)(x%2)*11:
                940+(int)(x/2)*2-(int)(y/2)*3+(int)((x/2+y/2)%5)*3;
            if(mode==2)value=1000+(int)(x/2)*2+(int)(y/2)*2+(x>=32&&y>=8?45:0);
            unsigned q=x%2,bias=small[q]<3?2:0;
            int n=(int)active(mag[q])-(int)bias;if(n<(int)(2+bias))n=2+bias;
            int delta=value-prediction(a,y,x),diff=floor_div(delta,4),lo=delta-4*diff;
            int raw=diff-avg[q];unsigned sign=raw<0,v=(unsigned)(sign?-1-raw:raw);
            unsigned high=v>>(unsigned)n;
            bits(d,&p,sign,1);bits(d,&p,(unsigned)lo,2);
            if(high<12){bits(d,&p,0,high);bits(d,&p,1,1);}
            else{bits(d,&p,0,12);bits(d,&p,high,15u-(unsigned)n);bits(d,&p,1,1);++escapes;}
            bits(d,&p,v&((1u<<n)-1),(unsigned)n);
            negative+=sign;mag[q]=v;avg[q]=floor_div(diff*3+avg[q],32);
            small[q]=v>16?0:small[q]+1;a[y*W+x]=(uint16_t)value;
        }
    }
    size_t size=(p+7)/8;
    if(!escapes||!negative||size>=RAW+N*3/2||size>MAX)abort();
    d[0]=d[1]=le?'I':'M';put(d,2,mode==2?0x5352:0x4f52,2,le);put(d,4,8,4,le);
    unsigned tags[]={256,257,258,259,262,271,272,273,277,278,279,33421,33422};
    unsigned types[]={4,4,3,3,3,2,2,4,3,4,4,3,1};
    const char *make=mode==2?"OM Digital Solutions":"OLYMPUS IMAGING CORP.";
    unsigned counts[]={1,1,1,1,1,(unsigned)strlen(make)+1,5,1,1,1,1,2,4};
    unsigned vals[]={W,H,12,1,32803,200,240,RAW,1,H,(unsigned)(size-RAW),0,0};
    put(d,8,13,2,le);
    for(unsigned t=0;t<13;++t)entry(d,10+12*t,(uint16_t)tags[t],(uint16_t)types[t],counts[t],vals[t],le);
    put(d,10+11*12+8,2,2,le);put(d,10+11*12+10,2,2,le);
    d[10+12*12+8]=0;d[10+12*12+9]=1;d[10+12*12+10]=1;d[10+12*12+11]=2;
    memcpy(d+200,make,strlen(make));memcpy(d+240,"TEST",4);
    return size;
}
static uint64_t fnv(const uint16_t*a,size_t n){
    uint64_t h=14695981039346656037ULL;
    for(size_t i=0;i<n;++i){h=(h^(a[i]&255))*1099511628211ULL;h=(h^(a[i]>>8))*1099511628211ULL;}
    return h;
}
#ifdef ORF_NATIVE_ONLY
struct lamaraw_orf_borrow{uint16_t*data;size_t len;};
extern int32_t lamaraw_orf_decode(const uint8_t*,size_t,const struct lamaraw_orf_borrow*,uint64_t,uint64_t);
int main(void){
    uint8_t d[MAX];uint16_t expected[N],out[N+2];struct lamaraw_orf_borrow b={out+1,N};
    for(int mode=0;mode<3;++mode){
        size_t len=fixture(d,expected,mode,1)-ENTROPY;out[0]=out[N+1]=0xcafe;
        if(!lamaraw_orf_decode(d+ENTROPY,len,&b,W,H)||memcmp(out+1,expected,N*2)){
            fprintf(stderr,"ORF native mismatch mode=%d\n",mode);return 1;
        }
        if(lamaraw_orf_decode(d+ENTROPY,len-1,&b,W,H)||lamaraw_orf_decode(d+ENTROPY,len,&b,W,H+1))return 1;
        for(unsigned j=0;j<600;++j){
            size_t p=j*7919u%len;d[ENTROPY+p]^=(uint8_t)(1u<<(j%8));
            (void)lamaraw_orf_decode(d+ENTROPY,len,&b,W,H);
            if(out[0]!=0xcafe||out[N+1]!=0xcafe)return 1;
            d[ENTROPY+p]^=(uint8_t)(1u<<(j%8));
        }
        printf("ORF native mode=%d exact hash=%016llx 600 mutations\n",mode,(unsigned long long)fnv(expected,N));
    }
    puts("ORF native: 1800 mutations, actual-tail and output bounds checked");
    return 0;
}
#else
static int one(int mode,int le,uint64_t budget){
    uint8_t d[MAX],bytes[N*2+2],cfa[4];uint16_t expected[N],out[N+1];
    size_t size=fixture(d,expected,mode,le);
    if(!budget){char path[80];snprintf(path,sizeof path,"build/orf-synth-%d-%d.orf",mode,le);
        FILE*fp=fopen(path,"wb");if(!fp)return 1;size_t wr=fwrite(d,1,size,fp);int cl=fclose(fp);if(wr!=size||cl)return 1;}
    lamaraw_context ctx=lamaraw_context_create(0,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=ctx?lamaraw_open_memory(ctx,d,size):0;int fail=1;uint32_t rows=0,cols=0;
    if(!f||lamaraw_file_width(f)!=W||lamaraw_file_height(f)!=H||lamaraw_file_cpp(f)!=1||
       lamaraw_file_bits(f)!=12||lamaraw_file_white(f)!=4095||
       lamaraw_file_cfa(f,&rows,&cols,cfa,4)||rows!=2||cols!=2||memcmp(cfa,(uint8_t[]){0,1,1,2},4))goto finish;
    out[N]=0xcafe;bytes[N*2]=0xca;bytes[N*2+1]=0xfe;
    if(lamaraw_decode(f,0,0,0,0,bytes,2*N+2)!=LAMARAW_OK||
       lamaraw_decode_u16_v1(f,0,0,0,0,0,out,N+1)!=LAMARAW_OK||lamaraw_check_trap())goto finish;
    if(memcmp(out,expected,N*2)||out[N]!=0xcafe||bytes[N*2]!=0xca||bytes[N*2+1]!=0xfe)goto finish;
    for(unsigned j=0;j<N;++j)if(((unsigned)bytes[j*2]|(unsigned)bytes[j*2+1]<<8)!=expected[j])goto finish;
    if(lamaraw_decode_u16_v1(f,0,0,0,0,0,out,N-1)==LAMARAW_OK||lamaraw_check_trap())goto finish;
    lamaraw_file_destroy(f);f=0;
    put(d,10+10*12+8,(unsigned)(size-RAW-1),4,le);
    f=lamaraw_open_memory(ctx,d,size);
    if(!f||lamaraw_decode_u16_v1(f,0,0,0,0,0,out,N)==LAMARAW_OK||lamaraw_check_trap())goto finish;
    lamaraw_file_destroy(f);f=0;put(d,10+10*12+8,(unsigned)(size-RAW),4,le);
    d[RAW+4]=2;f=lamaraw_open_memory(ctx,d,size);
    if(f||lamaraw_check_trap())goto finish;
    d[RAW+4]=1;put(d,10+2*12+8,14,2,le);f=lamaraw_open_memory(ctx,d,size);
    if(f||lamaraw_check_trap())goto finish;
    if(budget){
        put(d,10+2*12+8,12,2,le);
        for(unsigned j=0;j<300;++j){
            size_t at=j*7919u%size;uint8_t mask=(uint8_t)(1u<<(j%8));
            d[at]^=mask;out[N]=0xcafe;
            f=lamaraw_open_memory(ctx,d,size);
            if(f){(void)lamaraw_decode_u16_v1(f,0,0,0,0,0,out,N);lamaraw_file_destroy(f);f=0;}
            if(lamaraw_check_trap()||out[N]!=0xcafe)goto finish;
            d[at]^=mask;
        }
    }
    if(!budget)printf("ORF mode=%d II=%d ABI hash=%016llx\n",mode,le,(unsigned long long)fnv(expected,N));
    fail=0;
finish:
    if(f)lamaraw_file_destroy(f);
    if(ctx)lamaraw_context_destroy(ctx);
    return fail;
}
int main(void){
    for(int m=0;m<3;++m)for(int le=0;le<2;++le)for(int b=0;b<2;++b)
        if(one(m,le,b?3u*1024u*1024u:0)){fprintf(stderr,"ORF ABI failure mode=%d II=%d budget=%d\n",m,le,b);return 1;}
    puts("Olympus ORF: six adaptive fixtures exact, both ABI output paths, bounded memory, rejection checks and 1800 container mutations");
    return 0;
}
#endif
