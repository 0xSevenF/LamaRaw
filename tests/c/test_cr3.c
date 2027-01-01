/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Check a SHA-verified public CR3 through the actual C ABI.
 * Usage: test_cr3 file width height fnv cropX cropY cropW cropH model
 */
#include "lamaraw.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint64_t fnv(const uint16_t *p, size_t n) {
    uint64_t h=UINT64_C(14695981039346656037);
    for (size_t i=0;i<n;++i) {
        h=(h^(p[i]&255u))*UINT64_C(1099511628211);
        h=(h^(p[i]>>8))*UINT64_C(1099511628211);
    }
    return h;
}
int main(int argc, char **argv) {
    if(argc!=10) return 2;
    uint32_t w=(uint32_t)strtoul(argv[2],0,10),h=(uint32_t)strtoul(argv[3],0,10);
    uint64_t hash=strtoull(argv[4],0,16);
    uint32_t expected[4];
    for(unsigned i=0;i<4;++i) expected[i]=(uint32_t)strtoul(argv[5+i],0,10);
    if(!w||!h||w>SIZE_MAX/h||((size_t)w*h)>SIZE_MAX/2) return 2;
    lamaraw_context ctx=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=ctx?lamaraw_open_path(ctx,argv[1]):0;
    uint16_t *full=NULL;
    int rc=1;
    if(!f) goto done;
    if(lamaraw_file_width(f)!=w||lamaraw_file_height(f)!=h||lamaraw_file_cpp(f)!=1||
       lamaraw_file_bits(f)!=14) goto done;
    uint8_t make[64]={0},model[96]={0},cfa[4]={0};
    uint32_t rows=0,cols=0,crop[4]={0};
    if(lamaraw_file_make(f,make,sizeof make)<0 ||
       lamaraw_file_model(f,model,sizeof model)<0) goto done;
    if(strcmp((char*)make,"Canon")||strcmp((char*)model,argv[9])) goto done;
    if(lamaraw_file_cfa(f,&rows,&cols,cfa,sizeof cfa)||rows!=2||cols!=2||
       cfa[0]!=0||cfa[1]!=1||cfa[2]!=1||cfa[3]!=2) goto done;
    if(lamaraw_file_crop(f,crop,crop+1,crop+2,crop+3)||memcmp(crop,expected,sizeof crop)) goto done;
    size_t n=(size_t)w*h;
    full=malloc(n*sizeof *full);
    if(!full) goto done;
    if(lamaraw_decode_u16_v1(f,0,0,0,0,0,full,n)!=LAMARAW_OK||fnv(full,n)!=hash) goto done;
    uint16_t region[24];
    for(unsigned i=0;i<24;++i) region[i]=0xCAFEu;
    if(lamaraw_decode_u16_v1(f,3,5,4,3,8,region,24)!=LAMARAW_OK) goto done;
    for(unsigned y=0;y<3;++y) for(unsigned x=0;x<8;++x)
       if(region[y*8+x]!=(x<4?full[(size_t)(5+y)*w+3+x]:0xCAFEu)) goto done;
    if(lamaraw_decode_u16_v1(f,0,0,0,0,0,full,n-1)==LAMARAW_OK||lamaraw_check_trap()) goto done;
    printf("CR3 native metadata, full hash and strided region exact: %s %ux%u crop=%u,%u,%u,%u\n",
           model,w,h,crop[0],crop[1],crop[2],crop[3]);
    rc=0;
done:
    free(full);
    if(f)lamaraw_file_destroy(f);
    if(ctx)lamaraw_context_destroy(ctx);
    if(rc)fputs("CR3 reference C ABI check failed\n",stderr);
    return rc;
}
