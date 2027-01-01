/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independent generated Pentax legacy and modern Huffman fixtures.
 * Both endian forms, relative/absolute MakerNotes, exact signed predictor
 * differences, late long symbols, actual-bit truncation and overlap gates.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef PEF_NATIVE_ONLY
#include "lamaraw.h"
#endif
enum { W=32,H=18,N=W*H,RAW=1024,MAX=4096,EXIF=300,NOTE=512,TABLE=64,BLACK=128 };
static const unsigned codes[13]={30,6,4,0,1,5,14,62,126,254,510,1022,1023};
static const unsigned lens[13]={5,3,3,2,2,3,4,6,7,8,9,10,10};
static void put(uint8_t*d,size_t p,uint32_t v,unsigned count,int le){
    for(unsigned j=0;j<count;++j)d[p+j]=(uint8_t)(v>>(8*(le?j:count-1-j)));
}
static void entry(uint8_t*d,size_t p,uint16_t tag,uint16_t type,uint32_t count,uint32_t v,int le){
    put(d,p,tag,2,le);put(d,p+2,type,2,le);put(d,p+4,count,4,le);
    put(d,p+8,v,type==3&&count==1?2:4,le);
}
static void write_bits(uint8_t*d,size_t*p,unsigned v,unsigned n){
    for(unsigned i=0;i<n;++i,++*p)if(v>>(n-1-i)&1u)d[*p/8]|=(uint8_t)(1u<<(7-*p%8));
}
static size_t fixture(uint8_t*d,uint16_t*expect,int mode,int le){
    memset(d,0,MAX);
    size_t p=RAW*8;
    int pred[2]={0,0};
    for(unsigned y=0;y<H;++y){
        for(unsigned q=0;q<2;++q)pred[q]=y<2?0:expect[(y-2)*W+q];
        for(unsigned x=0;x<W;++x){
            int diff;
            if(y<2&&x<2)diff=(mode?5000:1000)+(int)(y*231+x*97);
            else if(y==H-1&&x==W-1)diff=mode?5000:1000;
            else if(x%8==4)diff=100;
            else if(x%8==6)diff=-100;
            else diff=(int)((x+2*y)%5)-2;
            int magnitude=diff<0?-diff:diff;
            unsigned n=0;while(magnitude){++n;magnitude>>=1;}
            if(mode)write_bits(d,&p,n,4);
            else write_bits(d,&p,codes[n],lens[n]);
            if(n){unsigned v=diff<0?(unsigned)((1u<<n)-1+diff):(unsigned)diff;write_bits(d,&p,v,n);}
            pred[x&1]+=diff;
            expect[y*W+x]=(uint16_t)pred[x&1];
        }
    }
    size_t size=(p+7)/8;
    d[0]=d[1]=le?'I':'M';put(d,2,42,2,le);put(d,4,8,4,le);
    unsigned tags[]={256,257,258,259,262,271,272,273,277,278,279,33421,33422,34665};
    unsigned types[]={4,4,3,3,3,2,2,4,3,4,4,3,1,4};
    unsigned counts[]={1,1,1,1,1,mode==3?16:7,5,1,1,1,1,2,4,1};
    unsigned vals[]={W,H,mode?14:12,65535,32803,200,224,RAW,1,H,(unsigned)(size-RAW),0,0,EXIF};
    put(d,8,mode?14:13,2,le);
    for(unsigned t=0;t<(mode?14u:13u);++t)entry(d,10+12*t,(uint16_t)tags[t],(uint16_t)types[t],counts[t],vals[t],le);
    put(d,10+11*12+8,2,2,le);put(d,10+11*12+10,2,2,le);
    d[10+12*12+8]=0;d[10+12*12+9]=1;d[10+12*12+10]=1;d[10+12*12+11]=2;
    if(mode==3)memcpy(d+200,"SAMSUNG TECHWIN",15);else memcpy(d+200,"PENTAX",6);
    memcpy(d+224,"TEST",4);
    if(mode){
        put(d,EXIF,1,2,le);entry(d,EXIF+2,37500,7,160,NOTE,le);
        unsigned order=mode==2?4:8,dir=order+2;
        // Note byte order deliberately opposite file order for modern tests.
        int ne=!le;
        if(mode==2)memcpy(d+NOTE,"AOC",3);
        else if(mode==3)memcpy(d+NOTE,"SAMSUNG",7);
        else memcpy(d+NOTE,"PENTAX ",7);
        d[NOTE+order]=d[NOTE+order+1]=ne?'I':'M';
        put(d,NOTE+dir,2,2,ne);
        entry(d,NOTE+dir+2,0x220,7,56,(mode==2?NOTE:0)+TABLE,ne);
        entry(d,NOTE+dir+14,0x200,3,4,(mode==2?NOTE:0)+BLACK,ne);
        put(d,NOTE+TABLE,2,2,ne);
        for(unsigned j=0;j<14;++j){put(d,NOTE+TABLE+14+2*j,j<<8,2,ne);d[NOTE+TABLE+42+j]=4;}
        for(unsigned j=0;j<4;++j)put(d,NOTE+BLACK+2*j,128,2,ne);
    }
    return size;
}
static uint64_t fnv(const uint16_t*a,size_t n){uint64_t h=14695981039346656037ULL;for(size_t i=0;i<n;++i){h=(h^(a[i]&255))*1099511628211ULL;h=(h^(a[i]>>8))*1099511628211ULL;}return h;}
#ifdef PEF_NATIVE_ONLY
struct lamaraw_pef_borrow {uint16_t*data;size_t len;};
extern int32_t lamaraw_pef_decode_huffman(const uint8_t*,size_t,const uint16_t*,size_t,const struct lamaraw_pef_borrow*,uint64_t,uint64_t);
static void make_table(uint16_t*t,int modern){
    memset(t,0,8192);
    for(unsigned i=0;i<(modern?14u:13u);++i){
        unsigned l=modern?4:lens[i],c=modern?i:codes[i],span=4096>>l;
        for(unsigned j=0;j<span;++j)t[c*span+j]=(uint16_t)((l<<8)|i);
    }
}
int main(void){
    uint8_t d[MAX];uint16_t expect[N],out[N+2],table[4096];struct lamaraw_pef_borrow b={out+1,N};
    for(int modern=0;modern<2;++modern){
        size_t length=fixture(d,expect,modern,1)-RAW;
        make_table(table,modern);out[0]=out[N+1]=0xcafe;
        if(!lamaraw_pef_decode_huffman(d+RAW,length,table,4096,&b,W,H)||memcmp(out+1,expect,N*2))return 1;
        if(lamaraw_pef_decode_huffman(d+RAW,length-1,table,4096,&b,W,H)||
           lamaraw_pef_decode_huffman(d+RAW,length,table,4095,&b,W,H)||
           lamaraw_pef_decode_huffman(d+RAW,length,table,4096,&b,W,H+1))return 1;
        for(unsigned j=0;j<600;++j){
            unsigned p=j*7919u%length;
            d[RAW+p]^=(uint8_t)(1u<<(j%8));
            (void)lamaraw_pef_decode_huffman(d+RAW,length,table,4096,&b,W,H);
            if(out[0]!=0xcafe||out[N+1]!=0xcafe)return 1;
            d[RAW+p]^=(uint8_t)(1u<<(j%8));
        }
        printf("PEF native table=%d exact hash=%016llx 600 mutations\n",modern,(unsigned long long)fnv(expect,N));
    }
    puts("PEF native: 1200 mutation cases, exact legacy/modern output, actual-tail and range checks");
    return 0;
}
#else
static int one(int mode,int le,uint64_t budget){
    uint8_t d[MAX],bytes[N*2+2],cfa[4];uint16_t expect[N],out[N+1];
    size_t size=fixture(d,expect,mode,le);
    if(!budget){
        char path[80];snprintf(path,sizeof path,"build/pef-synth-%d-%d.pef",mode,le);
        FILE*fp=fopen(path,"wb");if(!fp)return 1;size_t wr=fwrite(d,1,size,fp);int cl=fclose(fp);if(wr!=size||cl)return 1;
    }
    lamaraw_context ctx=lamaraw_context_create(0,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=ctx?lamaraw_open_memory(ctx,d,size):0;int fail=1;
    uint32_t rows=0,cols=0;
    if(!f||lamaraw_file_width(f)!=W||lamaraw_file_height(f)!=H||lamaraw_file_cpp(f)!=1||
       lamaraw_file_bits(f)!=(mode?14u:12u)||lamaraw_file_white(f)!=(mode?16383u:4095u)||
       lamaraw_file_cfa(f,&rows,&cols,cfa,4)||rows!=2||cols!=2||cfa[0]!=0||cfa[1]!=1||cfa[2]!=1||cfa[3]!=2||
       lamaraw_file_black(f,0)!=(mode?128u:0u))goto finish;
    out[N]=0xcafe;bytes[2*N]=0xca;bytes[2*N+1]=0xfe;
    if(lamaraw_decode(f,0,0,0,0,bytes,2*N+2)!=LAMARAW_OK||
       lamaraw_decode_u16_v1(f,0,0,0,0,0,out,N+1)!=LAMARAW_OK||lamaraw_check_trap())goto finish;
    if(memcmp(out,expect,N*2)||out[N]!=0xcafe||bytes[2*N]!=0xca||bytes[2*N+1]!=0xfe)goto finish;
    for(unsigned j=0;j<N;++j)if(((unsigned)bytes[2*j]|(unsigned)bytes[2*j+1]<<8)!=expect[j])goto finish;
    if(lamaraw_decode_u16_v1(f,0,0,0,0,0,out,N-1)==LAMARAW_OK||lamaraw_check_trap())goto finish;
    lamaraw_file_destroy(f);f=0;
    // Truncation declared honestly in the strip table: metadata may pass,
    // entropy must not consume missing bits from unrelated tail data.
    put(d,10+10*12+8,(unsigned)(size-RAW-1),4,le);
    f=lamaraw_open_memory(ctx,d,size);
    if(!f||lamaraw_decode_u16_v1(f,0,0,0,0,0,out,N)==LAMARAW_OK||lamaraw_check_trap())goto finish;
    lamaraw_file_destroy(f);f=0;
    put(d,10+10*12+8,(unsigned)(size-RAW),4,le);
    if(mode){
        // Modern table conflicting prefix must not fall back to legacy.
        put(d,NOTE+TABLE+16,0,2,!le);
        f=lamaraw_open_memory(ctx,d,size);
        if(f||lamaraw_check_trap())goto finish;
        put(d,NOTE+TABLE+16,256,2,!le);
        unsigned dir=mode==2?6:10;
        put(d,NOTE+dir+2+8,0xffffffffu,4,!le);
        f=lamaraw_open_memory(ctx,d,size);
        if(f||lamaraw_check_trap())goto finish;
    }
    if(!budget)printf("PEF mode=%d II=%d ABI hash=%016llx\n",mode,le,(unsigned long long)fnv(expect,N));
    fail=0;
finish:
    if(f)lamaraw_file_destroy(f);
    if(ctx)lamaraw_context_destroy(ctx);
    return fail;
}
int main(void){
    for(int mode=0;mode<4;++mode)for(int le=0;le<2;++le)for(int b=0;b<2;++b)
        if(one(mode,le,b?3u*1024u*1024u:0)){
            fprintf(stderr,"PEF ABI failure mode=%d II=%d budget=%d\n",mode,le,b);return 1;
        }
    puts("Pentax PEF ABI: eight endian/MakerNote fixtures exact, both output paths, bounded memory, truncated entropy and table rejection");
    return 0;
}
#endif
