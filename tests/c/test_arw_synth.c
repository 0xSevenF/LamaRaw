/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independently generate a Sony TIFF CFA fixture in C; verify both ABI paths.
 * No physical camera image is embedded in this test.
 */
#include "lamaraw.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { W=32,H=16,N=W*H,START=200 };
static void p16(uint8_t *b,size_t p,uint16_t x){b[p]=(uint8_t)x;b[p+1]=(uint8_t)(x>>8);}
static void p32(uint8_t *b,size_t p,uint32_t x){p16(b,p,(uint16_t)x);p16(b,p+2,(uint16_t)(x>>16));}
static void entry(uint8_t *b,size_t p,uint16_t tag,uint16_t type,uint32_t count,uint32_t v){
    p16(b,p,tag);p16(b,p+2,type);p32(b,p+4,count);p32(b,p+8,v);
}
/* Pack each bit separately: independent of the decoder's split u64 extraction. */
static void bits(uint8_t *p,unsigned bit,unsigned count,unsigned v){
    for(unsigned i=0;i<count;++i)if((v>>i)&1u)p[(bit+i)/8]|=(uint8_t)(1u<<((bit+i)%8));
}
static const unsigned ranges[]={0,127,128,255,256,511,512,1023,1024,1700};
static unsigned lo(unsigned block){return 37+block%67;}
static unsigned hi(unsigned block){return lo(block)+ranges[block%10];}
static unsigned imax(unsigned block){return (block*7+3)%16;}
static unsigned imin(unsigned block){return (imax(block)+1+block%15)%16;}
static unsigned step(unsigned block,unsigned s){return (block*19+s*11+7)%128;}
static unsigned shift_for(unsigned range){
    return range>=1024?4:range>=512?3:range>=256?2:range>=128?1:0;
}
static unsigned curve(unsigned code){
    unsigned value=0;
    for(unsigned x=1;x<=code*2;++x){
        value+=x<=100?1u:x<=500?2u:x<=1000?4u:x<=2000?8u:16u;
    }
    return value>65535?65535:value;
}
static unsigned nonlinear_pixel(unsigned i){
    unsigned row=i/W, col=i%W, block=row*2+(col%2), pos=col/2;
    if(pos==imax(block))return curve(hi(block));
    if(pos==imin(block))return curve(lo(block));
    unsigned s=pos-(pos>imax(block))-(pos>imin(block));
    unsigned v=lo(block)+(step(block,s)<<shift_for(hi(block)-lo(block)));
    return curve(v>2047?2047:v);
}
static size_t make(uint8_t*b,int mode){
    memset(b,0,START+2*N);
    size_t bytes=(mode==0||mode==4)?2*N:mode==1?3*N/2:N;
    b[0]=b[1]='I';p16(b,2,42);p32(b,4,8);
    p16(b,8,3);entry(b,10,271,2,5,50);entry(b,22,272,2,5,56);entry(b,34,330,4,1,64);
    memcpy(b+50,"SONY",4);memcpy(b+56,"TEST",4);
    if(mode==4){entry(b,22,272,2,7,56);memcpy(b+56,"DSC-R1",6);}
    p16(b,64,10);
    entry(b,66,254,4,1,0);entry(b,78,256,4,1,W);entry(b,90,257,4,1,H);
    entry(b,102,258,3,1,(mode==0||mode==4)?14:12);entry(b,114,259,3,1,(mode==0||mode==4)?1:32767);
    entry(b,126,262,3,1,32803);entry(b,138,273,4,1,START);entry(b,150,279,4,1,(uint32_t)bytes);
    entry(b,162,33422,1,4,0x02010100u);entry(b,174,0x7010,3,4,192);
    for(unsigned i=0;i<4;++i)p16(b,192+i*2,16380);
    if(mode==0){for(unsigned i=0;i<N;++i)p16(b,START+2*i,(uint16_t)i);}
    else if(mode==1){
        for(unsigned i=0;i<N/2;++i){unsigned a=2*i,c=a+1;size_t p=START+3*i;
            b[p]=(uint8_t)a;b[p+1]=(uint8_t)((a>>8)|((c&15)<<4));b[p+2]=(uint8_t)(c>>4);}
    } else if(mode==3){
        const uint16_t knots[]={400,2000,4000,8000};
        for(unsigned i=0;i<4;++i)p16(b,192+2*i,knots[i]);
        for(unsigned i=0;i<N/16;++i){
            uint8_t *p=b+START+i*16;
            bits(p,0,11,hi(i));bits(p,11,11,lo(i));
            bits(p,22,4,imax(i));bits(p,26,4,imin(i));
            for(unsigned j=0;j<14;++j)bits(p,30+7*j,7,step(i,j));
        }
    } else if(mode==4){
        for(unsigned i=0;i<N;++i){unsigned v=(i*31)%16384;b[START+2*i]=(uint8_t)(v>>8);b[START+2*i+1]=(uint8_t)v;}
    } else{
        for(unsigned i=0;i<N/16;++i){unsigned delta=(i*16/W)%32;
            p32(b,START+i*16,(100+delta)|((50+delta)<<11)|(1u<<26));}
    }
    return START+bytes;
}
static int one(int mode,uint64_t budget){
    uint8_t src[START+2*N],bytes[2*N];
    uint16_t typed[N];
    size_t count=make(src,mode);
    lamaraw_context c=lamaraw_context_create(0,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=c?lamaraw_open_memory(c,src,count):0;
    int result=1;
    if(!f||lamaraw_file_width(f)!=W||lamaraw_file_height(f)!=H||lamaraw_file_cpp(f)!=1)goto done;
    uint32_t nr=0,nc=0;uint8_t cfa[4]={0};
    if(lamaraw_file_cfa(f,&nr,&nc,cfa,4)||nr!=2||nc!=2||cfa[0]!=0||cfa[1]!=1||cfa[2]!=1||cfa[3]!=2)goto done;
    if(lamaraw_decode(f,0,0,0,0,bytes,sizeof bytes)!=LAMARAW_OK||
       lamaraw_decode_u16_v1(f,0,0,0,0,0,typed,N)!=LAMARAW_OK||lamaraw_check_trap())goto done;
    for(unsigned i=0;i<N;++i){
        unsigned expected=mode==2?((i%W<2?200:100)+2*((i/W)%32)):mode==3?nonlinear_pixel(i):mode==4?(i*31)%16384:i;
        if(typed[i]!=expected||((uint32_t)bytes[2*i]|((uint32_t)bytes[2*i+1]<<8))!=expected)goto done;
    }
    if(lamaraw_decode_u16_v1(f,0,0,0,0,0,typed,N-1)==LAMARAW_OK||lamaraw_check_trap())goto done;
    result=0;
done:
    if(f)lamaraw_file_destroy(f);
    if(c)lamaraw_context_destroy(c);
    return result;
}
int main(void){
    for(int i=0;i<5;++i){
        if(one(i,0)||one(i,3u*1024u*1024u)){
            fprintf(stderr,"Sony ABI synthetic mode %d failed\n",i);return 1;
        }
    }
    puts("Sony ABI: five synthetic modes, nonlinear curves/steps and BE16, both output buffers, unlimited and bounded memory exact");
    return 0;
}
