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

#define CR3_TEST_BLOB_SIZE 32768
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

/* Synthetic burst tables independent of the two-track fixture. Two valid
 * native frames share one CRAW description. Exercise one or two chunks,
 * and variable or fixed stsz; malformed table fields cannot select pixels. */
struct burst_offsets {size_t desc_count,fixed,count,sizes,first,per,desc,offsets,entry,coded;};
static struct burst_offsets burst_track(unsigned two_chunks,unsigned fixed){
    struct burst_offsets pos={0};
    size_t t=begin(0x7472616b),md=begin(0x6d646961),mi=begin(0x6d696e66),st=begin(0x7374626c);
    size_t stsd=begin(0x73747364);put32(0);pos.desc_count=n;put32(1);
    size_t craw=begin(0x43524157);pos.entry=n+24;
    for(unsigned i=0;i<82;i++)put8(i==25||i==27?2:0);
    size_t cmp=begin(0x434d5031);put32(0);put16(256);put16(0);pos.coded=n;
    for(unsigned i=0;i<4;i++)put32(4);
    put8(14);put8(64);put8(0);put8(0);put32(108);end(cmp);end(craw);end(stsd);
    size_t stsz=begin(0x7374737a);put32(0);pos.fixed=n;put32(fixed?112:0);pos.count=n;put32(2);
    if(!fixed){pos.sizes=n;put32(112);put32(112);}end(stsz);
    size_t stsc=begin(0x73747363);put32(0);put32(1);pos.first=n;put32(1);pos.per=n;put32(two_chunks?1:2);pos.desc=n;put32(1);end(stsc);
    size_t stco=begin(0x7374636f);put32(0);put32(two_chunks?2:1);pos.offsets=n;put32(0);if(two_chunks)put32(0);end(stco);
    end(st);end(mi);end(md);end(t);return pos;
}
static int bad_frame(lamaraw_context ctx){
    uint32_t shape[5]={0};uint16_t out[16]={0};
    return lamaraw_cr3_memory_frame_info_v1(ctx,blob,n,0,shape,5)!=LAMARAW_OK&&
           lamaraw_decode_cr3_memory_frame_u16_v1(ctx,blob,n,0,out,16)!=LAMARAW_OK&&
           lamaraw_memory_info_v1(ctx,blob,n,shape,4)!=LAMARAW_OK;
}
/* Raw C ranges must be rejected before the compiler constructs borrowing
 * slices; valid adjacent buffers stay disjoint and usable without copying. */
static int frame_pointer_guards(lamaraw_context ctx,uint64_t hash){
    uint32_t shape[6];uint16_t out[17];unsigned i;
    union {uint64_t align;unsigned char bytes[4096];} scratch;
    for(i=0;i<6;i++)shape[i]=0xCAFEu;
    for(i=0;i<17;i++)out[i]=0xCAFEu;
#define FRAME_INVALID(call) do {if((call)!=LAMARAW_ERR_INVALID_ARG||blood_last_trap_code())return 1;} while(0)
    FRAME_INVALID(lamaraw_cr3_memory_frame_info_v1(ctx,NULL,n,0,shape,5));
    FRAME_INVALID(lamaraw_cr3_memory_frame_info_v1(ctx,blob,n,0,NULL,5));
    FRAME_INVALID(lamaraw_cr3_memory_frame_info_v1(ctx,blob,0,0,shape,5));
    FRAME_INVALID(lamaraw_cr3_memory_frame_info_v1(ctx,blob,n,0,shape,0));
    FRAME_INVALID(lamaraw_cr3_memory_frame_info_v1(ctx,blob,SIZE_MAX,0,shape,5));
    FRAME_INVALID(lamaraw_cr3_memory_frame_info_v1(ctx,blob,n,0,shape,SIZE_MAX/sizeof(uint32_t)+1));
    FRAME_INVALID(lamaraw_cr3_memory_frame_info_v1(ctx,(const uint8_t*)(uintptr_t)(UINTPTR_MAX-3u),8,0,shape,5));
    FRAME_INVALID(lamaraw_cr3_memory_frame_info_v1(ctx,blob,n,0,(uint32_t*)(uintptr_t)(UINTPTR_MAX-3u),5));
    FRAME_INVALID(lamaraw_cr3_memory_frame_info_v1(ctx,blob,n,0,(uint32_t*)(scratch.bytes+1),5));
    FRAME_INVALID(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,NULL,n,0,out,16));
    FRAME_INVALID(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,blob,n,0,NULL,16));
    FRAME_INVALID(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,blob,0,0,out,16));
    FRAME_INVALID(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,blob,n,0,out,0));
    FRAME_INVALID(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,blob,SIZE_MAX,0,out,16));
    FRAME_INVALID(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,blob,n,0,out,SIZE_MAX/sizeof(uint16_t)+1));
    FRAME_INVALID(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,(const uint8_t*)(uintptr_t)(UINTPTR_MAX-3u),8,0,out,16));
    FRAME_INVALID(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,blob,n,0,(uint16_t*)(uintptr_t)(UINTPTR_MAX-1u),16));
    FRAME_INVALID(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,blob,n,0,(uint16_t*)(scratch.bytes+1),16));
    for(i=0;i<6;i++)if(shape[i]!=0xCAFEu)return 1;
    for(i=0;i<17;i++)if(out[i]!=0xCAFEu)return 1;
    memcpy(scratch.bytes,blob,n);
    FRAME_INVALID(lamaraw_cr3_memory_frame_info_v1(ctx,scratch.bytes,n,0,(uint32_t*)scratch.bytes,5));
    FRAME_INVALID(lamaraw_cr3_memory_frame_info_v1(ctx,scratch.bytes,n,0,(uint32_t*)(scratch.bytes+4),5));
    FRAME_INVALID(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,scratch.bytes,n,0,(uint16_t*)scratch.bytes,16));
    FRAME_INVALID(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,scratch.bytes,n,0,(uint16_t*)(scratch.bytes+2),16));
    if(memcmp(scratch.bytes,blob,n))return 1;
    memcpy(scratch.bytes+4,blob,n);
    FRAME_INVALID(lamaraw_cr3_memory_frame_info_v1(ctx,scratch.bytes+4,n,0,(uint32_t*)scratch.bytes,5));
    FRAME_INVALID(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,scratch.bytes+4,n,0,(uint16_t*)scratch.bytes,16));
    if(memcmp(scratch.bytes+4,blob,n))return 1;
#undef FRAME_INVALID
    /* Exact adjacency in both directions. */
    uint32_t *s=(uint32_t*)scratch.bytes;
    memcpy(scratch.bytes+5*sizeof(*s),blob,n);
    if(lamaraw_cr3_memory_frame_info_v1(ctx,scratch.bytes+5*sizeof(*s),n,0,s,5)||s[0]!=4||s[1]!=4||s[2]!=1||s[3]!=14||s[4]!=2||memcmp(scratch.bytes+5*sizeof(*s),blob,n))return 1;
    size_t pad=(4-n%4)%4;uint8_t *input=scratch.bytes+pad;s=(uint32_t*)(input+n);
    memcpy(input,blob,n);
    if(lamaraw_cr3_memory_frame_info_v1(ctx,input,n,0,s,5)||s[0]!=4||s[1]!=4||s[4]!=2||memcmp(input,blob,n))return 1;
    uint16_t *d=(uint16_t*)scratch.bytes;
    memcpy(scratch.bytes+16*sizeof(*d),blob,n);
    if(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,scratch.bytes+16*sizeof(*d),n,0,d,16)||fnv(d,16)!=hash||memcmp(scratch.bytes+16*sizeof(*d),blob,n))return 1;
    pad=(2-n%2)%2;input=scratch.bytes+pad;d=(uint16_t*)(input+n);memcpy(input,blob,n);
    if(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,input,n,1,d,16)||fnv(d,16)!=hash||memcmp(input,blob,n))return 1;
    lamaraw_context limited=lamaraw_context_create(1,1024,0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!limited)return 1;
    int rc=lamaraw_cr3_memory_frame_info_v1(limited,blob,n,0,shape,5);
    int rd=lamaraw_decode_cr3_memory_frame_u16_v1(limited,blob,n,0,out,16);
    lamaraw_context_destroy(limited);
    if(rc!=LAMARAW_ERR_LIMIT||rd!=LAMARAW_ERR_LIMIT)return 1;
    for(i=0;i<6;i++)if(shape[i]!=0xCAFEu)return 1;
    for(i=0;i<17;i++)if(out[i]!=0xCAFEu)return 1;
    return 0;
}
static int burst_verify(unsigned separate,unsigned fixed,uint64_t hash){
    n=0;size_t f=begin(0x66747970);put32(0x63727820);put32(0);put32(0x63727820);end(f);
    size_t m=begin(0x6d6f6f76);struct burst_offsets at=burst_track(separate,fixed);end(m);
    size_t md=begin(0x6d646174),start=n;patch32(at.offsets,(uint32_t)start);sample();
    if(separate){patch32(at.offsets+4,(uint32_t)n);}
    sample();end(md);
    lamaraw_context ctx=lamaraw_context_create(1,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!ctx)return 1;
    int rc=1;uint32_t s[6]={0,0,0,0,0,0xcafe};uint16_t out[17]={0};out[16]=0xcafe;
    for(unsigned i=0;i<2;i++){
        if(lamaraw_cr3_memory_frame_info_v1(ctx,blob,n,i,s,6)||s[0]!=4||s[1]!=4||s[2]!=1||s[3]!=14||s[4]!=2||s[5]!=0xcafe)goto done;
        if(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,blob,n,i,out,17)||fnv(out,16)!=hash||out[16]!=0xcafe)goto done;
    }
    if(lamaraw_cr3_memory_frame_info_v1(ctx,blob,n,2,s,5)==LAMARAW_OK||
       lamaraw_cr3_memory_frame_info_v1(ctx,blob,n,0,s,4)==LAMARAW_OK||
       lamaraw_decode_cr3_memory_frame_u16_v1(ctx,blob,n,0,out,15)==LAMARAW_OK||
       lamaraw_cr3_memory_image_info_v1(ctx,blob,n,0,s,5)==LAMARAW_OK||
       lamaraw_decode_cr3_memory_image_u16_v1(ctx,blob,n,0,out,16)==LAMARAW_OK)goto done;
    if(lamaraw_memory_info_v1(ctx,blob,n,s,4)||s[0]!=4||s[1]!=4||s[2]!=1||
       lamaraw_decode_memory_u16_v1(ctx,blob,n,out,16)||fnv(out,16)!=hash||out[16]!=0xcafe)goto done;
    if(!separate&&!fixed&&frame_pointer_guards(ctx,hash))goto done;
    patch32(at.count,3);if(!bad_frame(ctx))goto done;patch32(at.count,2);
    patch32(at.desc_count,2);if(!bad_frame(ctx))goto done;patch32(at.desc_count,1);
    patch32(at.first,0);if(!bad_frame(ctx))goto done;patch32(at.first,1);
    patch32(at.desc,2);if(!bad_frame(ctx))goto done;patch32(at.desc,1);
    patch32(at.per,3);if(!bad_frame(ctx))goto done;patch32(at.per,separate?1:2);
    patch32(at.offsets,(uint32_t)(n+1));if(!bad_frame(ctx))goto done;patch32(at.offsets,(uint32_t)start);
    if(separate){patch32(at.offsets+4,(uint32_t)start);if(!bad_frame(ctx))goto done;patch32(at.offsets+4,(uint32_t)(start+112));}
    if(!fixed){patch32(at.sizes,0);if(!bad_frame(ctx))goto done;patch32(at.sizes,112);}
    if(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,blob,n,1,out,16)||fnv(out,16)!=hash)goto done;
    rc=0;
 done:lamaraw_context_destroy(ctx);return rc;
}

/* Independent declared active dimensions identify the native RAW track.
 * A malformed large-track CMP1 must not make the smaller preview win. */
static int burst_no_proxy(void){
    n=0;size_t f=begin(0x66747970);put32(0x63727820);put32(0);put32(0x63727820);end(f);
    size_t m=begin(0x6d6f6f76);struct burst_offsets preview=burst_track(0,0),raw=burst_track(0,0);end(m);
    size_t md=begin(0x6d646174);patch32(preview.offsets,(uint32_t)n);sample();sample();patch32(raw.offsets,(uint32_t)n);sample();sample();end(md);
    patch16(raw.entry,4);patch16(raw.entry+2,4);
    lamaraw_context ctx=lamaraw_context_create(1,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!ctx)return 1;
    int rc=1;uint32_t shape[5]={0};
    if(lamaraw_cr3_memory_frame_info_v1(ctx,blob,n,0,shape,5)||shape[0]!=4||shape[1]!=4)goto done;
    for(unsigned i=0;i<2;i++){
        /* Zero or nonzero too-small width; preview remains valid. */
        patch32(raw.coded,i*2);if(!bad_frame(ctx))goto done;
        patch32(raw.coded,4);
    }
    /* Rename or truncate the independently larger CMP1, leaving the
     * smaller CRAW preview candidate intact. Neither API may demote RAW. */
    patch32(raw.coded-12,0x66726565);if(!bad_frame(ctx))goto done;
    patch32(raw.coded-12,0x434d5031);
    patch32(raw.coded-16,8);if(!bad_frame(ctx))goto done;
    patch32(raw.coded-16,40);
    patch16(raw.entry,0);if(!bad_frame(ctx))goto done;
    patch16(raw.entry,4);
    patch16(raw.entry,2);patch16(raw.entry+2,2);if(!bad_frame(ctx))goto done;
    rc=0;
 done:lamaraw_context_destroy(ctx);return rc;
}

/* Two independently distinct CTMD samples paired by index. */
#define CTMD_BYTES (46u+3778u*2u)
static void le16_at(size_t p,unsigned v){blob[p]=(uint8_t)v;blob[p+1]=(uint8_t)(v>>8);}
static void le32_at(size_t p,uint32_t v){le16_at(p,v);le16_at(p+2,v>>16);}
static void color_sample(unsigned k){
    size_t p=n;for(unsigned i=0;i<CTMD_BYTES;i++)put8(0);
    le32_at(p,CTMD_BYTES);le16_at(p+4,8);le32_at(p+12,CTMD_BYTES-12);le32_at(p+16,0x927c);
    blob[p+20]='I';blob[p+21]='I';le16_at(p+22,42);le32_at(p+24,8);le16_at(p+28,1);
    le16_at(p+30,0x4001);le16_at(p+32,3);le32_at(p+34,3778);le32_at(p+38,26);
    size_t v=p+46;le16_at(v,48);
    unsigned wb[4]={1800+100*k,1024,1024,1500+100*k};
    for(unsigned i=0;i<4;i++){le16_at(v+2*(0x69+i),wb[i]);le16_at(v+2*(0x16b+i),512+100*k);}
    le16_at(v+2*0x280,12000+100*k);le16_at(v+2*0x281,13000+100*k);
}
struct meta_pos {size_t count,offsets,description;};
static struct meta_pos ctmd_track(void){
    struct meta_pos out={0};size_t t=begin(0x7472616b),md=begin(0x6d646961),mi=begin(0x6d696e66),st=begin(0x7374626c);
    size_t sd=begin(0x73747364);put32(0);put32(1);size_t ct=begin(0x43544d44);put32(0);put32(1);end(ct);end(sd);
    size_t sz=begin(0x7374737a);put32(0);put32(CTMD_BYTES);out.count=n;put32(2);end(sz);
    size_t sc=begin(0x73747363);put32(0);put32(1);put32(1);put32(1);out.description=n;put32(1);end(sc);
    size_t co=begin(0x7374636f);put32(0);put32(2);out.offsets=n;put32(0);put32(0);end(co);
    end(st);end(mi);end(md);end(t);return out;
}
static int calibration_absent(lamaraw_context ctx,unsigned frame){
    uint32_t v[13];for(unsigned i=0;i<13;i++)v[i]=0xcafe;
    if(lamaraw_cr3_memory_frame_calibration_v1(ctx,blob,n,frame,v,13)||v[11]!=2||v[12]!=0xcafe||blood_last_trap_code())return 0;
    for(unsigned i=0;i<11;i++)if(v[i]!=0)return 0;
    return 1;
}
static int burst_calibration(void){
    n=0;size_t f=begin(0x66747970);put32(0x63727820);put32(0);put32(0x63727820);end(f);
    size_t m=begin(0x6d6f6f76);struct burst_offsets raw=burst_track(1,0);struct meta_pos meta=ctmd_track();end(m);
    size_t md=begin(0x6d646174),p0=n;patch32(raw.offsets,(uint32_t)n);sample();size_t m0=n;patch32(meta.offsets,(uint32_t)n);color_sample(0);
    size_t p1=n;patch32(raw.offsets+4,(uint32_t)n);sample();size_t m1=n;patch32(meta.offsets+4,(uint32_t)n);color_sample(1);end(md);
    lamaraw_context ctx=lamaraw_context_create(1,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!ctx)return 1;
    int rc=1;uint32_t v[13];
    for(unsigned k=0;k<2;k++){
        for(unsigned i=0;i<13;i++)v[i]=0xcafe;
        if(lamaraw_cr3_memory_frame_calibration_v1(ctx,blob,n,k,v,13)||v[0]!=15||v[11]!=2||v[12]!=0xcafe||blood_last_trap_code())goto done;
        for(unsigned i=1;i<5;i++)if(v[i]!=512+100*k)goto done;
        if(v[5]!=1800+100*k||v[6]!=1024||v[7]!=1024||v[8]!=1500+100*k||v[9]!=12000+100*k||v[10]!=13000+100*k)goto done;
    }
    /* The existing generic metadata path selects frame zero's own CTMD. */
    lamaraw_file file=lamaraw_open_memory(ctx,blob,n);if(!file)goto done;
    unsigned white=lamaraw_file_white(file),black=lamaraw_file_black(file,0);lamaraw_file_destroy(file);
    if(white!=13000||black!=512)goto done;
    for(unsigned i=0;i<13;i++)v[i]=0xcafe;
#define BAD_CAL(call) do {if((call)==LAMARAW_OK||blood_last_trap_code())goto done;}while(0)
    BAD_CAL(lamaraw_cr3_memory_frame_calibration_v1(ctx,blob,n,0,v,11));
    BAD_CAL(lamaraw_cr3_memory_frame_calibration_v1(ctx,blob,n,2,v,13));
    BAD_CAL(lamaraw_cr3_memory_frame_calibration_v1(ctx,NULL,n,0,v,13));
    BAD_CAL(lamaraw_cr3_memory_frame_calibration_v1(ctx,blob,n,0,NULL,13));
    BAD_CAL(lamaraw_cr3_memory_frame_calibration_v1(ctx,blob,n,0,(uint32_t*)(blob+1),13));
    BAD_CAL(lamaraw_cr3_memory_frame_calibration_v1(ctx,blob,n,0,(uint32_t*)blob,13));
    BAD_CAL(lamaraw_cr3_memory_frame_calibration_v1(ctx,blob,SIZE_MAX,0,v,13));
    BAD_CAL(lamaraw_cr3_memory_frame_calibration_v1(ctx,blob,n,0,v,SIZE_MAX/4+1));
    for(unsigned i=0;i<13;i++)if(v[i]!=0xcafe)goto done;
#undef BAD_CAL
    patch32(meta.count,3);if(!calibration_absent(ctx,0)||!calibration_absent(ctx,1))goto done;patch32(meta.count,2);
    patch32(meta.description,2);if(!calibration_absent(ctx,0))goto done;patch32(meta.description,1);
    patch32(meta.offsets,(uint32_t)p0);if(!calibration_absent(ctx,0)||!calibration_absent(ctx,1))goto done;patch32(meta.offsets,(uint32_t)m0);
    patch32(meta.offsets,(uint32_t)p1);if(!calibration_absent(ctx,0)||!calibration_absent(ctx,1))goto done;patch32(meta.offsets,(uint32_t)m0);
    patch32(meta.offsets+4,(uint32_t)m0);if(!calibration_absent(ctx,0))goto done;patch32(meta.offsets+4,(uint32_t)m1);
    patch32(meta.offsets+4,(uint32_t)(n+1));if(!calibration_absent(ctx,1))goto done;patch32(meta.offsets+4,(uint32_t)m1);
    le32_at(m1,1);if(!calibration_absent(ctx,1))goto done;le32_at(m1,CTMD_BYTES);
    if(lamaraw_cr3_memory_frame_calibration_v1(ctx,blob,n,0,v,13)||v[0]!=15||v[5]!=1800)goto done;
    /* A second CTMD track is intrinsically ambiguous, regardless of bytes. */
    n=0;f=begin(0x66747970);put32(0x63727820);put32(0);put32(0x63727820);end(f);
    m=begin(0x6d6f6f76);raw=burst_track(1,0);meta=ctmd_track();struct meta_pos duplicate=ctmd_track();end(m);
    md=begin(0x6d646174);patch32(raw.offsets,(uint32_t)n);sample();patch32(meta.offsets,(uint32_t)n);patch32(duplicate.offsets,(uint32_t)n);color_sample(0);
    patch32(raw.offsets+4,(uint32_t)n);sample();patch32(meta.offsets+4,(uint32_t)n);patch32(duplicate.offsets+4,(uint32_t)n);color_sample(1);end(md);
    if(!calibration_absent(ctx,0)||!calibration_absent(ctx,1))goto done;
    uint16_t dst[17];dst[16]=0xcafe;
    if(lamaraw_decode_cr3_memory_frame_u16_v1(ctx,blob,n,1,dst,17)||dst[16]!=0xcafe||blood_last_trap_code())goto done;
    rc=0;
 done:lamaraw_context_destroy(ctx);return rc;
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
    if(lamaraw_cr3_memory_frame_info_v1(ctx,blob,n,0,shape,5)==LAMARAW_OK)return 1;
    lamaraw_context_destroy(ctx);
    puts("CR3 indexed limits, active/coded geometry, overlap, invalid index, short buffers and legacy primary: ok");
    if(burst_verify(0,0,hash)||burst_verify(1,0,hash)||burst_verify(0,1,hash)||burst_verify(1,1,hash)||burst_no_proxy()||burst_calibration())return 1;
    puts("CR3 burst variable/fixed stsz, one/multiple chunks, invalid counts/runs/description/offsets/overlap, distinct track API, pointer bounds and adjacency, paired native calibration, legacy frame zero: ok");return 0;
}
