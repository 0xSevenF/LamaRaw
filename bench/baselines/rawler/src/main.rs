// rawler_baseline - rawler decode-only baseline for LamaRaw.
//
// For each file: reads the whole file, then rawler::decode (container parsing,
// metadata and decompression into the raw CFA array), timed. File reading is
// reported separately so it can be compared with tools that read lazily.
// Prints dimensions, bits per sample, black/white levels, CFA pattern and an
// FNV-1a 64-bit hash of the raw pixel buffer (u16 samples, little-endian).
//
// usage: rawler_baseline [--runs N] <file> [file...]
//
// rawler is LGPL-2.1; this tool only calls its public API and copies no rawler code.

use std::time::Instant;

fn fnv1a(mut h: u64, data: &[u8]) -> u64 {
    for &b in data {
        h ^= b as u64;
        h = h.wrapping_mul(1099511628211);
    }
    h
}

fn main() {
    let mut args: Vec<String> = std::env::args().skip(1).collect();
    let mut runs = 5usize;
    if args.len() >= 2 && args[0] == "--runs" {
        runs = args[1].parse().unwrap_or(5).max(1);
        args.drain(0..2);
    }
    if args.is_empty() {
        eprintln!("usage: rawler_baseline [--runs N] <file>...");
        std::process::exit(2);
    }
    println!("decoder\tversion\tfile\tstatus\tmake\tmodel\twidth\theight\tcpp\tbps\tblack\twhite\tcfa\tcfa_colors\tdata\traw_hash\traw_samples\tread_ms\tdecode_ms_median\tdecode_ms_min\truns");
    let mut failed = false;
    for path in &args {
        let mut times = Vec::with_capacity(runs);
        let mut read_ms = 0.0;
        let mut first: Option<rawler::RawImage> = None;
        let mut error: Option<String> = None;
        for r in 0..runs {
            let tr = Instant::now();
            let bytes = match std::fs::read(path) {
                Ok(b) => b,
                Err(e) => { error = Some(e.to_string()); break; }
            };
            let read_t = tr.elapsed().as_secs_f64() * 1000.0;
            let src = rawler::rawsource::RawSource::new_from_slice(&bytes);
            let t0 = Instant::now();
            let decoded = std::panic::catch_unwind(|| rawler::decode(&src, &rawler::decoders::RawDecodeParams::default()));
            let dt = t0.elapsed().as_secs_f64() * 1000.0;
            match decoded {
                Ok(Ok(img)) => {
                    times.push(dt);
                    if r == 0 { read_ms = read_t; first = Some(img); }
                }
                Ok(Err(e)) => { error = Some(format!("{}", e)); break; }
                Err(_) => { error = Some("panic inside rawler".into()); break; }
            }
        }
        match (error, first) {
            (None, Some(img)) => {
                times.sort_by(|a, b| a.partial_cmp(b).unwrap());
                let n = times.len();
                let median = if n % 2 == 1 { times[n / 2] } else { (times[n / 2 - 1] + times[n / 2]) / 2.0 };
                let (hash, samples, kind) = match &img.data {
                    rawler::RawImageData::Integer(d) => {
                        let mut h = 14695981039346656037u64;
                        for v in d { h = fnv1a(h, &v.to_le_bytes()); }
                        (h, d.len(), "integer")
                    }
                    rawler::RawImageData::Float(d) => {
                        let mut h = 14695981039346656037u64;
                        for v in d { h = fnv1a(h, &v.to_le_bytes()); }
                        (h, d.len(), "float")
                    }
                };
                let cfa = match &img.photometric {
                    rawler::rawimage::RawPhotometricInterpretation::Cfa(c) => (c.cfa.name.clone(), img.cpp),
                    rawler::rawimage::RawPhotometricInterpretation::BlackIsZero => ("BlackIsZero".into(), 0),
                    other => (format!("{:?}", other).split('(').next().unwrap_or("").to_string(), 0),
                };
                let black: Vec<String> = img.blacklevel.levels.iter().map(|r| format!("{}", r.as_f32())).collect();
                let white: Vec<String> = img.whitelevel.0.iter().map(|w| w.to_string()).collect();
                println!("rawler\t{}\t{}\tok\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{}\t{:016x}\t{}\t{:.2}\t{:.2}\t{:.2}\t{}",
                    env!("RAWLER_VERSION"), path, img.make, img.model, img.width, img.height, img.cpp, img.bps,
                    black.join("/"), white.join("/"), cfa.0, cfa.1, kind, hash, samples, read_ms, median, times[0], n);
            }
            (e, _) => {
                failed = true;
                println!("rawler\t{}\t{}\terror({}){}", env!("RAWLER_VERSION"), path, e.unwrap_or_default().replace(['\t', '\n'], " "), "\t".repeat(17));
            }
        }
    }
    if failed { std::process::exit(1); }
}
