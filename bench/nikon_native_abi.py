# SPDX-License-Identifier: LGPL-2.1-or-later
# Physical guarded Nikon C ABI native raster recheck.
import ctypes as C,sys,struct,hashlib
from pathlib import Path
lib,fixture,reference,w,h=sys.argv[1:];w,h=int(w),int(h)
L=C.CDLL(lib); u64=C.c_uint64; u32=C.c_uint32; sz=C.c_size_t; i32=C.c_int32; ptr=C.c_void_p
def bind(name,args,result=i32):
 f=getattr(L,'lamaraw_'+name);f.argtypes=args;f.restype=result;return f
ctxnew=bind('context_create',[u32,u64,u32,u32,u64,u32],u64)
ctxdrop=bind('context_destroy',[u64]);fopen=bind('open_memory',[u64,ptr,sz],u64)
fdrop=bind('file_destroy',[u64]);error=bind('last_error_code',[u64])
mi=bind('memory_info_v1',[u64,ptr,sz,ptr,sz]);borrow=bind('decode_memory_u16_v1',[u64,ptr,sz,ptr,sz])
dec=bind('decode',[u64,u32,u32,u32,u32,ptr,sz]);strided=bind('decode_strided',[u64,u32,u32,u32,u32,u32,ptr,sz]);typed=bind('decode_u16_v1',[u64,u32,u32,u32,u32,u32,ptr,sz])
filesize={q:bind('file_'+q,[u64],u32) for q in ['width','height','cpp','bits','white','orientation']}
cfa=bind('file_cfa',[u64,ptr,ptr,ptr,sz]);wb=bind('file_camera_wb_v1',[u64,ptr,sz]);crop=bind('file_crop',[u64,ptr,ptr,ptr,ptr])
data=Path(fixture).read_bytes();inp=C.create_string_buffer(data);ref=Path(reference).read_bytes();n=w*h;assert len(ref)==2*n
for budget in [0,256*1024*1024]:
 ctx=ctxnew(8,budget,0,0,0,0);assert ctx
 f=fopen(ctx,inp,len(data))
 if not f: print('open_error',error(ctx));sys.exit(3)
 shape=[filesize[q](f) for q in ['width','height','cpp','bits']]
 assert shape==[w,h,1,12],shape
 rows=u32();cols=u32();colors=(C.c_uint8*4)();cn=cfa(f,C.byref(rows),C.byref(cols),colors,4)
 gains=(u32*4)();wn=wb(f,gains,16)
 margins=(u32*4)();cr=crop(f,*[C.byref(margins,i*4) for i in range(4)])
 print('metadata',budget,shape,cn,list(colors),wn,list(gains),cr,list(margins),filesize['white'](f),filesize['orientation'](f))
 def check(name,call,byteslen):
  out=C.create_string_buffer(b'\xca'*(byteslen+16),byteslen+16);r=call(C.byref(out,8))
  assert r==0,(name,r,error(ctx))
  q=out.raw;assert q[:8]==b'\xca'*8 and q[-8:]==b'\xca'*8,(name,'guards')
  assert q[8:-8]==ref,(name,hashlib.sha256(q[8:-8]).hexdigest())
  print(name,budget,'exact')
 check('byte',lambda p:dec(f,0,0,0,0,p,2*n),2*n)
 check('byte_strided_full',lambda p:strided(f,0,0,0,0,w,p,2*n),2*n)
 check('typed',lambda p:typed(f,0,0,0,0,0,p,n),2*n)
 v=(u32*5)(0,0,0,0,0xcafecafe)
 assert mi(ctx,inp,len(data),v,5)==0 and list(v)==[w,h,1,12,0xcafecafe],list(v)
 check('borrowed_typed',lambda p:borrow(ctx,inp,len(data),p,n),2*n)
 rw,rh,x,y=17,11,7,9;pitch=23
 for name,call in [('roi_byte',lambda p:dec(f,x,y,rw,rh,p,2*rw*rh)),('roi_byte_strided',lambda p:strided(f,x,y,rw,rh,pitch,p,2*pitch*rh)),('roi_typed_strided',lambda p:typed(f,x,y,rw,rh,pitch,p,pitch*rh))]:
  stride=rw if name=='roi_byte' else pitch
  out=C.create_string_buffer(b'\xca'*(2*stride*rh+16),2*stride*rh+16);r=call(C.byref(out,8));assert r==0,(name,r,error(ctx))
  raw=out.raw;assert raw[:8]==b'\xca'*8 and raw[-8:]==b'\xca'*8
  for i in range(rh):
   offset=2*((i+y)*w+x);row=raw[8+2*i*stride:8+2*(i+1)*stride]
   assert row[:2*rw]==ref[offset:offset+2*rw] and row[2*rw:]==b'\xca'*(2*(stride-rw))
  print(name,budget,'exact')
 assert fdrop(f)==0;assert ctxdrop(ctx)==0
