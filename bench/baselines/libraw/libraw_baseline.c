// libraw_baseline.c - LibRaw decode-only baseline for LamaRaw.
//
// For each file and each run:
//   1. read the whole file into memory                       -> read_ms
//   2. libraw_init + libraw_open_buffer + libraw_unpack      -> decode_ms
// No demosaic or postprocessing is run.
// Prints raw dimensions, black/white levels, CFA pattern and an FNV-1a 64-bit
// hash of the unpacked raw pixel buffer (16-bit samples, little-endian bytes),
// plus process CPU time per decode (to see whether the decode used threads).
//
// usage: libraw_baseline [--runs N] [--dump out.raw] <file> [file...]
// Output: one tab-separated line per file (see header line).
//
// LibRaw is LGPL; this tool only calls its public C API and copies no LibRaw code.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <winsock2.h>
#include <windows.h>
#include "libraw/libraw.h"
#ifdef _OPENMP
#include <omp.h>
#endif

#ifndef DECODER_LABEL
#define DECODER_LABEL "libraw"
#endif

static uint64_t fnv1a(uint64_t h, const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    for (size_t i = 0; i < len; i++) {
        h ^= p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static double now_ms(void) {
    static LARGE_INTEGER freq;
    LARGE_INTEGER t;
    if (!freq.QuadPart) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)freq.QuadPart;
}

static double cpu_ms(void) {
    FILETIME c, e, k, u;
    GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u);
    uint64_t kk = ((uint64_t)k.dwHighDateTime << 32) | k.dwLowDateTime;
    uint64_t uu = ((uint64_t)u.dwHighDateTime << 32) | u.dwLowDateTime;
    return (double)(kk + uu) / 10000.0;
}

static int cmp_double(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static double median(double *v, int n) {
    qsort(v, (size_t)n, sizeof(double), cmp_double);
    return (n % 2) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
}

static void *read_file(const char *path, size_t *size) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    _fseeki64(f, 0, SEEK_END);
    long long n = _ftelli64(f);
    _fseeki64(f, 0, SEEK_SET);
    if (n <= 0) { fclose(f); return NULL; }
    void *buf = malloc((size_t)n);
    if (!buf) { fclose(f); return NULL; }
    size_t got = fread(buf, 1, (size_t)n, f);
    fclose(f);
    if (got != (size_t)n) { free(buf); return NULL; }
    *size = (size_t)n;
    return buf;
}

static void cfa_string(libraw_data_t *lr, char *out, size_t n) {
    unsigned filters = lr->idata.filters;
    if (filters == 9) {
        size_t k = 0;
        k += (size_t)snprintf(out + k, n - k, "X-Trans:");
        for (int r = 0; r < 6 && k < n; r++)
            for (int c = 0; c < 6 && k < n; c++) {
                int v = lr->idata.xtrans[r][c];
                char ch = (v >= 0 && v < 4) ? lr->idata.cdesc[v] : '?';
                out[k++] = ch;
            }
        if (k < n) out[k] = 0; else out[n - 1] = 0;
        return;
    }
    if (filters == 1) { snprintf(out, n, "none/stacked"); return; }
    if (filters == 0) { snprintf(out, n, "none"); return; }
    size_t k = 0;
    for (int r = 0; r < 2; r++)
        for (int c = 0; c < 2; c++) {
            int v = libraw_COLOR(lr, r, c);
            out[k++] = (v >= 0 && v < 4) ? lr->idata.cdesc[v] : '?';
        }
    out[k] = 0;
}

int main(int argc, char **argv) {
    int runs = 5;
    const char *dump = NULL;
    int first = 1;
    while (first < argc && strncmp(argv[first], "--", 2) == 0) {
        if (!strcmp(argv[first], "--runs") && first + 1 < argc) { runs = atoi(argv[first + 1]); first += 2; }
        else if (!strcmp(argv[first], "--dump") && first + 1 < argc) { dump = argv[first + 1]; first += 2; }
        else { fprintf(stderr, "unknown option %s\n", argv[first]); return 2; }
    }
    if (first >= argc) { fprintf(stderr, "usage: %s [--runs N] [--dump out.raw] <file>...\n", argv[0]); return 2; }
    if (runs < 1) runs = 1;

    int threads = 1;
#ifdef _OPENMP
    threads = omp_get_max_threads();
#endif

    printf("decoder\tversion\tfile\tstatus\tmake\tmodel\traw_width\traw_height\twidth\theight\ttop\tleft\tpitch\tbps\tblack\tcblack\tmaximum\tcfa\tbuffers\traw_hash\traw_samples\tread_ms_median\tdecode_ms_median\tdecode_ms_min\tcpu_ms_median\tthreads\truns\n");

    int rc_all = 0;
    for (int fi = first; fi < argc; fi++) {
        const char *path = argv[fi];
        double *reads = (double *)calloc((size_t)runs, sizeof(double));
        double *decs = (double *)calloc((size_t)runs, sizeof(double));
        double *cpus = (double *)calloc((size_t)runs, sizeof(double));
        int status = 0;
        char err[256] = "";
        unsigned raw_w = 0, raw_h = 0, w = 0, h = 0, top = 0, left = 0, pitch = 0, bps = 0, black = 0, maximum = 0;
        char cblack[128] = "", cfa[64] = "", make[64] = "", model[64] = "", buffers[64] = "";
        uint64_t hash = 0, samples = 0;

        for (int r = 0; r < runs; r++) {
            size_t size = 0;
            double tr0 = now_ms();
            void *buf = read_file(path, &size);
            double tr1 = now_ms();
            if (!buf) { status = -1; snprintf(err, sizeof err, "cannot read file"); break; }
            reads[r] = tr1 - tr0;

            double c0 = cpu_ms();
            double t0 = now_ms();
            libraw_data_t *lr = libraw_init(0);
            int rc = lr ? libraw_open_buffer(lr, buf, size) : -1;
            if (rc == 0) rc = libraw_unpack(lr);
            double t1 = now_ms();
            double c1 = cpu_ms();
            if (rc != 0) {
                status = rc;
                snprintf(err, sizeof err, "%s", libraw_strerror(rc));
                if (lr) libraw_close(lr);
                free(buf);
                break;
            }
            decs[r] = t1 - t0;
            cpus[r] = c1 - c0;
            if (r == 0) {
                raw_w = lr->sizes.raw_width; raw_h = lr->sizes.raw_height;
                w = lr->sizes.width; h = lr->sizes.height;
                top = lr->sizes.top_margin; left = lr->sizes.left_margin;
                pitch = lr->sizes.raw_pitch;
                bps = lr->color.raw_bps;
                black = lr->color.black; maximum = lr->color.maximum;
                snprintf(cblack, sizeof cblack, "%u/%u/%u/%u", lr->color.cblack[0], lr->color.cblack[1], lr->color.cblack[2], lr->color.cblack[3]);
                cfa_string(lr, cfa, sizeof cfa);
                snprintf(make, sizeof make, "%s", lr->idata.make);
                snprintf(model, sizeof model, "%s", lr->idata.model);
                hash = 14695981039346656037ULL;
                size_t nb = 0;
                const void *src = NULL;
                if (lr->rawdata.raw_image) {
                    nb = (size_t)pitch * raw_h;
                    src = lr->rawdata.raw_image;
                    snprintf(buffers, sizeof buffers, "raw_image");
                } else if (lr->rawdata.color4_image) {
                    nb = (size_t)raw_w * raw_h * 4 * sizeof(ushort);
                    src = lr->rawdata.color4_image;
                    snprintf(buffers, sizeof buffers, "color4_image");
                } else if (lr->rawdata.color3_image) {
                    nb = (size_t)raw_w * raw_h * 3 * sizeof(ushort);
                    src = lr->rawdata.color3_image;
                    snprintf(buffers, sizeof buffers, "color3_image");
                } else if (lr->rawdata.float_image) {
                    nb = (size_t)raw_w * raw_h * sizeof(float);
                    src = lr->rawdata.float_image;
                    snprintf(buffers, sizeof buffers, "float_image");
                } else {
                    snprintf(buffers, sizeof buffers, "none");
                }
                if (src) hash = fnv1a(hash, src, nb);
                samples = nb / 2;
                if (dump && src) {
                    FILE *f = fopen(dump, "wb");
                    if (f) { fwrite(src, 1, nb, f); fclose(f); }
                }
            }
            libraw_close(lr);
            free(buf);
        }
        if (status != 0) {
            printf("%s\t%s\t%s\terror(%d: %s)\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t%d\t%d\n", DECODER_LABEL, libraw_version(), path, status, err, threads, runs);
            rc_all = 1;
        } else {
            double rm = median(reads, runs);
            double dm = median(decs, runs);
            double dmin = decs[0];
            double cm = median(cpus, runs);
            printf("%s\t%s\t%s\tok\t%s\t%s\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%s\t%u\t%s\t%s\t%016llx\t%llu\t%.2f\t%.2f\t%.2f\t%.2f\t%d\t%d\n",
                   DECODER_LABEL, libraw_version(), path, make, model, raw_w, raw_h, w, h, top, left, pitch, bps, black, cblack, maximum, cfa, buffers,
                   (unsigned long long)hash, (unsigned long long)samples, rm, dm, dmin, cm, threads, runs);
        }
        fflush(stdout);
        free(reads); free(decs); free(cpus);
    }
    return rc_all;
}
