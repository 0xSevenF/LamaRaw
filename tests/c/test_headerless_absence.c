/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Actual headerless input remains unsupported by generic probing and open.
 * Independent of the explicit caller-geometry CHDK packing entry point.
 */
#include "lamaraw.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char**argv){
    if(argc!=2)return 2;
    FILE*f=fopen(argv[1],"rb");if(!f)return 2;
    if(fseek(f,0,SEEK_END)){fclose(f);return 2;}long n=ftell(f);
    if(n<=0||fseek(f,0,SEEK_SET)){fclose(f);return 2;}
    uint8_t*b=(uint8_t*)malloc((size_t)n);
    if(!b||fread(b,1,(size_t)n,f)!=(size_t)n){free(b);fclose(f);return 2;}fclose(f);
    uint32_t known=77,dec=77,shape[4]={77,77,77,77};int rc=1;
    lamaraw_context c=lamaraw_context_create(0,0,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    if(!c||blood_last_trap_code())goto done;
    if(lamaraw_probe_memory(b,(size_t)n,&known,&dec)||blood_last_trap_code()||dec)goto done;
    lamaraw_file file=lamaraw_open_memory(c,b,(size_t)n);
    if(file||blood_last_trap_code()){if(file)lamaraw_file_destroy(file);goto done;}
    if(lamaraw_last_error_code(c)!=LAMARAW_ERR_UNSUPPORTED||blood_last_trap_code())goto done;
    if(lamaraw_memory_info_v1(c,b,(size_t)n,shape,4)!=LAMARAW_ERR_UNSUPPORTED||blood_last_trap_code())goto done;
    for(unsigned i=0;i<4;i++)if(shape[i]!=77)goto done;
    printf("ordinary probe identifiable=%u decodable=%u; open and metadata shape unsupported, no inferred dimensions, no trap\n",known,dec);rc=0;
done:
    if(c)lamaraw_context_destroy(c);
    free(b);return rc;
}
