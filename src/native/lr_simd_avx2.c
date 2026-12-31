/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 */
#include "lr_simd.h"

#if defined(__x86_64__) || defined(_M_X64)
#define LR_VEC_BYTES 32
#define LR_FN(name) lr_##name##_avx2
#define LR_TARGET __attribute__((target("avx2")))
#include "lr_simd_kernels.h"
#else
typedef int lr_simd_avx2_unused;
#endif
