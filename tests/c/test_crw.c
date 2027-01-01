/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Physical CRW metadata checks. Verify the input SHA against the manifest first.
 * test_crw file cropL,T,W,H opticalL,T,W,H orientation blackR,G,G,B wbR,G,G,B|-
 * Values are independently recorded native CIFF tags, not visible image defaults.
 */
#include "lamaraw.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
static int words(const char *s, uint32_t v[4]) {
    char extra;
    return sscanf(s,"%" SCNu32 ",%" SCNu32 ",%" SCNu32 ",%" SCNu32 "%c",
                  v,v+1,v+2,v+3,&extra)==4;
}
static uint32_t load_le(const uint8_t *b) {
    return (uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;
}
int main(int argc,char **argv) {
    uint32_t crop[4],ob[4],black[4],wb[4];
    if(argc!=7 || !words(argv[2],crop) || !words(argv[3],ob) ||
       !words(argv[5],black)) return 2;
    int has_wb=strcmp(argv[6],"-")!=0;
    if(has_wb && !words(argv[6],wb)) return 2;
    uint32_t orient=(uint32_t)strtoul(argv[4],NULL,10);
    lamaraw_context ctx=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=ctx?lamaraw_open_path(ctx,argv[1]):0;
    int rc=1;
    uint32_t got[4]={0};
    uint8_t b[16]={0};
    if(!f || lamaraw_file_cpp(f)!=1 || lamaraw_file_orientation(f)!=orient ||
       lamaraw_file_crop(f,got,got+1,got+2,got+3) ||
       memcmp(got,crop,sizeof got)) goto done;
    if(lamaraw_file_optical_black_v1(f,b,sizeof b)!=4) goto done;
    for(unsigned i=0;i<4;++i)
        if(load_le(b+i*4)!=ob[i] || lamaraw_file_black(f,i)!=black[i]) goto done;
    memset(b,0xCC,sizeof b);
    if(lamaraw_file_camera_wb_v1(f,b,sizeof b)!=(has_wb?4:0)) goto done;
    for(unsigned i=0;i<4;++i)
        if(load_le(b+i*4)!=(has_wb?wb[i]:UINT32_C(0xCCCCCCCC))) goto done;
    puts("CRW native crop, optical mask, orientation, black and WB exact");
    rc=0;
done:
    if(f)lamaraw_file_destroy(f);
    if(ctx)lamaraw_context_destroy(ctx);
    if(rc)fputs("CRW native metadata check failed\n",stderr);
    return rc;
}
