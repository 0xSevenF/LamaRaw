/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Optional public DMC-GX85 RW2 metadata oracle.
 * First verify SHA-256 b60c6cf96efba1b21ed21a5517ddbcab2364e7ae1c349b4873226c16050b3c30.
 * Reference output denotes full sensor mosaic, not processed crop.
 */
#include "lamaraw.h"
#include <stdint.h>
#include <stdio.h>
static uint32_t le32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
int main(int argc,char**argv){
    if(argc!=2)return 2;
    lamaraw_context c=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    lamaraw_file f=c?lamaraw_open_path(c,argv[1]):0;int result=1;
    uint32_t x=0,y=0,w=0,h=0,rows=0,cols=0;uint8_t wb[16],cfa[4];
    if(!f||lamaraw_file_width(f)!=4816||lamaraw_file_height(f)!=3464||
       lamaraw_file_cpp(f)!=1||lamaraw_file_bits(f)!=12||lamaraw_file_white(f)!=4095)goto done;
    if(lamaraw_file_crop(f,&x,&y,&w,&h)||x!=8||y!=440||w!=4592||h!=2584)goto done;
    if(lamaraw_file_cfa(f,&rows,&cols,cfa,4)||rows!=2||cols!=2||cfa[0]!=2||cfa[1]!=1||cfa[2]!=1||cfa[3]!=0)goto done;
    for(unsigned i=0;i<4;++i)if(lamaraw_file_black(f,i)!=143)goto done;
    if(lamaraw_file_camera_wb_v1(f,wb,sizeof wb)!=4||le32(wb)!=607||le32(wb+4)!=256||le32(wb+8)!=256||le32(wb+12)!=416)goto done;
    if(lamaraw_check_trap())goto done;
    puts("GX85 V4: crop=8,440,4592,2584, black=143/143/143/143, WB=607/256/256/416, BGGR, white=4095");
    result=0;
done:
    if(f)lamaraw_file_destroy(f);
    if(c)lamaraw_context_destroy(c);
    return result;
}
