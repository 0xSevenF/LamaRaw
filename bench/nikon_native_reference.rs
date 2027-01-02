// SPDX-License-Identifier: LGPL-2.1-or-later
// Independent Rawler native integer raster probe, no render.
use std::io::{BufWriter,Write};
fn main() -> Result<(),Box<dyn std::error::Error>> {
 let args:Vec<String>=std::env::args().collect();
 let v=rawler::decode_file(&args[1])?;
 println!("geometry={}x{} cpp={}",v.width,v.height,v.cpp);
 match v.data {
  rawler::rawimage::RawImageData::Integer(data)=>{
   let mut file=BufWriter::new(std::fs::File::create(&args[2])?);
   let mut hash=14695981039346656037u64;
   for sample in data { let a=sample.to_le_bytes(); for b in a {hash=(hash^u64::from(b)).wrapping_mul(1099511628211);} file.write_all(&a)?; }
   file.flush()?;println!("fnv64={hash:016x}");
  }
  _=>return Err("noninteger data".into())
 }
 Ok(())
}
