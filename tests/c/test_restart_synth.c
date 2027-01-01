/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Restarted SOF3 integration proof with independently generated CR2 pixels.
 * The same checked JPEG is placed in a DNG mosaic; expected stream order is
 * independently reconstructed from the CR2 slice descriptor and truth array.
 */
#define _CRT_SECURE_NO_WARNINGS
#include "lamaraw.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned u16(const uint8_t*p){return (unsigned)p[0]|(unsigned)p[1]<<8;}
static unsigned u32(const uint8_t*p){return u16(p)|u16(p+2)<<16;}
static unsigned be16(const uint8_t*p){return (unsigned)p[0]<<8|p[1];}
static void put16(uint8_t*p,unsigned v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void put32(uint8_t*p,unsigned v){put16(p,v);put16(p+2,v>>16);}
static uint8_t *read_file(const char*p,size_t*n){
    FILE*f=fopen(p,"rb");if(!f)return NULL;
    if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}
    long sz=ftell(f);if(sz<=0||sz>1000000||fseek(f,0,SEEK_SET)){fclose(f);return NULL;}
    uint8_t*d=(uint8_t*)malloc((size_t)sz);
    if(!d||fread(d,1,(size_t)sz,f)!=(size_t)sz){free(d);fclose(f);return NULL;}
    fclose(f);*n=(size_t)sz;return d;
}
static size_t tag(const uint8_t*d,size_t n,size_t at,unsigned id){
    if(at>n||n-at<2)return 0;
    unsigned k=u16(d+at);if(k>(n-at-2)/12)return 0;
    for(unsigned i=0;i<k;++i)if(u16(d+at+2+12*i)==id)return at+2+12*i;
    return 0;
}
static uint64_t hash(const uint8_t*d,size_t n){uint64_t h=14695981039346656037ULL;for(size_t i=0;i<n;++i)h=(h^d[i])*1099511628211ULL;return h;}
static int save(const char*path,const uint8_t*d,size_t n){
    FILE*f=fopen(path,"wb");if(!f)return 0;size_t k=fwrite(d,1,n,f);int fail=fclose(f);return k==n&&!fail;
}
static int exact(const uint8_t*d,size_t len,const uint8_t*truth,size_t pixels,unsigned w,unsigned h,uint64_t lim){
    lamaraw_context ctx=lamaraw_context_create(0,lim,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=ctx?lamaraw_open_memory(ctx,d,len):0;
    uint16_t*out=(uint16_t*)malloc((pixels+2)*2);
    int ok=0;
    if(!f||!out||lamaraw_file_width(f)!=w||lamaraw_file_height(f)!=h||lamaraw_file_cpp(f)!=1)goto done;
    out[pixels]=0xcafe;out[pixels+1]=0xbeef;
    if(lamaraw_decode(f,0,0,0,0,(uint8_t*)out,pixels*2+4)!=0||lamaraw_check_trap()||
       memcmp(out,truth,pixels*2)||out[pixels]!=0xcafe||out[pixels+1]!=0xbeef)goto done;
    memset(out,0,pixels*2);
    if(lamaraw_decode_u16_v1(f,0,0,0,0,0,out,pixels+2)!=0||lamaraw_check_trap()||
       memcmp(out,truth,pixels*2)||out[pixels]!=0xcafe||out[pixels+1]!=0xbeef)goto done;
    uint32_t shape[4]={0};
    memset(out,0,pixels*2);
    if(lamaraw_memory_info_v1(ctx,d,len,shape,4)!=0||lamaraw_check_trap()||
       shape[0]!=w||shape[1]!=h||shape[2]!=1||shape[3]!=14||
       lamaraw_decode_memory_u16_v1(ctx,d,len,out,pixels+2)!=0||lamaraw_check_trap()||
       memcmp(out,truth,pixels*2)||out[pixels]!=0xcafe||out[pixels+1]!=0xbeef)goto done;
    ok=1;
done:
    free(out);if(f)lamaraw_file_destroy(f);if(ctx)lamaraw_context_destroy(ctx);return ok;
}
static int rejected(const uint8_t*d,size_t len,size_t pixels){
    lamaraw_context ctx=lamaraw_context_create(1,64u*1024u*1024u,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!ctx)return 0;
    uint16_t*out=(uint16_t*)malloc((pixels+1)*2);if(!out){lamaraw_context_destroy(ctx);return 0;}
    out[pixels]=0xcafe;
    lamaraw_file f=lamaraw_open_memory(ctx,d,len);
    int ok=(!f||lamaraw_decode_u16_v1(f,0,0,0,0,0,out,pixels)!=0)&&!lamaraw_check_trap()&&out[pixels]==0xcafe;
    ok=ok&&lamaraw_decode_memory_u16_v1(ctx,d,len,out,pixels)!=0&&!lamaraw_check_trap()&&out[pixels]==0xcafe;
    if(f)lamaraw_file_destroy(f);free(out);lamaraw_context_destroy(ctx);return ok;
}
static size_t dng(uint8_t*d,const uint8_t*jpg,size_t jlen,unsigned w,unsigned h,unsigned bits){
    const unsigned tags[]={254,256,257,258,259,262,273,277,278,279,33421,33422,50706,50717};
    const unsigned types[]={4,4,4,3,3,3,4,3,4,4,3,1,1,3};
    const unsigned counts[]={1,1,1,1,1,1,1,1,1,1,2,4,4,1};
    const unsigned vals[]={0,w,h,bits,7,32803,256,1,h,(unsigned)jlen,0x00020002,0x02010100,0x00000401,(1u<<bits)-1};
    memset(d,0,256);d[0]=d[1]='I';put16(d+2,42);put32(d+4,8);put16(d+8,14);
    for(unsigned i=0;i<14;++i){uint8_t*e=d+10+12*i;put16(e,tags[i]);put16(e+2,types[i]);put32(e+4,counts[i]);put32(e+8,vals[i]);}
    memcpy(d+256,jpg,jlen);return 256+jlen;
}
static unsigned nbits(int v){unsigned n=0,a=(unsigned)(v<0?-v:v);while(a){++n;a>>=1;}return n;}
/* Independently calculate the bit count from the source pixels and the
 * generator's canonical symbol lengths; find a genuine one-padding bit. */
static size_t pad_at(const uint8_t*jpg,size_t jlen,size_t scan,const uint8_t*truth,unsigned w,unsigned h,unsigned nc,unsigned rows,unsigned bps){
    const unsigned lens[]={2,2,3,3,4,5,6,7,8,9,10,11,12,13,14,15};
    size_t at=scan;unsigned jb=w/nc,initial=1u<<(bps-1);
    for(unsigned y0=0;y0<h;y0+=rows){
        unsigned end=y0+rows<h?y0+rows:h,total=0;
        for(unsigned y=y0;y<end;++y)for(unsigned x=0;x<jb;++x)for(unsigned c=0;c<nc;++c){
            size_t i=(size_t)y*w+x*nc+c;
            int p=x?(int)u16(truth+2*(i-nc)):(y==y0?(int)initial:(int)u16(truth+2*(i-w)));
            unsigned n=nbits((int)u16(truth+2*i)-p);if(n>15)return 0;
            total+=lens[c?15-n:n]+n;
        }
        size_t marker=at;
        while(marker+1<jlen){
            if(jpg[marker]==0xff){if(jpg[marker+1]!=0)break;marker+=2;}else ++marker;
        }
        if(marker+1>=jlen||marker<=at)return 0;
        if(total%8&&jpg[marker-1]!=0&&(jpg[marker-1]&1u))return marker-1;
        at=marker+2;
    }
    return 0;
}
static int mutate_checks(uint8_t*d,size_t len,size_t jpg_at,size_t jlen,size_t count_at,size_t scan,size_t dri,size_t rst,size_t pad,size_t pixels,const uint8_t*truth,unsigned w,unsigned h){
    uint8_t*j=d+jpg_at;
    const size_t offs[]={rst+1,rst+1,rst+1,jlen-1,dri+1,pad};
    const uint8_t vals[]={0xd7,0xd9,0,0xd0,(uint8_t)(j[dri+1]+1),(uint8_t)(j[pad]&0xfe)};
    for(unsigned k=0;k<6;++k){
        uint8_t old=j[offs[k]];j[offs[k]]=vals[k];
        if(!rejected(d,len,pixels)){fprintf(stderr,"restart negative case %u accepted\n",k);return 0;}
        j[offs[k]]=old;
    }
    put32(d+count_at,(unsigned)jlen-1);
    if(!rejected(d,len,pixels)){fprintf(stderr,"restart truncated declared strip accepted\n");return 0;}
    put32(d+count_at,(unsigned)jlen);
    // An extra FF fill byte immediately before a real RST marker is allowed.
    uint8_t*fill=(uint8_t*)malloc(len+1);if(!fill)return 0;
    size_t mark=jpg_at+rst;
    memcpy(fill,d,mark);fill[mark]=0xff;memcpy(fill+mark+1,d+mark,len-mark);
    put32(fill+count_at,(unsigned)jlen+1);
    int ok=exact(fill,len+1,truth,pixels,w,h,0);free(fill);
    if(!ok){fprintf(stderr,"restart marker fill rejected\n");return 0;}
    // Byte-stuffed entropy mutations may still form a valid scan: only
    // require that the public ABI returns without trap or overrun.
    lamaraw_context ctx=lamaraw_context_create(1,64u*1024u*1024u,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    uint16_t*out=(uint16_t*)malloc((pixels+1)*2);if(!ctx||!out){free(out);if(ctx)lamaraw_context_destroy(ctx);return 0;}
    for(unsigned k=0;k<300;++k){
        size_t a=jpg_at+scan+(k*7919u)%(jlen-scan);
        uint8_t flip=(uint8_t)(1u<<(k%8));d[a]^=flip;out[pixels]=0xcafe;
        lamaraw_file f=lamaraw_open_memory(ctx,d,len);
        if(f){(void)lamaraw_decode_u16_v1(f,0,0,0,0,0,out,pixels);lamaraw_file_destroy(f);}
        if(lamaraw_check_trap()||out[pixels]!=0xcafe){ok=0;break;}
        d[a]^=flip;
    }
    lamaraw_context_destroy(ctx);free(out);return ok;
}
int main(int argc,char**argv){
    if(argc!=3)return 2;
    size_t len=0,tlen=0;uint8_t *d=read_file(argv[1],&len),*truth=read_file(argv[2],&tlen);
    if(!d||!truth||len<16)return 2;
    size_t raw=u32(d+12),wt=tag(d,len,raw,256),ht=tag(d,len,raw,257),off=tag(d,len,raw,273),cnt=tag(d,len,raw,279),st=tag(d,len,raw,0xc640);
    if(!wt||!ht||!off||!cnt||!st)return 2;
    unsigned w=u16(d+wt+8),h=u16(d+ht+8);size_t pixels=(size_t)w*h,jo=u32(d+off+8),jl=u32(d+cnt+8),so=u32(d+st+8);
    if(!w||!h||pixels>100000||tlen!=pixels*2||jo>len||jl>len-jo||so>len||len-so<6)return 2;
    unsigned slices=u16(d+so),sw=u16(d+so+2),last=u16(d+so+4);
    if(slices*sw+last!=w)return 2;
    uint8_t*stream=(uint8_t*)malloc(tlen);if(!stream)return 2;
    size_t at=0;unsigned x0=0;
    for(unsigned i=0;i<=slices;++i){
        unsigned width=i==slices?last:sw;
        for(unsigned y=0;y<h;++y){memcpy(stream+at,truth+((size_t)y*w+x0)*2,width*2);at+=width*2;}
        x0+=width;
    }
    if(at!=tlen)return 2;
    const uint8_t*j=d+jo;size_t scan=0,dri=0,rst=0,pad=0;
    unsigned nc=0,bps=0,jw=0,rows=0,markers=0,stuffed=0;
    for(size_t p=2;p+4<=jl;){
        unsigned mk=j[p+1],sz=be16(j+p+2);if(j[p]!=0xff||sz<2||p+2+sz>jl)return 2;
        if(mk==0xc3){bps=j[p+4];jw=be16(j+p+7);nc=j[p+9];}
        if(mk==0xdd){dri=p+4;if(!jw||be16(j+dri)%jw)return 2;rows=be16(j+dri)/jw;}
        if(mk==0xda){scan=p+2+sz;break;}
        p+=2+sz;
    }
    if(!scan||!dri||!rows||!nc||jw*nc!=w||bps!=14)return 2;
    for(size_t p=scan;p+1<jl;++p)if(j[p]==0xff){
        if(j[p+1]==0){++stuffed;++p;}
        else if(j[p+1]>=0xd0&&j[p+1]<=0xd7){if(!rst)rst=p;if(j[p+1]!=0xd0+(markers&7u))return 2;++markers;++p;}
        else if(j[p+1]==0xd9)break;
    }
    pad=pad_at(j,jl,scan,stream,w,h,nc,rows,bps);
    if(!rst||!pad||!stuffed||markers<8){fprintf(stderr,"insufficient restart coverage %u %u %zu\n",markers,stuffed,pad);return 2;}
    uint8_t*dd=(uint8_t*)malloc(jl+256);if(!dd)return 2;size_t dl=dng(dd,j,jl,w,h,bps);
    char path[512];if(snprintf(path,sizeof path,"%s.dng",argv[1])<0||!save(path,dd,dl))return 2;
    if(snprintf(path,sizeof path,"%s.dng.expected",argv[1])<0||!save(path,stream,tlen))return 2;
    int ok=1;
    for(unsigned b=0;b<2;++b){
        uint64_t lim=b?64u*1024u*1024u:0;
        if(!exact(d,len,truth,pixels,w,h,lim)){fprintf(stderr,"restart CR2 exact failure budget=%u\n",b);ok=0;}
        if(!exact(dd,dl,stream,pixels,w,h,lim)){fprintf(stderr,"restart DNG exact failure budget=%u\n",b);ok=0;}
    }
    if(ok)ok=mutate_checks(d,len,jo,jl,cnt+8,scan,dri,rst,pad,pixels,truth,w,h)
             &&mutate_checks(dd,dl,256,jl,10+9*12+8,scan,dri,rst,pad,pixels,stream,w,h);
    printf("restart %u x %u components=%u interval_rows=%u RST=%u stuffed=%u CR2=%016llx DNG=%016llx %s\n",
           w,h,nc,rows,markers,stuffed,(unsigned long long)hash(truth,tlen),(unsigned long long)hash(stream,tlen),ok?"exact; 600 mutations":"FAILED");
    free(dd);free(stream);free(truth);free(d);return ok?0:1;
}
