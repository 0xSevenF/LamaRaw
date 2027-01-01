/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 * Public ABI-1 tests for synthetic legacy Canon TIFF RAW (gen_canon_tif.c).
 */
#define _CRT_SECURE_NO_WARNINGS
#include "lamaraw.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define JPEG_AT 60000u
#define NOTE_AT 600u
#define REQUIRE(x) do { if(!(x)){fprintf(stderr,"Canon TIF check failed at %d: %s\n",__LINE__,#x);goto done;} } while(0)

static unsigned char *read_all(const char *path,size_t *n){
    FILE *f=fopen(path,"rb");if(!f)return NULL;
    if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}long end=ftell(f);
    if(end<=0||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}
    unsigned char *b=malloc((size_t)end);if(!b){fclose(f);return NULL;}
    if(fread(b,1,(size_t)end,f)!=(size_t)end){free(b);fclose(f);return NULL;}
    fclose(f);*n=(size_t)end;return b;
}
static unsigned value(size_t i,unsigned w){
    unsigned row=(unsigned)(i/(w*2u)),x=(unsigned)(i%(w*2u)/2u),c=(unsigned)(i%2u);
    return 256u+(row*3u+x*5u)%3100u+c*70u;
}
static int exact_u16(const uint16_t *p,size_t n,unsigned w){
    for(size_t i=0;i<n;i++)if(p[i]!=value(i,w))return 0;return 1;
}
static int exact_bytes(const uint8_t *p,size_t n,unsigned w){
    for(size_t i=0;i<n;i++)if(((unsigned)p[i*2u]|((unsigned)p[i*2u+1]<<8))!=value(i,w))return 0;return 1;
}
static int reject(lamaraw_context c,const uint8_t *b,size_t n,uint16_t *dst,size_t count){
    dst[count]=0xCAFEu;
    return lamaraw_decode_memory_u16_v1(c,b,n,dst,count)!=LAMARAW_OK&&dst[count]==0xCAFEu&&!lamaraw_check_trap();
}
static void put32(uint8_t *p,uint32_t v,int le){for(unsigned i=0;i<4;i++)p[le?i:3-i]=(uint8_t)(v>>(i*8u));}
int main(int argc,char **argv){
    if(argc!=4)return 2;
    unsigned w=(unsigned)strtoul(argv[2],NULL,10),h=(unsigned)strtoul(argv[3],NULL,10);
    if(!((w==2496&&h==1662)||(w==4082&&h==2718)))return 2;
    size_t n=0,count=(size_t)w*h;
    uint8_t *b=read_all(argv[1],&n),*raw=NULL;
    uint16_t *dst=NULL;lamaraw_context c=0,tight=0,finite=0;lamaraw_file f=0;
    int rc=1;
    REQUIRE(b&&n>JPEG_AT+67&&n<=UINT32_MAX);
    int le=b[0]=='I';
    c=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);REQUIRE(c);
    uint32_t identifiable=0,decodable=0,shape[5]={0,0,0,0,0xCAFE};
    REQUIRE(lamaraw_probe_memory(b,n,&identifiable,&decodable)==LAMARAW_OK&&identifiable&&decodable);
    REQUIRE(lamaraw_memory_info_v1(c,b,n,shape,5)==LAMARAW_OK&&shape[0]==w&&shape[1]==h&&shape[2]==1&&shape[3]==12&&shape[4]==0xCAFE);
    dst=malloc((count+1)*sizeof *dst);raw=malloc(count*2+2);REQUIRE(dst&&raw);
    dst[count]=0xCAFEu;
    REQUIRE(lamaraw_decode_memory_u16_v1(c,b,n,dst,count+1)==LAMARAW_OK&&exact_u16(dst,count,w)&&dst[count]==0xCAFEu);
    REQUIRE(lamaraw_decode_memory_u16_v1(c,b,n,dst,count-1)!=LAMARAW_OK&&!lamaraw_check_trap());
    f=lamaraw_open_memory(c,b,n);REQUIRE(f);
    REQUIRE(lamaraw_file_width(f)==w&&lamaraw_file_height(f)==h&&lamaraw_file_cpp(f)==1&&lamaraw_file_bits(f)==12);
    REQUIRE(lamaraw_file_orientation(f)==6&&lamaraw_file_white(f)==4095);
    uint32_t rows=0,cols=0;
    uint8_t cfa[4],wb[16],mask[16];
    REQUIRE(lamaraw_file_cfa(f,&rows,&cols,cfa,sizeof cfa)==LAMARAW_OK&&rows==2&&cols==2&&cfa[0]==1&&cfa[1]==0&&cfa[2]==2&&cfa[3]==1);
    REQUIRE(lamaraw_file_camera_wb_v1(f,wb,sizeof wb)==0&&lamaraw_file_optical_black_v1(f,mask,sizeof mask)==0);
    raw[count*2]=0xEF;raw[count*2+1]=0xBE;
    REQUIRE(lamaraw_decode(f,0,0,0,0,raw,count*2+2)==LAMARAW_OK&&exact_bytes(raw,count,w)&&raw[count*2]==0xEF&&raw[count*2+1]==0xBE);
    REQUIRE(lamaraw_decode_u16_v1(f,0,0,0,0,0,dst,count+1)==LAMARAW_OK&&exact_u16(dst,count,w)&&dst[count]==0xCAFEu);
    uint16_t crop[12];for(unsigned j=0;j<12;j++)crop[j]=0xCAFEu;
    REQUIRE(lamaraw_decode_u16_v1(f,2,1,3,2,6,crop,12)==LAMARAW_OK);
    for(unsigned y=0;y<2;y++)for(unsigned x=0;x<6;x++)REQUIRE(crop[y*6+x]==(x<3?value((size_t)(y+1)*w+x+2,w):0xCAFEu));
    REQUIRE(lamaraw_file_destroy(f)==LAMARAW_OK);f=0;
    tight=lamaraw_context_create(1,1024,0,0,0,LAMARAW_FLAG_SAFE_MODE);REQUIRE(tight);
    REQUIRE(lamaraw_memory_info_v1(tight,b,n,shape,5)!=LAMARAW_OK&&reject(tight,b,n,dst,count));
    finite=lamaraw_context_create(1,64u*1024u*1024u,0,0,0,LAMARAW_FLAG_SAFE_MODE);REQUIRE(finite);
    REQUIRE(lamaraw_decode_memory_u16_v1(finite,b,n,dst,count)==LAMARAW_OK&&exact_u16(dst,count,w)&&dst[count]==0xCAFEu);
    // Same filename/model after development is not evidence of Canon RAW.
    uint8_t saved=b[NOTE_AT+2+(le?0:1)];b[NOTE_AT+2+(le?0:1)]=0x80;
    REQUIRE(lamaraw_probe_memory(b,n,&identifiable,&decodable)==LAMARAW_OK&&identifiable&&!decodable);
    REQUIRE(reject(c,b,n,dst,count));b[NOTE_AT+2+(le?0:1)]=saved;
    saved=b[308+6];b[308+6]='X';REQUIRE(reject(c,b,n,dst,count));b[308+6]=saved;
    put32(b+NOTE_AT+10,UINT32_MAX,le);REQUIRE(reject(c,b,n,dst,count));
    put32(b+NOTE_AT+10,NOTE_AT,le);REQUIRE(reject(c,b,n,dst,count));
    put32(b+NOTE_AT+10,1200u,le);REQUIRE(reject(c,b,n,dst,count)); /* ordinary TIFF thumbnail */
    put32(b+NOTE_AT+10,JPEG_AT,le);
    /* SOF3 geometry or precision, DC selector, unexpected markers and EOF. */
    saved=b[JPEG_AT+40];b[JPEG_AT+40]=16;REQUIRE(reject(c,b,n,dst,count));b[JPEG_AT+40]=saved;
    saved=b[JPEG_AT+43];b[JPEG_AT+43]=0;REQUIRE(reject(c,b,n,dst,count));b[JPEG_AT+43]=saved;
    saved=b[JPEG_AT+60];b[JPEG_AT+60]=0xF0;REQUIRE(reject(c,b,n,dst,count));b[JPEG_AT+60]=saved;
    REQUIRE(reject(c,b,JPEG_AT+2,dst,count));REQUIRE(reject(c,b,n-1,dst,count));REQUIRE(reject(c,b,n/2,dst,count));
    saved=b[n-1];b[n-1]=0xD0;REQUIRE(reject(c,b,n,dst,count));b[n-1]=saved;
    /* Deterministic bounded mutations of metadata and header. Inputs may
       remain valid; no trap, output overrun, or hang is allowed. */
    uint32_t state=0x9e3779b9u;
    for(unsigned j=0;j<128;j++){
        state=state*1664525u+1013904223u;
        size_t off=(j&1u)?JPEG_AT+state%64u:(size_t)state%700u;
        saved=b[off];b[off]^=(uint8_t)(1u<<(state%8u));
        dst[count]=0xCAFEu;
        (void)lamaraw_decode_memory_u16_v1(c,b,n,dst,count+1);
        REQUIRE(dst[count]==0xCAFEu&&!lamaraw_check_trap());b[off]=saved;
    }
    REQUIRE(lamaraw_decode_memory_u16_v1(c,b,n,dst,count)==LAMARAW_OK&&exact_u16(dst,count,w));
    printf("Canon legacy TIF %ux%u %s: packed byte/u16, borrowed, crop/stride, metadata, limits, negative controls and 128 mutations exact/safe\n",w,h,le?"LE":"BE");rc=0;
done:
    if(f)lamaraw_file_destroy(f);if(c)lamaraw_context_destroy(c);if(tight)lamaraw_context_destroy(tight);if(finite)lamaraw_context_destroy(finite);
    free(b);free(dst);free(raw);return rc;
}
