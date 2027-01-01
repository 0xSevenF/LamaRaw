/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Test native Canon CTMD color fields on a SHA-pinned CR3 sample.
 * test_cr3_color file blackR,G,G,B|- wbR,G,G,B white
 * Unknown black remains absent (scalar ABI returns zero); unknown white
 * must explicitly use the coded ceiling rather than a guessed calibration.
 */
#include "lamaraw.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
static int words(const char *s,uint32_t v[4]){
    char extra;
    return sscanf(s,"%" SCNu32 ",%" SCNu32 ",%" SCNu32 ",%" SCNu32 "%c",
                  v,v+1,v+2,v+3,&extra)==4;
}
static uint32_t le(const uint8_t *b){
    return (uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;
}
int main(int argc,char **argv){
    uint32_t black[4]={0},wb[4];
    if(argc!=5 || (strcmp(argv[2],"-") && !words(argv[2],black)) ||
       !words(argv[3],wb)) return 2;
    uint32_t white=(uint32_t)strtoul(argv[4],NULL,10);
    lamaraw_context c=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=c?lamaraw_open_path(c,argv[1]):0;
    int rc=1;
    uint8_t b[16]={0};
    if(!f || lamaraw_file_cpp(f)!=1 || lamaraw_file_white(f)!=white ||
       lamaraw_file_camera_wb_v1(f,b,sizeof b)!=4) goto done;
    for(unsigned i=0;i<4;++i)
        if(lamaraw_file_black(f,i)!=black[i] || le(b+i*4)!=wb[i]) goto done;
    puts("CR3 native CTMD color fields exact or explicitly absent");
    rc=0;
done:
    if(f)lamaraw_file_destroy(f);
    if(c)lamaraw_context_destroy(c);
    if(rc)fputs("CR3 native CTMD color check failed\n",stderr);
    return rc;
}
