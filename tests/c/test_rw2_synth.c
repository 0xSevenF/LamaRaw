/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independent Panasonic V4 generated packet and container oracle.
 * No actual camera data. Compile a second time with RW2_NATIVE_ONLY for
 * direct native boundary and mutation checks (also with sanitizers).
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef RW2_NATIVE_ONLY
#include "lamaraw.h"
#endif
enum { W=112, SHORT_H=128, LONG_H=1153, SAMPLES=14336, CHUNK=16384,
       START=512, N=W*LONG_H, MAX=START+10*CHUNK };
static void le16(uint8_t*d,size_t p,uint16_t v){d[p]=(uint8_t)v;d[p+1]=(uint8_t)(v>>8);}
static void le32(uint8_t*d,size_t p,uint32_t v){le16(d,p,(uint16_t)v);le16(d,p+2,(uint16_t)(v>>16));}
static void entry(uint8_t*d,size_t p,uint16_t tag,uint16_t ty,uint32_t count,uint32_t v){
    le16(d,p,tag);le16(d,p+2,ty);le32(d,p+4,count);le32(d,p+8,v);
}
/* Independent bit-at-a-time encoder writes logical packet bit MSB first
 * into its reversed bytes, then rotates the byte address. Not the decoder's
 * two-word shift/rotation algorithm. */
static void bits(uint8_t*chunk,unsigned k,unsigned *pos,unsigned v,unsigned n){
    for(unsigned b=0;b<n;++b,++*pos){
        unsigned logical=k*16+15-*pos/8;
        unsigned stored=(logical+8184)%CHUNK;
        chunk[stored]|=(uint8_t)(((v>>(n-1-b))&1u)<<(7-*pos%8));
    }
}
static void pack(uint8_t*chunk,unsigned k,unsigned index,uint16_t*out){
    unsigned pos=0,mode=index%5;
    unsigned a=mode==4?4090:1024+(index%127),b=mode==4?4092:1410+(index%151);
    unsigned val[2]={0,0};
    for(unsigned i=0;i<14;++i){
        unsigned q=i%2,v=0;
        if(i%3==2)bits(chunk,k,&pos,mode==1?3:mode==3?2:0,2);
        if(mode==2){
            // Both channels remain zero until mandatory late seeds.
            if(i<12)bits(chunk,k,&pos,0,8);
            else {v=q?b:a;bits(chunk,k,&pos,v>>4,8);bits(chunk,k,&pos,v&15,4);}
        }else if(i<2){
            v=q?b:a;bits(chunk,k,&pos,v>>4,8);bits(chunk,k,&pos,v&15,4);
        }else if(mode==1){
            // Every nonzero shift-4 code replaces high 8 bits, preserving low nibble.
            unsigned j=40+(i+index)%51;bits(chunk,k,&pos,j,8);
            v=(val[q]&15)+16*j;
        }else if(mode==4){
            // A nominally 12-bit packet can contain predicted values above white.
            bits(chunk,k,&pos,255,8);v=val[q]+127;
        }else if(mode==3){
            // Diff code zero leaves both predictors unchanged for any shift.
            bits(chunk,k,&pos,0,8);v=val[q];
        }else{
            // Shift 0 and 129/127 codes increment/decrement the previous sample.
            unsigned j=i%4<2?129:127;bits(chunk,k,&pos,j,8);
            v=(unsigned)((int)val[q]+(j==129?1:-1));
        }
        val[q]=v;if(out)out[i]=(uint16_t)v;
    }
    if(pos!=128){fprintf(stderr,"bad generator: %u bits\n",pos);exit(2);}
}
static size_t fixture(uint8_t*d,uint16_t*expect,unsigned h,unsigned phase){
    unsigned total=W*h, chunks=(total+SAMPLES-1)/SAMPLES;
    size_t n=START+chunks*CHUNK;
    memset(d,0,n);
    d[0]=d[1]='I';le16(d,2,85);le32(d,4,24);le16(d,24,21);
    unsigned tags[]={2,3,9,10,11,45,271,0x118,0x1c,0x1d,0x1e,0x24,0x25,0x26,0x2f,0x30,0x31,0x32,0x0e,0x0f,0x10};
    unsigned tys[]={3,3,3,3,3,3,2,4,3,3,3,3,3,3,3,3,3,3,3,3,3};
    unsigned counts[]={1,1,1,1,1,1,10,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
    unsigned vals[]={W,h,phase,12,34316,4,300,START,128,128,128,607,256,416,4,8,h-4,W-8,4095,4095,4095};
    for(unsigned t=0;t<21;++t)entry(d,26+t*12,(uint16_t)tags[t],(uint16_t)tys[t],counts[t],vals[t]);
    memcpy(d+300,"Panasonic",9);
    for(unsigned c=0;c<chunks;++c)for(unsigned k=0;k<1024;++k){
        unsigned j=c*1024+k;
        uint16_t*dst=j<total/14?expect+j*14:NULL;
        pack(d+START+c*CHUNK,k,j,dst);
    }
    return n;
}
#ifdef RW2_NATIVE_ONLY
struct lamaraw_rw2_borrow { uint16_t *data; size_t len; };
extern int32_t lamaraw_rw2_decode_chunks(const uint8_t*,size_t,const struct lamaraw_rw2_borrow*,uint64_t);
#ifdef RW2_COMPARE_GENERIC
extern int32_t lamaraw_rw2_decode_chunks_generic(const uint8_t*,size_t,const struct lamaraw_rw2_borrow*,uint64_t);
#endif
int main(void){
    uint8_t*d=malloc(MAX);uint16_t*expect=malloc(N*2),*out=malloc((N+2)*2);
    if(!d||!expect||!out)return 1;
    size_t n=fixture(d,expect,LONG_H,1);
    out[0]=out[N+1]=0xcafe;
    struct lamaraw_rw2_borrow b={out+1,N};
    if(!lamaraw_rw2_decode_chunks(d+START,n-START,&b,0) ||
       memcmp(out+1,expect,N*2) || out[0]!=0xcafe || out[N+1]!=0xcafe)return 1;
    if(lamaraw_rw2_decode_chunks(d+START,n-START-1,&b,0) ||
       lamaraw_rw2_decode_chunks(d+START,CHUNK,&b,N) ||
       lamaraw_rw2_decode_chunks(d+START,CHUNK,&b,14))return 1;
    #ifdef RW2_COMPARE_GENERIC
    uint16_t *reference=malloc(2*SAMPLES);
    if(!reference)return 1;
    struct lamaraw_rw2_borrow generic={reference,SAMPLES};
    #endif
    for(unsigned i=0;i<1200;++i){
        unsigned at=(i*7919u+8180u)%CHUNK;
        d[START+at]^=(uint8_t)(1u<<(i%8));
        #ifdef RW2_COMPARE_GENERIC
        int fast=lamaraw_rw2_decode_chunks(d+START,CHUNK,&b,0);
        int slow=lamaraw_rw2_decode_chunks_generic(d+START,CHUNK,&generic,0);
        if(fast!=slow || (fast && memcmp(out+1,reference,2*SAMPLES)))return 1;
        #else
        (void)lamaraw_rw2_decode_chunks(d+START,CHUNK,&b,0);
        #endif
        if(out[0]!=0xcafe || out[N+1]!=0xcafe)return 1;
        d[START+at]^=(uint8_t)(1u<<(i%8));
    }
    #ifdef RW2_COMPARE_GENERIC
    free(reference);
    puts("Panasonic V4 fast/generic: 1200 full mutated chunks bit-exact");
    #endif
    free(d);free(expect);free(out);
    puts("Panasonic V4 native: 1200 mutated packet cases, exact rotation and short final group, native bounds and canaries intact");
    return 0;
}
#else
static int one(unsigned h,unsigned phase,uint64_t budget){
    unsigned total=W*h;
    uint8_t*d=malloc(MAX),*bytes=malloc(2*total+2);
    uint16_t*expect=malloc(2*total),*typed=malloc(2*total+2);
    if(!d||!bytes||!expect||!typed)return 1;
    size_t n=fixture(d,expect,h,phase);
    if(!budget && h==SHORT_H && phase==1){
        FILE *fp=fopen("build/rw2-synthetic.rw2","wb");
        if(!fp)return 1;
        size_t wr=fwrite(d,1,n,fp);int cl=fclose(fp);
        if(wr!=n||cl)return 1;
    }
    lamaraw_context ctx=lamaraw_context_create(0,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=ctx?lamaraw_open_memory(ctx,d,n):0;
    unsigned rows=0,cols=0;uint8_t cfa[4];
    static const uint8_t phases[4][4]={{0,1,1,2},{1,0,2,1},{1,2,0,1},{2,1,1,0}};
    int fail=1;
    if(!f||lamaraw_file_width(f)!=W||lamaraw_file_height(f)!=h||lamaraw_file_cpp(f)!=1||
       lamaraw_file_bits(f)!=12||lamaraw_file_white(f)!=4095||
       lamaraw_file_cfa(f,&rows,&cols,cfa,4)||rows!=2||cols!=2||memcmp(cfa,phases[phase-1],4))goto done;
    uint32_t x=0,y=0,cw=0,ch=0;
    uint8_t wb[16];
    static const uint8_t wb_known[16]={95,2,0,0,0,1,0,0,0,1,0,0,160,1,0,0};
    if(lamaraw_file_crop(f,&x,&y,&cw,&ch)!=LAMARAW_OK||x!=8||y!=4||cw!=W-16||ch!=h-8||
       lamaraw_file_camera_wb_v1(f,wb,sizeof wb)!=4||memcmp(wb,wb_known,16))goto done;
    for(unsigned j=0;j<4;j++)if(lamaraw_file_black(f,j)!=143)goto done;
    typed[total]=0xcafe;bytes[2*total]=0xca;bytes[2*total+1]=0xfe;
    if(lamaraw_decode(f,0,0,0,0,bytes,2*total+2)!=LAMARAW_OK||
       lamaraw_decode_u16_v1(f,0,0,0,0,0,typed,total+1)!=LAMARAW_OK||lamaraw_check_trap())goto done;
    if(memcmp(typed,expect,2*total)||typed[total]!=0xcafe||bytes[2*total]!=0xca||bytes[2*total+1]!=0xfe)goto done;
    for(unsigned i=0;i<total;i++)if(((unsigned)bytes[2*i]|(unsigned)bytes[2*i+1]<<8)!=expect[i])goto done;
    if(lamaraw_decode_u16_v1(f,0,0,0,0,0,typed,total-1)==LAMARAW_OK||lamaraw_check_trap())goto done;
    lamaraw_file_destroy(f);f=0;
    le16(d,26+8*12+8,127);le16(d,26+12*12+8,0);le16(d,26+16*12+8,h+1);
    f=lamaraw_open_memory(ctx,d,n);
    if(!f||lamaraw_file_black(f,0)!=0||lamaraw_file_camera_wb_v1(f,wb,sizeof wb)!=0||
       lamaraw_file_crop(f,&x,&y,&cw,&ch)==LAMARAW_OK)goto done;
    lamaraw_file_destroy(f);f=0;
    f=lamaraw_open_memory(ctx,d,n-1);if(f||lamaraw_check_trap())goto done;
    le32(d,26+7*12+8,START-200);
    f=lamaraw_open_memory(ctx,d,n);if(f||lamaraw_check_trap())goto done;
    le32(d,26+7*12+8,START);le16(d,26+5*12+8,5);
    f=lamaraw_open_memory(ctx,d,n);if(f||lamaraw_check_trap())goto done;
    fail=0;
done:
    if(f)lamaraw_file_destroy(f);
    if(ctx)lamaraw_context_destroy(ctx);
    free(d);free(bytes);free(expect);free(typed);return fail;
}
int main(void){
    for(unsigned phase=1;phase<=4;++phase)for(unsigned big=0;big<2;++big)for(unsigned b=0;b<2;++b)
        if(one(big?LONG_H:SHORT_H,phase,b?4u*1024u*1024u:0)){
            fprintf(stderr,"Panasonic V4 ABI failed phase=%u long=%u budget=%u\n",phase,big,b);return 1;
        }
    puts("Panasonic V4 ABI: four Bayer phases, full/partial final chunks, zero/shift/delta packets, both outputs and budgets exact");
    return 0;
}
#endif
