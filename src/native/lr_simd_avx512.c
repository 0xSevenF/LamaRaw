/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 */
#include "lr_simd.h"

#if defined(__x86_64__) || defined(_M_X64)
#define LR_VEC_BYTES 64
#define LR_FN(name) lr_##name##_avx512
#define LR_TARGET __attribute__((target("avx512f,avx512bw")))
#include "lr_simd_kernels.h"
#else
typedef int lr_simd_avx512_unused;
#endif
