/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 *
 * ARM64 NEON is mandatory, so this TU is compiled for the baseline ARM64
 * target. Dispatch is compile-time: unpack uses these kernels unless the
 * forced-scalar test mode is on.
 */
#include "lr_simd.h"

#if defined(__aarch64__) || defined(_M_ARM64)
#define LR_VEC_BYTES 16
#define LR_FN(name) lr_##name##_neon
#define LR_TARGET
#include "lr_simd_kernels.h"
#else
typedef int lr_simd_neon_unused;
#endif
