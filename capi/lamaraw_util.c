/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 *
 * C helpers over the Blood cdylib: versioned options, caller I/O, trap check.
 */
#include "lamaraw.h"

#include <stdlib.h>
#include <string.h>

int32_t lamaraw_check_trap(void) {
    if (blood_last_trap_code() != 0) {
        return LAMARAW_ERR_TRAP;
    }
    return LAMARAW_OK;
}

lamaraw_context lamaraw_context_create_opts(const lamaraw_options *opts) {
    uint32_t threads = 0;
    uint64_t max_memory = 0;
    uint32_t max_width = 100000;
    uint32_t max_height = 100000;
    uint64_t max_samples = 1600000000ull;
    uint32_t flags = LAMARAW_FLAG_SAFE_MODE;
    if (opts != NULL && opts->size >= 8) {
        if (opts->size >= 16) {
            threads = opts->threads;
            flags = opts->flags ? opts->flags : flags;
        }
        if (opts->size >= 24) {
            max_memory = opts->max_memory;
        }
        if (opts->size >= 32) {
            max_width = opts->max_width ? opts->max_width : max_width;
            max_height = opts->max_height ? opts->max_height : max_height;
        }
        if (opts->size >= 40) {
            max_samples = opts->max_samples ? opts->max_samples : max_samples;
        }
    }
    return lamaraw_context_create(threads, max_memory, max_width, max_height, max_samples, flags);
}

lamaraw_file lamaraw_open_io(lamaraw_context ctx, const lamaraw_io *io) {
    uint64_t size = 0;
    uint8_t *buf;
    uint64_t off = 0;
    lamaraw_file file;
    if (io == NULL || io->size < sizeof(lamaraw_io) || io->size_fn == NULL || io->read_fn == NULL) {
        return 0;
    }
    if (io->size_fn(io->user, &size) != 0 || size == 0 || size > 0x7fffffffull) {
        return 0;
    }
    buf = (uint8_t *)malloc((size_t)size);
    if (buf == NULL) {
        return 0;
    }
    while (off < size) {
        size_t got = 0;
        size_t chunk = (size_t)(size - off);
        if (io->read_fn(io->user, off, buf + off, chunk, &got) != 0 || got == 0) {
            free(buf);
            return 0;
        }
        off += got;
    }
    file = lamaraw_open_memory(ctx, buf, (size_t)size);
    free(buf);
    return file;
}
