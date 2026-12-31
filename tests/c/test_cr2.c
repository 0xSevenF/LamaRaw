/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Standalone CR2 ABI consumer. Synthetic fixture or explicitly supplied
 * SHA-pinned public corpus file; no dependency on an editor application.
 */
#include "lamaraw.h"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int fails;
static void expect(int valid, const char *what) {
    if (!valid) {
        fprintf(stderr, "FAIL: %s (trap=%d)\n", what, lamaraw_check_trap());
        ++fails;
    }
}
static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint8_t *read_file(const char *p, size_t *n) {
    FILE *f = fopen(p, "rb");
    long len;
    uint8_t *data;
    if (!f)
        return NULL;
    if (fseek(f, 0, SEEK_END) || (len = ftell(f)) <= 0 || fseek(f, 0, SEEK_SET)) {
        fclose(f);
        return NULL;
    }
    data = (uint8_t *)malloc((size_t)len);
    if (!data || fread(data, 1, (size_t)len, f) != (size_t)len) {
        free(data);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *n = (size_t)len;
    return data;
}
static uint64_t hash_bytes(const uint8_t *p, size_t n) {
    uint64_t h = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < n; i++)
        h = (h ^ p[i]) * UINT64_C(1099511628211);
    return h;
}
static uint16_t get16(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static size_t find_tag(const uint8_t *p, size_t n, size_t at, uint16_t tag) {
    if (at > n || n - at < 2)
        return 0;
    size_t count = get16(p + at);
    if (count > (n - at - 2) / 12)
        return 0;
    for (size_t i = 0; i < count; i++) {
        size_t e = at + 2 + i * 12;
        if (get16(p + e) == tag)
            return e;
    }
    return 0;
}
static void test_optional_metadata(lamaraw_context ctx, uint8_t *bytes, size_t n, uint8_t *out,
                                   size_t len, uint64_t truth) {
    if (n < 16) {
        expect(0, "synthetic metadata fixture");
        return;
    }
    size_t exif = find_tag(bytes, n, get32(bytes + 4), 34665);
    size_t note = exif ? find_tag(bytes, n, get32(bytes + exif + 8), 37500) : 0;
    size_t color = note ? find_tag(bytes, n, get32(bytes + note + 8), 0x4001) : 0;
    expect(color != 0, "synthetic Canon ColorData entry");
    if (!color)
        return;
    size_t off = get32(bytes + color + 8);
    if (off > n || n - off < 2) {
        expect(0, "ColorData offset");
        return;
    }
    uint8_t saved = bytes[off], wb[16];
    bytes[off] = 0xff; /* unrecognized ColorData version */
    lamaraw_file f = lamaraw_open_memory(ctx, bytes, n);
    expect(f && lamaraw_file_camera_wb_v1(f, wb, sizeof wb) == 0 && lamaraw_check_trap() == 0,
           "unrecognized WB stays absent");
    if (f) {
        expect(lamaraw_decode(f, 0, 0, 0, 0, out, len) == 0 && hash_bytes(out, len) == truth,
               "optional metadata does not change pixels");
        lamaraw_file_destroy(f);
    }
    bytes[off] = saved;
}
static lamaraw_context context(uint64_t limit) {
    return lamaraw_context_create(0, limit, 0, 0, 0, LAMARAW_FLAG_SAFE_MODE);
}
int main(int argc, char **argv) {
    if (argc != 3 && argc != 6) {
        fprintf(
            stderr,
            "usage: test_cr2 sample.cr2 expected.raw | sample.cr2 --reference width height hash\n");
        return 2;
    }
    const int reference = argc == 6 && !strcmp(argv[2], "--reference");
    if (argc == 6 && !reference)
        return 2;
    size_t n = 0, expected_len = 0;
    uint8_t *bytes = read_file(argv[1], &n);
    uint8_t *expected = reference ? NULL : read_file(argv[2], &expected_len);
    if (!bytes || (!reference && !expected)) {
        free(bytes);
        free(expected);
        return 2;
    }
    uint32_t ident = 0, decodable = 0;
    expect(lamaraw_probe_memory(bytes, n, &ident, &decodable) == LAMARAW_OK && ident && decodable,
           "probe mosaic CR2");
    lamaraw_context ctx = context(0);
    lamaraw_file f = lamaraw_open_path(ctx, argv[1]);
    expect(ctx && f && lamaraw_check_trap() == 0, "open CR2 path");
    if (!ctx || !f) {
        free(bytes);
        free(expected);
        return 1;
    }
    uint32_t w = lamaraw_file_width(f), h = lamaraw_file_height(f);
    expect(w && h && lamaraw_file_cpp(f) == 1, "mosaic dimensions and cpp");
    size_t len = (size_t)w * h * 2;
    uint8_t *out = (uint8_t *)malloc(len);
    if (!out) {
        return 2;
    }
    expect(lamaraw_decode(f, 0, 0, 0, 0, out, len) == LAMARAW_OK && lamaraw_check_trap() == 0,
           "full CR2 decode");
    uint64_t hash = hash_bytes(out, len);
    if (reference) {
        expect(w == (uint32_t)strtoul(argv[3], NULL, 10) &&
                   h == (uint32_t)strtoul(argv[4], NULL, 10),
               "reference dimensions");
        expect(hash == strtoull(argv[5], NULL, 16), "reference hash");
    } else {
        expect(len == expected_len && !memcmp(out, expected, len), "exact generated pixels");
    }
    uint8_t wb[20], cfa[4];
    uint32_t rows = 0, cols = 0, x = 0, y = 0, cw = 0, ch = 0;
    memset(wb, 0xa5, sizeof wb);
    int wb_count = lamaraw_file_camera_wb_v1(f, wb, sizeof wb);
    expect(wb_count == 4 && lamaraw_check_trap() == 0, "native camera WB record");
    expect(wb[16] == 0xa5 && wb[19] == 0xa5, "WB padding preserved");
    expect(lamaraw_file_camera_wb_v1(f, wb, 15) == -1 && lamaraw_check_trap() == 0,
           "short WB buffer rejected");
    expect(lamaraw_file_as_shot_neutral_v1(f, wb, sizeof wb) == 0,
           "CR2 neutral is not DNG AsShotNeutral");
    expect(lamaraw_file_cfa(f, &rows, &cols, cfa, sizeof cfa) == 0 && rows == 2 && cols == 2 &&
               cfa[0] == 0 && cfa[1] == 1 && cfa[2] == 1 && cfa[3] == 2,
           "file RGGB");
    expect(lamaraw_file_crop(f, &x, &y, &cw, &ch) == 0 && cw && ch, "recorded sensor crop");
    if (!reference) {
        expect(get32(wb) == 1800 && get32(wb + 4) == 1024 && get32(wb + 8) == 1025 &&
                   get32(wb + 12) == 2300,
               "exact synthetic WB words");
        expect(lamaraw_file_black(f, 0) == 2048 && lamaraw_file_black(f, 1) == 2048 &&
                   lamaraw_file_black(f, 2) == 2047 && lamaraw_file_black(f, 3) == 2047 &&
                   lamaraw_file_white(f) == 15181,
               "synthetic Canon file levels");
        expect(x == 2 && y == 0 && cw == w - 4 && ch == h, "synthetic recorded crop");
        expect(lamaraw_file_orientation(f) == 1, "synthetic default orientation");
    }
    printf("CR2 %ux%u %016" PRIx64 " black=%u/%u/%u/%u white=%u WB=%u/%u/%u/%u crop=%u,%u,%u,%u\n",
           w, h, hash, lamaraw_file_black(f, 0), lamaraw_file_black(f, 1), lamaraw_file_black(f, 2),
           lamaraw_file_black(f, 3), lamaraw_file_white(f), get32(wb), get32(wb + 4), get32(wb + 8),
           get32(wb + 12), x, y, cw, ch);
    /* Exact subregion, strided destination with unchanged padding. */
    if (w >= 8 && h >= 4) {
        uint8_t r[3 * 8 * 2];
        memset(r, 0xa5, sizeof r);
        expect(lamaraw_decode_strided(f, 1, 1, 4, 3, 8, r, sizeof r) == 0 &&
                   lamaraw_check_trap() == 0,
               "CR2 strided region");
        for (size_t row = 0; row < 3; row++) {
            expect(!memcmp(r + row * 16, out + ((row + 1) * w + 1) * 2, 8), "strided region bytes");
            for (size_t i = 8; i < 16; i++)
                expect(r[row * 16 + i] == 0xa5, "stride padding unchanged");
        }
    }
    expect(lamaraw_decode(f, UINT32_MAX, 0, 4, 4, out, 32) == LAMARAW_ERR_INVALID_ARG &&
               lamaraw_check_trap() == 0,
           "overflowing region rejected");
    expect(lamaraw_decode(f, 0, 0, 0, 0, out, len - 1) == LAMARAW_ERR_INVALID_ARG &&
               lamaraw_check_trap() == 0,
           "short full buffer rejected");
    lamaraw_file fm = lamaraw_open_memory(ctx, bytes, n);
    expect(fm != 0 && lamaraw_decode(fm, 0, 0, 0, 0, out, len) == 0 &&
               hash_bytes(out, len) == hash && lamaraw_check_trap() == 0,
           "memory and path match");
    if (fm)
        lamaraw_file_destroy(fm);
    if (!reference) {
        test_optional_metadata(ctx, bytes, n, out, len, hash);
        /* Hostile short header and truncated payload must never trap. */
        for (size_t cut = 0; cut < 12; cut++) {
            lamaraw_file tiny = lamaraw_open_memory(ctx, bytes, cut);
            expect(!tiny && lamaraw_check_trap() == 0, "truncated header");
            if (tiny)
                lamaraw_file_destroy(tiny);
        }
        lamaraw_file half = lamaraw_open_memory(ctx, bytes, n / 2);
        expect(!half || lamaraw_decode(half, 0, 0, 0, 0, out, len) != 0, "truncated raw payload");
        expect(lamaraw_check_trap() == 0, "truncated payload no trap");
        if (half)
            lamaraw_file_destroy(half);
        lamaraw_context low = context(1024);
        lamaraw_file blocked = lamaraw_open_memory(low, bytes, n);
        expect(!blocked && lamaraw_last_error_code(low) == LAMARAW_ERR_LIMIT &&
                   lamaraw_check_trap() == 0,
               "tiny memory limit");
        if (blocked)
            lamaraw_file_destroy(blocked);
        lamaraw_context_destroy(low);
        /* Finite-memory serial route must reproduce identical pixels. */
        lamaraw_context bounded = context(64u * 1024u * 1024u);
        lamaraw_file bf = lamaraw_open_memory(bounded, bytes, n);
        expect(bf && lamaraw_decode(bf, 0, 0, 0, 0, out, len) == 0 &&
                   hash_bytes(out, len) == hash && lamaraw_check_trap() == 0,
               "bounded serial exact");
        if (bf)
            lamaraw_file_destroy(bf);
        lamaraw_context_destroy(bounded);
    }
    lamaraw_file_destroy(f);
    lamaraw_context_destroy(ctx);
    free(out);
    free(expected);
    free(bytes);
    if (!fails)
        puts("CR2 ABI checks: ok");
    return fails ? 1 : 0;
}
