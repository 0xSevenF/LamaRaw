
/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 * Deterministic synthetic Canon mosaic data and independent expected samples.
 */
// usage: gensyn out.cr2 W H nc ns seed [prec [restart_rows [distinct_tables]]]
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint64_t rs;
static uint32_t rnd(void) {
    rs ^= rs << 13;
    rs ^= rs >> 7;
    rs ^= rs << 17;
    return (uint32_t)rs;
}
typedef struct {
    uint8_t *out;
    size_t len, cap;
    uint64_t acc;
    int n;
} BW;
static void put(BW *b, uint32_t v, int n) {
    if (!n)
        return;
    b->acc = (b->acc << n) | (v & ((1u << n) - 1));
    b->n += n;
    while (b->n >= 8) {
        uint8_t x = (b->acc >> (b->n - 8)) & 255;
        b->n -= 8;
        if (b->len + 2 > b->cap) {
            b->cap *= 2;
            b->out = realloc(b->out, b->cap);
        }
        b->out[b->len++] = x;
        if (x == 255)
            b->out[b->len++] = 0;
    }
}
int main(int argc, char **argv) {
    if (argc < 7 || argc > 10) {
        fprintf(stderr, "usage: gen_cr2 output width height components slices seed [precision [restart_rows [distinct_tables]]]\n");
        return 2;
    }
    const char *out = argv[1];
    int W = atoi(argv[2]), H = atoi(argv[3]), nc = atoi(argv[4]), ns = atoi(argv[5]);
    rs = atoi(argv[6]) * 2654435761u + 12345;
    int prec = argc > 7 ? atoi(argv[7]) : 14;
    int restart_rows = argc > 8 ? atoi(argv[8]) : 0;
    int distinct_tables = restart_rows || (argc > 9 && atoi(argv[9]) != 0);
    if (restart_rows < 0 || restart_rows > H || (nc > 0 && (uint64_t)restart_rows * (unsigned)(W/nc) > 65535u))
        return 2;
    if (W < 8 || W > 12000 || H < 1 || H > 12000 || (nc != 2 && nc != 4) || W % nc || ns < 1 ||
        ns > 32 || W / ns < 2 || prec < 12 || prec > 14)
        return 2;
    int slices[64];
    int nsl;
    if (ns <= 1) {
        slices[0] = W;
        nsl = 1;
    } else {
        int sw = (W / ns) & ~1;
        for (int i = 0; i < ns - 1; i++)
            slices[i] = sw;
        slices[ns - 1] = W - sw * (ns - 1);
        nsl = ns;
    }
    uint16_t *img = malloc((size_t)W * H * 2);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            uint32_t v = rnd() & ((1 << prec) - 1);
            img[(size_t)y * W + x] = (v / 16 + (x * 3 + y * 5) % 3000 + 2048) & ((1 << prec) - 1);
        }
    // huffman
    int lens[16] = {2, 2, 3, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
    int counts[17] = {0};
    for (int i = 0; i < 16; i++)
        counts[lens[i]]++;
    uint32_t codes[17];
    int clen[17];
    uint32_t code = 0;
    int k = 0;
    for (int l = 1; l <= 16; l++) {
        for (int i = 0; i < counts[l]; i++) {
            codes[k] = code;
            clen[k] = l;
            code++;
            k++;
        }
        code <<= 1;
    }
    // stream
    size_t *stream = malloc((size_t)W * H * sizeof(size_t));
    size_t si = 0;
    int x0 = 0;
    for (int s = 0; s < nsl; s++) {
        for (int y = 0; y < H; y++)
            for (int x = 0; x < slices[s]; x++)
                stream[si++] = (size_t)y * W + x0 + x;
        x0 += slices[s];
    }
    int jw = W / nc;
    BW bw = {malloc(1 << 20), 0, 1 << 20, 0, 0};
    int init = 1 << (prec - 1);
    unsigned rst = 0;
    for (int y = 0; y < H; y++) {
        int fresh = restart_rows && y % restart_rows == 0;
        if (fresh && y) {
            if (bw.n) put(&bw, (1 << (8 - bw.n)) - 1, 8 - bw.n);
            if (bw.len + 2 > bw.cap) {
                bw.cap *= 2;
                bw.out = realloc(bw.out, bw.cap);
            }
            bw.out[bw.len++] = 0xff;
            bw.out[bw.len++] = (uint8_t)(0xd0u + (rst++ & 7u));
            bw.acc = 0;
        }
        for (int x = 0; x < jw; x++)
            for (int c = 0; c < nc; c++) {
                size_t idx = ((size_t)y * jw + x) * nc + c;
                int v = img[stream[idx]];
                int p;
                if (x == 0 && (y == 0 || fresh))
                    p = init;
                else if (x == 0)
                    p = img[stream[(((size_t)(y - 1) * jw)) * nc + c]];
                else
                    p = img[stream[idx - nc]];
                int d = v - p;
                int a = d < 0 ? -d : d;
                int s = 0;
                while (a) {
                    s++;
                    a >>= 1;
                }
                int code_index = distinct_tables && c != 0 ? 15 - s : s;
                put(&bw, codes[code_index], clen[code_index]);
                if (s && s != 16) {
                    int vv = d >= 0 ? d : d + (1 << s) - 1;
                    put(&bw, vv, s);
                }
            }
    }
    if (bw.n)
        put(&bw, (1 << (8 - bw.n)) - 1, 8 - bw.n);
    // assemble JPEG
    uint8_t sof[64];
    int sl = 0;
    sof[sl++] = prec;
    sof[sl++] = H >> 8;
    sof[sl++] = H & 255;
    sof[sl++] = jw >> 8;
    sof[sl++] = jw & 255;
    sof[sl++] = nc;
    for (int c = 0; c < nc; c++) {
        sof[sl++] = c + 1;
        sof[sl++] = 0x11;
        sof[sl++] = 0;
    }
    uint8_t dht[80];
    int dl = 0;
    dht[dl++] = 0;
    for (int l = 1; l <= 16; l++)
        dht[dl++] = counts[l];
    for (int i = 0; i < 16; i++)
        dht[dl++] = i;
    if (nc >= 2) {
        dht[dl++] = 1;
        for (int l = 1; l <= 16; l++)
            dht[dl++] = counts[l];
        for (int i = 0; i < 16; i++)
            dht[dl++] = distinct_tables ? 15 - i : i;
    }
    uint8_t sos[32];
    int ol = 0;
    sos[ol++] = nc;
    for (int c = 0; c < nc; c++) {
        sos[ol++] = c + 1;
        sos[ol++] = c == 0 ? 0 : (distinct_tables ? 0x10 : 0x11);
    }
    sos[ol++] = 1;
    sos[ol++] = 0;
    sos[ol++] = 0;
    size_t jlen = 2 + 2 + 2 + sl + 2 + 2 + dl + 2 + 2 + ol + bw.len + 2 + (restart_rows ? 6 : 0);
    uint8_t *jpg = malloc(jlen);
    size_t jp = 0;
#define M(a, b)                                                                                    \
    do {                                                                                           \
        jpg[jp++] = a;                                                                             \
        jpg[jp++] = b;                                                                             \
    } while (0)
#define L(n)                                                                                       \
    do {                                                                                           \
        jpg[jp++] = ((n) + 2) >> 8;                                                                \
        jpg[jp++] = ((n) + 2) & 255;                                                               \
    } while (0)
    M(255, 216);
    M(255, 195);
    L(sl);
    memcpy(jpg + jp, sof, sl);
    jp += sl;
    M(255, 196);
    L(dl);
    memcpy(jpg + jp, dht, dl);
    jp += dl;
    if (restart_rows) {
        M(255, 221);
        L(2);
        M((restart_rows * jw) >> 8, (restart_rows * jw) & 255);
    }
    M(255, 218);
    L(ol);
    memcpy(jpg + jp, sos, ol);
    jp += ol;
    memcpy(jpg + jp, bw.out, bw.len);
    jp += bw.len;
    M(255, 217);
    jlen = jp;
    // TIFF: header(16) IFD0, exif, maker note, raw IFD, jpeg. Build with python-compatible layout
    // via offsets computed simply. Use a simple layout: IFD0 at 16 with Make, Model, ExifIFD; next
    // -> raw IFD.
    const char *make = "Canon", *model = "Canon EOS 5D Mark IV";
    size_t ifd0 = 16;
    size_t ifd0_size = 2 + 12 * 3 + 4 + 6 + 22; // make 6, model 21 padded
    size_t exif = ifd0 + ifd0_size;
    size_t exif_size = 2 + 12 + 4;
    size_t mn = exif + exif_size;
    size_t mn_size = 2 + 12 * 2 + 4 + 34 + 1560 * 2;
    size_t raw = mn + mn_size;
    int nraw = 7;
    size_t raw_size = 2 + 12 * nraw + 4 + 6;
    size_t jat = raw + raw_size;
    uint8_t *f = calloc(jat + jlen, 1);
    memcpy(f, "II*\0", 4);
    uint32_t t = 16;
    memcpy(f + 4, &t, 4);
    memcpy(f + 8, "CR\2\0", 4);
#define W16(o, v)                                                                                  \
    do {                                                                                           \
        uint16_t q = (v);                                                                          \
        memcpy(f + (o), &q, 2);                                                                    \
    } while (0)
#define W32(o, v)                                                                                  \
    do {                                                                                           \
        uint32_t q = (v);                                                                          \
        memcpy(f + (o), &q, 4);                                                                    \
    } while (0)
#define E(o, tag, typ, cnt, val)                                                                   \
    do {                                                                                           \
        W16(o, tag);                                                                               \
        W16(o + 2, typ);                                                                           \
        W32(o + 4, cnt);                                                                           \
        W32(o + 8, val);                                                                           \
    } while (0)
    W32(12, (uint32_t)raw);
    W16(ifd0, 3);
    E(ifd0 + 2, 271, 2, 6, ifd0 + 2 + 36 + 4);
    memcpy(f + ifd0 + 2 + 36 + 4, make, 6);
    E(ifd0 + 14, 272, 2, 21, ifd0 + 2 + 36 + 4 + 6);
    memcpy(f + ifd0 + 2 + 36 + 4 + 6, model, 21);
    E(ifd0 + 26, 34665, 4, 1, exif);
    W32(ifd0 + 38, raw);
    W16(exif, 1);
    E(exif + 2, 37500, 7, mn_size, mn);
    W32(exif + 14, 0);
    W16(mn, 2);
    E(mn + 2, 0xe0, 3, 17, mn + 30);
    E(mn + 14, 0x4001, 3, 1560, mn + 64);
    uint16_t sinfo[17] = {34, (uint16_t)W,       (uint16_t)H,      0, 0, 2,
                         0,  (uint16_t)(W - 3), (uint16_t)(H - 1), 0, 0, 1, (uint16_t)(H - 1), 0, 0, 0, 0};
    memcpy(f + mn + 30, sinfo, sizeof sinfo);
    size_t color = mn + 64;
    W16(color, 12);
    W16(color + 2 * 0x3f, 1800);
    W16(color + 2 * 0x40, 1024);
    W16(color + 2 * 0x41, 1025);
    W16(color + 2 * 0x42, 2300);
    W16(color + 2 * 0x30a, 2048);
    W16(color + 2 * 0x30b, 2048);
    W16(color + 2 * 0x30c, 2047);
    W16(color + 2 * 0x30d, 2047);
    W16(color + 2 * 0x30e, 14669);
    W16(color + 2 * 0x30f, 15181);
    W16(raw, nraw);
    size_t o = raw + 2;
    E(o, 256, 3, 1, W);
    o += 12;
    E(o, 257, 3, 1, H);
    o += 12;
    E(o, 259, 3, 1, 6);
    o += 12;
    E(o, 273, 4, 1, jat);
    o += 12;
    E(o, 279, 4, 1, jlen);
    o += 12;
    E(o, 0xc640, 3, 3, raw + 2 + 12 * nraw + 4);
    o += 12;
    uint16_t st[3] = {(uint16_t)(nsl > 1 ? nsl - 1 : 0), (uint16_t)(nsl > 1 ? slices[0] : 0),
                      (uint16_t)slices[nsl - 1]};
    memcpy(f + raw + 2 + 12 * nraw + 4, st, 6);
    E(o, 0xc5e0, 3, 1, 0);
    o += 12;
    W32(o, 0);
    memcpy(f + jat, jpg, jlen);
    FILE *fp = fopen(out, "wb");
    if (!fp)
        return 1;
    if (fwrite(f, 1, jat + jlen, fp) != jat + jlen) {
        fclose(fp);
        return 1;
    }
    fclose(fp);
    // expected
    char en[1024];
    snprintf(en, sizeof en, "%s.expected", out);
    fp = fopen(en, "wb");
    if (!fp)
        return 1;
    if (fwrite(img, 2, (size_t)W * H, fp) != (size_t)W * H) {
        fclose(fp);
        return 1;
    }
    fclose(fp);
    uint64_t h = 14695981039346656037ULL;
    uint8_t *ib = (uint8_t *)img;
    for (size_t i = 0; i < (size_t)W * H * 2; i++) {
        h ^= ib[i];
        h *= 1099511628211ULL;
    }
    printf("%s %d %d %d slices=%d %016llx\n", out, W, H, nc, nsl, (unsigned long long)h);
    return 0;
}
