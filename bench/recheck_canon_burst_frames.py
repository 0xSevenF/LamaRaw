#!/usr/bin/env python3
# SPDX-License-Identifier: LGPL-2.1-or-later
"""Replay all selected physical native burst frames and their own CTMD fields.
Usage: BLOOD_THREADS=4 python3 bench/recheck_canon_burst_frames.py CORPUS_DIR COMMIT
Input files are SHA-named public fixtures, never output or retained by this tool.
"""
import csv
import ctypes as C
import hashlib
import mmap
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
EV = ROOT / "bench/evidence"
corpus = pathlib.Path(sys.argv[1])
commit = sys.argv[2]
assert sys.byteorder == "little"
lib = C.CDLL(str(ROOT / "build/liblamaraw.so"))
p, z, u, q = C.c_void_p, C.c_size_t, C.c_uint32, C.c_uint64
lib.lamaraw_context_create.argtypes = [u,q,u,u,q,u]
lib.lamaraw_context_create.restype = p
lib.lamaraw_context_destroy.argtypes = [p]
for name in ("lamaraw_cr3_memory_frame_info_v1", "lamaraw_decode_cr3_memory_frame_u16_v1", "lamaraw_cr3_memory_frame_calibration_v1"):
    fn = getattr(lib, name)
    fn.argtypes = [p,p,z,u,p,z]
    fn.restype = C.c_int32
lib.blood_last_trap_code.restype = C.c_uint32
def rows(name):
    with (EV / name).open() as f:
        return list(csv.DictReader(f, delimiter="\t"))
pixels = rows("canon-cr3-r8-burst-native-frames-2027-01-01.tsv")+rows("canon-cr3-r10-r7-native-frames-2027-01-01.tsv")
calib = rows("canon-cr3-r8-burst-frame-calibration-observations-2027-01-01.tsv")+rows("canon-cr3-r10-r7-frame-calibration-observations-2027-01-01.tsv")
truth = {(r["input_sha256"],r["frame"]):r for r in calib}
assert len(pixels)==len(truth)==103
writer = csv.writer(sys.stdout, delimiter="\t", lineterminator="\n")
writer.writerow(["input_sha256","frame","width","height","coded_bits","frame_count","native_fnv","native_sha256","native_black","native_wb","native_normal","native_specular","test_commit","exact"])
for sha in dict.fromkeys(r["input_sha256"] for r in pixels):
    with (corpus / (sha+".CR3")).open("rb") as f, mmap.mmap(f.fileno(),0,access=mmap.ACCESS_COPY) as mm:
        assert hashlib.sha256(mm).hexdigest()==sha
        source = (C.c_uint8*len(mm)).from_buffer(mm)
        ctx = lib.lamaraw_context_create(1,0,0,0,0,1)
        assert ctx
        seen = set()
        for row in (r for r in pixels if r["input_sha256"]==sha):
            i = int(row["frame_index"])
            shape=(u*6)(0,0,0,0,0,0xcafe)
            assert lib.lamaraw_cr3_memory_frame_info_v1(ctx,source,len(mm),i,shape,6)==0
            assert list(shape)==[int(row["width"]),int(row["height"]),1,int(row["coded_bits"]),int(row["frame_count"]),0xcafe]
            count=shape[0]*shape[1]
            out=(C.c_uint16*(count+1))()
            out[count]=0xcafe
            assert lib.lamaraw_decode_cr3_memory_frame_u16_v1(ctx,source,len(mm),i,out,count+1)==0
            assert out[count]==0xcafe and not lib.blood_last_trap_code()
            digest=hashlib.sha256(memoryview(out).cast("B")[:count*2]).hexdigest()
            assert digest==row["native_sha256"]==row["libraw0223_sha256"]==row["libraw023_sha256"] and digest not in seen
            seen.add(digest)
            v=(u*13)(*([0xcafe]*13))
            assert lib.lamaraw_cr3_memory_frame_calibration_v1(ctx,source,len(mm),i,v,13)==0
            r=truth[(sha,str(i))]
            black="/".join(map(str,v[1:5])); wb="/".join(map(str,v[5:9]))
            assert v[0]==15 and v[11]==shape[4] and v[12]==0xcafe and not lib.blood_last_trap_code()
            assert black==r["fallback_black_rg_gb"]==r["both_reference_native_black"]
            assert wb==r["native_wb_rg_gb"]==r["both_reference_native_wb"]
            assert str(v[9])==r["normal_white"]==r["both_reference_normal_white"]
            assert str(v[10])==r["specular_white"]==r["both_reference_specular_white"]
            # FNV is the independently verified digest of these same SHA-exact serialized bytes.
            writer.writerow([sha,i,shape[0],shape[1],shape[3],shape[4],row["native_fnv"],digest,black,wb,v[9],v[10],commit,"true"])
            sys.stdout.flush()
            del out
        assert lib.lamaraw_context_destroy(ctx)==0
        del source
