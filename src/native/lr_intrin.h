/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 *
 * LamaRaw C intrinsics shim. Blood 0.0.28 cannot emit prefetch, SIMD
 * lane-type bitcasts, or unchecked loads. These entry points are called
 * once per row (or once per tile), never once per pixel.
 *
 * All buffers are borrowed for the duration of the call. Callers must
 * pass exact slice lengths. Functions return 0 on success and -1 when a
 * bounds check fails; they never write past dst.
 */
#ifndef LR_INTRIN_H
#define LR_INTRIN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Bit 0 SSE4.1, 1 AVX2, 2 AVX-512F, 3 BMI2, 4 NEON, 5 WASM SIMD128, 6 AVX-512BW. */
uint32_t lr_cpu_features(void);

/* Force an unpack ISA for tests. 0=auto, 1=scalar, 2=sse41, 3=avx2,
 * 4=avx512, 5=neon, 6=wasm128. Returns 0 on success, -1 if unavailable.
 * LAMARAW_SIMD=scalar|sse41|avx2|avx512|neon|wasm|auto is read once. */
int lr_simd_force(uint32_t isa);
uint32_t lr_simd_active(void);

void lr_prefetch_t0(const uint8_t *p, size_t n, size_t at);
void lr_prefetch_range(const uint8_t *p, size_t n, size_t at, size_t bytes);

uint64_t lr_load_u64_be(const uint8_t *p, size_t n, size_t at);
uint64_t lr_load_u64_le(const uint8_t *p, size_t n, size_t at);
uint16_t lr_bswap16(uint16_t x);
uint32_t lr_bswap32(uint32_t x);
uint64_t lr_bswap64(uint64_t x);
uint32_t lr_lzcnt32(uint32_t x);
uint32_t lr_tzcnt32(uint32_t x);
uint32_t lr_rbit32(uint32_t x);
uint64_t lr_pext64(uint64_t x, uint64_t mask);

/* Reinterpret 32 packed bytes as 16 little-endian u16 lanes and store. */
int lr_bitcast_u8x32_to_u16(const uint8_t *src, size_t src_n,
                            uint16_t *dst, size_t dst_n);

/* Streaming store of 16 u16 values. Falls back to a normal store. */
int lr_stream_u16x16(const uint16_t *src, size_t src_n,
                     uint16_t *dst, size_t dst_n);

/*
 * Unpack one packed row. bps is 8, 10, 12, 14 or 16.
 * little is used only for bps==16 (DNG byte order).
 * Returns samples written, or -1 on error.
 */
int64_t lr_unpack_row(const uint8_t *src, size_t src_n, size_t src_off,
                      uint16_t *dst, size_t dst_n, size_t dst_off,
                      uint64_t samples, uint32_t bps, uint32_t little,
                      const uint16_t *curve, size_t curve_n);

/*
 * Decode one lossless-JPEG tile, predictor 1, 1 component, no curve,
 * point transform 0. Writes into dst[dst_base + y*dst_stride + x].
 * fast/fast_n is the 11-bit combined LUT (2048 i32 entries).
 * Returns 0 on success, -1 on error.
 */
int lr_lj92_pred1_c1(const uint8_t *data, size_t data_n,
                     size_t scan_offset,
                     const int32_t *fast, size_t fast_n,
                     uint16_t *dst, size_t dst_n,
                     size_t dst_base, size_t dst_stride,
                     uint64_t width, uint64_t height,
                     uint64_t copy_w, uint64_t copy_h,
                     uint32_t precision);

#ifdef __cplusplus
}
#endif

#endif
