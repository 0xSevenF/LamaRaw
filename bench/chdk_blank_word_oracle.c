/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independent generic MSB stream over little-endian 16-bit words.
 * Explicit caller geometry, no camera-size heuristics or metadata.
 * Verify a public corpus input size and SHA before calling this tool.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <inttypes.h>
int main(int argc,char**argv){
    if(argc!=5)return 2;
    char*e;uint64_t w=strtoull(argv[2],&e,10);if(*e||!w||w>40000||w%4)return 2;
    uint64_t h=strtoull(argv[3],&e,10);if(*e||!h||h>40000)return 2;
    uint64_t count=w*h,bytes=count*12/8;
    FILE*in=fopen(argv[1],"rb"),*out=fopen(argv[4],"wb");if(!in||!out)return 2;
    uint64_t consumed=0, produced=0, hash=UINT64_C(14695981039346656037);
    uint32_t acc=0;unsigned bits=0;
    while(consumed<bytes){
        int a=fgetc(in),b=fgetc(in);if(a==EOF||b==EOF)return 1;
        consumed+=2;acc=(acc<<16)|((unsigned)b<<8)|(unsigned)a;bits+=16;
        while(bits>=12){
            bits-=12;unsigned v=(acc>>bits)&4095u;
            unsigned lo=v&255,hi=v>>8;
            if(fputc(lo,out)==EOF||fputc(hi,out)==EOF)return 1;
            hash=(hash^lo)*UINT64_C(1099511628211);hash=(hash^hi)*UINT64_C(1099511628211);
            produced++;
        }
        acc&=(1u<<bits)-1u;
    }
    if(bits||produced!=count||fgetc(in)!=EOF)return 1;
    if(fclose(in)||fclose(out))return 1;
    printf("explicit width=%" PRIu64 " height=%" PRIu64 " bps=12 samples=%" PRIu64 " bytes=%" PRIu64 " FNV=%016" PRIx64 "\n",w,h,produced,consumed,hash);
    return 0;
}
