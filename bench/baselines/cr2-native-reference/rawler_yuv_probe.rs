// Independent native stage public Rawler API consumer. Explicit validated
// strip and destination geometry provided by the container inspection.
use std::{env,fs::{self,File},io::{BufWriter,Write}};
use rawler::decompressors::ljpeg::LjpegDecompressor;
fn main() {
    let a:Vec<_>=env::args().collect();
    assert!(a.len()>=8,"INPUT OFFSET LENGTH OUT_WIDTH OUT_HEIGHT OUT_FILE SLICE_WIDTH...");
    let v=|i:usize|a[i].parse::<usize>().expect("integer");
    let (off,len,w,h)=(v(2),v(3),v(4),v(5));
    let slices:Vec<usize>=a[7..].iter().map(|s|s.parse().unwrap()).collect();
    assert!(w>0&&h>0&&w<=20000&&h<=20000&&w*h<=100_000_000);
    assert_eq!(slices.iter().sum::<usize>(),w);
    assert!(slices.iter().all(|&x| x>0&&x%2==0));
    let file=fs::read(&a[1]).unwrap();
    let src=file.get(off..off.checked_add(len).unwrap()).expect("strip bounds");
    let dec=LjpegDecompressor::new(src).expect("native JPEG");
    let (sw,sh,vs)=(dec.width(),dec.height(),dec.super_v());
    assert_eq!(dec.components(),3);assert_eq!(dec.super_h(),2);
    assert!(vs==1||vs==2); assert_eq!(sw%6,0); assert_eq!(sh%vs,0); assert_eq!(h%vs,0);
    assert_eq!(sw.checked_mul(sh).unwrap(),w*h*3);
    assert_eq!(dec.precision(),15);
    let mut coded=vec![0u16;sw*sh];
    dec.decode(&mut coded,0,sw,sw,sh,false).expect("native Y/chroma entropy");
    let gw=w/2;let gh=h/vs;let group=vs*2+2;
    let mut out=vec![0u16;gw*gh*group];
    let mut k=0usize; let mut base=0usize;
    for slice in slices{
        for y in 0..gh{for x in 0..slice/2{
            // Direct sequence of JPEG 2xV groups, then place each into
            // container-declared vertical slice and raster row.
            let sy=(k/(sw/6))*vs;let sx=(k%(sw/6))*6;
            let dst=(y*gw+base+x)*group;
            for dy in 0..vs {for dx in 0..2 {out[dst+dy*2+dx]=coded[(sy+dy)*sw+sx+dx*3];}}
            out[dst+group-2]=coded[sy*sw+sx+1];
            out[dst+group-1]=coded[sy*sw+sx+2];
            k+=1;
        }}
        base+=slice/2;
    }
    assert_eq!(k,gw*gh);assert_eq!(base,gw);
    let mut f=BufWriter::new(File::create(&a[6]).unwrap());
    let mut hash=0xcbf29ce484222325u64; let mut max=0u16;
    for &x in &out{assert!(x<=32767);max=max.max(x);let bytes=x.to_le_bytes();f.write_all(&bytes).unwrap();for b in bytes {hash=(hash^(b as u64)).wrapping_mul(0x100000001b3);}}
    f.flush().unwrap();
    println!("native_{}x{} subsampling=2x{} jpeg_samples={}x{} groups={} count={} max={} fnv={:016x}",w,h,vs,sw,sh,k,out.len(),max,hash);
}
