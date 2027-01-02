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

#include "fixture_cr3_tracks.h"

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
    size_t m=begin(0x6d6f6f76);size_t o0=track_with_dims(&entry0,&coded0),o1=track_with_dims(&entry1,&coded1);end(m);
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
