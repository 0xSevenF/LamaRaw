/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Separate host threads own independent RAW contexts and output buffers.
 * Defaults to CR2 fixtures; optional hashes exercise external public DNGs.
 */
#include "lamaraw.h"
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <thread>
#include <vector>
static uint64_t fnv(const uint8_t *p, size_t n) {
    uint64_t h = UINT64_C(14695981039346656037);
    for (size_t i = 0; i < n; ++i)
        h = (h ^ p[i]) * UINT64_C(1099511628211);
    return h;
}
static void check(const char *path, uint64_t truth, std::atomic<unsigned> &fails,
                  std::atomic<unsigned> &ready, std::atomic<bool> &go) {
    const int entered = blood_thread_enter();
    lamaraw_context ctx =
        entered == 0 ? lamaraw_context_create(0, 0, 0, 0, 0, LAMARAW_FLAG_SAFE_MODE) : 0;
    lamaraw_file f = ctx ? lamaraw_open_path(ctx, path) : 0;
    const uint32_t w = f ? lamaraw_file_width(f) : 0, h = f ? lamaraw_file_height(f) : 0;
    std::vector<uint8_t> out((size_t)w * h * 2);
    std::vector<uint16_t> typed((size_t)w * h);
    ++ready;
    while (!go.load(std::memory_order_acquire))
        std::this_thread::yield();
    if (!ctx || !f || !w || !h || lamaraw_check_trap())
        ++fails;
    else
        for (unsigned i = 0; i < 8; ++i) {
            if (lamaraw_decode(f, 0, 0, 0, 0, out.data(), out.size()) != LAMARAW_OK ||
                lamaraw_check_trap() != 0 || fnv(out.data(), out.size()) != truth)
                ++fails;
            if (lamaraw_decode_u16_v1(f, 0, 0, 0, 0, 0, typed.data(), typed.size()) != LAMARAW_OK ||
                lamaraw_check_trap() != 0 || fnv(reinterpret_cast<const uint8_t *>(typed.data()), typed.size() * 2) != truth)
                ++fails;
        }
    if (f)
        lamaraw_file_destroy(f);
    if (ctx)
        lamaraw_context_destroy(ctx);
    if (entered == 0)
        blood_thread_leave();
}
int main(int argc, char **argv) {
    if (argc != 3 && argc != 5)
        return 2;
    uint64_t expected_a = UINT64_C(0xd355dec8d1a26889);
    uint64_t expected_b = UINT64_C(0xfbe98881f1d526ab);
    if (argc == 5) {
        char *end_a = nullptr, *end_b = nullptr;
        expected_a = std::strtoull(argv[3], &end_a, 16);
        expected_b = std::strtoull(argv[4], &end_b, 16);
        if (end_a == argv[3] || *end_a || end_b == argv[4] || *end_b)
            return 2;
    }
    std::atomic<unsigned> fails{0}, ready{0};
    std::atomic<bool> go{false};
    std::thread a(check, argv[1], expected_a, std::ref(fails), std::ref(ready),
                  std::ref(go));
    std::thread b(check, argv[2], expected_b, std::ref(fails), std::ref(ready),
                  std::ref(go));
    while (ready.load(std::memory_order_acquire) != 2)
        std::this_thread::yield();
    go.store(true, std::memory_order_release);
    a.join();
    b.join();
    if (fails) {
        std::fprintf(stderr, "RAW concurrent checks failed: %u\n", fails.load());
        return 1;
    }
    std::puts(argc == 3 ? "CR2 distinct-context concurrent decode: 32/32 exact (16 byte, 16 typed)" : "RAW distinct-context concurrent decode: 32/32 exact (16 byte, 16 typed)");
    return 0;
}
