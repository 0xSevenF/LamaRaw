/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Dump libtiff decoded strip/tile bytes (native endian, predictor undone).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <tiffio.h>

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: tiff_truth in.tif out.bin\n");
        return 2;
    }
    TIFF *tif = TIFFOpen(argv[1], "r");
    if (!tif) {
        fprintf(stderr, "open failed\n");
        return 1;
    }
    FILE *out = fopen(argv[2], "wb");
    if (!out) {
        TIFFClose(tif);
        return 1;
    }
    if (TIFFIsTiled(tif)) {
        tmsize_t ts = TIFFTileSize(tif);
        if (ts <= 0) { fclose(out); TIFFClose(tif); return 1; }
        uint8_t *buf = (uint8_t *)malloc((size_t)ts);
        uint32_t n = TIFFNumberOfTiles(tif);
        for (uint32_t i = 0; i < n; i++) {
            tmsize_t nread = TIFFReadEncodedTile(tif, i, buf, ts);
            if (nread < 0) { free(buf); fclose(out); TIFFClose(tif); return 1; }
            fwrite(buf, 1, (size_t)nread, out);
        }
        free(buf);
    } else {
        uint32_t n = TIFFNumberOfStrips(tif);
        tmsize_t cap = TIFFStripSize(tif);
        if (cap <= 0) { fclose(out); TIFFClose(tif); return 1; }
        uint8_t *buf = (uint8_t *)malloc((size_t)cap);
        for (uint32_t i = 0; i < n; i++) {
            tmsize_t nread = TIFFReadEncodedStrip(tif, i, buf, cap);
            if (nread < 0) { free(buf); fclose(out); TIFFClose(tif); return 1; }
            fwrite(buf, 1, (size_t)nread, out);
        }
        free(buf);
    }
    fclose(out);
    TIFFClose(tif);
    return 0;
}
