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

/* Canonical lossless codes for differences in [-2,2], independent of the
 * production LUT builder. The predictors are tracked in a separate array. */
static void write_bits(uint8_t *d,size_t *p,unsigned v,unsigned n){
    for(unsigned j=0;j<n;j++,(*p)++)if((v>>(n-1-j))&1u)d[*p/8]|=(uint8_t)(1u<<(7-*p%8));
}
enum {LI0=1400,LEXIF=1600,LMN=1648,LMT=LMN+10,LSIZE=1800};
static size_t loss_fixture(uint8_t *d,uint16_t *expect,unsigned b,int le){
    uint8_t base[MAX];make(base,b,1,le);
    memset(d,0,LSIZE);memcpy(d,base,256);
    size_t p=256*8;int vert[4]={100,200,300,400};
    for(unsigned y=0;y<H;y++){
        int prev[2]={0,0};
        for(unsigned x=0;x<W;x++){
            int e=(int)((y*W+x)%5)-2;
            unsigned a=(unsigned)(e<0?-e:e),n=a==0?0:a==1?1:2;
            unsigned code=b==12?(n==0?30u:n==1?28u:12u):(n==0?62u:n==1?126u:61u);
            unsigned clen=b==12?(n==2?4u:5u):(n==1?7u:6u);
            write_bits(d,&p,code,clen);
            if(n){unsigned v=e<0?(unsigned)((1<<n)-1+e):(unsigned)e;write_bits(d,&p,v,n);}
            unsigned q=x%2,i=(y%2)*2+q;
            int v=(x<2?vert[i]:prev[q])+e;
            if(x<2)vert[i]=v;prev[q]=v;expect[y*W+x]=(uint16_t)v;
        }
    }
    size_t size=(p+7)/8-256;
    put(d,4,LI0,4,le);put(d,LI0,14,2,le);
    memcpy(d+LI0+2,base+10,156);
    entry(d,LI0+2+4*12,259,4,1,34713,le);
    entry(d,LI0+2+8*12,273,4,1,256,le);
    entry(d,LI0+2+10*12,278,4,1,H,le);
    entry(d,LI0+2+11*12,279,4,1,(uint32_t)size,le);
    entry(d,LI0+2+13*12,34665,4,1,LEXIF,le);
    put(d,LEXIF,1,2,le);entry(d,LEXIF+2,37500,7,54,LMN,le);
    static const uint8_t hdr[]={78,105,107,111,110,0,2,16,0,0};
    memcpy(d+LMN,hdr,10);
    d[LMT]=d[LMT+1]=le?'I':'M';put(d,LMT+2,42,2,le);put(d,LMT+4,8,4,le);
    put(d,LMT+8,1,2,le);entry(d,LMT+10,0x0096,7,12,32,le);
    d[LMT+32]=0x46;
    for(unsigned j=0;j<4;j++)put(d,LMT+34+2*j,(j+1)*100,2,le);
    return size;
}
static int lossless(unsigned b,int le,uint64_t budget){
    uint8_t d[LSIZE],bytes[2*N];uint16_t expected[N],out[N];
    size_t entropy=loss_fixture(d,expected,b,le);
    if(!budget){
        char path[80];snprintf(path,sizeof path,"build/nef-lossless-%u-%d.nef",b,le);
        FILE *fp=fopen(path,"wb");if(!fp)return 1;
        size_t wr=fwrite(d,1,sizeof d,fp);int c=fclose(fp);if(wr!=sizeof d||c)return 1;
    }
    lamaraw_context ctx=lamaraw_context_create(0,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=ctx?lamaraw_open_memory(ctx,d,sizeof d):0;
    int result=1;
    if(!f||lamaraw_file_width(f)!=W||lamaraw_file_height(f)!=H||lamaraw_file_bits(f)!=b)goto done;
    if(lamaraw_decode(f,0,0,0,0,bytes,sizeof bytes)!=LAMARAW_OK||
       lamaraw_decode_u16_v1(f,0,0,0,0,0,out,N)!=LAMARAW_OK||lamaraw_check_trap())goto done;
    for(unsigned i=0;i<N;i++)if(out[i]!=expected[i]||((uint32_t)bytes[2*i]|((uint32_t)bytes[2*i+1]<<8))!=expected[i])goto done;
    lamaraw_file_destroy(f);f=0;
    entry(d,LI0+2+11*12,279,4,1,(uint32_t)(entropy-2),le);
    f=lamaraw_open_memory(ctx,d,sizeof d);
    if(!f)goto done;
    if(lamaraw_decode_u16_v1(f,0,0,0,0,0,out,N)==LAMARAW_OK||lamaraw_check_trap())goto done;
    lamaraw_file_destroy(f);f=0;
    put(d,LMT+14,UINT32_MAX,4,le);
    f=lamaraw_open_memory(ctx,d,sizeof d);
    if(f||lamaraw_check_trap())goto done;
    result=0;
done:
    if(f)lamaraw_file_destroy(f);
    if(ctx)lamaraw_context_destroy(ctx);
    return result;
}


enum {YSIZE=2400};
static void lossy_fixture(uint8_t*d,uint16_t*expected,int mode,int le){
    unsigned b=mode?14:12,domain=mode==2?4096u:(1u<<b),scale=mode?4u:1u,step=domain/4;
    unsigned knots[]={0,1000*scale,1500*scale,2500*scale,4095*scale};
    uint8_t base[LSIZE];uint16_t tmp[N];loss_fixture(base,tmp,b,le);
    memset(d,0,YSIZE);memcpy(d,base,LSIZE);memset(d+256,0,1024);
    size_t p=256*8;int vert[]={1000,1200,1400,1600};unsigned split=3;
    for(unsigned y=0;y<H;y++){
        int prev[2]={0,0};
        for(unsigned x=0;x<W;x++){
            int e=0;
            if(y<split){
                e=(int)((y*W+x)%5)-2;
                unsigned a=(unsigned)(e<0?-e:e),n=a==0?0:a==1?1:2;
                unsigned code=b==12?(n==0?30u:n==1?14u:5u):(n==0?62u:n==1?30u:14u);
                unsigned clen=(b==12?5u:6u)-n;
                write_bits(d,&p,code,clen);
                if(n)write_bits(d,&p,e<0?(unsigned)((1<<n)-1+e):(unsigned)e,n);
            }else{
                unsigned phase=(x/2+y)%3;
                if(phase==2)write_bits(d,&p,b==12?254u:1022u,b==12?8u:10u);
                else if(b==12){
                    write_bits(d,&p,0,2);write_bits(d,&p,phase==0?32:31,6);e=phase==0?260:-260;
                }else{
                    write_bits(d,&p,5,3);write_bits(d,&p,phase==0?64:63,7);e=phase==0?258:-258;
                }
            }
            unsigned q=x%2,i=(y%2)*2+q;
            int v=(x<2?vert[i]:prev[q])+e;if(x<2)vert[i]=v;prev[q]=v;
            unsigned j=(unsigned)v/step,k=(unsigned)v%step;
            expected[y*W+x]=(uint16_t)((knots[j]*(step-k)+knots[j+1]*k)/step);
        }
    }
    entry(d,LI0+2+11*12,279,4,1,(uint32_t)((p+7)/8-256),le);
    entry(d,LEXIF+2,37500,7,606,LMN,le);entry(d,LMT+10,0x0096,7,564,32,le);
    size_t c=LMT+32;d[c]=0x44;d[c+1]=(uint8_t)(mode==2?0x40:0x20);
    for(unsigned j=0;j<4;j++)put(d,c+2+2*j,(j+5)*200,2,le);
    put(d,c+10,5,2,le);
    for(unsigned j=0;j<5;j++)put(d,c+12+2*j,knots[j],2,le);
    put(d,c+562,split,2,le);
}
static int lossy(int mode,int le,uint64_t budget){
    uint8_t d[YSIZE],bytes[2*N];uint16_t expected[N],out[N];
    lossy_fixture(d,expected,mode,le);
    if(!budget){
        char path[80];snprintf(path,sizeof path,"build/nef-lossy-%d-%d.nef",mode,le);
        FILE *fp=fopen(path,"wb");if(!fp)return 1;
        size_t wr=fwrite(d,1,sizeof d,fp);int c=fclose(fp);if(wr!=sizeof d||c)return 1;
    }
    lamaraw_context ctx=lamaraw_context_create(0,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=ctx?lamaraw_open_memory(ctx,d,sizeof d):0;
    int result=1;
    if(!f||lamaraw_file_width(f)!=W||lamaraw_file_height(f)!=H||lamaraw_file_bits(f)!=(mode?14u:12u))goto done;
    if(lamaraw_decode(f,0,0,0,0,bytes,sizeof bytes)!=LAMARAW_OK||
       lamaraw_decode_u16_v1(f,0,0,0,0,0,out,N)!=LAMARAW_OK||lamaraw_check_trap())goto done;
    for(unsigned i=0;i<N;i++)if(out[i]!=expected[i]||((uint32_t)bytes[2*i]|((uint32_t)bytes[2*i+1]<<8))!=expected[i])goto done;
    lamaraw_file_destroy(f);f=0;
    put(d,LMT+32+562,H+1,2,le);
    f=lamaraw_open_memory(ctx,d,sizeof d);if(f||lamaraw_check_trap())goto done;
    put(d,LMT+32+562,3,2,le);put(d,LMT+32+10,4,2,le);
    f=lamaraw_open_memory(ctx,d,sizeof d);if(f||lamaraw_check_trap())goto done;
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
    for(unsigned b=12;b<=14;b+=2)for(int le=0;le<2;le++){
        if(lossless(b,le,0)||lossless(b,le,3u*1024u*1024u)){fprintf(stderr,"Nikon lossless synthetic %u/%d failed\n",b,le);return 1;}
    }
    for(int mode=0;mode<3;mode++)for(int le=0;le<2;le++){
        if(lossy(mode,le,0)||lossy(mode,le,3u*1024u*1024u)){fprintf(stderr,"Nikon lossy synthetic %d/%d failed\n",mode,le);return 1;}
    }
    puts("Nikon ABI: six lossy exact-grid and shifted split-row modes exact; invalid split/curve grid rejected");
    puts("Nikon ABI: four lossless Huffman modes signed exact, truncated entropy and MakerNote rejected");
    puts("Nikon ABI: eight packed and word layout fixtures, odd rows, disjoint strips and short final strip, both byte/typed paths and memory budgets exact");
    return 0;
}
