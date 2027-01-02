/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Numeric selected-frame native calibration only. No raw image output. */
#include "lamaraw.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
int main(int argc,char **argv){
    if(argc!=2)return 2;
    FILE *f=fopen(argv[1],"rb");if(!f||fseek(f,0,SEEK_END))return 2;
    long n=ftell(f);if(n<=0||fseek(f,0,SEEK_SET))return 2;
    uint8_t *input=malloc((size_t)n);if(!input||fread(input,1,(size_t)n,f)!=(size_t)n||fclose(f))return 2;
    lamaraw_context ctx=lamaraw_context_create(1,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!ctx)return 3;
    uint32_t s[5]={0};if(lamaraw_cr3_memory_frame_info_v1(ctx,input,(size_t)n,0,s,5)||!s[4]||s[4]>4096)return 4;
    for(uint32_t i=0;i<s[4];i++){
        uint32_t v[13];for(unsigned j=0;j<13;j++)v[j]=0xcafe;
        if(lamaraw_cr3_memory_frame_calibration_v1(ctx,input,(size_t)n,i,v,13)||v[11]!=s[4]||v[12]!=0xcafe||blood_last_trap_code())return 5;
        printf("%u\t%u\t%u/%u/%u/%u\t%u/%u/%u/%u\t%u\t%u\t%u\n",i,v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9],v[10],v[11]);
    }
    lamaraw_file file=lamaraw_open_memory(ctx,input,(size_t)n);if(!file)return 6;
    uint8_t wb[16]={0};int32_t present=lamaraw_file_camera_wb_v1(file,wb,sizeof wb);
    uint32_t w[4];for(unsigned j=0;j<4;j++)w[j]=(uint32_t)wb[4*j]|((uint32_t)wb[4*j+1]<<8)|((uint32_t)wb[4*j+2]<<16)|((uint32_t)wb[4*j+3]<<24);
    printf("primary\t%u\t%u/%u/%u/%u\t%d\t%u/%u/%u/%u\n",lamaraw_file_white(file),lamaraw_file_black(file,0),lamaraw_file_black(file,1),lamaraw_file_black(file,2),lamaraw_file_black(file,3),present,w[0],w[1],w[2],w[3]);
    lamaraw_file_destroy(file);lamaraw_context_destroy(ctx);free(input);return 0;
}
