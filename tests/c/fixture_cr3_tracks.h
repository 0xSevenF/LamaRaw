/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Flat CRX residual vector adapted from RAWmakase (MIT contributors).
 * Shared test-only synthetic fixture, extracted from test_cr3_tracks.c.
 */
#ifndef CR3_TEST_BLOB_SIZE
#define CR3_TEST_BLOB_SIZE 2048
#endif
static unsigned char blob[CR3_TEST_BLOB_SIZE];
static size_t n;
static void put8(unsigned v){if(n>=sizeof blob)abort();blob[n++]=(unsigned char)v;}
static void put16(unsigned v){put8(v>>8);put8(v);}
static void put32(uint32_t v){put16(v>>16);put16(v);}
static inline void patch16(size_t off,unsigned v){if(off+2>n)abort();blob[off]=(unsigned char)(v>>8);blob[off+1]=(unsigned char)v;}
static void patch32(size_t off,uint32_t v){if(off+4>n)abort();blob[off]=(unsigned char)(v>>24);blob[off+1]=(unsigned char)(v>>16);blob[off+2]=(unsigned char)(v>>8);blob[off+3]=(unsigned char)v;}
static size_t begin(uint32_t tag){size_t at=n;put32(0);put32(tag);return at;}
static void end(size_t at){patch32(at,(uint32_t)(n-at));}
static void marker(unsigned mark,uint32_t size,uint32_t flags){put16(mark);put16(8);put32(size);put32(flags);}
static void sample(void){
    marker(65281,4,0);
    for(unsigned i=0;i<4;i++){marker(65282,1,i<<28);marker(65283,1,0);}
    for(unsigned i=0;i<4;i++)put8(30);
}
static size_t track_with_dims(size_t *entry_dims,size_t *coded_dims){
    size_t t=begin(0x7472616b),mdia=begin(0x6d646961),minf=begin(0x6d696e66),stbl=begin(0x7374626c);
    size_t stsd=begin(0x73747364);put32(0);put32(1);
    size_t craw=begin(0x43524157);
    if(entry_dims)*entry_dims=n+24;
    for(unsigned i=0;i<82;i++)put8(i==25||i==27?4:0);
    size_t cmp=begin(0x434d5031);
    if(coded_dims)*coded_dims=n+8;
    put32(0);put16(256);put16(0);
    for(unsigned i=0;i<4;i++)put32(4);
    put8(14);put8(64);put8(0);put8(0);put32(108);
    end(cmp);end(craw);end(stsd);
    size_t stsz=begin(0x7374737a);put32(0);put32(112);put32(1);end(stsz);
    size_t stco=begin(0x7374636f);put32(0);put32(1);size_t offset=n;put32(0);end(stco);
    end(stbl);end(minf);end(mdia);end(t);return offset;
}
static inline size_t track(void){return track_with_dims(NULL,NULL);}
