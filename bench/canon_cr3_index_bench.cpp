/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Paired in-memory indexed CR3 native parse+decode benchmark; no demosaic.
 */
#include <libraw/libraw.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <sys/resource.h>
int main(int argc,char **argv){
 if(argc!=3)return 2;
 char *end=nullptr;unsigned long idx=strtoul(argv[2],&end,10);if(!end||end==argv[2]||*end||idx>255)return 2;
 FILE *f=fopen(argv[1],"rb");if(!f||fseek(f,0,SEEK_END))return 2;
 long sz=ftell(f);if(sz<=0||fseek(f,0,SEEK_SET))return 2;
 uint8_t *input=(uint8_t*)malloc((size_t)sz);if(!input||fread(input,1,sz,f)!=(size_t)sz||fclose(f))return 2;
 LibRaw r; r.imgdata.rawparams.shot_select=(unsigned)idx;
 using clock=std::chrono::steady_clock;
 auto start=clock::now();
 int status=r.open_buffer(input,(size_t)sz);if(!status&&idx>=r.imgdata.idata.raw_count)return 3;if(!status)status=r.unpack();
 double elapsed=std::chrono::duration<double,std::milli>(clock::now()-start).count();
 if(status||!r.imgdata.rawdata.raw_image)return 3;
 auto &s=r.imgdata.sizes;uint32_t w=s.raw_width,h=s.raw_height,pitch=s.raw_pitch;
 if(!w||!h||pitch<2*w||pitch%2)return 4;
 uint64_t hash=14695981039346656037ull;
 for(uint32_t y=0;y<h;y++){auto p=r.imgdata.rawdata.raw_image+(size_t)y*(pitch/2);for(uint32_t x=0;x<w;x++){uint16_t v=p[x];hash=(hash^(v&255))*1099511628211ull;hash=(hash^(v>>8))*1099511628211ull;}}
 struct rusage u;if(getrusage(RUSAGE_SELF,&u))return 5;
 printf("%.6f\t%ld\t%u\t%u\t%016llx\t%u\n",elapsed,u.ru_maxrss,w,h,(unsigned long long)hash,r.imgdata.idata.raw_count);
 free(input);return 0;
}
