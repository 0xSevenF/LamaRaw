/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
 *
 * Stable C ABI for LamaRaw. Opaque integer handles, integer error codes,
 * no Blood types. Versioned option/I/O structs carry a size field.
 *
 * Distinct handles may be used from different threads. Do not use one handle
 * concurrently.
 *
 * After every call, check blood_last_trap_code() on the same thread. A
 * non-zero trap is a failed call (LAMARAW_ERR_TRAP). Do not abort.
 */
#ifndef LAMARAW_H
#define LAMARAW_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LAMARAW_ABI_VERSION 1
#define LAMARAW_VERSION_MAJOR 0
#define LAMARAW_VERSION_MINOR 2
#define LAMARAW_VERSION_PATCH 0

#define LAMARAW_OK 0
#define LAMARAW_ERR_INVALID_ARG 1
#define LAMARAW_ERR_IO 2
#define LAMARAW_ERR_UNSUPPORTED 3
#define LAMARAW_ERR_CORRUPT 4
#define LAMARAW_ERR_LIMIT 5
#define LAMARAW_ERR_NOMEM 6
#define LAMARAW_ERR_CAMERA_DB 7
#define LAMARAW_ERR_BUSY 8
#define LAMARAW_ERR_TRAP 9
#define LAMARAW_ERR_NOT_FOUND 10
#define LAMARAW_ERR_VERSION 11
#define LAMARAW_ERR_SIGNATURE 12

#define LAMARAW_FLAG_SAFE_MODE 1u
#define LAMARAW_FLAG_REQUIRE_CAMERA_SIGNATURE 2u

typedef uint64_t lamaraw_context;
typedef uint64_t lamaraw_file;

typedef struct lamaraw_options {
    uint32_t size;
    uint32_t abi_version;
    uint32_t threads;
    uint32_t flags;
    uint64_t max_memory;
    uint32_t max_width;
    uint32_t max_height;
    uint64_t max_samples;
} lamaraw_options;

typedef struct lamaraw_io {
    uint32_t size;
    void *user;
    int (*size_fn)(void *user, uint64_t *out_size);
    int (*read_fn)(void *user, uint64_t offset, void *dst, size_t len, size_t *got);
} lamaraw_io;

uint32_t lamaraw_abi_version(void);
uint32_t lamaraw_version_packed(void);

lamaraw_context lamaraw_context_create(
    uint32_t threads,
    uint64_t max_memory,
    uint32_t max_width,
    uint32_t max_height,
    uint64_t max_samples,
    uint32_t flags);
int32_t lamaraw_context_destroy(lamaraw_context ctx);
int32_t lamaraw_context_load_baked(lamaraw_context ctx, const uint8_t *bytes, size_t len);
int32_t lamaraw_context_load_overlay(lamaraw_context ctx, const uint8_t *bytes, size_t len);
uint32_t lamaraw_camera_count(lamaraw_context ctx);
uint32_t lamaraw_camera_db_build(lamaraw_context ctx);
uint32_t lamaraw_camera_format_version(lamaraw_context ctx);
int32_t lamaraw_last_error_code(lamaraw_context ctx);

int32_t lamaraw_probe_memory(
    const uint8_t *bytes,
    size_t len,
    uint32_t *identifiable,
    uint32_t *decodable);

lamaraw_file lamaraw_open_memory(lamaraw_context ctx, const uint8_t *bytes, size_t len);
lamaraw_file lamaraw_open_path(lamaraw_context ctx, const char *path);
int32_t lamaraw_file_destroy(lamaraw_file file);

uint32_t lamaraw_file_width(lamaraw_file file);
uint32_t lamaraw_file_height(lamaraw_file file);
uint32_t lamaraw_file_cpp(lamaraw_file file);
/* Recorded coded precision; the output sample domain can be wider for
 * explicitly preserved physical words (e.g. NRW P7700/P7800 coded12,
 * stored 16-bit). Do not truncate or shift samples based on this field. */
uint32_t lamaraw_file_bits(lamaraw_file file);
/* Native/calibrated white when available; otherwise the decoder's nominal
 * output-domain ceiling. Stored NRW word mode uses the 16-bit ceiling
 * 65535, not a measured/calibrated white level. */
uint32_t lamaraw_file_white(lamaraw_file file);
uint32_t lamaraw_file_orientation(lamaraw_file file);
uint32_t lamaraw_file_black(lamaraw_file file, uint32_t index);
int32_t lamaraw_file_crop(
    lamaraw_file file,
    uint32_t *left,
    uint32_t *top,
    uint32_t *width,
    uint32_t *height);
int32_t lamaraw_file_cfa(
    lamaraw_file file,
    uint32_t *rows,
    uint32_t *cols,
    uint8_t *out,
    size_t out_len);
/* DNG AsShotNeutral, exact unsigned rationals in file color-plane order.
 * Each pair is two little-endian u32 values (numerator, denominator).
 * Returns 1..8 pairs; 0 for absent/malformed/unsupported tag; -1 for invalid
 * handle or short buffer. Supply up to 64 bytes; unused bytes are untouched.
 * This is camera-space neutral, not normalized white-balance gains.
 * Added to ABI 1 without changing existing signatures.
 */
int32_t lamaraw_file_as_shot_neutral_v1(lamaraw_file file, uint8_t *out, size_t out_len);
/* Native camera as-shot white-balance coefficients, unsigned u32 LE, in
 * RGGB sensor-site order. For Fuji X-Trans and Panasonic RW2 with a single recorded green gain,
 * both green slots repeat that coefficient. Not normalized; distinct from DNG AsShotNeutral.
 * Returns 4 values when available, 0 if unknown, -1 on invalid handle/buffer.
 * Supply 16 bytes. Added to ABI 1 without changing existing signatures.
 */
int32_t lamaraw_file_camera_wb_v1(lamaraw_file file, uint8_t *out, size_t out_len);
/* Canon recorded optical-black rectangle, full-sensor coordinates.
 * Writes four u32 LE words [left,top,width,height]. Return 4 on success,
 * 0 if unavailable, -1 for invalid handle/short buffer; no partial output.
 */
int32_t lamaraw_file_optical_black_v1(lamaraw_file file, uint8_t *out, size_t out_len);
/* Measure rounded means at TL/TR/BL/BR raw mosaic sites of the recorded
 * optical-black rectangle. raw is the already decoded, packed full frame
 * (exactly width*height*2 bytes, u16 LE). Writes four u32 LE means. Return
 * 4 on success, 0 if unavailable, -1 for invalid arguments or short buffer.
 * Does not decode, allocate a frame, change black metadata or alter raw.
 */
int32_t lamaraw_measure_optical_black_v1(lamaraw_file file, const uint8_t *raw, size_t raw_len,
                                        uint8_t *out, size_t out_len);
int32_t lamaraw_file_matrix(lamaraw_file file, uint8_t *out, size_t out_len);
int32_t lamaraw_file_make(lamaraw_file file, uint8_t *out, size_t out_len);
int32_t lamaraw_file_model(lamaraw_file file, uint8_t *out, size_t out_len);

/* Full image when width==0 && height==0. `out` receives little-endian u16 samples. */
int32_t lamaraw_decode(
    lamaraw_file file,
    uint32_t x,
    uint32_t y,
    uint32_t width,
    uint32_t height,
    uint8_t *out,
    size_t out_len);

/* Same decode into caller-owned memory. `stride` is the row pitch in u16
 * samples (0 = tightly packed width*cpp). Extra pitch bytes are left alone
 * so a GPU staging buffer can keep its own row alignment. */
int32_t lamaraw_decode_strided(
    lamaraw_file file,
    uint32_t x,
    uint32_t y,
    uint32_t width,
    uint32_t height,
    uint32_t stride,
    uint8_t *out,
    size_t out_len);

/* Direct decode into naturally aligned, caller-owned uint16_t samples.
 * Full packed image (width=height=stride=0) avoids a staging frame and
 * endian serialization. Values are native-endian uint16_t, sample_count
 * and stride are in samples, not bytes. Cropped/strided requests retain the
 * existing region path and preserve unused pitch. Caller must provide valid,
 * naturally aligned memory; no ownership is transferred to the library.
 */
int32_t lamaraw_decode_u16_v1(lamaraw_file file, uint32_t x, uint32_t y,
                             uint32_t width, uint32_t height, uint32_t stride,
                             uint16_t *out, size_t sample_count);

/* Additive ABI-1, borrowed full-frame path. The caller supplies valid,
 * immutable encoded input and naturally aligned, disjoint native-endian
 * output storage for the whole call. No file handle, ownership transfer,
 * file-handle input copy or retained pointer; decoders may allocate scratch.
 * Query the packed shape (width, height,
 * cpp, bits) into at least four uint32_t words before allocating samples.
 * Shape alone does not guarantee a complete entropy decode. Extra words
 * or samples are untouched. On a decode error discard the output. Finite
 * max_memory counts both buffers and decoder scratch. To obtain detailed
 * metadata or perform cropped/strided decode use the existing file API.
 */
int32_t lamaraw_memory_info_v1(lamaraw_context ctx, const uint8_t *bytes, size_t len,
                               uint32_t *shape, size_t word_count);
int32_t lamaraw_decode_memory_u16_v1(lamaraw_context ctx, const uint8_t *bytes, size_t len,
                                     uint16_t *out, size_t sample_count);
/* Additive ABI-1 for CR3 files with separate equally sized full-resolution
 * RAW tracks (e.g. Dual Pixel RAW). Index zero preserves the primary RAW.
 * The five shape words are width, height, cpp, bits, image_count.
 * Smaller previews and multi-sample burst rolls are not exposed here.
 * Native-endian u16 output, caller-owned immutable input/disjoint output,
 * finite context limits and no retained pointers, as in borrowed decode.
 * Secondary-track calibration is not inferred from primary metadata. */
int32_t lamaraw_cr3_memory_image_info_v1(lamaraw_context ctx, const uint8_t *bytes,
                                       size_t len, uint32_t index,
                                       uint32_t *shape, size_t word_count);
int32_t lamaraw_decode_cr3_memory_image_u16_v1(lamaraw_context ctx, const uint8_t *bytes,
                                              size_t len, uint32_t index,
                                              uint16_t *out, size_t sample_count);
/* Explicit burst-roll frame selection within one full-resolution RAW track.
 * Separate from the image-track API above. Five shape words: coded width,
 * height, cpp, bits, frame_count. Native u16 CFA output only; no capture,
 * calibration, or preview metadata is inherited from frame zero.
 * Borrowed immutable input, naturally aligned disjoint caller-owned output,
 * and finite context limits follow the existing borrowed decode contract. */
int32_t lamaraw_cr3_memory_frame_info_v1(lamaraw_context ctx, const uint8_t *bytes,
                                       size_t len, uint32_t index,
                                       uint32_t *shape, size_t word_count);
int32_t lamaraw_decode_cr3_memory_frame_u16_v1(lamaraw_context ctx, const uint8_t *bytes,
                                              size_t len, uint32_t index,
                                              uint16_t *out, size_t sample_count);
/* Native calibration from the selected frame's own validated CTMD sample.
 * Twelve u32 words: presence mask, black R/G1/G2/B, WB R/G1/G2/B,
 * normal white, specular white, frame_count. Absent fields are zero and
 * flags authoritative; no effective/default/inherited calibration. */
#define LAMARAW_CR3_FRAME_BLACK_PRESENT 1u
#define LAMARAW_CR3_FRAME_WB_PRESENT 2u
#define LAMARAW_CR3_FRAME_NORMAL_WHITE_PRESENT 4u
#define LAMARAW_CR3_FRAME_SPECULAR_WHITE_PRESENT 8u
int32_t lamaraw_cr3_memory_frame_calibration_v1(lamaraw_context ctx, const uint8_t *bytes,
                                              size_t len, uint32_t index,
                                              uint32_t *out, size_t word_count);
/* Explicit headerless CHDK word packing: five little-endian 16-bit words
 * contain eight MSB-first 10-bit samples (packing 1), or three words contain
 * four MSB-first 12-bit samples (packing 2). No identity/metadata inference.
 * Width is divisible by 8 or 4 respectively; input_stride_bytes >= width*bits/8,
 * and len == input_stride_bytes*height.
 * output_stride_samples >= width, and sample_count >=
 * (height-1)*output_stride_samples+width. Output is native-endian u16, row
 * padding and trailing samples untouched. Input must be immutable and
 * disjoint from naturally aligned, valid output storage. No retained pointer
 * or extra frame allocation. All layout/limit errors precede writes.
 * A finite max_memory counts the input plus required output span and selects
 * serial decode; context threads=1 also selects serial. Otherwise the caller
 * runtime's Tasks service may decode row bands in parallel.
 * This is not automatic CRW detection and conveys no CFA/crop/WB/identity.
 */
#define LAMARAW_HEADERLESS_CHDK10_LE16_MSB 1u
#define LAMARAW_HEADERLESS_CHDK12_LE16_MSB 2u
int32_t lamaraw_decode_headerless_u16_v1(lamaraw_context ctx, const uint8_t *bytes,
    size_t len, uint32_t packing, uint32_t width, uint32_t height,
    uint64_t input_stride_bytes, uint64_t output_stride_samples,
    uint16_t *out, size_t sample_count);
/* Additive ABI-1 native CR2 mosaic selection. Five shape words: width,
 * height, cpp=1, bits, image_count. Index 0 is the normal primary; index 1
 * is exposed only for the strictly validated EOS 5D Mark IV secondary
 * storage layout. A valid single mosaic reports count=1. Shape does not
 * guarantee full entropy decode. No secondary calibration or physical
 * left/right role is inferred. Input must be immutable; output must be disjoint,
 * naturally aligned caller-owned allocations for the call. Output is
 * native-endian u16, extra words/samples untouched, discard output on
 * error, finite max_memory counts both buffers and decoder scratch.
 * Separate contexts may be used concurrently; one context is not
 * concurrently reentrant. Existing ordinary CR2 API is unchanged. */
int32_t lamaraw_cr2_memory_image_info_v1(lamaraw_context ctx, const uint8_t *bytes,
                                       size_t len, uint32_t index,
                                       uint32_t *shape, size_t word_count);
int32_t lamaraw_decode_cr2_memory_image_u16_v1(lamaraw_context ctx, const uint8_t *bytes,
                                              size_t len, uint32_t index,
                                              uint16_t *out, size_t sample_count);
/* Additive native floating DNG API: explicit tiled single-component CFA,
 * source SampleFormat=3, 16/24/32 bits, uncompressed or Deflate with
 * predictor 34894. No normalization, linearization, crop or integer cast.
 * Shape words: width, height, cpp=1, source bits. A shape query validates
 * layout, not entropy. Output contains native-endian IEEE binary32 bit
 * patterns (uint32_t; use memcpy to obtain float, never type-pun a pointer).
 * Signed zero and nonfinite values retain the source sign/payload. Input
 * and naturally aligned output must be disjoint; no retained pointers.
 * Extra words/samples untouched. On decode error discard output. Finite
 * context memory limit includes input, output and bounded serial scratch.
 */
int32_t lamaraw_dng_float_info_v1(lamaraw_context ctx, const uint8_t *bytes,
                                  size_t len, uint32_t *shape, size_t word_count);
int32_t lamaraw_decode_dng_float_bits_v1(lamaraw_context ctx, const uint8_t *bytes,
                                        size_t len, uint32_t *out, size_t sample_count);
/* Opt-in ABI-1 Canon CR2 native reduced sample groups. No RGB conversion,
 * interpolation, implicit reference crop or Bayer CFA. The packed raster is
 * row-major groups, 2x1 (Y0,Y1,Cb,Cr) or 2x2
 * (Y00,Y01,Y10,Y11,Cb,Cr), unsigned coded native-endian u16.
 * Fourteen uint64_t shape words, in order:
 * native_width, native_height, SOF_scan_width, SOF_scan_height, coded_bits,
 * group_width, group_height, words_per_group, sample_count,
 * recorded_IFD_width, recorded_IFD_height, diagnostic_LibRaw_reference_width,
 * diagnostic_LibRaw_reference_height, layout_code.
 * layout_code=1 for 422, 2 for 420. Zero recorded/diagnostic dimensions mean
 * absent/not established; diagnostic reference width is NOT a camera crop,
 * and output always contains the full native raster. Allocate sample_count
 * u16 words, not width*height*cpp. Extra shape and destination words remain
 * untouched; shape is not proof of valid entropy. Input immutable, output
 * naturally aligned and disjoint, caller-owned for the duration only. Null,
 * overlap, misalignment and range arithmetic overflow are rejected before
 * borrowing; actual allocation validity remains the caller's responsibility. On
 * decode error discard output. Finite max_memory counts both supplied
 * buffers and decoder scratch; independent contexts may run concurrently.
 * Ordinary mosaic APIs do not expose these samples as Bayer or RGB. */
#define LAMARAW_CR2_REDUCED_LAYOUT_422 1u
#define LAMARAW_CR2_REDUCED_LAYOUT_420 2u
int32_t lamaraw_cr2_reduced_memory_info_v1(lamaraw_context ctx, const uint8_t *bytes,
                                         size_t len, uint64_t *shape, size_t word_count);
int32_t lamaraw_decode_cr2_reduced_memory_u16_v1(lamaraw_context ctx, const uint8_t *bytes,
                                                size_t len, uint16_t *out, size_t sample_count);
uint32_t lamaraw_preview_count(lamaraw_file file);
int32_t lamaraw_preview_info(
    lamaraw_file file,
    uint32_t index,
    uint32_t *width,
    uint32_t *height,
    uint32_t *compression,
    uint32_t *length);
/* Returns LAMARAW_OK and writes the stored preview bytes. Length comes from
 * lamaraw_preview_info. This copies the embedded preview; it does not decode. */
int32_t lamaraw_preview_extract(
    lamaraw_file file,
    uint32_t index,
    uint8_t *out,
    size_t out_len);

/* C helpers implemented in src/cabi/support/lamaraw_util.c */
lamaraw_context lamaraw_context_create_opts(const lamaraw_options *opts);
lamaraw_file lamaraw_open_io(lamaraw_context ctx, const lamaraw_io *io);
int32_t lamaraw_check_trap(void);

int32_t blood_thread_enter(void);
void blood_thread_leave(void);
int32_t blood_last_trap_code(void);
const char *blood_last_trap_msg(void);
int32_t blood_cdylib_last_trap(void);

#ifdef __cplusplus
}
#endif

#endif /* LAMARAW_H */
