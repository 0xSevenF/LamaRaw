// rawmakase_baseline - RAWmakase (rawmakase-raw) decode-only baseline for LamaRaw.
//
// For each file and each run:
//   1. read the whole file into memory                       -> read_ms
//   2. rawmakase_raw::open (container + metadata)            -> part of decode_ms
//   3. rawmakase_raw::decode (sensor data -> Sensor)         -> part of decode_ms
// decode_ms is open + decode, i.e. container parsing, metadata and decompression
// into the raw sensor buffer, with no demosaic and no scaling.
// Prints dimensions, channels, black/white levels, CFA pattern and an FNV-1a
// 64-bit hash of the sensor samples (u16 little-endian), the same hash the
// LibRaw, rawler and RawSpeed tools compute.
//
// usage: rawmakase_baseline [--runs N] [--dump out.raw] <file>...

use std::time::Instant;

fn fnv1a(mut h: u64, data: &[u8]) -> u64 {
    for &b in data {
        h ^= b as u64;
        h = h.wrapping_mul(1099511628211);
    }
    h
}

fn median(v: &mut Vec<f64>) -> f64 {
    v.sort_by(|a, b| a.partial_cmp(b).unwrap());
    let n = v.len();
    if n % 2 == 1 { v[n / 2] } else { (v[n / 2 - 1] + v[n / 2]) / 2.0 }
}

fn cfa_string(cfa: &Option<rawmakase_raw::Cfa>) -> String {
    let Some(c) = cfa else { return "none".into() };
    let names = ['R', 'G', 'B', 'G'];
    let s: String = c.colors.iter().map(|&v| *names.get(v as usize).unwrap_or(&'?')).collect();
    if c.rows == 6 && c.cols == 6 { format!("X-Trans:{s}") } else { s }
}

fn main() {
    let mut args: Vec<String> = std::env::args().skip(1).collect();
    let mut runs = 5usize;
    let mut dump: Option<String> = None;
    while args.first().map(|a| a.starts_with("--")).unwrap_or(false) {
        match args[0].as_str() {
            "--runs" if args.len() >= 2 => { runs = args[1].parse().unwrap_or(5).max(1); args.drain(0..2); }
            "--dump" if args.len() >= 2 => { dump = Some(args[1].clone()); args.drain(0..2); }
            _ => { eprintln!("unknown option {}", args[0]); std::process::exit(2); }
        }
    }
    if args.is_empty() {
        eprintln!("usage: rawmakase_baseline [--runs N] [--dump out.raw] <file>...");
        std::process::exit(2);
    }
    let threads = rayon::current_num_threads();
    println!("decoder\tversion\tfile\tstatus\tmake\tmodel\traw_width\traw_height\tcpp\tblack\twhite\tcfa\tdata\traw_hash\traw_samples\tread_ms_median\tdecode_ms_median\tdecode_ms_min\tthreads\truns");
    let mut failed = false;
    for path in &args {
        let mut reads = Vec::new();
        let mut decs = Vec::new();
        let mut error: Option<String> = None;
        let mut first: Option<(rawmakase_raw::RawInfo, rawmakase_raw::Sensor)> = None;
        for r in 0..runs {
            let tr = Instant::now();
            let bytes = match std::fs::read(path) {
                Ok(b) => b,
                Err(e) => { error = Some(e.to_string()); break; }
            };
            reads.push(tr.elapsed().as_secs_f64() * 1000.0);
            let t0 = Instant::now();
            let res = std::panic::catch_unwind(|| -> Result<_, String> {
                let info = rawmakase_raw::open(&bytes).map_err(|e| format!("{e:?}"))?;
                let sensor = rawmakase_raw::decode(&info, &bytes, rawmakase_cancel::Cancel::NEVER).map_err(|e| format!("{e:?}"))?;
                Ok((info, sensor))
            });
            let dt = t0.elapsed().as_secs_f64() * 1000.0;
            match res {
                Ok(Ok(v)) => { decs.push(dt); if r == 0 { first = Some(v); } }
                Ok(Err(e)) => { error = Some(e); break; }
                Err(_) => { error = Some("panic inside rawmakase-raw".into()); break; }
            }
        }
        match (error, first) {
            (None, Some((info, s))) => {
                let rm = median(&mut reads);
                let dm = median(&mut decs);
                let dmin = decs[0];
                let (hash, samples, kind, bytes_out) = match &s.data {
                    rawmakase_raw::SensorData::U16(d) => {
                        let mut h = 14695981039346656037u64;
                        let mut out = Vec::with_capacity(d.len() * 2);
                        for v in d { let b = v.to_le_bytes(); h = fnv1a(h, &b); out.extend_from_slice(&b); }
                        (h, d.len(), "u16", out)
                    }
                    rawmakase_raw::SensorData::F32(d) => {
                        let mut h = 14695981039346656037u64;
                        for v in d { h = fnv1a(h, &v.to_le_bytes()); }
                        (h, d.len(), "f32", Vec::new())
                    }
                };
                if let Some(p) = &dump { let _ = std::fs::write(p, &bytes_out); }
                println!("rawmakase\t{}\t{}\tok\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{:016x}\t{}\t{:.2}\t{:.2}\t{:.2}\t{}\t{}",
                    rawmakase_raw::VERSION.replace('\t', " "), path, info.make, info.model, s.width, s.height, s.channels,
                    s.black.iter().map(|b| b.to_string()).collect::<Vec<_>>().join("/"), s.white,
                    cfa_string(&info.cfa), kind, hash, samples, rm, dm, dmin, threads, decs.len());
            }
            (e, _) => {
                failed = true;
                let msg = e.unwrap_or_default().replace(['\t', '\n'], " ");
                println!("rawmakase\t{}\t{}\terror({}){}", rawmakase_raw::VERSION, path, msg, "\t".repeat(16));
            }
        }
    }
    if failed { std::process::exit(1); }
}
