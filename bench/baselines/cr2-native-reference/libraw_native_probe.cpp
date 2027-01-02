// Independent public LibRaw API consumer; no decoder code.
#include <libraw/libraw.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
static bool put(FILE *f,uint16_t v,uint64_t &h) {
    uint8_t b[2]={(uint8_t)v,(uint8_t)(v>>8)};
    for(auto x:b){h^=x;h*=UINT64_C(1099511628211);}
    return fwrite(b,1,2,f)==2;
}
int main(int argc,char**argv){
    if(argc!=5){fprintf(stderr,"usage: cr2_native_ref_probe INPUT 422|420|mosaic SHOT OUTPUT\n");return 2;}
    const bool full=!strcmp(argv[2],"420-full"); const bool m=!strcmp(argv[2],"mosaic"), v2=!strcmp(argv[2],"420")||full;
    if(!m&&!v2&&strcmp(argv[2],"422")) return 2;
    char*end=nullptr;unsigned long shot=strtoul(argv[3],&end,10);if(!end||*end||shot>1)return 2;
    LibRaw raw;
    raw.imgdata.rawparams.use_rawspeed=0;
    raw.imgdata.rawparams.shot_select=(unsigned)shot;
    if(!m) raw.imgdata.rawparams.specials|=LIBRAW_RAWSPECIAL_SRAW_NO_INTERPOLATE;
    int rc=raw.open_file(argv[1]);
    if(rc){fprintf(stderr,"open=%d\n",rc);return 1;}
    const auto count=raw.imgdata.idata.raw_count;
    printf("open raw_count=%u raw=%ux%u active=%ux%u margins=%u,%u\n",count,raw.imgdata.sizes.raw_width,raw.imgdata.sizes.raw_height,raw.imgdata.sizes.width,raw.imgdata.sizes.height,raw.imgdata.sizes.left_margin,raw.imgdata.sizes.top_margin);
    if(full){auto& s=raw.imgdata.sizes; if(!((s.raw_width==3344&&s.raw_height==2178&&s.width==3272&&s.height==2178)||(s.raw_width==3872&&s.raw_height==2574&&s.width==3866&&s.height==2574))||s.left_margin||s.top_margin)return 1; printf("diagnostic explicit width override %u->%u before native unpack\n",s.width,s.raw_width);s.width=s.iwidth=s.raw_width;}
    if(shot>=count){fprintf(stderr,"shot outside raw_count\n");return 1;}
    rc=raw.unpack();
    if(rc){fprintf(stderr,"unpack=%d\n",rc);return 1;}
    auto &d=raw.imgdata.rawdata;auto s=d.sizes;
    unsigned w=s.raw_width,h=s.raw_height,pitch=s.raw_pitch;
    printf("native geometry=%ux%u active=%ux%u pitch=%u storage=%s\n",w,h,s.width,s.height,pitch,d.raw_image?"mosaic":d.color4_image?"color4":"other");
    if(w<2||h<2||w>20000||h>20000||uint64_t(w)*h>100000000)return 1;
    if(m?(!d.raw_image||pitch!=2*w):(!d.color4_image||(w&1)||(v2&&(h&1))||pitch!=8*w))return 1;
    FILE*f=fopen(argv[4],"wb");if(!f)return 1;
    uint64_t hash=UINT64_C(14695981039346656037),n=0;bool ok=true;
    auto emit=[&](uint16_t nval){++n;if(!put(f,nval,hash))ok=false;};
    if(m) for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++)emit(d.raw_image[y*w+x]);
    else{
       const unsigned ys=v2?2:1;
       for(unsigned y=0;y<h;y+=ys)for(unsigned x=0;x<w;x+=2){
           auto p=d.color4_image+y*w+x;
           for(unsigned dy=0;dy<ys;dy++)for(unsigned dx=0;dx<2;dx++){
               auto &q=p[dy*w+dx];
               if(q[0]>32767 || ((dy||dx)&&(q[1]!=8192||q[2]!=8192)))ok=false;
               emit(q[0]);
           }
           int cb=int((int16_t)p[0][1])+8192,cr=int((int16_t)p[0][2])+8192;
           if(cb<0||cb>32767||cr<0||cr>32767)ok=false;
           emit((uint16_t)cb);emit((uint16_t)cr);
       }
    }
    if(fclose(f))ok=false;
    printf("samples=%llu FNV=%016llx guard=%s\n",(unsigned long long)n,(unsigned long long)hash,ok?"ok":"failed");
    return ok?0:1;
}
