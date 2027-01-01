/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independent generated Nikon TIFF CFA strip fixtures. No physical RAWs.
 */
#define _CRT_SECURE_NO_WARNINGS
#include "lamaraw.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
enum {W=31,H=7,N=W*H,RPS=3,START=256,MAX=START+2*N+24};
static void put(uint8_t*b,size_t p,uint32_t v,unsigned n,int le){
    for(unsigned j=0;j<n;j++)b[p+j]=(uint8_t)(v>>(8*(le?j:n-1-j)));
}
static void entry(uint8_t*b,size_t p,uint16_t tag,uint16_t type,uint32_t count,uint32_t v,int le){
    put(b,p,tag,2,le);put(b,p+2,type,2,le);put(b,p+4,count,4,le);put(b,p+8,v,4,le);
}
static uint32_t sample(unsigned i,unsigned b){return (i*73u+19u)&((1u<<b)-1);}
static size_t make(uint8_t*d,unsigned b,int words,int le){
    memset(d,0,MAX);
    d[0]=d[1]=le?'I':'M';put(d,2,42,2,le);put(d,4,8,4,le);
    put(d,8,13,2,le);
    const unsigned stride=words?W*2:(W*b+7)/8;
    unsigned tag[]={254,256,257,258,259,262,271,272,273,277,278,279,33422};
    unsigned ty[]={4,4,4,4,4,4,2,2,4,4,4,4,1};
    unsigned count[]={1,1,1,1,1,1,18,5,3,1,1,3,4};
    unsigned val[]={0,W,H,b,1,32803,180,200,224,1,RPS,240,0};
    for(unsigned i=0;i<13;i++)entry(d,10+i*12,(uint16_t)tag[i],(uint16_t)ty[i],count[i],val[i],le);
    memcpy(d+180,"NIKON CORPORATION",17);memcpy(d+200,"TEST",4);
    d[162]=2;d[163]=1;d[164]=1;d[165]=0;
    for(unsigned s=0;s<3;s++){
        unsigned y0=s*RPS,rows=H-y0<RPS?H-y0:RPS;
        size_t off=START+y0*stride+7*s;
        put(d,224+4*s,(uint32_t)off,4,le);put(d,240+4*s,stride*rows,4,le);
        for(unsigned y=0;y<rows;y++)for(unsigned x=0;x<W;x++){
            uint32_t v=sample((y+y0)*W+x,b);
            size_t base=off+y*stride;
            if(words)put(d,base+2*x,v,2,le);
            else for(unsigned bit=0;bit<b;bit++){
                unsigned p=x*b+bit,from=le?bit:b-1-bit;
                if((v>>from)&1u)d[base+p/8]|=(uint8_t)(1u<<(le?p%8:7-p%8));
            }
        }
    }
    return START+H*stride+14;
}
static int one(int mode,int le,uint64_t budget){
    unsigned b=mode==0?12u:mode==1||mode==3?14u:16u;
    int words=mode>=2;
    uint8_t d[MAX],bytes[2*N],cfa[4];uint16_t typed[N];
    uint32_t rows=0,cols=0;
    size_t n=make(d,b,words,le);
    if(!budget){
        char path[80];snprintf(path,sizeof path,"build/nef-synthetic-%d-%d.nef",mode,le);
        FILE *fp=fopen(path,"wb");if(!fp)return 1;
        size_t wr=fwrite(d,1,n,fp);int c=fclose(fp);if(wr!=n||c)return 1;
    }
    lamaraw_context ctx=lamaraw_context_create(0,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=ctx?lamaraw_open_memory(ctx,d,n):0;
    int result=1;
    if(!f||lamaraw_file_width(f)!=W||lamaraw_file_height(f)!=H||lamaraw_file_cpp(f)!=1||
       lamaraw_file_bits(f)!=b||lamaraw_file_white(f)!=(1u<<b)-1)goto done;
    if(lamaraw_file_cfa(f,&rows,&cols,cfa,4)||rows!=2||cols!=2||cfa[0]!=2||cfa[1]!=1||cfa[2]!=1||cfa[3]!=0)goto done;
    if(lamaraw_decode(f,0,0,0,0,bytes,sizeof bytes)!=LAMARAW_OK||
       lamaraw_decode_u16_v1(f,0,0,0,0,0,typed,N)!=LAMARAW_OK||lamaraw_check_trap())goto done;
    for(unsigned i=0;i<N;i++)if(typed[i]!=sample(i,b)||((uint32_t)bytes[2*i]|((uint32_t)bytes[2*i+1]<<8))!=sample(i,b))goto done;
    if(lamaraw_decode_u16_v1(f,0,0,0,0,0,typed,N-1)==LAMARAW_OK||lamaraw_check_trap())goto done;
    lamaraw_file_destroy(f);f=0;
    put(d,228,START,4,le);
    f=lamaraw_open_memory(ctx,d,n);
    if(f||lamaraw_check_trap())goto done;
    result=0;
done:
    if(f)lamaraw_file_destroy(f);
    if(ctx)lamaraw_context_destroy(ctx);
    return result;
}
int main(void){
    for(int m=0;m<4;m++)for(int le=0;le<2;le++){
        if(one(m,le,0)||one(m,le,3u*1024u*1024u)){fprintf(stderr,"Nikon synthetic %d/%d failed\n",m,le);return 1;}
    }
    puts("Nikon ABI: eight packed and word layout fixtures, odd rows, disjoint strips and short final strip, both byte/typed paths and memory budgets exact");
    return 0;
}
