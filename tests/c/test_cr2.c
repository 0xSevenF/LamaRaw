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
static void put16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
}
static void put32(uint8_t *p, uint32_t v) {
    for (unsigned i = 0; i < 4; ++i) p[i] = (uint8_t)(v >> (8 * i));
}
/* The primary IFD is authoritative even when another slice-tagged IFD follows.
 * Append a structurally valid but non-JPEG secondary strip; it must not win. */
static void test_primary_ifd(lamaraw_context ctx, const uint8_t *bytes, size_t n,
                             uint8_t *out, size_t len, uint64_t truth) {
    size_t raw = get32(bytes + 12);
    if (!raw || raw > n || n - raw < 2) { expect(0, "primary fixture pointer"); return; }
    size_t span = 2 + 12 * (size_t)get16(bytes + raw) + 4;
    if (span > n - raw || n > UINT32_MAX - span) { expect(0, "primary fixture extent"); return; }
    uint8_t *copy = (uint8_t *)malloc(n + span);
    if (!copy) { expect(0, "primary test allocation"); return; }
    memcpy(copy, bytes, n);
    memcpy(copy + n, bytes + raw, span);
    put32(copy + raw + span - 4, (uint32_t)n);
    size_t so = find_tag(copy, n + span, n, 273);
    expect(so != 0, "secondary strip tag");
    if (so) {
        put32(copy + so + 8, 0);
        lamaraw_file f = lamaraw_open_memory(ctx, copy, n + span);
        expect(f && lamaraw_decode(f, 0, 0, 0, 0, out, len) == 0 &&
                   hash_bytes(out, len) == truth && lamaraw_check_trap() == 0,
               "primary IFD not secondary strip");
        if (f) lamaraw_file_destroy(f);
    }
    put32(copy + 12, UINT32_MAX);
    lamaraw_file bad = lamaraw_open_memory(ctx, copy, n + span);
    expect(!bad && lamaraw_check_trap() == 0, "invalid primary IFD rejected");
    if (bad) lamaraw_file_destroy(bad);
    free(copy);
}
/* Independent byte fixtures for each new layout, plus wrong length/version.
 * Reuse the valid mosaic but append metadata separately from its payload. */
static void test_color_layouts(lamaraw_context ctx, const uint8_t *bytes, size_t n) {
    static const struct { uint16_t type, count, ver, wb, bl, white; } cases[] = {
        {3,582,1164,0x19,0xa6,0}, {3,692,3,0x3f,0xe7,0},
        {3,1250,6,0x3f,0x2cb,0x2d0}, {3,1337,7,0x3f,0x2cb,0x2d0},
        {3,1251,7,0x3f,0x2cb,0x2d0}, {3,1338,7,0x3f,0x2cb,0x2d0},
        {3,1275,10,0x3f,0x1df,0x1e4},
        {3,1312,10,0x3f,0x1f8,0x1fd}, {3,1353,14,0x3f,0x22c,0x231},
        {3,796,1,0x3f,0xc4,0}, {3,1227,5,0x3f,0x2b4,0x2b9},
        {3,1346,9,0x3f,0x2cf,0x2d4},
        {3,1273,10,0x3f,0x1df,0x1e4}, {3,1506,11,0x3f,0x2d8,0x2dd},
        {3,1602,15,0x3f,0x30a,0x30f}, {7,5120,65532,0x47,0x14d,0x56a},
        {7,5120,65533,0x47,0x108,0}
    };
    size_t exif = find_tag(bytes, n, get32(bytes + 4), 34665);
    size_t note = exif ? find_tag(bytes, n, get32(bytes + exif + 8), 37500) : 0;
    size_t color = note ? find_tag(bytes, n, get32(bytes + note + 8), 0x4001) : 0;
    size_t cfa = find_tag(bytes, n, get32(bytes + 12), 50656);
    if (!color || !cfa || n > UINT32_MAX - 5120) { expect(0, "layout fixture tags"); return; }
    uint8_t *copy = (uint8_t *)calloc(n + 5120, 1);
    if (!copy) { expect(0, "layout test allocation"); return; }
    memcpy(copy, bytes, n);
    put32(copy + color + 8, (uint32_t)n);
    /* File tag 3 is GBRG, and tag 4 is GRBG. */
    for (uint16_t tag = 3; tag <= 4; ++tag) {
        uint8_t c[4] = {0}; uint32_t rows = 0, cols = 0;
        put16(copy + cfa + 8, tag);
        lamaraw_file f = lamaraw_open_memory(ctx, copy, n + 5120);
        expect(f && lamaraw_file_cfa(f, &rows, &cols, c, sizeof c) == 0 &&
                   rows == 2 && cols == 2 && c[0] == 1 && c[3] == 1 &&
                   c[1] == (tag == 3 ? 2 : 0) && c[2] == (tag == 3 ? 0 : 2),
               "Canon CFA tag orientation");
        if (f) lamaraw_file_destroy(f);
    }
    put16(copy + cfa + 8, 1);
    for (size_t k = 0; k < sizeof cases / sizeof cases[0]; ++k) {
        uint8_t w[16] = {0};
        memset(copy + n, 0, 5120);
        put16(copy + color + 2, cases[k].type);
        put32(copy + color + 4, cases[k].count);
        put16(copy + n, cases[k].ver);
        for (unsigned i = 0; i < 4; ++i) {
            put16(copy + n + 2 * (cases[k].wb + i), (uint16_t)(1100 + i));
            put16(copy + n + 2 * (cases[k].bl + i), (uint16_t)(120 + i));
        }
        if (cases[k].white) put16(copy + n + 2 * cases[k].white, 3000);
        lamaraw_file f = lamaraw_open_memory(ctx, copy, n + 5120);
        expect(f && lamaraw_file_camera_wb_v1(f, w, sizeof w) == 4 &&
                   lamaraw_check_trap() == 0, "known ColorData layout WB");
        if (f) {
            for (unsigned i = 0; i < 4; ++i) {
                expect(get32(w + 4 * i) == 1100 + i, "layout exact WB");
                expect(lamaraw_file_black(f,i) == 120 + i, "layout exact black");
            }
            uint32_t precision = lamaraw_file_bits(f);
            expect(lamaraw_file_white(f) == (cases[k].white ? 3000u : (1u << precision) - 1),
                   "recorded white or precision fallback");
            lamaraw_file_destroy(f);
        }
        put16(copy + n, 0x1234);
        f = lamaraw_open_memory(ctx, copy, n + 5120);
        expect(f && lamaraw_file_camera_wb_v1(f, w, sizeof w) == 0 &&
                   lamaraw_check_trap() == 0, "wrong ColorData subversion stays absent");
        if (f) lamaraw_file_destroy(f);
        /* Restore the valid version, then independently invalidate length,
         * type, offset, record extent, zero WB and contradictory white. */
        put16(copy + n, cases[k].ver);
        put32(copy + color + 4, 9u);
        f = lamaraw_open_memory(ctx, copy, n + 5120);
        expect(f && lamaraw_file_camera_wb_v1(f, w, sizeof w) == 0 &&
                   lamaraw_check_trap() == 0, "wrong ColorData length stays absent");
        if (f) lamaraw_file_destroy(f);
        put32(copy + color + 4, cases[k].count);
        put16(copy + color + 2, 1u);
        f = lamaraw_open_memory(ctx, copy, n + 5120);
        expect(f && lamaraw_file_camera_wb_v1(f, w, sizeof w) == 0 &&
                   lamaraw_check_trap() == 0, "wrong ColorData type stays absent");
        if (f) lamaraw_file_destroy(f);
        put16(copy + color + 2, cases[k].type);
        put32(copy + color + 8, UINT32_MAX);
        f = lamaraw_open_memory(ctx, copy, n + 5120);
        expect(f && lamaraw_file_camera_wb_v1(f, w, sizeof w) == 0 &&
                   lamaraw_check_trap() == 0, "out-of-bounds ColorData offset stays absent");
        if (f) lamaraw_file_destroy(f);
        put32(copy + color + 8, (uint32_t)n);
        const size_t record_bytes = cases[k].type == 3 ? 2u * cases[k].count : cases[k].count;
        f = lamaraw_open_memory(ctx, copy, n + record_bytes - 1);
        expect(f && lamaraw_file_camera_wb_v1(f, w, sizeof w) == 0 &&
                   lamaraw_check_trap() == 0, "truncated ColorData extent stays absent");
        if (f) lamaraw_file_destroy(f);
        put16(copy + n + 2 * cases[k].wb, 0u);
        f = lamaraw_open_memory(ctx, copy, n + 5120);
        expect(f && lamaraw_file_camera_wb_v1(f, w, sizeof w) == 0 &&
                   lamaraw_check_trap() == 0, "zero ColorData WB stays absent");
        if (f) lamaraw_file_destroy(f);
        put16(copy + n + 2 * cases[k].wb, 1100u);
        if (cases[k].white) {
            put16(copy + n + 2 * cases[k].white, 1u);
            f = lamaraw_open_memory(ctx, copy, n + 5120);
            expect(f && lamaraw_file_camera_wb_v1(f, w, sizeof w) == 0 &&
                       lamaraw_check_trap() == 0, "white below black stays absent");
            if (f) lamaraw_file_destroy(f);
        }
    }
    free(copy);
}

static void test_mask(lamaraw_file f, const uint8_t *raw, size_t len, uint32_t w, uint32_t h,
                      int reference, const char *mask_expected, const char *means_expected) {
    uint8_t area[20], means[20];
    memset(area, 0xa5, sizeof area); memset(means, 0xa5, sizeof means);
    int n = lamaraw_file_optical_black_v1(f, area, sizeof area);
    expect((n == 4 || (reference && !mask_expected && n == 0)) && lamaraw_check_trap() == 0,
           "optical-black presence contract");
    if (n != 4) {
        expect(lamaraw_measure_optical_black_v1(f, raw, len, means, sizeof means) == 0 &&
                   means[0] == 0xa5, "absent optical mask writes nothing");
        return;
    }
    uint32_t x=get32(area), y=get32(area+4), mw=get32(area+8), mh=get32(area+12);
    expect(area[16] == 0xa5 && area[19] == 0xa5, "mask padding unchanged");
    if (!reference) expect(x==0 && y==0 && mw==2 && mh==h, "synthetic optical rectangle");
    if (mask_expected) {
        unsigned a[4];
        if (sscanf(mask_expected,"%u/%u/%u/%u",&a[0],&a[1],&a[2],&a[3])!=4) {expect(0,"mask arguments");return;}
        expect(x==a[0] && y==a[1] && mw==a[2] && mh==a[3], "reference native mask");
    }
    if (x>w || mw>w-x || y>h || mh>h-y || mw<2 || mh<2) {expect(0,"mask bounds");return;}
    uint64_t sums[4]={0}, counts[4]={0};
    for (uint32_t row=y;row<y+mh;++row) for(uint32_t col=x;col<x+mw;++col) {
        unsigned site=(row%2)*2+col%2;
        sums[site]+=get16(raw+2*((size_t)row*w+col));counts[site]++;
    }
    const uint64_t before=hash_bytes(raw,len);
    expect(lamaraw_measure_optical_black_v1(f,raw,len,means,sizeof means)==4 &&
           lamaraw_check_trap()==0,"measure optical black from packed pixels");
    for(unsigned i=0;i<4;++i) {
        expect(counts[i] && get32(means+4*i)==(sums[i]+counts[i]/2)/counts[i],"independent rounded site mean");
    }
    if(means_expected) {
        unsigned a[4];
        if(sscanf(means_expected,"%u/%u/%u/%u",&a[0],&a[1],&a[2],&a[3])!=4) {expect(0,"mean arguments");return;}
        for(unsigned i=0;i<4;++i) expect(get32(means+4*i)==a[i],"reference rounded optical mean");
    }
    printf("optical mask=%u/%u/%u/%u means=%u/%u/%u/%u\n",x,y,mw,mh,get32(means),get32(means+4),get32(means+8),get32(means+12));
    expect(means[16]==0xa5 && means[19]==0xa5 && hash_bytes(raw,len)==before,"means padding and input preserved");
    memset(means,0xa5,sizeof means);
    expect(lamaraw_measure_optical_black_v1(f,raw,len-1,means,sizeof means)==-1 && means[0]==0xa5,"short raw rejected");
    expect(lamaraw_measure_optical_black_v1(f,raw,len,means,15)==-1 && means[0]==0xa5,"short means rejected");
    expect(lamaraw_file_optical_black_v1(f,means,15)==-1 && means[0]==0xa5,"short rectangle rejected");
}
static void test_bad_mask(lamaraw_context ctx, uint8_t *bytes, size_t n) {
    size_t exif=find_tag(bytes,n,get32(bytes+4),34665);
    size_t note=exif?find_tag(bytes,n,get32(bytes+exif+8),37500):0;
    size_t sensor=note?find_tag(bytes,n,get32(bytes+note+8),224):0;
    if(!sensor){expect(0,"sensor tag exists");return;}
    size_t off=get32(bytes+sensor+8);
    if (off>n || n-off<34){expect(0,"sensor record extent");return;}
    uint8_t saved[8], out[16]; memcpy(saved,bytes+off+18,8);
    put16(bytes+off+18,2);put16(bytes+off+22,3);
    lamaraw_file f=lamaraw_open_memory(ctx,bytes,n);
    expect(f && lamaraw_file_optical_black_v1(f,out,sizeof out)==0 && lamaraw_check_trap()==0,
           "overlapping optical mask rejected");
    if(f)lamaraw_file_destroy(f);
    memcpy(bytes+off+18,saved,8);
}

static lamaraw_context context(uint64_t limit) {
    return lamaraw_context_create(0, limit, 0, 0, 0, LAMARAW_FLAG_SAFE_MODE);
}
int main(int argc, char **argv) {
    if (argc != 3 && argc != 6 && argc != 11 && argc != 13) {
        fprintf(
            stderr,
            "usage: test_cr2 sample.cr2 expected.raw | sample.cr2 --reference width height hash [CFA black0/1/2/3 white wb0/1/2/3 cropX/Y/W/H [maskX/Y/W/H mean0/1/2/3]]\n");
        return 2;
    }
    const int reference = (argc == 6 || argc == 11 || argc == 13) && !strcmp(argv[2], "--reference");
    if (argc != 3 && !reference)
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
    /* malloc storage is naturally aligned. The typed consumer must match
     * the independent byte-pixel truth without an extra staging output. */
    expect(lamaraw_decode_u16_v1(f,0,0,0,0,0,(uint16_t *)out,len/2-1)==LAMARAW_ERR_INVALID_ARG &&
               lamaraw_check_trap()==0 && hash_bytes(out,len)==hash, "typed short CR2 output untouched");
    expect(lamaraw_decode_u16_v1(f,0,0,0,0,0,(uint16_t *)out,len/2)==LAMARAW_OK &&
               lamaraw_check_trap()==0 && hash_bytes(out,len)==hash, "typed full CR2 pixel truth");

    {
        uint32_t shape[6]={0,0,0,0,0xcafe,0xbeef};
        expect(lamaraw_memory_info_v1(ctx,bytes,n,shape,6)==LAMARAW_OK &&
               lamaraw_check_trap()==0 && shape[0]==w && shape[1]==h && shape[2]==1 &&
               shape[3]==lamaraw_file_bits(f) && shape[4]==0xcafe && shape[5]==0xbeef,
               "borrowed CR2 shape");
        expect(lamaraw_decode_memory_u16_v1(ctx,bytes,n,(uint16_t*)out,len/2)==LAMARAW_OK &&
               lamaraw_check_trap()==0 && hash_bytes(out,len)==hash,"borrowed CR2 exact pixel truth");
    }
    uint8_t wb[20], cfa[4];
    uint32_t rows = 0, cols = 0, x = 0, y = 0, cw = 0, ch = 0;
    memset(wb, 0xa5, sizeof wb);
    int wb_count = lamaraw_file_camera_wb_v1(f, wb, sizeof wb);
    expect((wb_count == 4 || (reference && wb_count == 0)) && lamaraw_check_trap() == 0,
           "native camera WB record or absent");
    expect(wb[16] == 0xa5 && wb[19] == 0xa5, "WB padding preserved");
    expect(lamaraw_file_camera_wb_v1(f, wb, 15) == (wb_count == 4 ? -1 : 0) &&
               lamaraw_check_trap() == 0, "WB short buffer contract");
    if (wb_count == 0) memset(wb, 0, 16);
    expect(lamaraw_file_as_shot_neutral_v1(f, wb, sizeof wb) == 0,
           "CR2 neutral is not DNG AsShotNeutral");
    expect(lamaraw_file_cfa(f, &rows, &cols, cfa, sizeof cfa) == 0 && rows == 2 && cols == 2,
           "file CFA shape");
    if (!reference)
        expect(cfa[0] == 0 && cfa[1] == 1 && cfa[2] == 1 && cfa[3] == 2, "synthetic RGGB");
    if (argc >= 11) {
        char label[5] = {0};
        for (unsigned i = 0; i < 4; ++i)
            label[i] = cfa[i] < 3 ? "RGB"[cfa[i]] : '?';
        expect(!strcmp(label, argv[6]), "reference CFA");
        unsigned b[4], gains[4], crop[4];
        if (sscanf(argv[7], "%u/%u/%u/%u", &b[0], &b[1], &b[2], &b[3]) != 4 ||
            sscanf(argv[9], "%u/%u/%u/%u", &gains[0], &gains[1], &gains[2], &gains[3]) != 4 ||
            sscanf(argv[10], "%u/%u/%u/%u", &crop[0], &crop[1], &crop[2], &crop[3]) != 4)
            return 2;
        for (unsigned i = 0; i < 4; ++i) {
            expect(lamaraw_file_black(f, i) == b[i], "reference black");
            expect(get32(wb + 4 * i) == gains[i], "reference WB");
        }
        expect(lamaraw_file_white(f) == strtoul(argv[8], NULL, 10), "reference white");
        expect(lamaraw_file_crop(f, &x, &y, &cw, &ch) == 0 &&
                   x == crop[0] && y == crop[1] && cw == crop[2] && ch == crop[3], "reference crop");
    }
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
    test_mask(f, out, len, w, h, reference, argc == 13 ? argv[11] : NULL, argc == 13 ? argv[12] : NULL);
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
        test_primary_ifd(ctx, bytes, n, out, len, hash);
        test_color_layouts(ctx, bytes, n);
        test_bad_mask(ctx, bytes, n);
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
