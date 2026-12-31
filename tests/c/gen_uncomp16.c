/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Write the 8x4 uncompressed synthetic DNG used by C ABI tests.
 * No camera photos and no Python.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void put16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : "tests/synthetic/out/uncomp16.dng";
    const uint32_t w = 8, h = 4;
    uint8_t buf[512];
    memset(buf, 0, sizeof(buf));
    buf[0] = 'I'; buf[1] = 'I'; put16(buf + 2, 42); put32(buf + 4, 8);

    const uint16_t nent = 17;
    put16(buf + 8, nent);
    uint32_t extra = 8 + 2 + (uint32_t)nent * 12 + 4;
    uint8_t *e = buf + 10;
    uint32_t make_off = extra;
    uint32_t model_off = extra + 10;
    uint32_t neutral_off = extra + 20;
    uint32_t pix_off = neutral_off + 24;

    #define ENT(tag, typ, count, val) do { \
        put16(e, (uint16_t)(tag)); put16(e + 2, (uint16_t)(typ)); \
        put32(e + 4, (uint32_t)(count)); put32(e + 8, (uint32_t)(val)); e += 12; \
    } while (0)

    ENT(254, 4, 1, 0);
    ENT(256, 4, 1, w);
    ENT(257, 4, 1, h);
    ENT(258, 3, 1, 16);
    ENT(259, 3, 1, 1);
    ENT(262, 3, 1, 32803);
    ENT(271, 2, 8, make_off);
    ENT(272, 2, 9, model_off);
    ENT(273, 4, 1, pix_off);
    ENT(277, 3, 1, 1);
    ENT(278, 4, 1, h);
    ENT(279, 4, 1, 64);
    ENT(33421, 3, 2, 2u | (2u << 16));
    ENT(33422, 1, 4, 0u | (1u << 8) | (1u << 16) | (2u << 24));
    ENT(50706, 1, 4, 1u | (4u << 8));
    ENT(50717, 3, 1, 65535);
    ENT(50728, 5, 3, neutral_off);
    put32(e, 0);

    memcpy(buf + make_off, "LamaRaw", 8);
    memcpy(buf + model_off, "SynthCam", 9);
    /* Exact neutral ratios 2/5, 1/1, 7/12, intentionally non-integer. */
    put32(buf + neutral_off, 2);
    put32(buf + neutral_off + 4, 5);
    put32(buf + neutral_off + 8, 1);
    put32(buf + neutral_off + 12, 1);
    put32(buf + neutral_off + 16, 7);
    put32(buf + neutral_off + 20, 12);
    for (uint32_t i = 0; i < 32; i++) {
        uint16_t pix = (uint16_t)((i * 17u + 3u) & 0xffffu);
        put16(buf + pix_off + i * 2, pix);
    }

    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return 1; }
    fwrite(buf, 1, pix_off + 64, f);
    fclose(f);
    return 0;
}
