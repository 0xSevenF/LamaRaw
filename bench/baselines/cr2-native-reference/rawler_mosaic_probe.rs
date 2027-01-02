// Public Rawler entropy API native mosaic oracle for a specifically chosen
// CR2 IFD's raw strip. Caller provides independently measured slice geometry.
use std::{env,fs::{self,File},io::{BufWriter,Write}};
use rawler::decompressors::ljpeg::LjpegDecompressor;
fn main(){
 let a:Vec<_>=env::args().collect();assert!(a.len()>=8);
 let v=|i:usize|a[i].parse::<usize>().unwrap();
 let(off,len,w,h)=(v(2),v(3),v(4),v(5));
 let slices:Vec<usize>=a[7..].iter().map(|s|s.parse().unwrap()).collect();
 assert!(w>0&&h>0&&w<=20000&&h<=20000&&w*h<=100_000_000);
 assert_eq!(slices.iter().sum::<usize>(),w);assert!(slices.iter().all(|&x|x>0));
 let file=fs::read(&a[1]).unwrap();
 let src=file.get(off..off.checked_add(len).unwrap()).expect("strip bounds");
 let dec=LjpegDecompressor::new(src).expect("native JPEG");
 let(sw,sh)=(dec.width(),dec.height());
 assert_eq!((dec.super_h(),dec.super_v()),(1,1));
 assert!(dec.precision()>=10&&dec.precision()<=16);
 assert_eq!(sw.checked_mul(sh).unwrap(),w*h);
 let mut coded=vec![0u16;w*h];dec.decode(&mut coded,0,sw,sw,sh,false).unwrap();
 let mut ras=vec![0u16;w*h];
 let mut srcp=0usize;let mut col=0usize;
 for width in slices{for y in 0..h{
   let dst=y*w+col;ras[dst..dst+width].copy_from_slice(&coded[srcp..srcp+width]);srcp+=width;
 }col+=width;}
 assert_eq!(srcp,w*h);assert_eq!(col,w);
 let mut f=BufWriter::new(File::create(&a[6]).unwrap());
 let mut hash=0xcbf29ce484222325u64;
 for x in ras{assert!((x as u32)<(1u32<<dec.precision()));let bytes=x.to_le_bytes();f.write_all(&bytes).unwrap();for b in bytes{hash=(hash^(b as u64)).wrapping_mul(0x100000001b3);}}
 f.flush().unwrap();
 println!("native mosaic {}x{} SOF samples={}x{} precision={} comps={} FNV={:016x}",w,h,sw,sh,dec.precision(),dec.components(),hash);
}
