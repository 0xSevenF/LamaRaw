/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Single-thread libtiff decode timer: open + read every strip/tile.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <tiffio.h>

static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

static int decode_once(const char *path, uint64_t *nbytes) {
    TIFF *tif = TIFFOpen(path, "r");
    if (!tif) return 1;
    uint64_t total = 0;
    if (TIFFIsTiled(tif)) {
        tmsize_t ts = TIFFTileSize(tif);
        uint32_t n = TIFFNumberOfTiles(tif);
        uint8_t *out = (uint8_t *)malloc((size_t)ts * (size_t)n);
        if (!out) { TIFFClose(tif); return 1; }
        for (uint32_t i = 0; i < n; i++) {
            tmsize_t nread = TIFFReadEncodedTile(tif, i, out + (size_t)i * (size_t)ts, ts);
            if (nread < 0) { free(out); TIFFClose(tif); return 1; }
            total += (uint64_t)nread;
        }
        free(out);
    } else {
        tmsize_t cap = TIFFStripSize(tif);
        uint32_t n = TIFFNumberOfStrips(tif);
        uint8_t *out = (uint8_t *)malloc((size_t)cap * (size_t)n + 64);
        if (!out) { TIFFClose(tif); return 1; }
        uint8_t *dst = out;
        for (uint32_t i = 0; i < n; i++) {
            tmsize_t nread = TIFFReadEncodedStrip(tif, i, dst, cap);
            if (nread < 0) { free(out); TIFFClose(tif); return 1; }
            dst += nread;
            total += (uint64_t)nread;
        }
        free(out);
    }
    TIFFClose(tif);
    *nbytes = total;
    return 0;
}

int main(int argc, char **argv) {
    int runs = 5;
    const char *path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--runs") == 0 && i + 1 < argc) {
            runs = atoi(argv[++i]);
        } else {
            path = argv[i];
        }
    }
    if (!path) {
        fprintf(stderr, "usage: tiff_libtiff_bench [--runs N] file.tif\n");
        return 2;
    }
    uint64_t nbytes = 0;
    if (decode_once(path, &nbytes) != 0) {
        fprintf(stderr, "decode failed\n");
        return 1;
    }
    uint64_t *samples = (uint64_t *)malloc((size_t)runs * sizeof(uint64_t));
    for (int r = 0; r < runs; r++) {
        uint64_t t0 = now_ns();
        if (decode_once(path, &nbytes) != 0) return 1;
        samples[r] = now_ns() - t0;
    }
    for (int i = 0; i < runs; i++) {
        for (int j = i + 1; j < runs; j++) {
            if (samples[j] < samples[i]) {
                uint64_t tmp = samples[i];
                samples[i] = samples[j];
                samples[j] = tmp;
            }
        }
    }
    uint64_t med = samples[runs / 2];
    uint64_t mn = samples[0];
    printf("libtiff\t%s\t%.3f\t%.3f\t%llu\n", path, med / 1e6, mn / 1e6,
           (unsigned long long)nbytes);
    free(samples);
    return 0;
}
