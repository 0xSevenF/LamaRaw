use std::{env,fs::File,io::{BufWriter,Write}};
fn main() {
  let args:Vec<_>=env::args().collect(); assert_eq!(args.len(),3);
  let im=rawler::decode_file(&args[1]).expect("native decode");
  assert_eq!((im.width,im.height,im.cpp),(1552,1024,1));
  let rawler::RawImageData::Integer(data)=im.data else {panic!("not native integer")};
  assert_eq!(data.len(),1552*1024);
  let mut f=BufWriter::new(File::create(&args[2]).unwrap());
  let mut hash=0xcbf29ce484222325u64;
  for v in data {assert!(v<=1023); let b=v.to_le_bytes(); f.write_all(&b).unwrap(); for x in b { hash=(hash^(x as u64)).wrapping_mul(0x100000001b3); }}
  f.flush().unwrap();
  println!("native {}x{} cpp={} bps={} fnv={:016x}",im.width,im.height,im.cpp,im.bps,hash);
}
