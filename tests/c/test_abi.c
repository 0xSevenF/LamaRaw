/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Local C ABI tests against synthetic DNGs. Never reads private camera photos.
 */
#include "lamaraw.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_fails = 0;

static void expect(int cond, const char *msg) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s (trap=%d %s)\n", msg, blood_last_trap_code(), blood_last_trap_msg());
        g_fails += 1;
    }
}

static uint8_t *read_file(const char *path, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    uint8_t *buf;
    long n;
    if (f == NULL) {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    n = ftell(f);
    if (n < 0) {
        fclose(f);
        return NULL;
    }
    rewind(f);
    buf = (uint8_t *)malloc((size_t)n);
    if (buf == NULL) {
        fclose(f);
        return NULL;
    }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) {
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *out_len = (size_t)n;
    return buf;
}

typedef struct mem_io {
    const uint8_t *bytes;
    uint64_t len;
} mem_io;

static int mem_size(void *user, uint64_t *out_size) {
    mem_io *m = (mem_io *)user;
    *out_size = m->len;
    return 0;
}

static int mem_read(void *user, uint64_t offset, void *dst, size_t len, size_t *got) {
    mem_io *m = (mem_io *)user;
    if (offset >= m->len) {
        *got = 0;
        return 0;
    }
    if (offset + len > m->len) {
        len = (size_t)(m->len - offset);
    }
    memcpy(dst, m->bytes + offset, len);
    *got = len;
    return 0;
}

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : "tests/synthetic/out/uncomp16.dng";
    size_t len = 0;
    uint8_t *bytes = read_file(path, &len);
    lamaraw_options opts;
    lamaraw_context ctx;
    lamaraw_file file;
    lamaraw_file file_io;
    uint32_t ident = 0, decodable = 0;
    uint32_t w, h, cpp;
    uint8_t *out;
    uint8_t *out_path;
    size_t samples;
    char make[80];
    mem_io mio;
    lamaraw_io io;
    int32_t st;

    expect(bytes != NULL, "read synthetic DNG");
    if (bytes == NULL) {
        return 1;
    }

    expect(lamaraw_abi_version() == LAMARAW_ABI_VERSION, "abi version");
    expect(lamaraw_version_packed() == 0x000200u, "library version 0.2.0");

    memset(&opts, 0, sizeof(opts));
    opts.size = (uint32_t)sizeof(opts);
    opts.abi_version = LAMARAW_ABI_VERSION;
    opts.flags = LAMARAW_FLAG_SAFE_MODE;
    ctx = lamaraw_context_create_opts(&opts);
    expect(ctx != 0, "context create");
    expect(lamaraw_camera_count(ctx) > 1000u, "baked camera table loaded");

    st = lamaraw_probe_memory(bytes, len, &ident, &decodable);
    expect(st == 0 && ident == 1 && decodable == 1, "probe synthetic DNG");

    file = lamaraw_open_memory(ctx, bytes, len);
    expect(file != 0, "open memory");
    w = lamaraw_file_width(file);
    h = lamaraw_file_height(file);
    cpp = lamaraw_file_cpp(file);
    expect(w == 8 && h == 4 && cpp == 1, "metadata dims");
    expect(lamaraw_file_bits(file) == 16, "bits");
    expect(lamaraw_file_white(file) == 65535, "white");
    lamaraw_file_make(file, (uint8_t *)make, sizeof(make));
    expect(strcmp(make, "LamaRaw") == 0, "make");

    samples = (size_t)w * (size_t)h * (size_t)cpp;
    out = (uint8_t *)malloc(samples * 2);
    out_path = (uint8_t *)malloc(samples * 2);
    expect(out != NULL && out_path != NULL, "alloc output");
    st = lamaraw_decode(file, 0, 0, 0, 0, out, samples * 2);
    expect(st == 0 && lamaraw_check_trap() == 0, "decode memory");
    /* gen_uncomp16.c writes sample i as i * 17 + 3. Compare every pixel
     * against the independent generator, not merely another decode path. */
    if (st == 0 && samples == 32) {
        size_t i;
        for (i = 0; i < samples; ++i) {
            uint16_t actual = (uint16_t)(out[i * 2] | ((uint16_t)out[i * 2 + 1] << 8));
            expect(actual == (uint16_t)(i * 17u + 3u), "exact synthetic sample");
        }
    } else {
        expect(0, "expected 32 decoded samples");
    }

    {
        lamaraw_file path_file = lamaraw_open_path(ctx, path);
        expect(path_file != 0, "open path");
        st = lamaraw_decode(path_file, 0, 0, 0, 0, out_path, samples * 2);
        expect(st == 0, "decode path");
        expect(memcmp(out, out_path, samples * 2) == 0, "path and memory decode match");
        lamaraw_file_destroy(path_file);
    }

    mio.bytes = bytes;
    mio.len = len;
    memset(&io, 0, sizeof(io));
    io.size = (uint32_t)sizeof(io);
    io.user = &mio;
    io.size_fn = mem_size;
    io.read_fn = mem_read;
    file_io = lamaraw_open_io(ctx, &io);
    expect(file_io != 0, "open io callbacks");
    st = lamaraw_decode(file_io, 0, 0, 0, 0, out_path, samples * 2);
    expect(st == 0, "decode io");
    expect(memcmp(out, out_path, samples * 2) == 0, "io and memory decode match");

    /* Region decode: 4x2 window at (2,1) */
    {
        uint8_t region[16];
        st = lamaraw_decode(file, 2, 1, 4, 2, region, sizeof(region));
        expect(st == 0, "decode region");
        if (st == 0) {
            size_t y;
            for (y = 0; y < 2; ++y) {
                expect(memcmp(region + y * 8, out + ((y + 1) * 8 + 2) * 2, 8) == 0,
                       "region row pixels");
            }
        }
    }

    /* Strided decode into a caller buffer with pitch 12 samples. */
    {
        uint8_t strided[12 * 4 * 2];
        memset(strided, 0xAB, sizeof(strided));
        st = lamaraw_decode_strided(file, 0, 0, 0, 0, 12, strided, sizeof(strided));
        expect(st == 0, "decode strided");
        if (st == 0) {
            size_t y, x;
            for (y = 0; y < 4; ++y) {
                expect(memcmp(strided + y * 24, out + y * 16, 16) == 0, "strided row pixels");
                for (x = 16; x < 24; ++x) {
                    expect(strided[y * 24 + x] == 0xAB, "stride padding preserved");
                }
            }
        }
    }

    expect(lamaraw_preview_count(file) == 0, "synthetic DNG has no preview");

    lamaraw_file_destroy(file_io);
    lamaraw_file_destroy(file);
    lamaraw_context_destroy(ctx);
    free(out);
    free(out_path);
    free(bytes);

    if (g_fails) {
        fprintf(stderr, "%d C ABI tests failed\n", g_fails);
        return 1;
    }
    printf("c abi tests: ok\n");
    return 0;
}
