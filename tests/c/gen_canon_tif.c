/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 * Synthetic Canon legacy TIFF envelope and independent predictor-1 SOF3
 * entropy writer. It creates a tiny RGB thumbnail and a full-size, entirely
 * synthetic two-row-per-JPEG-line mosaic. No camera file is read.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define JPEG_AT 60000u
#define NOTE_AT 600u
#define EXIF_AT 512u
static unsigned char head[JPEG_AT];
static int le;
static void w16(size_t at,unsigned v) {
    head[at+(le?0:1)]=(unsigned char)v;
    head[at+(le?1:0)]=(unsigned char)(v>>8);
}
static void w32(size_t at,uint32_t v) {
    for(unsigned i=0;i<4;i++)head[at+(le?i:3-i)]=(unsigned char)(v>>(8*i));
}
static void tag(size_t at,unsigned id,unsigned ty,unsigned n,unsigned v){
    w16(at,id);w16(at+2,ty);w32(at+4,n);
    if(ty==3&&n==1)w16(at+8,v);else w32(at+8,v);
}
static int byte(FILE *f,unsigned v){return fputc((int)(v&255u),f)!=EOF;}
static int be16(FILE *f,unsigned v){return byte(f,v>>8)&&byte(f,v);}
struct bw{FILE *f;unsigned acc,bits;int ok;};
static void put(struct bw *b,unsigned v,unsigned n){
    for(unsigned i=n;i>0;i--){
        b->acc=(b->acc<<1)|((v>>(i-1))&1u);b->bits++;
        if(b->bits==8){b->ok &= byte(b->f,b->acc);if(b->acc==255)b->ok &= byte(b->f,0);b->acc=0;b->bits=0;}
    }
}
static unsigned value(unsigned row,unsigned x,unsigned c){return 256u+(row*3u+x*5u)%3100u+c*70u;}
static uint64_t hash_sample(uint64_t h,unsigned v){
    h=(h^(v&255u))*UINT64_C(1099511628211);return(h^(v>>8))*UINT64_C(1099511628211);
}
int main(int argc,char **argv){
    if(argc!=4)return 2;
    unsigned model=(unsigned)atoi(argv[2]);le=atoi(argv[3])!=0;
    if(model>1)return 2;
    unsigned w=model?4082u:2496u,h=model?2718u:1662u;
    const char *name=model?"Canon EOS-1DS":"Canon EOS-1D";
    head[0]=head[1]=(unsigned char)(le?'I':'M');w16(2,42);w32(4,8);
    /* A classic TIFF thumbnail precedes the private RAW payload. EXIF owns
       its absolute-offset MakerNote; tag 0x0081 is one inline LONG. */
    w16(8,12);size_t i=10;
    tag(i,256,3,1,160);i+=12;tag(i,257,3,1,120);i+=12;
    tag(i,258,3,3,330);i+=12;tag(i,259,3,1,1);i+=12;
    tag(i,262,3,1,2);i+=12;tag(i,271,2,6,300);i+=12;
    tag(i,272,2,(unsigned)strlen(name)+1,308);i+=12;
    tag(i,273,4,1,1200);i+=12;tag(i,274,3,1,6);i+=12;
    tag(i,277,3,1,3);i+=12;tag(i,279,4,1,57600);i+=12;
    tag(i,34665,4,1,EXIF_AT);i+=12;w32(i,0);
    memcpy(head+300,"Canon",6);memcpy(head+308,name,strlen(name)+1);
    for(unsigned t=0;t<3;t++)w16(330+2*t,8);
    w16(EXIF_AT,1);tag(EXIF_AT+2,37500,7,18,NOTE_AT);w32(EXIF_AT+14,0);
    w16(NOTE_AT,1);tag(NOTE_AT+2,129,4,1,JPEG_AT);w32(NOTE_AT+14,0);
    FILE *f=fopen(argv[1],"wb");if(!f)return 1;
    int ok=fwrite(head,1,sizeof head,f)==sizeof head;
    /* Thirteen four-bit category codes (0..12, no all-ones code).
       This ordering also puts SOF3 height at JPEG offset 41, the field
       used by old TIFF-aware reference readers. */
    ok &= be16(f,0xffd8)&&be16(f,0xffc4)&&be16(f,32)&&byte(f,0);
    for(unsigned len=1;len<=16;len++)ok &= byte(f,len==4?13:0);
    for(unsigned s=0;s<13;s++)ok &= byte(f,s);
    ok &= be16(f,0xffc3)&&be16(f,14)&&byte(f,12)&&be16(f,h/2)&&be16(f,w)&&byte(f,2);
    ok &= byte(f,1)&&byte(f,0x11)&&byte(f,0)&&byte(f,2)&&byte(f,0x11)&&byte(f,0);
    ok &= be16(f,0xffda)&&be16(f,10)&&byte(f,2)&&byte(f,1)&&byte(f,0)&&byte(f,2)&&byte(f,0)&&byte(f,1)&&byte(f,0)&&byte(f,0);
    struct bw b={f,0,0,ok};uint64_t hash=UINT64_C(14695981039346656037);
    for(unsigned row=0;row<h/2;row++)for(unsigned x=0;x<w;x++)for(unsigned c=0;c<2;c++){
        unsigned v=value(row,x,c);int p=x?(int)value(row,x-1,c):(row?(int)value(row-1,0,c):2048);
        int diff=(int)v-p;unsigned a=(unsigned)(diff<0?-diff:diff),n=0;
        for(;a;a>>=1)n++;
        if(n>12)return 2;
        put(&b,n,4);if(n)put(&b,(unsigned)(diff<0?diff+(1<<n)-1:diff),n);
        hash=hash_sample(hash,v);
    }
    if(b.bits)put(&b,(1u<<(8-b.bits))-1u,8-b.bits);
    ok=b.ok&&be16(f,0xffd9);if(fclose(f)!=0||!ok)return 1;
    printf("Canon legacy TIF %ux%u %s expected=%016llx\n",w,h,le?"LE":"BE",(unsigned long long)hash);
    return 0;
}
