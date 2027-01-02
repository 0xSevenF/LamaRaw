# SPDX-License-Identifier: LGPL-2.1-or-later
# Physical in-memory Nikon as-shot WB corruption controls; no files modified.
import ctypes as C,struct,sys
from pathlib import Path
L=C.CDLL(sys.argv[1]);u64=C.c_uint64;u32=C.c_uint32;sz=C.c_size_t;p=C.c_void_p
def bind(name,args,result=C.c_int32):
 f=getattr(L,'lamaraw_'+name);f.argtypes=args;f.restype=result;return f
ctxnew=bind('context_create',[u32,u64,u32,u32,u64,u32],u64);ctxdrop=bind('context_destroy',[u64])
fopen=bind('open_memory',[u64,p,sz],u64);fdrop=bind('file_destroy',[u64]);err=bind('last_error_code',[u64]);wb=bind('file_camera_wb_v1',[u64,p,sz])
trap=L.blood_last_trap_code;trap.argtypes=[];trap.restype=C.c_int32
ctx=ctxnew(8,256*1024*1024,0,0,0,0);assert ctx and not trap()
for f in map(Path,sys.argv[2:]):
 b=bytearray(f.read_bytes());order='<' if b[:2]==b'II' else '>'
 def u16(o):return struct.unpack_from(order+'H',b,o)[0]
 def u32at(o):return struct.unpack_from(order+'I',b,o)[0]
 def ifd(off,base):
  n=u16(off);out={}
  for ix in range(n):
   po=off+2+ix*12;tag,ft,c,of=struct.unpack_from(order+'HHII',b,po)
   cnt={1:1,2:1,3:2,4:4,5:8,7:1,9:4,10:8}.get(ft,1)*c;at=po+8 if cnt<=4 else base+of
   out[tag]=(ft,c,at,po)
  return out
 first=ifd(u32at(4),0);exif=ifd(u32at(first[34665][2]),0);ft,mc,mo,me=exif[37500]
 base=mo+10 if b[mo:mo+6]==b'Nikon\0' else 0
 mn=ifd(base+u32at(base+4),base) if base else ifd(mo,0)
 tag=0x97 if f.name=='d100.nef' else 0xc
 ft,c,off,entry=mn[tag]
 mods=[('count',entry+4,struct.pack(order+'I',c-1)),('offset-outside',entry+8,struct.pack(order+'I',0xffffffff)),
       ('offset-inside-header',entry+8,struct.pack(order+'I',0)),
       ('wrong-type',entry+2,struct.pack(order+'H',2)),
       ('wrong-version' if tag==0x97 else 'zero-denominator',off if tag==0x97 else off+4,b'X' if tag==0x97 else struct.pack(order+'I',0)),
       ('zero-green' if tag==0x97 else 'different-denominator',off+76 if tag==0x97 else off+12,struct.pack(order+'H',0) if tag==0x97 else struct.pack(order+'I',255))]
 for name,pos,val in mods:
  copy=bytearray(b);copy[pos:pos+len(val)]=val
  buf=(C.c_uint8*len(copy)).from_buffer(copy);h=fopen(ctx,buf,len(copy));assert not trap(),(f,name,'open trap')
  if not h:
   assert err(ctx)!=9,(f,name,'trap');print(f.name,name,'clean open rejection',err(ctx));continue
  out=(C.c_uint8*24)(*([0xca]*24));n=wb(h,C.byref(out,4),16)
  assert not trap() and n==0 and bytes(out)==b'\xca'*24,(f,name,n,list(out))
  assert fdrop(h)==0
  print(f.name,name,'WB absent canaries exact')
assert ctxdrop(ctx)==0
