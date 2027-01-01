/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Optional public X-T50 RAF metadata oracle. First verify the manifest
 * source hash 2353162430a3d4e47ed4adf3e220f2ccdb1ef364a10528bb492432090d448894.
 * The crop is the actual recorded native inset, not LibRaw's adjusted crop.
 */
#include "lamaraw.h"
#include <stdint.h>
#include <stdio.h>
static uint32_t le32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
int main(int argc,char**argv){
    if(argc!=2)return 2;
    lamaraw_context c=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=c?lamaraw_open_path(c,argv[1]):0;
    int result=1;
    if(!f||lamaraw_file_width(f)!=7872||lamaraw_file_height(f)!=5196||lamaraw_file_bits(f)!=14||lamaraw_file_white(f)!=16383)goto done;
    uint32_t x=0,y=0,w=0,h=0,rows=0,cols=0;uint8_t wb[16],cfa[36];
    if(lamaraw_file_crop(f,&x,&y,&w,&h)||x!=12||y!=21||w!=7728||h!=5152)goto done;
    if(lamaraw_file_cfa(f,&rows,&cols,cfa,sizeof cfa)||rows!=6||cols!=6)goto done;
    const char *pattern="GGRGGBGGBGGRBRGRBGGGBGGRGGRGGBRBGBRG";
    for(unsigned i=0;i<36;i++)if(lamaraw_file_black(f,i)!=1020||cfa[i]>2u||"RGB"[cfa[i]]!=pattern[i])goto done;
    if(lamaraw_file_camera_wb_v1(f,wb,sizeof wb)!=4||le32(wb)!=594||le32(wb+4)!=302||le32(wb+8)!=302||le32(wb+12)!=551)goto done;
    if(lamaraw_check_trap())goto done;
    puts("X-T50 recorded metadata: crop=12,21,7728,5152; native black grid=36x1020; WB=594/302/302/551; XTrans=6x6; precision ceiling=16383");
    result=0;
done:
    if(f)lamaraw_file_destroy(f);
    if(c)lamaraw_context_destroy(c);
    return result;
}
