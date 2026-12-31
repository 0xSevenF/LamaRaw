/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 *
 * ISA entry points for the portable unpack kernels. Scalar unpack stays in
 * lr_intrin.c and is always available.
 */
#ifndef LR_SIMD_H
#define LR_SIMD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
    LR_ISA_AUTO = 0,
    LR_ISA_SCALAR = 1,
    LR_ISA_SSE41 = 2,
    LR_ISA_AVX2 = 3,
    LR_ISA_AVX512 = 4,
    LR_ISA_NEON = 5,
    LR_ISA_WASM128 = 6
};

enum {
    LR_FEAT_SSE41 = 1u,
    LR_FEAT_AVX2 = 2u,
    LR_FEAT_AVX512F = 4u,
    LR_FEAT_BMI2 = 8u,
    LR_FEAT_NEON = 16u,
    LR_FEAT_WASM128 = 32u,
    LR_FEAT_AVX512BW = 64u
};

#if defined(__x86_64__) || defined(_M_X64)
void lr_unpack8_sse41(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack16_sse41(const uint8_t *src, uint16_t *dst, uint64_t n, int little);
void lr_unpack10_sse41(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack12_sse41(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack14_sse41(const uint8_t *src, uint16_t *dst, uint64_t n);

void lr_unpack8_avx2(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack16_avx2(const uint8_t *src, uint16_t *dst, uint64_t n, int little);
void lr_unpack10_avx2(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack12_avx2(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack14_avx2(const uint8_t *src, uint16_t *dst, uint64_t n);

void lr_unpack8_avx512(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack16_avx512(const uint8_t *src, uint16_t *dst, uint64_t n, int little);
void lr_unpack10_avx512(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack12_avx512(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack14_avx512(const uint8_t *src, uint16_t *dst, uint64_t n);
#endif

#if defined(__aarch64__) || defined(_M_ARM64)
void lr_unpack8_neon(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack16_neon(const uint8_t *src, uint16_t *dst, uint64_t n, int little);
void lr_unpack10_neon(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack12_neon(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack14_neon(const uint8_t *src, uint16_t *dst, uint64_t n);
#endif

#if defined(__wasm__)
void lr_unpack8_wasm128(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack16_wasm128(const uint8_t *src, uint16_t *dst, uint64_t n, int little);
void lr_unpack10_wasm128(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack12_wasm128(const uint8_t *src, uint16_t *dst, uint64_t n);
void lr_unpack14_wasm128(const uint8_t *src, uint16_t *dst, uint64_t n);
#endif

#ifdef __cplusplus
}
#endif

#endif
