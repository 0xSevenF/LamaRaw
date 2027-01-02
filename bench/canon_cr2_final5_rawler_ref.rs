// SPDX-License-Identifier: LGPL-2.1-or-later
use std::io::{BufWriter,Write};
fn main()->Result<(),Box<dyn std::error::Error>>{
let a:Vec<String>=std::env::args().collect(); let i=rawler::decode_file(&a[1])?;
println!("geometry={}x{} cpp={}",i.width,i.height,i.cpp);match i.data {rawler::rawimage::RawImageData::Integer(data)=>{let mut f=BufWriter::new(std::fs::File::create(&a[2])?);let mut h=14695981039346656037u64;for v in data{let b=v.to_le_bytes();for x in b{h=(h^u64::from(x)).wrapping_mul(1099511628211);}f.write_all(&b)?;}f.flush()?;println!("fnv={h:016x}");},_=>return Err("noninteger".into())}Ok(())}
