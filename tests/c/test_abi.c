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

static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void set32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16); p[3] = (uint8_t)(v >> 24);
}

static void expect_neutral(lamaraw_file file) {
    const uint32_t expected[] = {2, 5, 1, 1, 7, 12};
    uint8_t out[64];
    size_t i;
    memset(out, 0xa5, sizeof(out));
    expect(lamaraw_file_as_shot_neutral_v1(file, out, sizeof(out)) == 3 &&
           lamaraw_check_trap() == 0, "read exact DNG AsShotNeutral");
    for (i = 0; i < 6; ++i) {
        expect(get32(out + i * 4) == expected[i], "exact rational component");
    }
    for (i = 24; i < sizeof(out); ++i) expect(out[i] == 0xa5, "unused output preserved");
    memset(out, 0xa5, sizeof(out));
    expect(lamaraw_file_as_shot_neutral_v1(file, out, 23) == -1 &&
           lamaraw_check_trap() == 0, "short neutral buffer rejected");
    for (i = 0; i < sizeof(out); ++i) expect(out[i] == 0xa5, "short buffer unchanged");
}

static void test_neutral_mutations(lamaraw_context ctx, const uint8_t *src, size_t len) {
    uint8_t *bytes = (uint8_t *)malloc(len);
    uint32_t ifd = get32(src + 4);
    uint32_t n = src[ifd] | ((uint32_t)src[ifd + 1] << 8);
    uint32_t e = ifd + 2, i, neutral_off;
    uint8_t out[64];
    lamaraw_file f;
    expect(bytes != NULL, "allocate mutation fixture");
    if (!bytes) return;
    for (i = 0; i < n; ++i, e += 12) {
        if (src[e] == 0x28 && src[e+1] == 0xc6) break; /* 50728 */
    }
    expect(i < n, "synthetic AsShotNeutral tag found");
    if (i == n) { free(bytes); return; }
    neutral_off = get32(src + e + 8);
    for (i = 0; i < 7; ++i) {
        memcpy(bytes, src, len);
        switch (i) {
        case 0: bytes[e] = 0; break; /* absent */
        case 1: set32(bytes + e + 4, 0); break; /* zero count */
        case 2: set32(bytes + e + 4, 0xffffffffu); break; /* hostile count */
        case 3: set32(bytes + e + 8, 0xffffffffu); break; /* invalid offset */
        case 4: set32(bytes + neutral_off + 4, 0); break; /* zero denominator */
        case 5: set32(bytes + neutral_off + 8, 0); break; /* zero numerator */
        case 6: bytes[e + 2] = 10; break; /* invalid signed rational type */
        }
        f = lamaraw_open_memory(ctx, bytes, len);
        expect(f != 0 && lamaraw_check_trap() == 0, "optional malformed neutral does not block open");
        memset(out, 0xa5, sizeof(out));
        expect(lamaraw_file_as_shot_neutral_v1(f, out, sizeof(out)) == 0 &&
               lamaraw_check_trap() == 0, "absent/malformed neutral rejected without trap");
        for (size_t j = 0; j < sizeof(out); ++j) expect(out[j] == 0xa5, "absent output unchanged");
        lamaraw_file_destroy(f);
    }
    /* SHORT with two inline values, exercising actual inline TIFF encoding. */
    memcpy(bytes, src, len);
    bytes[e + 2] = 3;
    set32(bytes + e + 4, 2);
    set32(bytes + e + 8, 2u | (5u << 16));
    f = lamaraw_open_memory(ctx, bytes, len);
    expect(f != 0, "inline SHORT neutral fixture opens");
    memset(out, 0xa5, sizeof(out));
    expect(lamaraw_file_as_shot_neutral_v1(f, out, sizeof(out)) == 2 &&
           lamaraw_check_trap() == 0, "SHORT neutral");
    expect(get32(out) == 2 && get32(out + 4) == 1 &&
           get32(out + 8) == 5 && get32(out + 12) == 1, "SHORT neutral exact integers");
    lamaraw_file_destroy(f);
    expect(lamaraw_file_as_shot_neutral_v1(f, out, sizeof(out)) == -1 &&
           lamaraw_check_trap() == 0, "destroyed handle rejected");
    free(bytes);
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

static void test_headerless(lamaraw_context ctx) {
    /* Independently concatenated MSB-first 10-bit samples, serialized as
     * little-endian 16-bit words. Deliberate odd source/padded output pitch. */
    const uint8_t bytes[27] = {
        0,0,254,31,85,0,160,106,232,171,0xa5,0xa5,0xa5,
        255,255,1,224,170,255,95,149,42,160,0xa5,0xa5,0xa5,0
    };
    const uint16_t truth[16] = {0,1,1023,512,341,682,42,1000,1023,1022,0,511,682,341,1000,42};
    uint16_t out[22];
    const uint32_t packing = LAMARAW_HEADERLESS_CHDK10_LE16_MSB;
    uint32_t identifiable = 99, decodable = 99;
    expect(lamaraw_probe_memory(bytes,26,&identifiable,&decodable)==LAMARAW_OK &&
           !identifiable && !decodable && lamaraw_check_trap()==0,
           "headerless bytes do not auto-identify");
    for(size_t i=0;i<22;++i)out[i]=0xa5a5u;
    expect(lamaraw_decode_headerless_u16_v1(ctx,bytes,26,packing,8,2,13,11,out,22)==LAMARAW_OK &&
           lamaraw_check_trap()==0,"explicit headerless CHDK10");
    for(size_t y=0;y<2;++y){
        for(size_t x=0;x<8;++x)expect(out[y*11+x]==truth[y*8+x],"headerless exact independent value");
        for(size_t x=8;x<11;++x)expect(out[y*11+x]==0xa5a5u,"headerless pitch preserved");
    }
    for(size_t i=0;i<22;++i)out[i]=0xa5a5u;
    for(size_t n=0;n<26;++n){
        expect(lamaraw_decode_headerless_u16_v1(ctx,bytes,n,packing,8,2,13,11,out,22)!=LAMARAW_OK &&
               lamaraw_check_trap()==0,"headerless truncated length rejected");
    }
    expect(lamaraw_decode_headerless_u16_v1(ctx,bytes,27,packing,8,2,13,11,out,22)!=LAMARAW_OK &&
           lamaraw_check_trap()==0,"headerless trailing source rejected");
    expect(lamaraw_decode_headerless_u16_v1(ctx,bytes,26,packing,8,2,13,11,out,18)==LAMARAW_ERR_INVALID_ARG &&
           lamaraw_check_trap()==0,"headerless short output");
    expect(lamaraw_decode_headerless_u16_v1(ctx,bytes,26,12345,8,2,13,11,out,22)==LAMARAW_ERR_UNSUPPORTED &&
           lamaraw_check_trap()==0,"unknown headerless packing");
    expect(lamaraw_decode_headerless_u16_v1(0,bytes,26,packing,8,2,13,11,out,22)==LAMARAW_ERR_INVALID_ARG &&
           lamaraw_check_trap()==0,"headerless invalid context");
    expect(lamaraw_decode_headerless_u16_v1(ctx,bytes,26,packing,7,2,13,11,out,22)==LAMARAW_ERR_INVALID_ARG &&
           lamaraw_check_trap()==0,"headerless fractional group");
    expect(lamaraw_decode_headerless_u16_v1(ctx,bytes,26,packing,8,0,13,11,out,22)==LAMARAW_ERR_INVALID_ARG &&
           lamaraw_check_trap()==0,"headerless zero height");
    expect(lamaraw_decode_headerless_u16_v1(ctx,bytes,26,packing,8,2,9,11,out,22)==LAMARAW_ERR_INVALID_ARG &&
           lamaraw_check_trap()==0,"headerless short source pitch");
    expect(lamaraw_decode_headerless_u16_v1(ctx,bytes,26,packing,8,2,13,7,out,22)==LAMARAW_ERR_INVALID_ARG &&
           lamaraw_check_trap()==0,"headerless short output pitch");
    expect(lamaraw_decode_headerless_u16_v1(ctx,bytes,26,packing,8,2,UINT64_MAX,11,out,22)!=LAMARAW_OK &&
           lamaraw_check_trap()==0,"headerless overflowing input pitch");
    expect(lamaraw_decode_headerless_u16_v1(ctx,bytes,26,packing,8,2,13,UINT64_MAX,out,22)!=LAMARAW_OK &&
           lamaraw_check_trap()==0,"headerless overflowing output pitch");
    lamaraw_context tiny=lamaraw_context_create(1,63,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    expect(tiny && lamaraw_decode_headerless_u16_v1(tiny,bytes,26,packing,8,2,13,11,out,22)==LAMARAW_ERR_LIMIT &&
           lamaraw_check_trap()==0,"headerless one byte under finite input + output span");
    if(tiny)lamaraw_context_destroy(tiny);
    lamaraw_context dims=lamaraw_context_create(1,0,7,2,16,LAMARAW_FLAG_SAFE_MODE);
    expect(dims && lamaraw_decode_headerless_u16_v1(dims,bytes,26,packing,8,2,13,11,out,22)==LAMARAW_ERR_LIMIT &&
           lamaraw_check_trap()==0,"headerless context width bound");
    if(dims)lamaraw_context_destroy(dims);
    lamaraw_context count=lamaraw_context_create(1,0,8,2,15,LAMARAW_FLAG_SAFE_MODE);
    expect(count && lamaraw_decode_headerless_u16_v1(count,bytes,26,packing,8,2,13,11,out,22)==LAMARAW_ERR_LIMIT &&
           lamaraw_check_trap()==0,"headerless context sample bound");
    if(count)lamaraw_context_destroy(count);
    for(size_t i=0;i<22;++i)expect(out[i]==0xa5a5u,"headerless rejected input preserves canary");
    lamaraw_context exact=lamaraw_context_create(1,64,8,2,16,LAMARAW_FLAG_SAFE_MODE);
    expect(exact && lamaraw_decode_headerless_u16_v1(exact,bytes,26,packing,8,2,13,11,out,22)==LAMARAW_OK &&
           lamaraw_check_trap()==0,"headerless exact finite buffer budget");
    for(size_t y=0;y<2;++y){
        for(size_t x=0;x<8;++x)expect(out[y*11+x]==truth[y*8+x],"headerless finite exact value");
        for(size_t x=8;x<11;++x)expect(out[y*11+x]==0xa5a5u,"headerless finite pitch preserved");
    }
    if(exact)lamaraw_context_destroy(exact);
    /* 12-bit word packing, width divisible by four but not eight. */
    const uint8_t bytes12[18]={0,0,255,1,0,248,0xa5,0xa5,0xa5,255,255,85,254,170,90,0xa5,0xa5,0xa5};
    const uint16_t truth12[8]={0,1,4095,2048,4095,4094,1365,2730};
    uint16_t out12[14];
    for(size_t i=0;i<14;++i)out12[i]=0xa5a5u;
    expect(lamaraw_decode_headerless_u16_v1(ctx,bytes12,18,LAMARAW_HEADERLESS_CHDK12_LE16_MSB,4,2,9,7,out12,14)==LAMARAW_OK &&
           lamaraw_check_trap()==0,"explicit headerless CHDK12");
    for(size_t y=0;y<2;++y){
        for(size_t x=0;x<4;++x)expect(out12[y*7+x]==truth12[y*4+x],"headerless12 exact value");
        for(size_t x=4;x<7;++x)expect(out12[y*7+x]==0xa5a5u,"headerless12 pitch preserved");
    }
    for(size_t i=0;i<14;++i)out12[i]=0xa5a5u;
    expect(lamaraw_decode_headerless_u16_v1(ctx,bytes12,18,LAMARAW_HEADERLESS_CHDK10_LE16_MSB,4,2,9,7,out12,14)==LAMARAW_ERR_INVALID_ARG &&
           lamaraw_check_trap()==0,"headerless wrong 10-bit profile rejects four-wide row");
    for(size_t n=0;n<18;++n)expect(lamaraw_decode_headerless_u16_v1(ctx,bytes12,n,LAMARAW_HEADERLESS_CHDK12_LE16_MSB,4,2,9,7,out12,14)!=LAMARAW_OK &&
           lamaraw_check_trap()==0,"headerless12 short source rejected");
    lamaraw_context tiny12=lamaraw_context_create(1,39,0,0,0,LAMARAW_FLAG_SAFE_MODE);
    expect(tiny12 && lamaraw_decode_headerless_u16_v1(tiny12,bytes12,18,LAMARAW_HEADERLESS_CHDK12_LE16_MSB,4,2,9,7,out12,14)==LAMARAW_ERR_LIMIT &&
           lamaraw_check_trap()==0,"headerless12 finite one byte under");
    if(tiny12)lamaraw_context_destroy(tiny12);
    for(size_t i=0;i<14;++i)expect(out12[i]==0xa5a5u,"headerless12 rejected input preserves canary");
    lamaraw_context exact12=lamaraw_context_create(1,40,4,2,8,LAMARAW_FLAG_SAFE_MODE);
    expect(exact12 && lamaraw_decode_headerless_u16_v1(exact12,bytes12,18,LAMARAW_HEADERLESS_CHDK12_LE16_MSB,4,2,9,7,out12,14)==LAMARAW_OK &&
           lamaraw_check_trap()==0,"headerless12 exact finite buffer budget");
    for(size_t y=0;y<2;++y){
        for(size_t x=0;x<4;++x)expect(out12[y*7+x]==truth12[y*4+x],"headerless12 finite value");
        for(size_t x=4;x<7;++x)expect(out12[y*7+x]==0xa5a5u,"headerless12 finite pitch");
    }
    if(exact12)lamaraw_context_destroy(exact12);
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
    expect_neutral(file);
    test_neutral_mutations(ctx, bytes, len);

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
        expect_neutral(path_file);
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
    expect_neutral(file_io);
    st = lamaraw_decode(file_io, 0, 0, 0, 0, out_path, samples * 2);
    expect(st == 0, "decode io");
    expect(memcmp(out, out_path, samples * 2) == 0, "io and memory decode match");

    /* Direct aligned-u16 consumer: every value equals the independent fixture.
     * Reject short output and invalid geometry before touching caller memory. */
    {
        uint16_t typed[40];
        for (size_t i=0;i<40;++i) typed[i]=0xa5a5u;
        expect(lamaraw_decode_u16_v1(file,0,0,0,0,0,typed,31)==LAMARAW_ERR_INVALID_ARG &&
               lamaraw_check_trap()==0, "typed short full output rejected");
        for(size_t i=0;i<40;++i) expect(typed[i]==0xa5a5u,"short typed output untouched");
        expect(lamaraw_decode_u16_v1(file,0,0,0,0,0,typed,40)==LAMARAW_OK &&
               lamaraw_check_trap()==0, "typed DNG full decode");
        for(size_t i=0;i<32;++i) expect(typed[i]==(uint16_t)(i*17u+3u),"typed independent sample");
        for(size_t i=32;i<40;++i) expect(typed[i]==0xa5a5u,"typed trailing padding");
        for(size_t i=0;i<40;++i) typed[i]=0xa5a5u;
        expect(lamaraw_decode_u16_v1(file,2,1,4,2,6,typed,40)==LAMARAW_OK &&
               lamaraw_check_trap()==0,"typed region strided");
        for(size_t row=0;row<2;++row){
            for(size_t col=0;col<4;++col) expect(typed[row*6+col]==(uint16_t)(((row+1)*8+col+2)*17u+3u),"typed region exact");
            for(size_t col=4;col<6;++col) expect(typed[row*6+col]==0xa5a5u,"typed pitch unchanged");
        }
        expect(lamaraw_decode_u16_v1(file,UINT32_MAX,0,2,2,0,typed,40)==LAMARAW_ERR_INVALID_ARG &&
               lamaraw_check_trap()==0, "typed overflowing region rejected");
    }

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

    /* Borrowed input shape and full packed decode, without opening a file. */
    {
        uint32_t shape[6]={0xa5a5a5a5u,0xa5a5a5a5u,0xa5a5a5a5u,0xa5a5a5a5u,0xa5a5a5a5u,0xa5a5a5a5u};
        uint16_t typed[40];
        for(size_t i=0;i<40;++i)typed[i]=0xa5a5u;
        expect(lamaraw_memory_info_v1(ctx,bytes,len,shape,3)==LAMARAW_ERR_INVALID_ARG &&
               lamaraw_check_trap()==0 && shape[0]==0xa5a5a5a5u,"borrowed shape short untouched");
        expect(lamaraw_memory_info_v1(ctx,bytes,3,shape,6)!=LAMARAW_OK &&
               lamaraw_check_trap()==0 && shape[0]==0xa5a5a5a5u,"borrowed truncated header");
        expect(lamaraw_memory_info_v1(0,bytes,len,shape,6)==LAMARAW_ERR_INVALID_ARG &&
               shape[0]==0xa5a5a5a5u,"borrowed invalid context");
        expect(lamaraw_memory_info_v1(ctx,bytes,len,shape,6)==LAMARAW_OK &&
               lamaraw_check_trap()==0 && shape[0]==8 && shape[1]==4 && shape[2]==1 &&
               shape[3]==16 && shape[4]==0xa5a5a5a5u && shape[5]==0xa5a5a5a5u,"borrowed exact shape");
        expect(lamaraw_decode_memory_u16_v1(ctx,bytes,len,typed,31)==LAMARAW_ERR_INVALID_ARG &&
               lamaraw_check_trap()==0 && typed[0]==0xa5a5u,"borrowed short output untouched");
        expect(lamaraw_decode_memory_u16_v1(ctx,bytes,len,typed,40)==LAMARAW_OK &&
               lamaraw_check_trap()==0,"borrowed exact u16");
        for(size_t i=0;i<32;++i)expect(typed[i]==(uint16_t)(i*17u+3u),"borrowed independent pixel");
        for(size_t i=32;i<40;++i)expect(typed[i]==0xa5a5u,"borrowed trailing samples untouched");
        lamaraw_context limited=lamaraw_context_create(1,(uint64_t)len+64u+1024u,0,0,0,LAMARAW_FLAG_SAFE_MODE);
        for(size_t i=0;i<40;++i)typed[i]=0xa5a5u;
        expect(limited!=0 && lamaraw_memory_info_v1(limited,bytes,len,shape,6)==LAMARAW_OK,
               "borrowed shape within finite buffer budget");
        expect(limited!=0 && lamaraw_decode_memory_u16_v1(limited,bytes,len,typed,40)==LAMARAW_ERR_LIMIT &&
               lamaraw_check_trap()==0 && typed[0]==0xa5a5u,"borrowed scratch budget enforced");
        if(limited)lamaraw_context_destroy(limited);
    }
    test_headerless(ctx);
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
