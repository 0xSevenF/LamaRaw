# SPDX-License-Identifier: LGPL-2.1-or-later
"""Candidate test for eight explicitly observed Type3 2/17 native WB rasters.
Run only against the pinned public files, outside the checkout.
No source fixture or mutated images are written.
"""
import ctypes as C
import hashlib
from pathlib import Path
import struct
import sys
LIB = C.CDLL(sys.argv[1])
U64, U32, SZ, P = C.c_uint64, C.c_uint32, C.c_size_t, C.c_void_p
def bind(name, args, restype=C.c_int32):
    f = getattr(LIB, "lamaraw_" + name)
    f.argtypes, f.restype = args, restype
    return f
new = bind("context_create", [U32,U64,U32,U32,U64,U32], U64)
drop = bind("context_destroy", [U64])
op = bind("open_memory", [U64,P,SZ], U64)
fd = bind("file_destroy", [U64])
wb = bind("file_camera_wb_v1", [U64,P,SZ])
err = bind("last_error_code", [U64])
trap = LIB.blood_last_trap_code
trap.argtypes, trap.restype = [], C.c_int32
known = {
    "8c8cf431f5807e2d216318f8a42e30a4d4f8561e325eb6495d9aa0e466ef53fe": (1110,512,512,807),
    "b0c7a24a4efd41a45ce03bac7eae3056bc5f8fc9dfbd9bdb08b569ab42734205": (884,512,512,684),
    "4c75e683bd4e751615c93842f519579cde8e0e7fbee3cc58ba7f6a1a23f060dc": (884,512,512,684),
    '7cd1caa3fbf7f19348ea3cc3dd31927a4bc1b105a4a90dab36a46e7693eacff1': (1110, 512, 512, 807),
    '13c1ec5c2d020b3038d9cb660bc0e0b5a52cb9fe12561dec9ba0e9919e9cbee2': (609, 512, 512, 1085),
    'b4cdb8ecf8a971ec023dd242251c6cbfb19966914e37c2311dc9813a7ab5e15f': (609, 512, 512, 1086),
    'b2166f9ac7a9f348da74f51055b8e1a03a3bcac7bff8d0863a74618c1b402765': (996, 512, 512, 588),
    '33a6a4838bc9d80fa1cb2e7c2011e52ca9f4965a26e67b604412c69928d37c45': (994, 512, 512, 589),
}
def read_dir(b, off, base):
    assert 0 <= off <= len(b)-2
    count, = struct.unpack_from("<H", b, off)
    assert off+2+12*count+4 <= len(b)
    rows = {}
    sizes = {1:1,2:1,3:2,4:4,5:8,7:1,9:4,10:8}
    for ix in range(count):
        at = off+2+12*ix
        tag, kind, n, value = struct.unpack_from("<HHII", b, at)
        size = sizes.get(kind, 1)*n
        vo = at+8 if size <= 4 else base+value
        assert tag not in rows
        rows[tag] = (kind,n,vo,at)
    return rows
def at32(b, pos):
    return struct.unpack_from("<I",b,pos)[0]
def check(ctx, b, good=None, allow_open_reject=False):
    arr = (C.c_uint8*len(b)).from_buffer(b)
    f = op(ctx, arr, len(b))
    assert not trap()
    if not f:
        assert good is None and allow_open_reject and err(ctx)!=9
        return "structural_reject"
    out = (C.c_uint8*24)(*([0xca]*24))
    n = wb(f,C.byref(out,4),16)
    assert not trap()
    if good is None:
        assert n==0 and bytes(out)==b"\xca"*24
        result="WB_absent_untouched"
    else:
        assert n==4 and bytes(out)[:4]==bytes(out)[20:]==b"\xca"*4
        assert struct.unpack_from("<IIII",bytes(out),4)==good
        result="WB_exact"
    assert fd(f)==0
    return result
print("input_sha256\tbudget\tcase\tresult")
for path in map(Path,sys.argv[2:]):
    data=bytearray(path.read_bytes())
    sha=hashlib.sha256(data).hexdigest()
    exp=known[sha]
    assert data[:2]==b"II"
    first=read_dir(data,at32(data,4),0)
    exif=read_dir(data,at32(data,first[34665][2]),0)
    note=exif[37500][2]
    base=note+10
    assert bytes(data[note:base])==bytes.fromhex("4e696b6f6e0002110000")
    off=base+at32(data,base+4)
    nt=read_dir(data,off,base)
    kind,count,ptr,entry=nt[0xC]
    assert (kind,count)==(5,4)
    words=struct.unpack_from("<IIIIIIII",data,ptr)
    assert words==(exp[0],exp[1],exp[3],exp[1],exp[1],exp[1],exp[2],exp[2])
    other=nt[0x3D][3]
    changes=[
        ("wrong_count",entry+4,struct.pack("<I",3),False),
        ("wrong_type",entry+2,struct.pack("<H",2),False),
        ("outside_note",entry+8,struct.pack("<I",0xffffffff),False),
        ("inside_tiff_header",entry+8,struct.pack("<I",0),False),
        ("inside_note_ifd",entry+8,struct.pack("<I",off-base),False),
        ("zero_denom",ptr+4,struct.pack("<I",0),False),
        ("different_denom",ptr+12,struct.pack("<I",511),False),
        ("green_not_unity",ptr+16,struct.pack("<I",511),False),
        ("duplicate_WB",other,struct.pack("<H",0xC),False),
        ("duplicate_flag",other,struct.pack("<H",0x51 if 0x51 in nt else 0x93),True),
    ]
    for budget in (0,256*1024*1024):
        ctx=new(8,budget,0,0,0,0)
        assert ctx and not trap()
        print(sha,budget,"original",check(ctx,data,exp),sep="\t")
        for label,pos,repl,may_reject in changes:
            original=data[pos:pos+len(repl)]
            data[pos:pos+len(repl)]=repl
            result=check(ctx,data,allow_open_reject=may_reject)
            data[pos:pos+len(repl)]=original
            print(sha,budget,label,result,sep="\t")
        assert drop(ctx)==0
        assert hashlib.sha256(data).hexdigest()==sha
