// rawspeed_baseline.cpp - RawSpeed decode-only baseline for LamaRaw.
//
// For each file and each run:
//   1. read the whole file into memory                                  -> read_ms
//   2. RawParser + getDecoder + decodeRaw + decodeMetaData              -> decode_ms
// Only the raw CFA buffer is produced (no demosaic, no interpolators).
// Prints dimensions, bits per sample, black/white levels, CFA pattern and an
// FNV-1a 64-bit hash of the raw buffer. For cpp == 1 the hash covers the u16
// samples in row order, little-endian, same as the LibRaw and rawler tools.
// For cpp > 1 samples are hashed per pixel, component by component.
//
// usage: rawspeed_baseline [--runs N] [--cameras path\cameras.xml] [--dump out.raw] <file>...
//
// RawSpeed is LGPL-2.1; this tool only calls its public API and copies no RawSpeed code.

#include "RawSpeed-API.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
#include <vector>
#include <windows.h>
#ifdef HAVE_OPENMP
#include <omp.h>
#endif

using namespace rawspeed;

#ifndef RAWSPEED_VERSION_STR
#define RAWSPEED_VERSION_STR "develop"
#endif

static uint64_t fnv1a(uint64_t h, const void* data, size_t len) {
  const auto* p = static_cast<const uint8_t*>(data);
  for (size_t i = 0; i < len; i++) {
    h ^= p[i];
    h *= 1099511628211ULL;
  }
  return h;
}

static double now_ms() {
  static LARGE_INTEGER freq;
  LARGE_INTEGER t;
  if (!freq.QuadPart) QueryPerformanceFrequency(&freq);
  QueryPerformanceCounter(&t);
  return static_cast<double>(t.QuadPart) * 1000.0 / static_cast<double>(freq.QuadPart);
}

static double cpu_ms() {
  FILETIME c, e, k, u;
  GetProcessTimes(GetCurrentProcess(), &c, &e, &k, &u);
  uint64_t kk = (static_cast<uint64_t>(k.dwHighDateTime) << 32) | k.dwLowDateTime;
  uint64_t uu = (static_cast<uint64_t>(u.dwHighDateTime) << 32) | u.dwLowDateTime;
  return static_cast<double>(kk + uu) / 10000.0;
}

static double median(std::vector<double> v) {
  std::sort(v.begin(), v.end());
  size_t n = v.size();
  return (n % 2) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
}

static bool read_file(const char* path, std::vector<uint8_t>& out) {
  std::ifstream f(path, std::ios::binary | std::ios::ate);
  if (!f) return false;
  std::streamsize n = f.tellg();
  if (n <= 0) return false;
  f.seekg(0);
  out.resize(static_cast<size_t>(n));
  return static_cast<bool>(f.read(reinterpret_cast<char*>(out.data()), n));
}

int main(int argc, char** argv) {
  int runs = 5;
  std::string cameras = "cameras.xml";
  std::string dump;
  std::vector<std::string> files;
  for (int i = 1; i < argc; i++) {
    std::string a = argv[i];
    if (a == "--runs" && i + 1 < argc) runs = std::max(1, atoi(argv[++i]));
    else if (a == "--cameras" && i + 1 < argc) cameras = argv[++i];
    else if (a == "--dump" && i + 1 < argc) dump = argv[++i];
    else files.push_back(a);
  }
  if (files.empty()) {
    fprintf(stderr, "usage: %s [--runs N] [--cameras cameras.xml] [--dump out.raw] <file>...\n", argv[0]);
    return 2;
  }

  std::unique_ptr<CameraMetaData> meta;
  try {
    meta = std::make_unique<CameraMetaData>(cameras.c_str());
  } catch (std::exception& e) {
    fprintf(stderr, "cannot load cameras.xml (%s): %s\n", cameras.c_str(), e.what());
    return 2;
  }

  int threads = 1;
#ifdef HAVE_OPENMP
  threads = omp_get_max_threads();
#endif

  printf("decoder\tversion\tfile\tstatus\tmake\tmodel\traw_width\traw_height\tcpp\tbps\tblack\twhite\tcfa\traw_hash\traw_samples\tread_ms_median\tdecode_ms_median\tdecode_ms_min\tcpu_ms_median\tthreads\truns\n");

  int rc_all = 0;
  for (const auto& path : files) {
    std::vector<double> reads, decs, cpus;
    std::string err;
    std::string make, model, cfa, black, white;
    int W = 0, H = 0, cpp = 0, bpp = 0;
    uint64_t hash = 14695981039346656037ULL, samples = 0;

    for (int r = 0; r < runs; r++) {
      std::vector<uint8_t> bytes;
      double tr0 = now_ms();
      bool ok = read_file(path.c_str(), bytes);
      double tr1 = now_ms();
      if (!ok) { err = "cannot read file"; break; }
      reads.push_back(tr1 - tr0);

      double c0 = cpu_ms();
      double t0 = now_ms();
      std::optional<RawImage> raw;
      try {
        Buffer bf(bytes.data(), static_cast<Buffer::size_type>(bytes.size()));
        RawParser parser(bf);
        auto decoder = parser.getDecoder(meta.get());
        decoder->failOnUnknown = false;
        decoder->checkSupport(meta.get());
        decoder->decodeRaw();
        decoder->decodeMetaData(meta.get());
        raw = decoder->mRaw;
      } catch (std::exception& e) {
        err = e.what();
        break;
      }
      double t1 = now_ms();
      double c1 = cpu_ms();
      decs.push_back(t1 - t0);
      cpus.push_back(c1 - c0);

      if (r == 0) {
        iPoint2D dim = (*raw)->getUncroppedDim();
        W = dim.x; H = dim.y;
        cpp = static_cast<int>((*raw)->getCpp());
        bpp = static_cast<int>((*raw)->getBpp());
        cfa = (*raw)->cfa.asString(); std::replace(cfa.begin(), cfa.end(), (char)10, (char)47); std::replace(cfa.begin(), cfa.end(), (char)13, (char)47);
        if ((*raw)->blackLevelSeparate.has_value()) {
          auto bl = *(*raw)->blackLevelSeparate;
          for (int y = 0; y < bl.height(); y++)
            for (int x = 0; x < bl.width(); x++)
              black += (black.empty() ? "" : "/") + std::to_string(bl(y, x));
        } else {
          black = std::to_string((*raw)->blackLevel);
        }
        white = (*raw)->whitePoint.has_value() ? std::to_string(*(*raw)->whitePoint) : "";
        std::vector<uint8_t> out;
        if ((*raw)->getDataType() == RawImageType::UINT16) {
          auto ref = (*raw)->getU16DataAsUncroppedArray2DRef();
          for (int y = 0; y < H; y++) {
            for (int x = 0; x < W * cpp; x++) {
              uint16_t v = ref(y, x);
              uint8_t b[2] = {static_cast<uint8_t>(v & 0xff), static_cast<uint8_t>(v >> 8)};
              hash = fnv1a(hash, b, 2);
              samples++;
              if (!dump.empty()) { out.push_back(b[0]); out.push_back(b[1]); }
            }
          }
        } else {
          cfa += "(float)";
        }
        if (!dump.empty()) {
          std::ofstream o(dump, std::ios::binary);
          o.write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size()));
        }
      }
    }

    if (!err.empty()) {
      std::replace(err.begin(), err.end(), '\t', ' ');
      std::replace(err.begin(), err.end(), '\n', ' ');
      printf("rawspeed\t%s\t%s\terror(%s)\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t\t%d\t%d\n", RAWSPEED_VERSION_STR, path.c_str(), err.c_str(), threads, runs);
      rc_all = 1;
    } else {
      std::vector<double> sorted = decs;
      std::sort(sorted.begin(), sorted.end());
      printf("rawspeed\t%s\t%s\tok\t%s\t%s\t%d\t%d\t%d\t%d\t%s\t%s\t%s\t%016llx\t%llu\t%.2f\t%.2f\t%.2f\t%.2f\t%d\t%d\n",
             RAWSPEED_VERSION_STR, path.c_str(), make.c_str(), model.c_str(), W, H, cpp, bpp * 8, black.c_str(), white.c_str(), cfa.c_str(),
             static_cast<unsigned long long>(hash), static_cast<unsigned long long>(samples),
             median(reads), median(decs), sorted.front(), median(cpus), threads, runs);
    }
    fflush(stdout);
  }
  return rc_all;
}
