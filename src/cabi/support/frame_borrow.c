/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Narrow raw-pointer gateway for the explicit CR3 frame ABI. The public
 * Blood exports only nullable raw pointers; this C range check runs before
 * the internal slice roots. No borrowed pointer is retained. */
#include <stdint.h>
#include <stddef.h>
#if !defined(_WIN32) && (defined(__GNUC__) || defined(__clang__))
#define LAMARAW_FRAME_HIDDEN __attribute__((visibility("hidden")))
#else
#define LAMARAW_FRAME_HIDDEN
#endif
LAMARAW_FRAME_HIDDEN extern int32_t lamaraw_cr3_frame_shape_borrow_internal(const uint8_t *,size_t,uint32_t *,size_t,uint64_t,uint32_t);
LAMARAW_FRAME_HIDDEN extern int32_t lamaraw_cr3_frame_decode_borrow_internal(const uint8_t *,size_t,uint16_t *,size_t,uint64_t,uint32_t);
LAMARAW_FRAME_HIDDEN extern int32_t lamaraw_cr3_frame_calibration_borrow_internal(const uint8_t *,size_t,uint32_t *,size_t,uint64_t,uint32_t);
static int ranges_ok(const void *src,size_t len,const void *dst,size_t count,size_t unit,size_t alignment){
    if(!src||!dst||!len||!count||len>PTRDIFF_MAX||count>PTRDIFF_MAX/unit||count>SIZE_MAX/unit)return 0;
    uintptr_t a=(uintptr_t)src,b=(uintptr_t)dst;size_t out_bytes=count*unit;
    if(b%alignment||len>UINTPTR_MAX-a||out_bytes>UINTPTR_MAX-b)return 0;
    return !(a<b+out_bytes&&b<a+len);
}
LAMARAW_FRAME_HIDDEN int32_t lamaraw_frame_gateway_shape(const uint8_t *src,size_t len,uint32_t *dst,size_t count,uint64_t ctx,uint32_t index){
    if(!ranges_ok(src,len,dst,count,sizeof(*dst),sizeof(*dst)))return -1;
    return lamaraw_cr3_frame_shape_borrow_internal(src,len,dst,count,ctx,index);
}
LAMARAW_FRAME_HIDDEN int32_t lamaraw_frame_gateway_decode(const uint8_t *src,size_t len,uint16_t *dst,size_t count,uint64_t ctx,uint32_t index){
    if(!ranges_ok(src,len,dst,count,sizeof(*dst),sizeof(*dst)))return -1;
    return lamaraw_cr3_frame_decode_borrow_internal(src,len,dst,count,ctx,index);
}
LAMARAW_FRAME_HIDDEN int32_t lamaraw_frame_gateway_calibration(const uint8_t *src,size_t len,uint32_t *dst,size_t count,uint64_t ctx,uint32_t index){
    if(!ranges_ok(src,len,dst,count,sizeof(*dst),sizeof(*dst)))return -1;
    return lamaraw_cr3_frame_calibration_borrow_internal(src,len,dst,count,ctx,index);
}
