/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Deterministic dual-track CR3 C ABI test. No camera photo required.
 * Optional physical proof: test_cr3_tracks file primary-fnv secondary-fnv
 * Flat CRX residual vector adapted from RAWmakase (MIT contributors).
 */
#include "lamaraw.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char blob[2048];
static size_t n;
static void put8(unsigned v){if(n>=sizeof blob)abort();blob[n++]=(unsigned char)v;}
static void put16(unsigned v){put8(v>>8);put8(v);}
static void put32(uint32_t v){put16(v>>16);put16(v);}
static void patch16(size_t off,unsigned v){if(off+2>n)abort();blob[off]=(unsigned char)(v>>8);blob[off+1]=(unsigned char)v;}
static void patch32(size_t off,uint32_t v){if(off+4>n)abort();blob[off]=(unsigned char)(v>>24);blob[off+1]=(unsigned char)(v>>16);blob[off+2]=(unsigned char)(v>>8);blob[off+3]=(unsigned char)v;}
static size_t begin(uint32_t tag){size_t at=n;put32(0);put32(tag);return at;}
static void end(size_t at){patch32(at,(uint32_t)(n-at));}
static void marker(unsigned mark,uint32_t size,uint32_t flags){put16(mark);put16(8);put32(size);put32(flags);}
static void sample(void){
    marker(65281,4,0);
    for(unsigned i=0;i<4;i++){marker(65282,1,i<<28);marker(65283,1,0);}
    for(unsigned i=0;i<4;i++)put8(30);
}
static size_t track(size_t *entry_dims,size_t *coded_dims){
    size_t t=begin(0x7472616b),mdia=begin(0x6d646961),minf=begin(0x6d696e66),stbl=begin(0x7374626c);
    size_t stsd=begin(0x73747364);put32(0);put32(1);
    size_t craw=begin(0x43524157);
    *entry_dims=n+24;
    for(unsigned i=0;i<82;i++)put8(i==25||i==27?4:0);
    size_t cmp=begin(0x434d5031);
    *coded_dims=n+8;
    put32(0);put16(256);put16(0);
    for(unsigned i=0;i<4;i++)put32(4);
    put8(14);put8(64);put8(0);put8(0);put32(108);
    end(cmp);end(craw);end(stsd);
    size_t stsz=begin(0x7374737a);put32(0);put32(112);put32(1);end(stsz);
    size_t stco=begin(0x7374636f);put32(0);put32(1);size_t offset=n;put32(0);end(stco);
    end(stbl);end(minf);end(mdia);end(t);return offset;
}
static uint64_t fnv(const uint16_t *p,size_t len){
    uint64_t h=UINT64_C(14695981039346656037);
    for(size_t i=0;i<len;i++){h=(h^(p[i]&255u))*UINT64_C(1099511628211);h=(h^(p[i]>>8))*UINT64_C(1099511628211);}
    return h;
}
static int verify(const unsigned char *data,size_t len,uint64_t h0,uint64_t h1){
    lamaraw_context ctx=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    uint32_t shape[6]={0,0,0,0,0,0xCAFEu},other[5]={0};
    uint16_t *out=NULL; int rc=1;
    if(!ctx)goto done;
    if(lamaraw_cr3_memory_image_info_v1(ctx,data,len,0,shape,6)||shape[2]!=1||shape[4]!=2||shape[5]!=0xCAFEu)goto done;
    if(lamaraw_cr3_memory_image_info_v1(ctx,data,len,1,other,5)||memcmp(shape,other,5*sizeof *shape))goto done;
    if(lamaraw_cr3_memory_image_info_v1(ctx,data,len,2,other,5)==LAMARAW_OK||
       lamaraw_cr3_memory_image_info_v1(ctx,data,len,0,other,4)==LAMARAW_OK)goto done;
    if(!shape[0]||!shape[1]||shape[0]>SIZE_MAX/shape[1])goto done;
    size_t count=(size_t)shape[0]*shape[1]; if(count>SIZE_MAX/2-1)goto done;
    out=malloc((count+1)*sizeof *out); if(!out)goto done;
    out[count]=0xCAFEu;
    if(lamaraw_decode_memory_u16_v1(ctx,data,len,out,count)||fnv(out,count)!=h0)goto done;
    if(lamaraw_decode_cr3_memory_image_u16_v1(ctx,data,len,0,out,count+1)||fnv(out,count)!=h0||out[count]!=0xCAFEu)goto done;
    if(lamaraw_decode_cr3_memory_image_u16_v1(ctx,data,len,1,out,count+1)||fnv(out,count)!=h1||out[count]!=0xCAFEu)goto done;
    if(lamaraw_decode_cr3_memory_image_u16_v1(ctx,data,len,1,out,count-1)==LAMARAW_OK||
       lamaraw_decode_cr3_memory_image_u16_v1(ctx,data,len,2,out,count)==LAMARAW_OK)goto done;
    printf("CR3 indexed %ux%u count=%u primary=%016llx secondary=%016llx exact\n",shape[0],shape[1],shape[4],(unsigned long long)h0,(unsigned long long)h1);
    rc=0;
done: free(out); if(ctx)lamaraw_context_destroy(ctx); if(rc)fputs("CR3 indexed C ABI verification failed\n",stderr);return rc;
}
int main(int argc,char **argv){
    if(argc==4){
        FILE *fp=fopen(argv[1],"rb");if(!fp)return 2;
        if(fseek(fp,0,SEEK_END)){fclose(fp);return 2;} long size=ftell(fp);
        if(size<=0||fseek(fp,0,SEEK_SET)){fclose(fp);return 2;}
        unsigned char *data=malloc((size_t)size);if(!data){fclose(fp);return 2;}
        if(fread(data,1,(size_t)size,fp)!=(size_t)size){fclose(fp);free(data);return 2;}
        fclose(fp);int rc=verify(data,(size_t)size,strtoull(argv[2],0,16),strtoull(argv[3],0,16));free(data);return rc;
    }
    if(argc!=1)return 2;
    size_t f=begin(0x66747970);put32(0x63727820);put32(0);put32(0x63727820);end(f);
    size_t entry0,entry1,coded0,coded1;
    size_t m=begin(0x6d6f6f76);size_t o0=track(&entry0,&coded0),o1=track(&entry1,&coded1);end(m);
    size_t md=begin(0x6d646174);size_t start=n;patch32(o0,(uint32_t)n);sample();patch32(o1,(uint32_t)n);sample();end(md);
    uint16_t expected[16];for(unsigned i=0;i<16;i++)expected[i]=8193;
    uint64_t hash=fnv(expected,16);
    if(verify(blob,n,hash,hash))return 1;
    lamaraw_context limited=lamaraw_context_create(1,1024,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    uint32_t shape[5]={0};if(!limited)return 1;
    if(lamaraw_cr3_memory_image_info_v1(limited,blob,n,0,shape,5)==LAMARAW_OK)return 1;
    lamaraw_context_destroy(limited);
    lamaraw_context ctx=lamaraw_context_create(1,33554432,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    uint16_t out[16];if(!ctx)return 1;
    if(lamaraw_decode_cr3_memory_image_u16_v1(ctx,blob,n,1,out,16)||fnv(out,16)!=hash)return 1;
    /* Valid cropped sample-entry dimensions are smaller than equal coded RAWs. */
    patch16(entry0,2);patch16(entry0+2,2);patch16(entry1,2);patch16(entry1+2,2);
    if(verify(blob,n,hash,hash))return 1;
    /* A differing active rectangle cannot silently hide an equal coded track. */
    patch16(entry1,4);
    if(lamaraw_cr3_memory_image_info_v1(ctx,blob,n,0,shape,5)==LAMARAW_OK||
       lamaraw_decode_cr3_memory_image_u16_v1(ctx,blob,n,1,out,16)==LAMARAW_OK)return 1;
    patch16(entry1,2);
    /* Reject entry dimensions exceeding coded bounds, or zero. */
    patch16(entry0,6);patch16(entry1,6);
    if(lamaraw_cr3_memory_image_info_v1(ctx,blob,n,0,shape,5)==LAMARAW_OK)return 1;
    patch16(entry0,2);patch16(entry1,0);
    if(lamaraw_cr3_memory_image_info_v1(ctx,blob,n,0,shape,5)==LAMARAW_OK)return 1;
    patch16(entry1,2);
    /* Equal active dimensions do not make different coded dimensions equal. */
    patch32(coded1,6);
    if(lamaraw_cr3_memory_image_info_v1(ctx,blob,n,0,shape,5)==LAMARAW_OK||
       lamaraw_decode_cr3_memory_image_u16_v1(ctx,blob,n,1,out,16)==LAMARAW_OK)return 1;
    patch32(coded1,4);patch32(coded0,4);
    if(lamaraw_decode_memory_u16_v1(ctx,blob,n,out,16)||fnv(out,16)!=hash)return 1;
    patch16(entry0,4);patch16(entry0+2,4);patch16(entry1,4);patch16(entry1+2,4);
    patch32(o1,(uint32_t)start); /* overlapping secondary must not become another image */
    if(lamaraw_cr3_memory_image_info_v1(ctx,blob,n,0,shape,5)==LAMARAW_OK||
       lamaraw_decode_cr3_memory_image_u16_v1(ctx,blob,n,1,out,16)==LAMARAW_OK)return 1;
    if(lamaraw_decode_memory_u16_v1(ctx,blob,n,out,16)||fnv(out,16)!=hash)return 1; /* old primary remains exact */
    lamaraw_context_destroy(ctx);
    puts("CR3 indexed limits, active/coded geometry, overlap, invalid index, short buffers and legacy primary: ok");return 0;
}
