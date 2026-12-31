/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Minimal C example: probe, open, print metadata, decode, print sample count.
 *
 *   cc -I include examples/c/decode.c src/cabi/support/lamaraw_util.c -L build -llamaraw -o decode
 */
#include "lamaraw.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : "tests/synthetic/out/uncomp16.dng";
    lamaraw_options opts;
    lamaraw_context ctx;
    lamaraw_file file;
    uint32_t w, h, cpp;
    uint8_t *out;
    size_t samples;
    char make[80];
    char model[80];
    int32_t st;

    memset(&opts, 0, sizeof(opts));
    opts.size = (uint32_t)sizeof(opts);
    opts.abi_version = LAMARAW_ABI_VERSION;
    opts.flags = LAMARAW_FLAG_SAFE_MODE;

    ctx = lamaraw_context_create_opts(&opts);
    if (ctx == 0) {
        fprintf(stderr, "context_create failed trap=%d\n", blood_last_trap_code());
        return 1;
    }
    printf("abi=%u cameras=%u db_build=%u\n",
           lamaraw_abi_version(),
           lamaraw_camera_count(ctx),
           lamaraw_camera_db_build(ctx));

    file = lamaraw_open_path(ctx, path);
    if (file == 0) {
        fprintf(stderr, "open failed code=%d trap=%d %s\n",
                lamaraw_last_error_code(ctx),
                blood_last_trap_code(),
                blood_last_trap_msg());
        lamaraw_context_destroy(ctx);
        return 1;
    }

    lamaraw_file_make(file, (uint8_t *)make, sizeof(make));
    lamaraw_file_model(file, (uint8_t *)model, sizeof(model));
    w = lamaraw_file_width(file);
    h = lamaraw_file_height(file);
    cpp = lamaraw_file_cpp(file);
    printf("%s %s %ux%u cpp=%u bits=%u white=%u orient=%u\n",
           make, model, w, h, cpp,
           lamaraw_file_bits(file),
           lamaraw_file_white(file),
           lamaraw_file_orientation(file));

    samples = (size_t)w * (size_t)h * (size_t)cpp;
    out = (uint8_t *)malloc(samples * 2);
    if (out == NULL) {
        return 1;
    }
    st = lamaraw_decode(file, 0, 0, 0, 0, out, samples * 2);
    if (st != 0 || lamaraw_check_trap() != 0) {
        fprintf(stderr, "decode failed st=%d trap=%d\n", st, blood_last_trap_code());
        free(out);
        lamaraw_file_destroy(file);
        lamaraw_context_destroy(ctx);
        return 1;
    }
    printf("decoded %zu samples first=%u\n", samples, (unsigned)(out[0] | (out[1] << 8)));

    free(out);
    lamaraw_file_destroy(file);
    lamaraw_context_destroy(ctx);
    return 0;
}
