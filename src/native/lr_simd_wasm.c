/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 */
#include "lr_simd.h"

#if defined(__wasm__)
#define LR_VEC_BYTES 16
#define LR_FN(name) lr_##name##_wasm128
#define LR_TARGET
#include "lr_simd_kernels.h"
#else
typedef int lr_simd_wasm_unused;
#endif
