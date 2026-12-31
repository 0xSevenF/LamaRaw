@echo off
rem Builds the RAWmakase (rawmakase-raw) baseline in release mode with target-cpu=native.
rem Needs Rust 1.98 or newer (edition 2024). rawmakase-raw is fetched by cargo from
rem github.com/pch/rawmakase at the commit pinned in Cargo.toml (MIT).
setlocal
cd /d "%~dp0"
set RUSTFLAGS=-C target-cpu=native
cargo build --release --locked
if errorlevel 1 (echo build failed & exit /b 1)
echo built target\release\rawmakase-baseline.exe
