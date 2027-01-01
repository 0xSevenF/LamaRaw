/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independent CR3 full-resolution RAW track reference using the public
 * LibRaw 0.22.3 API. Build against the pinned library, not LamaRaw.
 */
#include <libraw/libraw.h>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

int main(int argc,char **argv){
    if(argc!=3)return 2;
    char *end=nullptr;errno=0;unsigned long shot=std::strtoul(argv[2],&end,10);
    if(errno||!end||*end||shot>UINT32_MAX)return 2;
    LibRaw r;r.imgdata.rawparams.shot_select=(unsigned)shot;
    int e=r.open_file(argv[1]);if(!e)e=r.unpack();
    if(e||!r.imgdata.rawdata.raw_image){std::fprintf(stderr,"LibRaw decode failed %d\n",e);return 1;}
    unsigned w=r.imgdata.sizes.raw_width,h=r.imgdata.sizes.raw_height;
    uint64_t hash=UINT64_C(14695981039346656037);
    for(uint64_t i=0;i<(uint64_t)w*h;i++){
        uint16_t p=r.imgdata.rawdata.raw_image[i];
        hash=(hash^(p&255u))*UINT64_C(1099511628211);
        hash=(hash^(p>>8))*UINT64_C(1099511628211);
    }
    std::printf("shot=%lu raw_count=%u %ux%u %016llx\n",shot,r.imgdata.idata.raw_count,w,h,(unsigned long long)hash);
}
