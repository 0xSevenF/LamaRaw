// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (c) 2026 Hazhir Ahmadzadeh. See LICENSE.
// Lazy anonymous output buffers, slice trampolines, huge pages, prefetch,
// first-touch, and non-temporal stores for LamaRaw huge-file decode.
// Windows: VirtualAlloc(MEM_RESERVE|MEM_COMMIT) so pages are demand-zero.
// Linux/macOS: mmap(MAP_PRIVATE|MAP_ANONYMOUS). Optional 2 MiB pages.

#define _DEFAULT_SOURCE
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#ifdef __APPLE__
#include <sys/types.h>
#include <sys/sysctl.h>
#endif
#include <sys/mman.h>
#include <unistd.h>
#ifndef MAP_ANONYMOUS
#ifdef MAP_ANON
#define MAP_ANONYMOUS MAP_ANON
#endif
#endif
#endif

#if defined(__clang__) || defined(__GNUC__)
#define LAMARAW_HAS_NT 1
#endif

struct lamaraw_buf {
    uint16_t *data;
    size_t len;
    size_t bytes;
    uint32_t huge;
    uint32_t pad;
};

typedef void (*lamaraw_view_cb)(const uint16_t *p, size_t n, uint64_t ctx);
typedef void (*lamaraw_view_mut_cb)(uint16_t *p, size_t n, uint64_t ctx);
typedef void (*lamaraw_band_cb)(const uint8_t *in, size_t in_len, uint16_t *out, size_t out_len, uint64_t ctx, uint64_t ty);

static size_t lamaraw_round_up(size_t n, size_t a) {
    if (a == 0) return n;
    return (n + a - 1) & ~(a - 1);
}

#ifdef _WIN32
static int lamaraw_enable_lock_memory(void) {
    HANDLE token = NULL;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token)) {
        return 0;
    }
    TOKEN_PRIVILEGES tp;
    tp.PrivilegeCount = 1;
    tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    if (!LookupPrivilegeValueA(NULL, "SeLockMemoryPrivilege", &tp.Privileges[0].Luid)) {
        CloseHandle(token);
        return 0;
    }
    BOOL ok = AdjustTokenPrivileges(token, FALSE, &tp, 0, NULL, NULL);
    DWORD err = GetLastError();
    CloseHandle(token);
    return ok && err == ERROR_SUCCESS;
}
#endif

struct lamaraw_buf lamaraw_lazy_u16(uint64_t n, uint32_t huge) {
    struct lamaraw_buf b;
    b.data = NULL;
    b.len = 0;
    b.bytes = 0;
    b.huge = 0;
    b.pad = 0;
    if (n == 0) {
        return b;
    }
    if (n > (UINT64_MAX / 2)) {
        return b;
    }
    size_t bytes = (size_t)n * 2u;

#ifdef _WIN32
    void *p = NULL;
    if (huge) {
        SIZE_T large = GetLargePageMinimum();
        if (large >= 2u * 1024u * 1024u && lamaraw_enable_lock_memory()) {
            size_t rounded = lamaraw_round_up(bytes, (size_t)large);
            p = VirtualAlloc(NULL, rounded, MEM_RESERVE | MEM_COMMIT | MEM_LARGE_PAGES, PAGE_READWRITE);
            if (p) {
                b.data = (uint16_t *)p;
                b.len = (size_t)n;
                b.bytes = rounded;
                b.huge = 1;
                return b;
            }
        }
    }
    p = VirtualAlloc(NULL, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!p) {
        return b;
    }
    b.data = (uint16_t *)p;
    b.len = (size_t)n;
    b.bytes = bytes;
    return b;
#else
    int flags = MAP_PRIVATE | MAP_ANONYMOUS;
    size_t map_bytes = bytes;
#ifdef MAP_HUGETLB
    if (huge) {
        size_t rounded = lamaraw_round_up(bytes, 2u * 1024u * 1024u);
        void *hp = mmap(NULL, rounded, PROT_READ | PROT_WRITE, flags | MAP_HUGETLB, -1, 0);
        if (hp != MAP_FAILED) {
            b.data = (uint16_t *)hp;
            b.len = (size_t)n;
            b.bytes = rounded;
            b.huge = 1;
            return b;
        }
    }
#endif
    void *p = mmap(NULL, map_bytes, PROT_READ | PROT_WRITE, flags, -1, 0);
    if (p == MAP_FAILED) {
        return b;
    }
#ifdef MADV_HUGEPAGE
    if (huge) {
        (void)madvise(p, map_bytes, MADV_HUGEPAGE);
        b.huge = 2; /* THP requested; kernel may still use 4 KiB pages */
    }
#endif
    b.data = (uint16_t *)p;
    b.len = (size_t)n;
    b.bytes = map_bytes;
    return b;
#endif
}

void lamaraw_lazy_free(const struct lamaraw_buf *b) {
    if (!b || !b->data || b->bytes == 0) {
        return;
    }
#ifdef _WIN32
    VirtualFree(b->data, 0, MEM_RELEASE);
#else
    munmap(b->data, b->bytes);
#endif
}

void lamaraw_with_u16(const struct lamaraw_buf *b, lamaraw_view_cb cb, uint64_t ctx) {
    if (!cb) {
        return;
    }
    if (!b || !b->data || b->len == 0) {
        cb(NULL, 0, ctx);
        return;
    }
    cb(b->data, b->len, ctx);
}

void lamaraw_with_u16_mut(const struct lamaraw_buf *b, lamaraw_view_mut_cb cb, uint64_t ctx) {
    if (!cb) {
        return;
    }
    if (!b || !b->data || b->len == 0) {
        cb(NULL, 0, ctx);
        return;
    }
    cb(b->data, b->len, ctx);
}

void lamaraw_with_band_in(
    const uint8_t *in,
    size_t in_len,
    const struct lamaraw_buf *b,
    uint64_t start,
    uint64_t len,
    lamaraw_band_cb cb,
    uint64_t ctx,
    uint64_t ty
) {
    if (!cb || !b || !b->data) {
        return;
    }
    if (start > b->len || len > b->len - start) {
        return;
    }
    cb(in, in_len, b->data + start, (size_t)len, ctx, ty);
}

// Decode an exact contiguous little-endian u16 band directly into the owner.
// The caller partitions bands before entering parallel work. No other slice
// to this range may exist; input and output belong to distinct allocations.
int32_t lamaraw_copy_le16_band(
    const uint8_t *in, size_t in_len, const struct lamaraw_buf *b,
    uint64_t start, uint64_t len
) {
    if (!in || !b || !b->data || len == 0 || len > SIZE_MAX / 2 ||
        start > b->len || len > b->len - start || in_len != (size_t)len * 2) {
        return 0;
    }
#if defined(_WIN32) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
    memcpy(b->data + (size_t)start, in, in_len);
#else
    uint16_t *dst = b->data + (size_t)start;
    for (size_t i = 0; i < (size_t)len; ++i) {
        dst[i] = (uint16_t)((uint16_t)in[2*i] | ((uint16_t)in[2*i+1] << 8));
    }
#endif
    return 1;
}

int lamaraw_u16_is_zero_page(const struct lamaraw_buf *b) {
    if (!b || !b->data || b->len == 0) {
        return 1;
    }
    return b->data[0] == 0 && b->data[b->len - 1] == 0;
}

uint64_t lamaraw_page_size(void) {
#ifdef _WIN32
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return (uint64_t)si.dwPageSize;
#else
    long p = sysconf(_SC_PAGESIZE);
    return p > 0 ? (uint64_t)p : 4096u;
#endif
}

uint64_t lamaraw_llc_bytes(void) {
#ifdef _WIN32
    DWORD len = 0;
    GetLogicalProcessorInformation(NULL, &len);
    if (len == 0) {
        return 8u * 1024u * 1024u;
    }
    SYSTEM_LOGICAL_PROCESSOR_INFORMATION *info = (SYSTEM_LOGICAL_PROCESSOR_INFORMATION *)malloc(len);
    if (!info) {
        return 8u * 1024u * 1024u;
    }
    uint64_t llc = 0;
    if (GetLogicalProcessorInformation(info, &len)) {
        DWORD n = len / sizeof(*info);
        for (DWORD i = 0; i < n; i++) {
            if (info[i].Relationship == RelationCache && info[i].Cache.Level >= 3) {
                if ((uint64_t)info[i].Cache.Size > llc) {
                    llc = (uint64_t)info[i].Cache.Size;
                }
            }
        }
        if (llc == 0) {
            for (DWORD i = 0; i < n; i++) {
                if (info[i].Relationship == RelationCache && info[i].Cache.Level == 2) {
                    llc += (uint64_t)info[i].Cache.Size;
                }
            }
        }
    }
    free(info);
    return llc ? llc : 8u * 1024u * 1024u;
#elif defined(__APPLE__)
    const char *names[3] = { "hw.l3cachesize", "hw.perflevel0.l2cachesize", "hw.l2cachesize" };
    for (int i = 0; i < 3; i++) {
        uint64_t cache = 0;
        size_t size = sizeof(cache);
        if (sysctlbyname(names[i], &cache, &size, NULL, 0) == 0) {
            if (size == sizeof(uint32_t)) {
                uint32_t small = 0;
                memcpy(&small, &cache, sizeof(small));
                cache = small;
            } else if (size != sizeof(uint64_t)) {
                cache = 0;
            }
            if (cache > 0) {
                return cache;
            }
        }
    }
    return 8u * 1024u * 1024u;
#else
    long l3 = sysconf(_SC_LEVEL3_CACHE_SIZE);
    if (l3 > 0) {
        return (uint64_t)l3;
    }
    long l2 = sysconf(_SC_LEVEL2_CACHE_SIZE);
    if (l2 > 0) {
        return (uint64_t)l2;
    }
    return 8u * 1024u * 1024u;
#endif
}

int lamaraw_first_touch(const struct lamaraw_buf *b, uint64_t start, uint64_t len) {
    if (!b || !b->data || len == 0) {
        return 0;
    }
    if (start > b->len || len > b->len - start) {
        return -1;
    }
    uint16_t *p = b->data + start;
    size_t bytes = (size_t)len * 2u;
    size_t page = (size_t)lamaraw_page_size();
    if (b->huge == 1) {
        page = 2u * 1024u * 1024u;
    }
    volatile uint16_t *vp = (volatile uint16_t *)p;
    size_t i = 0;
    while (i < bytes) {
        vp[i / 2u] = 0;
        i += page;
    }
    if (bytes > 0) {
        vp[(bytes - 1u) / 2u] = 0;
    }
    return 0;
}

int lamaraw_prefetch(const uint8_t *p, size_t n) {
    if (!p || n == 0) {
        return 0;
    }
#ifdef _WIN32
    WIN32_MEMORY_RANGE_ENTRY e;
    e.VirtualAddress = (PVOID)p;
    e.NumberOfBytes = n;
    if (PrefetchVirtualMemory(GetCurrentProcess(), 1, &e, 0)) {
        return 0;
    }
    volatile uint8_t sink = 0;
    size_t page = (size_t)lamaraw_page_size();
    for (size_t i = 0; i < n; i += page) {
        sink = (uint8_t)(sink + p[i]);
    }
    sink = (uint8_t)(sink + p[n - 1]);
    (void)sink;
    return 0;
#else
    uintptr_t addr = (uintptr_t)p;
    size_t page = (size_t)lamaraw_page_size();
    uintptr_t aligned = addr & ~(uintptr_t)(page - 1u);
    size_t lead = (size_t)(addr - aligned);
    size_t span = n + lead;
#ifdef MADV_WILLNEED
    (void)madvise((void *)aligned, span, MADV_WILLNEED);
#endif
#ifdef POSIX_MADV_WILLNEED
    (void)posix_madvise((void *)aligned, span, POSIX_MADV_WILLNEED);
#endif
    return 0;
#endif
}

int lamaraw_range_resident(const uint8_t *p, size_t n) {
    if (!p || n == 0) {
        return 1;
    }
#ifdef _WIN32
    MEMORY_BASIC_INFORMATION mbi;
    const uint8_t *cur = p;
    const uint8_t *end = p + n;
    while (cur < end) {
        if (!VirtualQuery(cur, &mbi, sizeof(mbi))) {
            return 0;
        }
        if (mbi.State != MEM_COMMIT) {
            return 0;
        }
        cur = (const uint8_t *)mbi.BaseAddress + mbi.RegionSize;
    }
    return 1;
#else
    size_t page = (size_t)lamaraw_page_size();
    uintptr_t addr = (uintptr_t)p;
    uintptr_t aligned = addr & ~(uintptr_t)(page - 1u);
    size_t lead = (size_t)(addr - aligned);
    size_t span = n + lead;
    size_t pages = (span + page - 1u) / page;
    unsigned char *vec = (unsigned char *)malloc(pages);
    if (!vec) {
        return 0;
    }
#ifdef __APPLE__
    int rc = mincore((void *)aligned, span, (char *)vec);
#else
    int rc = mincore((void *)aligned, span, vec);
#endif
    int ok = 1;
    if (rc != 0) {
        ok = 0;
    } else {
        for (size_t i = 0; i < pages; i++) {
            if ((vec[i] & 1u) == 0) {
                ok = 0;
                break;
            }
        }
    }
    free(vec);
    return ok;
#endif
}

void lamaraw_sfence(void) {
#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__)
    __asm__ __volatile__("sfence" ::: "memory");
#else
    __sync_synchronize();
#endif
}

void lamaraw_nt_copy_u16(uint16_t *dst, const uint16_t *src, size_t n) {
    if (!dst || !src || n == 0) {
        return;
    }
#ifdef LAMARAW_HAS_NT
    size_t i = 0;
    /* 4 x u16 = 8 bytes; use 64-bit nontemporal stores when aligned. */
    if ((((uintptr_t)dst) & 7u) == 0 && (((uintptr_t)src) & 7u) == 0) {
        size_t n8 = n / 4u;
        const uint64_t *s64 = (const uint64_t *)src;
        uint64_t *d64 = (uint64_t *)dst;
        for (i = 0; i < n8; i++) {
            uint64_t v;
            memcpy(&v, s64 + i, 8);
            __builtin_nontemporal_store(v, d64 + i);
        }
        i = n8 * 4u;
    }
    for (; i < n; i++) {
        __builtin_nontemporal_store(src[i], dst + i);
    }
    lamaraw_sfence();
#else
    memcpy(dst, src, n * 2u);
#endif
}

void lamaraw_copy_u16(uint16_t *dst, const uint16_t *src, size_t n, int nt) {
    if (nt) {
        lamaraw_nt_copy_u16(dst, src, n);
    } else if (dst && src && n) {
        memcpy(dst, src, n * 2u);
    }
}

/* Blood slice ABI: (ptr, len) */
void lamaraw_prefetch_slice(const uint8_t *p, size_t n) {
    (void)lamaraw_prefetch(p, n);
}

static int lamaraw_env_on(const char *name, int default_on) {
    const char *v = getenv(name);
    if (!v || !v[0]) {
        return default_on;
    }
    if (v[0] == '0' || v[0] == 'f' || v[0] == 'n' || v[0] == 'F' || v[0] == 'N') {
        return 0;
    }
    return 1;
}

int lamaraw_want_prefetch(void) { return lamaraw_env_on("LAMARAW_PREFETCH", 1); }
int lamaraw_want_prefault(void) { return lamaraw_env_on("LAMARAW_PREFAULT", 0); }
int lamaraw_want_huge(void) { return lamaraw_env_on("LAMARAW_HUGE_PAGES", 1); }

void lamaraw_hugepage_slice(uint16_t *p, size_t n) {
    if (!p || n == 0) {
        return;
    }
#ifndef _WIN32
#ifdef MADV_HUGEPAGE
    size_t bytes = n * 2u;
    size_t page = (size_t)lamaraw_page_size();
    uintptr_t addr = (uintptr_t)p;
    uintptr_t aligned = addr & ~(uintptr_t)(page - 1u);
    size_t lead = (size_t)(addr - aligned);
    (void)madvise((void *)aligned, bytes + lead, MADV_HUGEPAGE);
#endif
#else
    (void)p;
    (void)n;
#endif
}

void lamaraw_first_touch_slice(uint16_t *p, size_t n) {
    if (!p || n == 0) {
        return;
    }
    size_t page = (size_t)lamaraw_page_size();
    volatile uint16_t *vp = (volatile uint16_t *)p;
    size_t step = page / 2u;
    if (step == 0) {
        step = 1;
    }
    size_t i = 0;
    while (i < n) {
        uint16_t v = vp[i];
        vp[i] = v;
        i += step;
    }
    vp[n - 1] = vp[n - 1];
}

int lamaraw_resident_slice(const uint8_t *p, size_t n) {
    return lamaraw_range_resident(p, n);
}

void lamaraw_nt_copy_slice(uint16_t *dst, size_t dst_n, const uint16_t *src, size_t src_n) {
    size_t n = dst_n < src_n ? dst_n : src_n;
    lamaraw_nt_copy_u16(dst, src, n);
}

void lamaraw_copy_slice(uint16_t *dst, size_t dst_n, const uint16_t *src, size_t src_n, int nt) {
    size_t n = dst_n < src_n ? dst_n : src_n;
    lamaraw_copy_u16(dst, src, n, nt);
}

void lamaraw_blit_tile(
    const struct lamaraw_buf *b,
    uint64_t dst_base,
    uint64_t dst_stride,
    uint64_t copy_samples,
    uint64_t copy_h,
    const uint16_t *src,
    size_t src_n,
    uint64_t src_stride,
    int nt
) {
    if (!b || !b->data || !src || copy_samples == 0 || copy_h == 0) {
        return;
    }
    uint64_t y = 0;
    while (y < copy_h) {
        uint64_t dst_off = dst_base + y * dst_stride;
        uint64_t src_off = y * src_stride;
        if (dst_off + copy_samples > b->len || src_off + copy_samples > src_n) {
            return;
        }
        lamaraw_copy_u16(b->data + dst_off, src + src_off, (size_t)copy_samples, nt);
        y += 1;
    }
}

// Lends only one contiguous row rectangle at a time. The caller partitions
// the image into disjoint rectangles; the callback must not retain a view.
int32_t lamaraw_with_rect_rows(
    const uint8_t *in, size_t in_len, const struct lamaraw_buf *b,
    uint64_t dst_base, uint64_t dst_stride, uint64_t width, uint64_t height,
    lamaraw_band_cb cb, uint64_t ctx
) {
    if (!cb || !in || !b || !b->data || !width || !height ||
        width > dst_stride || dst_base > b->len ||
        width > b->len - dst_base ||
        height - 1 > (b->len - dst_base - width) / dst_stride) {
        return 0;
    }
    for (uint64_t y = 0; y < height; ++y) {
        cb(in, in_len, b->data + (size_t)(dst_base+y*dst_stride), (size_t)width, ctx, y);
    }
    return 1;
}

// Caller proves tile rectangles are disjoint. Validate every row span before
// any write so malformed dimensions cannot partially modify the destination.
int32_t lamaraw_blit_checked(
    const struct lamaraw_buf *b, uint64_t dst_base, uint64_t dst_stride,
    uint64_t copy_samples, uint64_t copy_h, const uint16_t *src,
    size_t src_n, uint64_t src_stride
) {
    if (!b || !b->data || !src || !copy_samples || !copy_h ||
        copy_samples > dst_stride || copy_samples > src_stride ||
        copy_samples > SIZE_MAX / 2 || dst_base > b->len ||
        copy_samples > b->len - dst_base || copy_samples > src_n ||
        copy_h - 1 > (b->len - dst_base - copy_samples) / dst_stride ||
        copy_h - 1 > (src_n - copy_samples) / src_stride) {
        return 0;
    }
    for (uint64_t y = 0; y < copy_h; ++y) {
        memcpy(b->data + (size_t)(dst_base + y * dst_stride),
            src + (size_t)(y * src_stride), (size_t)copy_samples * 2);
    }
    return 1;
}

void lamaraw_blit_slice(
    const struct lamaraw_buf *b,
    uint64_t dst_base,
    uint64_t dst_stride,
    uint64_t copy_samples,
    uint64_t copy_h,
    const uint16_t *src,
    size_t src_n,
    uint64_t src_stride,
    int nt
) {
    lamaraw_blit_tile(b, dst_base, dst_stride, copy_samples, copy_h, src, src_n, src_stride, nt);
}

/* Scoped, non-owning CRX output view. The decoder retains the caller's
 * writable slice and joins all plane workers before the borrow ends.
 * Overlap is excluded by the checked tile grid and distinct Bayer phases.
 * This type intentionally cannot be passed to the allocation/free API. */
struct lamaraw_crx_borrow {
    uint16_t *data;
    size_t len;
};
struct lamaraw_crx_plane {
    struct lamaraw_crx_borrow image;
    uint64_t base, stride, width, height;
};

struct lamaraw_crx_borrow lamaraw_crx_borrow_u16(uint16_t *p, size_t n) {
    struct lamaraw_crx_borrow b = {p, n};
    return b;
}

int32_t lamaraw_crx_scatter_row(const struct lamaraw_crx_plane *p,
                                uint64_t row, const uint16_t *src, size_t n) {
    if (!p || !p->image.data || !src || !p->width || !p->height ||
        row >= p->height || p->width != n ||
        p->stride < 2 || p->width > p->stride / 2 ||
        p->base >= p->image.len ||
        row > (p->image.len - 1 - p->base) / p->stride) {
        return 0;
    }
    size_t start = (size_t)(p->base + row * p->stride);
    if (p->width - 1 > (p->image.len - 1 - start) / 2) return 0;
    for (size_t x = 0; x < n; ++x)
        p->image.data[start + 2 * x] = src[x];
    return 1;
}

/* Native CRX encoding-3 inverse plane transform. Integer coefficients and
 * rounding are compatible with LibRaw 0.23 snapshot crxConvertPlaneLine
 * (LGPL-2.1 or later); our storage is the caller-owned interleaved plane
 * slots and each 2x2 group is transformed in place after the plane join.
 * This recovers the coded Bayer samples, not demosaiced RGB pixels. */
static int64_t crx_signed16(uint16_t v) {
    return v >= 32768u ? (int64_t)v - 65536 : (int64_t)v;
}
static int64_t crx_floor_div(int64_t v, int64_t d) {
    return v >= 0 ? v / d : -((-v + d - 1) / d);
}
static uint16_t crx_clip14(int64_t v) {
    return v < 0 ? 0u : v > 16383 ? 16383u : (uint16_t)v;
}
int32_t lamaraw_crx_reconstruct_encoding3(const struct lamaraw_crx_borrow *image,
                                          uint64_t width, uint64_t height,
                                          uint64_t bits) {
    if (!image || !image->data || bits != 14 || !width || !height ||
        (width & 1u) || (height & 1u) || width > SIZE_MAX ||
        image->len > PTRDIFF_MAX / sizeof(uint16_t) || height > image->len / width) return 0;
    const int64_t median = INT64_C(8192) * 1024;
    for (size_t y = 0; y < (size_t)height; y += 2) {
        size_t row0 = y * (size_t)width, row1 = row0 + (size_t)width;
        for (size_t x = 0; x < (size_t)width; x += 2) {
            int64_t p0 = crx_signed16(image->data[row0+x]);
            int64_t p1 = crx_signed16(image->data[row0+x+1]);
            int64_t p2 = crx_signed16(image->data[row1+x]);
            int64_t p3 = crx_signed16(image->data[row1+x+1]);
            int64_t base = median + p0 * 1024;
            int64_t g = base - 168*p1 - 585*p3;
            int64_t q = ((g < 0 ? -g : g) + 512) / 512;
            q -= q % 2;
            if (g < 0) q = -q;
            image->data[row0+x]   = crx_clip14(crx_floor_div(base+1510*p3+512,1024));
            image->data[row0+x+1] = crx_clip14(crx_floor_div(p2+q+1,2));
            image->data[row1+x]   = crx_clip14(crx_floor_div(q-p2+1,2));
            image->data[row1+x+1] = crx_clip14(crx_floor_div(base+1927*p1+512,1024));
        }
    }
    return 1;
}

/* Checked borrowing for the explicit native reduced CR2 ABI. Do not form
 * Blood read/mutable slices until null, element-size overflow, address
 * overflow, natural alignment, and disjointness have been proven. The host
 * still owns both allocations and must supply valid accessible storage. */
typedef int32_t (*lamaraw_reduced_u16_cb)(const uint8_t *, size_t, uint16_t *, size_t, uint64_t);
typedef int32_t (*lamaraw_reduced_u64_cb)(const uint8_t *, size_t, uint64_t *, size_t, uint64_t);

static int lamaraw_reduced_ranges_ok(const void *src, size_t len, const void *dst,
                                    size_t count, size_t unit, size_t alignment) {
    if (!src || !dst || !len || !count || count > SIZE_MAX / unit)
        return 0;
    uintptr_t a = (uintptr_t)src, b = (uintptr_t)dst;
    size_t out_bytes = count * unit;
    if (b % alignment || len > UINTPTR_MAX - a || out_bytes > UINTPTR_MAX - b)
        return 0;
    return !(a < b + out_bytes && b < a + len);
}

int32_t lamaraw_reduced_checked_u16(const uint8_t *src, size_t len, uint16_t *dst,
                                    size_t count, uint64_t ctx, lamaraw_reduced_u16_cb cb) {
    if (!cb || !lamaraw_reduced_ranges_ok(src, len, dst, count, sizeof(*dst), sizeof(*dst))) return -1;
    return cb(src, len, dst, count, ctx);
}

int32_t lamaraw_reduced_checked_u64(const uint8_t *src, size_t len, uint64_t *dst,
                                    size_t count, uint64_t ctx, lamaraw_reduced_u64_cb cb) {
    if (!cb || !lamaraw_reduced_ranges_ok(src, len, dst, count, sizeof(*dst), sizeof(*dst))) return -1;
    return cb(src, len, dst, count, ctx);
}
