# SPDX-License-Identifier: LGPL-2.1-or-later
# Read-only, SHA-pinned Canon burst physical observations of bounded CTMD color words.
# Emit only explicit numeric native calibration fields, not private tags.
import mmap,struct,pathlib,hashlib,sys
p=pathlib.Path(sys.argv[1]);pins={'4c9a891177eca0ef24e5df1e2e6ef9c3d386ce76deac9c6c355e494599e2012d':(161309192,11,120466),'6478f75c206e4e731ad3ace58d07f1f84bb57b42f82ae20af039bbfe96d4a0ee':(196768520,26,117082),'ad3c93b86aebf13f7debc41dfa73e9c7578a1830d3a23dcb2852ed09db11fbe4':(1158930168,66,117082)}
assert p.stem in pins and hashlib.file_digest(p.open('rb'),'sha256').hexdigest()==p.stem
expected_bytes,expected_frames,expected_ctmd_bytes=pins[p.stem];assert p.stat().st_size==expected_bytes
f=p.open('rb');d=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ)
def load(buf,p,n,endian='big'):
 assert p>=0 and p+n<=len(buf)
 return int.from_bytes(buf[p:p+n],endian)
def boxes(start,end):
 pos=start;out=[]
 while pos<end:
  assert pos+8<=end
  n=load(d,pos,4);tag=d[pos+4:pos+8];h=8
  if n==1:n=load(d,pos+8,8);h=16
  if n==0:n=end-pos
  if tag==b'uuid':h+=16
  assert n>=h and pos+n<=end
  out.append((tag,pos+h,pos+n));pos+=n
 assert pos==end
 return out
def one(lst,tag):
 v=[x for x in lst if x[0]==tag];assert len(v)==1,(tag,len(v));return v[0]
def child(box,tag):return one(boxes(box[1],box[2]),tag)
top=boxes(0,len(d));moov=one(top,b'moov');ctmd=[]
for t in boxes(moov[1],moov[2]):
 if t[0]!=b'trak':continue
 stbl=child(child(child(t,b'mdia'),b'minf'),b'stbl');b=boxes(stbl[1],stbl[2]);stsd=one(b,b'stsd');entries=boxes(stsd[1]+8,stsd[2]);assert load(d,stsd[1]+4,4)==1 and len(entries)==1
 if entries[0][0]!=b'CTMD':continue
 sz=one(b,b'stsz');sc=one(b,b'stsc');off=one(b,b'co64') if any(x[0]==b'co64' for x in b) else one(b,b'stco');w=8 if off[0]==b'co64' else 4
 assert load(d,sc[1]+4,4)==1 and [load(d,sc[1]+x,4) for x in [8,12,16]]==[1,1,1]
 n=load(d,sz[1]+8,4);size=load(d,sz[1]+4,4);assert n==expected_frames and size==expected_ctmd_bytes and n==load(d,off[1]+4,4);assert off[1]+8+w*n==off[2]
 for i in range(n):
  pos=load(d,off[1]+8+w*i,w);assert any(x[0]==b'mdat' and x[1]<=pos and pos+size<=x[2] for x in top);ctmd.append((pos,size))
assert len(ctmd)==expected_frames and all(ctmd[i][0]+ctmd[i][1]<=ctmd[i+1][0] for i in range(expected_frames-1))
def get_color(buf):
 p=0;found=[]
 while p<len(buf):
  assert p+6<=len(buf);n=load(buf,p,4,'little');kind=load(buf,p+4,2,'little');assert n>=6 and p+n<=len(buf)
  if kind in (7,8) and n>=12:
   i=p+12
   while i<p+n:
    assert i+8<=p+n;nn=load(buf,i,4,'little');tag=load(buf,i+4,4,'little');assert nn>=8 and i+nn<=p+n
    if tag==0x927c and nn>16:
     v=buf[i+8:i+nn];endian='little' if v[:2]==b'II' else 'big';assert v[:2] in (b'II',b'MM') and load(v,2,2,endian)==42;at=load(v,4,4,endian);nnn=load(v,at,2,endian);assert nnn<=4096 and at+2+nnn*12<=len(v)
     for k in range(nnn):
      q=at+2+k*12
      if load(v,q,2,endian)==0x4001:
       assert load(v,q+2,2,endian)==3;ct=load(v,q+4,4,endian);data=load(v,q+8,4,endian);assert 0<ct<=10000 and data+ct*2<=len(v);found.append([load(v,data+j*2,2,endian) for j in range(ct)])
    i+=nn
  p+=n
 assert len(found)==1,len(found)
 return found[0]
def quad(values): return '/'.join(map(str,values))
print('frame\tctmd_offset\tctmd_size\tcolordata_count\tcolordata_version\tnative_wb_rg_gb\tprimary_black_rg_gb\tfallback_black_rg_gb\tnormal_white\tspecular_white')
for i,(pos,n) in enumerate(ctmd):
 v=get_color(d[pos:pos+n]);assert len(v)==3778 and v[0]==48
 print(i,pos,n,len(v),v[0],quad(v[0x69:0x6d]),quad(v[0x27c:0x280]),quad(v[0x16b:0x16f]),v[0x280],v[0x281],sep='\t')
