/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Native CR3 color and raw mosaic reference via the public LibRaw API.
 * Build against the pinned LibRaw 0.22.3 library; no LamaRaw code linked.
 * Canon's native channel order R,G,B,G is converted to RGGB.
 */
#include <libraw/libraw.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

int main(int argc, char **argv) {
    const char *version = libraw_version();
    if (argc != 2 || std::strncmp(version, "0.22.3", 6) != 0 ||
        (version[6] != 0 && version[6] != '-')) return 2;
    LibRaw r;
    if (r.open_file(argv[1]) != 0) return 3;
    const auto &canon = r.imgdata.makernotes.canon;
    const auto &color = r.imgdata.color;
    const unsigned order[4] = {0, 1, 3, 2};
    uint32_t black[4], wb[4];
    for (unsigned i = 0; i < 4; ++i) {
        black[i] = static_cast<uint32_t>(canon.ChannelBlackLevel[order[i]]);
        double gain = color.cam_mul[order[i]];
        if (!std::isfinite(gain) || gain <= 0.0 || gain > UINT32_MAX ||
            std::floor(gain) != gain) return 4;
        wb[i] = static_cast<uint32_t>(gain);
    }
    const auto white = static_cast<uint32_t>(canon.SpecularWhiteLevel);
    if (!white || r.unpack() != 0 || !r.imgdata.rawdata.raw_image) return 5;
    const uint64_t w = r.imgdata.sizes.raw_width, h = r.imgdata.sizes.raw_height;
    if (!w || !h) return 6;
    uint64_t hash = UINT64_C(14695981039346656037);
    for (uint64_t i = 0; i < w*h; ++i) {
        uint16_t p = r.imgdata.rawdata.raw_image[i];
        hash = (hash ^ (p & 255u)) * UINT64_C(1099511628211);
        hash = (hash ^ (p >> 8)) * UINT64_C(1099511628211);
    }
    std::printf("version\twidth\theight\tcpp\tfnv\tblack\twb\twhite\n");
    std::printf("%s\t%llu\t%llu\t1\t%016llx\t%u,%u,%u,%u\t%u,%u,%u,%u\t%u\n",
        version, (unsigned long long)w, (unsigned long long)h,
        (unsigned long long)hash, black[0], black[1], black[2], black[3],
        wb[0], wb[1], wb[2], wb[3], white);
}
