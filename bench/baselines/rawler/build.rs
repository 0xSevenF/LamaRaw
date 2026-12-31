fn main() {
    let v = std::env::var("CARGO_PKG_VERSION").unwrap_or_default();
    let _ = v;
    // Record the resolved rawler version from Cargo.lock if present.
    let lock = std::fs::read_to_string("Cargo.lock").unwrap_or_default();
    let mut ver = String::from("unknown");
    let mut lines = lock.lines();
    while let Some(l) = lines.next() {
        if l.trim() == "name = \"rawler\"" {
            if let Some(n) = lines.next() {
                ver = n.trim().trim_start_matches("version = ").trim_matches('"').to_string();
            }
            break;
        }
    }
    println!("cargo:rustc-env=RAWLER_VERSION={}", ver);
}
