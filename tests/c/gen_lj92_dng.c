/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Synthetic tiled LJ92 DNGs. No camera photos. No Python.
 *
 * Layouts mimic Adobe-converted DNGs:
 *   1DX-like  5344x3584, 256x256 tiles, 1 component, predictor 1, 14-bit
 *   5DS-like  8896x5920, 256x256 tiles, 1 component
 *   X-T50-like 7728x5152, 256x256 tiles, 1 component
 *   plus 2/3/4-component 1024x768 tiles of 256.
 *
 * usage: gen_lj92_dng OUTDIR
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}
static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}
static void be16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

typedef struct {
    uint8_t *b;
    size_t n, cap;
    uint32_t acc;
    int bits;
} BW;

static void bw_grow(BW *w, size_t need) {
    if (w->n + need <= w->cap) return;
    w->cap = (w->n + need) * 2 + 64;
    w->b = realloc(w->b, w->cap);
    if (!w->b) { perror("realloc"); exit(1); }
}
static void bw_byte(BW *w, uint8_t v) {
    bw_grow(w, 2);
    w->b[w->n++] = v;
    if (v == 0xFF) w->b[w->n++] = 0x00;
}
static void bw_bits(BW *w, uint32_t v, int n) {
    if (n <= 0) return;
    w->acc = (w->acc << n) | (v & ((1u << n) - 1u));
    w->bits += n;
    while (w->bits >= 8) {
        w->bits -= 8;
        bw_byte(w, (uint8_t)(w->acc >> w->bits));
    }
}
static void bw_flush(BW *w) {
    if (w->bits > 0) {
        int pad = 8 - w->bits;
        bw_bits(w, (1u << pad) - 1u, pad);
    }
}

/* Length-4 codes for categories 0..14. */
static void emit_diff(BW *w, int diff) {
    uint32_t cat = 0, bits = 0;
    if (diff == -32768) {
        cat = 16;
    } else {
        int a = diff < 0 ? -diff : diff;
        while ((1 << cat) <= a) cat++;
        if (diff < 0) bits = (uint32_t)(diff + (1 << cat) - 1);
        else bits = (uint32_t)diff;
    }
    if (cat > 14) { fprintf(stderr, "diff category %u too large\n", cat); exit(1); }
    bw_bits(w, cat, 4);
    if (cat > 0) bw_bits(w, bits, (int)cat);
}

static uint16_t sample_at(uint32_t x, uint32_t y, uint32_t c) {
    return (uint16_t)((x * 3u + y * 5u + c * 17u) & 0x3FFFu);
}

static uint8_t *encode_tile(uint32_t tw, uint32_t th, uint32_t ncomp,
                            uint32_t x0, uint32_t y0, size_t *out_n) {
    BW w = {0};
    /* SOI */
    bw_grow(&w, 2); w.b[w.n++] = 0xFF; w.b[w.n++] = 0xD8;
    /* SOF3 */
    uint16_t sof_len = (uint16_t)(8 + 3 * ncomp);
    bw_grow(&w, 4 + sof_len);
    w.b[w.n++] = 0xFF; w.b[w.n++] = 0xC3;
    be16(w.b + w.n, sof_len); w.n += 2;
    w.b[w.n++] = 14; /* precision */
    be16(w.b + w.n, (uint16_t)th); w.n += 2;
    be16(w.b + w.n, (uint16_t)tw); w.n += 2;
    w.b[w.n++] = (uint8_t)ncomp;
    for (uint32_t c = 0; c < ncomp; c++) {
        w.b[w.n++] = (uint8_t)(c + 1);
        w.b[w.n++] = 0x11;
        w.b[w.n++] = 0;
    }
    /* DHT: one table, 15 symbols of length 4, categories 0..14 */
    bw_grow(&w, 40);
    w.b[w.n++] = 0xFF; w.b[w.n++] = 0xC4;
    be16(w.b + w.n, 2 + 1 + 16 + 15); w.n += 2;
    w.b[w.n++] = 0x00;
    for (int i = 0; i < 16; i++) w.b[w.n++] = (i == 3) ? 15 : 0;
    for (int s = 0; s < 15; s++) w.b[w.n++] = (uint8_t)s;
    /* SOS */
    uint16_t sos_len = (uint16_t)(6 + 2 * ncomp);
    bw_grow(&w, 4 + sos_len);
    w.b[w.n++] = 0xFF; w.b[w.n++] = 0xDA;
    be16(w.b + w.n, sos_len); w.n += 2;
    w.b[w.n++] = (uint8_t)ncomp;
    for (uint32_t c = 0; c < ncomp; c++) {
        w.b[w.n++] = (uint8_t)(c + 1);
        w.b[w.n++] = 0x00;
    }
    w.b[w.n++] = 1; /* predictor 1 */
    w.b[w.n++] = 0;
    w.b[w.n++] = 0;

    int initial = 1 << 13;
    int mask = (1 << 14) - 1;
    int *prev = calloc(ncomp, sizeof(int));
    int *cur = calloc(ncomp, sizeof(int));
    for (uint32_t y = 0; y < th; y++) {
        for (uint32_t x = 0; x < tw; x++) {
            for (uint32_t c = 0; c < ncomp; c++) {
                int pix = sample_at(x0 + x, y0 + y, c);
                int pred;
                if (x == 0 && y == 0) pred = initial;
                else if (x == 0) pred = prev[c];
                else pred = cur[c];
                int diff = pix - pred;
                /* predictor arithmetic is modulo 2^14 in the decoder via mask,
                   but our samples stay inside 0..16383 and diffs stay small. */
                emit_diff(&w, diff);
                cur[c] = (pred + diff) & mask;
                (void)mask;
            }
        }
        memcpy(prev, cur, ncomp * sizeof(int));
    }
    free(prev);
    free(cur);
    bw_flush(&w);
    bw_grow(&w, 2);
    w.b[w.n++] = 0xFF; w.b[w.n++] = 0xD9;
    *out_n = w.n;
    return w.b;
}

static void write_dng(const char *path, uint32_t W, uint32_t H, uint32_t ncomp,
                      uint32_t TW, uint32_t TH) {
    uint32_t across = (W + TW - 1) / TW;
    uint32_t down = (H + TH - 1) / TH;
    uint32_t ntiles = across * down;
    uint8_t **tiles = calloc(ntiles, sizeof(uint8_t *));
    uint32_t *tlens = calloc(ntiles, sizeof(uint32_t));
    size_t payload = 0;
    for (uint32_t ty = 0; ty < down; ty++) {
        for (uint32_t tx = 0; tx < across; tx++) {
            uint32_t i = ty * across + tx;
            size_t n = 0;
            tiles[i] = encode_tile(TW, TH, ncomp, tx * TW, ty * TH, &n);
            tlens[i] = (uint32_t)n;
            payload += n;
        }
    }

    const char *make = "LamaRaw";
    const char *model = "SynthLJ";
    uint16_t nent = 16;
    uint32_t ifd_off = 8;
    uint32_t extra = ifd_off + 2 + nent * 12 + 4;
    uint32_t make_off = extra;
    uint32_t model_off = make_off + 9;
    uint32_t cfa_dim = model_off + 8;
    uint32_t cfa_pat = cfa_dim + 4;
    uint32_t dng_ver = cfa_pat + 4;
    uint32_t tile_off_arr = dng_ver + 4;
    uint32_t tile_cnt_arr = tile_off_arr + ntiles * 4;
    uint32_t data_off = tile_cnt_arr + ntiles * 4;
    size_t file_n = data_off + payload;
    uint8_t *f = calloc(1, file_n);
    f[0] = 'I'; f[1] = 'I'; put16(f + 2, 42); put32(f + 4, ifd_off);
    put16(f + ifd_off, nent);
    uint8_t *e = f + ifd_off + 2;
    #define ENT(tag, typ, count, val) do { \
        put16(e, (uint16_t)(tag)); put16(e + 2, (uint16_t)(typ)); \
        put32(e + 4, (uint32_t)(count)); put32(e + 8, (uint32_t)(val)); e += 12; \
    } while (0)
    ENT(254, 4, 1, 0);
    ENT(256, 4, 1, W);
    ENT(257, 4, 1, H);
    ENT(258, 3, 1, 14);
    ENT(259, 3, 1, 7);
    ENT(262, 3, 1, ncomp == 1 ? 32803 : 34892);
    ENT(271, 2, 8, make_off);
    ENT(272, 2, 8, model_off);
    ENT(277, 3, 1, ncomp);
    ENT(322, 4, 1, TW);
    ENT(323, 4, 1, TH);
    ENT(324, 4, ntiles, ntiles == 1 ? data_off : tile_off_arr);
    ENT(325, 4, ntiles, ntiles == 1 ? tlens[0] : tile_cnt_arr);
    ENT(33421, 3, 2, cfa_dim);
    ENT(33422, 1, 4, cfa_pat);
    ENT(50706, 1, 4, dng_ver);
    put32(f + ifd_off + 2 + nent * 12, 0);
    memcpy(f + make_off, make, 8);
    memcpy(f + model_off, model, 8);
    put16(f + cfa_dim, 2); put16(f + cfa_dim + 2, 2);
    f[cfa_pat] = 0; f[cfa_pat + 1] = 1; f[cfa_pat + 2] = 1; f[cfa_pat + 3] = 2;
    f[dng_ver] = 1; f[dng_ver + 1] = 4; f[dng_ver + 2] = 0; f[dng_ver + 3] = 0;

    uint32_t cursor = data_off;
    for (uint32_t i = 0; i < ntiles; i++) {
        if (ntiles > 1) {
            put32(f + tile_off_arr + i * 4, cursor);
            put32(f + tile_cnt_arr + i * 4, tlens[i]);
        }
        memcpy(f + cursor, tiles[i], tlens[i]);
        cursor += tlens[i];
        free(tiles[i]);
    }
    FILE *fp = fopen(path, "wb");
    if (!fp) { perror(path); exit(1); }
    fwrite(f, 1, file_n, fp);
    fclose(fp);
    printf("wrote %s %ux%u c%u tiles %u bytes %zu\n", path, W, H, ncomp, ntiles, file_n);
    free(f); free(tiles); free(tlens);
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "/tmp/lj92-synth";
    char path[512];
    #define OUT(name) (snprintf(path, sizeof(path), "%s/%s", dir, name), path)
    /* mkdir via shell is avoided; caller creates the directory. */
    write_dng(OUT("lj_1dx.dng"), 5344, 3584, 1, 256, 256);
    write_dng(OUT("lj_5ds.dng"), 8896, 5920, 1, 256, 256);
    write_dng(OUT("lj_xt50.dng"), 7728, 5152, 1, 256, 256);
    write_dng(OUT("lj_c2.dng"), 1024, 768, 2, 256, 256);
    write_dng(OUT("lj_c3.dng"), 1024, 768, 3, 256, 256);
    write_dng(OUT("lj_c4.dng"), 1024, 768, 4, 256, 256);
    return 0;
}
