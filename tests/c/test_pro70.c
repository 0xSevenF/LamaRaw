/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independent packed CIFF fixture and actual C ABI checks.
 * No args: generated full frame. Optional physical fixture (verify SHA first)
 * and a pinned reference native-u16 LE dump path for exact byte comparison.
 */
#include "lamaraw.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define WIDTH 1552u
#define HEIGHT 1024u
#define SAMPLES ((size_t)WIDTH*HEIGHT)
#define RAW_BYTES ((SAMPLES*10u)/8u)
static void u16le(uint8_t*d,size_t p,uint16_t v){d[p]=(uint8_t)v;d[p+1]=(uint8_t)(v>>8);}
static void u32le(uint8_t*d,size_t p,uint32_t v){u16le(d,p,(uint16_t)v);u16le(d,p+2,(uint16_t)(v>>16));}
static void entry(uint8_t*d,size_t p,uint16_t tag,uint32_t len,uint32_t off){u16le(d,p,tag);u32le(d,p+2,len);u32le(d,p+6,off);}
static uint16_t sample(size_t i){return i%11u==0?0:i%13u==0?1023:(uint16_t)((i*37u+i/19u)&1023u);}
static uint8_t *generated(size_t *size){
    size_t root=26,m=root+RAW_BYTES,table=m+90;
    *size=table+26;
    uint8_t*d=(uint8_t*)calloc(*size,1);
    if(!d)return NULL;
    d[0]=d[1]='I';u32le(d,2,26);memcpy(d+6,"HEAPCCDR",8);u16le(d,14,2);u16le(d,16,1);
    /* Append each source bit into an LE 16-bit word from its high bit.
       No reuse of the decoder's 5-word / 8-sample extraction formulas. */
    for(size_t i=0;i<SAMPLES;i++){
        uint16_t s=sample(i);
        for(unsigned b=0;b<10;b++){
            size_t k=i*10u+b, word=k/16u;
            unsigned bit=15u-(unsigned)(k%16u);
            if(s&(1u<<(9u-b)))d[root+word*2u+bit/8u]|=(uint8_t)(1u<<(bit%8u));
        }
    }
    memcpy(d+m,"Canon\0Canon PowerShot Pro70\0",28);
    u32le(d,m+32,1536);u32le(d,m+36,1024);u32le(d,m+40,UINT32_C(1065353216));
    u16le(d,m+64,2);entry(d,m+66,0x080a,32,0);entry(d,m+76,0x1810,28,32);u32le(d,m+86,64);
    u16le(d,table,2);entry(d,table+2,0x2005,(uint32_t)RAW_BYTES,0);entry(d,table+12,0x300a,90,(uint32_t)RAW_BYTES);u32le(d,table+22,(uint32_t)(table-root));
    return d;
}
static uint8_t *read_file(const char*path,size_t*size){
    FILE*f=fopen(path,"rb");if(!f)return NULL;
    if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}
    long n=ftell(f);if(n<=0||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}
    uint8_t*d=(uint8_t*)malloc((size_t)n);if(!d){fclose(f);return NULL;}
    if(fread(d,1,(size_t)n,f)!=(size_t)n){free(d);fclose(f);return NULL;}
    fclose(f);*size=(size_t)n;return d;
}
static uint64_t hash_bytes(const uint8_t *p,size_t n){uint64_t h=UINT64_C(14695981039346656037);for(size_t i=0;i<n;i++){h^=p[i];h*=UINT64_C(1099511628211);}return h;}
int main(int argc,char**argv){
    if(argc>3)return 2;
    size_t n=0,ref_n=0;uint8_t*input=argc==1?generated(&n):read_file(argv[1],&n);
    uint8_t*ref=argc==3?read_file(argv[2],&ref_n):NULL;
    uint8_t*bytes=(uint8_t*)malloc(2u*SAMPLES+1u);
    uint16_t*typed=(uint16_t*)malloc((SAMPLES+1u)*sizeof(uint16_t));
    lamaraw_context c=0,lim=0;lamaraw_file f=0;int rc=1;
    if(!input||!bytes||!typed||(argc==3&&(!ref||ref_n!=2u*SAMPLES)))goto done;
    c=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!c||blood_last_trap_code())goto done;
    uint32_t known=0,dec=0,shape[5]={0,0,0,0,UINT32_C(0xfeedcafe)};
    if(lamaraw_probe_memory(input,n,&known,&dec)||blood_last_trap_code()||known!=1||dec!=1)goto done;
    if(lamaraw_memory_info_v1(c,input,n,shape,5)||blood_last_trap_code()||shape[0]!=WIDTH||shape[1]!=HEIGHT||shape[2]!=1||shape[3]!=10||shape[4]!=UINT32_C(0xfeedcafe))goto done;
    f=lamaraw_open_memory(c,input,n);
    if(!f||blood_last_trap_code()||lamaraw_file_width(f)!=WIDTH||lamaraw_file_height(f)!=HEIGHT||lamaraw_file_cpp(f)!=1||lamaraw_file_bits(f)!=10||lamaraw_file_white(f)!=1023||lamaraw_file_orientation(f)!=1)goto done;
    uint32_t rows=99,cols=99,crop[4]={99,99,99,99};uint8_t meta[48];memset(meta,0xca,sizeof meta);
    if(lamaraw_file_cfa(f,&rows,&cols,meta,sizeof meta)||blood_last_trap_code()||rows||cols)goto done;
    if(lamaraw_file_crop(f,crop,crop+1,crop+2,crop+3)!=LAMARAW_ERR_NOT_FOUND||blood_last_trap_code())goto done;
    if(lamaraw_file_optical_black_v1(f,meta,sizeof meta)!=0||blood_last_trap_code()||lamaraw_file_camera_wb_v1(f,meta,sizeof meta)!=0||blood_last_trap_code()||lamaraw_file_matrix(f,meta,sizeof meta)!=0||blood_last_trap_code())goto done;
    for(size_t i=0;i<sizeof meta;i++)if(meta[i]!=0xca)goto done;
    for(unsigned i=0;i<4;i++)if(crop[i]!=0||lamaraw_file_black(f,i)!=0)goto done;
    memset(bytes,0xca,2u*SAMPLES+1u);typed[SAMPLES]=0xcafe;
    if(lamaraw_decode(f,0,0,0,0,bytes,2u*SAMPLES+1u)||blood_last_trap_code()||bytes[2u*SAMPLES]!=0xca)goto done;
    if(lamaraw_decode_u16_v1(f,0,0,0,0,0,typed,SAMPLES+1u)||blood_last_trap_code()||typed[SAMPLES]!=0xcafe)goto done;
    for(size_t i=0;i<SAMPLES;i++){
        uint16_t v=(uint16_t)(bytes[2*i]|((uint16_t)bytes[2*i+1]<<8));
        if(v!=typed[i]||(argc==1&&v!=sample(i)))goto done;
    }
    uint64_t hash=hash_bytes(bytes,2u*SAMPLES);
    if(argc>1&&hash!=UINT64_C(0xc7be7fecfd68339f))goto done;
    if(ref&&memcmp(bytes,ref,2u*SAMPLES))goto done;
    memset(typed,0xca,(SAMPLES+1u)*sizeof(uint16_t));typed[SAMPLES]=0xcafe;
    if(lamaraw_decode_memory_u16_v1(c,input,n,typed,SAMPLES+1u)||blood_last_trap_code()||typed[SAMPLES]!=0xcafe)goto done;
    for(size_t i=0;i<SAMPLES;i++)if(typed[i]!=(uint16_t)(bytes[2*i]|((uint16_t)bytes[2*i+1]<<8)))goto done;
    memset(typed,0xca,(SAMPLES+1u)*sizeof(uint16_t));
    if(lamaraw_decode_memory_u16_v1(c,input,n,typed,SAMPLES-1u)==LAMARAW_OK||blood_last_trap_code())goto done;
    for(size_t i=0;i<SAMPLES+1u;i++)if(typed[i]!=0xcaca)goto done;
    uint64_t budget=(uint64_t)n+2u*SAMPLES+2097152u;
    lim=lamaraw_context_create(0,budget-1u,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!lim||blood_last_trap_code()||lamaraw_decode_memory_u16_v1(lim,input,n,typed,SAMPLES)!=LAMARAW_ERR_LIMIT||blood_last_trap_code())goto done;
    for(size_t i=0;i<SAMPLES+1u;i++)if(typed[i]!=0xcaca)goto done;
    if(lamaraw_context_destroy(lim)||blood_last_trap_code())goto done;
    lim=0;
    lim=lamaraw_context_create(0,budget,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!lim||blood_last_trap_code()||lamaraw_decode_memory_u16_v1(lim,input,n,typed,SAMPLES)||blood_last_trap_code()||typed[SAMPLES]!=0xcaca)goto done;
    for(size_t i=0;i<SAMPLES;i++)if(typed[i]!=(uint16_t)(bytes[2*i]|((uint16_t)bytes[2*i+1]<<8)))goto done;
    printf("Pro70 %ux%u 10-bit FNV %016llx exact byte/typed/borrowed; absent crop/RGB CFA/black/WB/matrix, budget and guards OK\n",WIDTH,HEIGHT,(unsigned long long)hash);
    rc=0;
done:
    if(lim)lamaraw_context_destroy(lim);
    if(f)lamaraw_file_destroy(f);
    if(c)lamaraw_context_destroy(c);
    free(input);free(ref);free(bytes);free(typed);
    if(rc)fputs("Pro70 ABI verification failed\n",stderr);
    return rc;
}
