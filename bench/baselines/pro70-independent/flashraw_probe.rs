use std::{env,fs::File,io::{BufWriter,Write}};
use flashraw::{Backend,DecodeOptions,FlashRaw,OutputFormat,FrameSource};
fn main() {
  let args:Vec<_>=env::args().collect(); assert_eq!(args.len(),3);
  let raw=FlashRaw::open_path(&args[1]).expect("open native CRW");
  let frame=raw.decode(DecodeOptions {backend:Backend::Cpu,..DecodeOptions::new(OutputFormat::RawU16)}).expect("native decode");
  assert!(matches!(frame.source,FrameSource::Sensor));
  assert_eq!((frame.width,frame.height,frame.cpp),(1552,1024,1));
  let data=frame.as_u16().expect("not native integer");
  assert_eq!(data.len(),1552*1024);
  let mut f=BufWriter::new(File::create(&args[2]).unwrap());
  let mut hash=0xcbf29ce484222325u64;
  for &v in data {assert!(v<=1023); let b=v.to_le_bytes(); f.write_all(&b).unwrap(); for x in b { hash=(hash^(x as u64)).wrapping_mul(0x100000001b3); }}
  f.flush().unwrap();
  println!("native {}x{} cpp={} fnv={:016x}",frame.width,frame.height,frame.cpp,hash);
}
