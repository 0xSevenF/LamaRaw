// Pinned independent LibRaw NO_INTERPOLATE native packed comparison.
// Output is explicitly packed into the same group layout; no RGB conversion.
// Includes open_buffer + unpack + pack; record unpack-only separately.
#include <libraw/libraw.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>
#include <sys/resource.h>
static uint64_t fnv(const uint16_t*p,size_t n){uint64_t h=UINT64_C(14695981039346656037);for(size_t i=0;i<n;i++){h=(h^(p[i]&255))*UINT64_C(1099511628211);h=(h^(p[i]>>8))*UINT64_C(1099511628211);}return h;}
int main(int argc,char**argv){
 if(argc!=7)return 2;
 const uint32_t w=std::strtoul(argv[2],nullptr,10),h=std::strtoul(argv[3],nullptr,10),v=std::strtoul(argv[4],nullptr,10);
 const uint64_t expected=std::strtoull(argv[5],nullptr,16);const unsigned runs=std::strtoul(argv[6],nullptr,10);
 if(!w||!h||(v!=1&&v!=2)||runs!=7)return 2;
 std::ifstream f(argv[1],std::ios::binary|std::ios::ate);auto len=f.tellg();if(len<=0||len>500000000)return 2;
 std::vector<uint8_t>d(static_cast<size_t>(len));f.seekg(0);f.read(reinterpret_cast<char*>(d.data()),len);if(!f)return 2;
 const size_t n=(size_t(w)/2)*(h/v)*(2*v+2);std::vector<uint16_t>out(n);
 std::vector<double> total,unpack;
 for(unsigned i=0;i<=runs;i++){
    const auto start=std::chrono::steady_clock::now();
    LibRaw raw;raw.imgdata.rawparams.use_rawspeed=0;
    raw.imgdata.rawparams.specials|=LIBRAW_RAWSPECIAL_SRAW_NO_INTERPOLATE;
    if(raw.open_buffer(d.data(),d.size())||raw.imgdata.idata.raw_count!=1)return 1;
    auto &s=raw.imgdata.sizes;
    // Check full storage, do not equate reference active margins with native raster.
    if(s.raw_width!=w||s.raw_height!=h)return 1;
    // Only these two explicitly verified legacy width-normalized modes require
    // a diagnostic full-width override; not part of the sixteen expansion cases.
    if((w==3344&&h==2178&&s.width==3272)||(w==3872&&h==2574&&s.width==3866)){
       if(s.height!=h||s.left_margin||s.top_margin)return 1;
       s.width=s.iwidth=s.raw_width;
    }
    const auto mid=std::chrono::steady_clock::now();
    if(raw.unpack())return 1;
    const auto unpacked=std::chrono::steady_clock::now();
    auto &r=raw.imgdata.rawdata;
    if(!r.color4_image||r.sizes.raw_width!=w||r.sizes.raw_height!=h||r.sizes.raw_pitch!=w*8)return 1;
    size_t k=0;
    for(unsigned y=0;y<h;y+=v)for(unsigned x=0;x<w;x+=2){
        auto p=r.color4_image+size_t(y)*w+x;
        for(unsigned dy=0;dy<v;dy++){out[k++]=p[size_t(dy)*w][0];out[k++]=p[size_t(dy)*w+1][0];}
        out[k++]=uint16_t(int(int16_t(p[0][1]))+8192);out[k++]=uint16_t(int(int16_t(p[0][2]))+8192);
    }
    const auto end=std::chrono::steady_clock::now();
    if(k!=n||fnv(out.data(),n)!=expected)return 1;
    if(i){total.push_back(std::chrono::duration<double,std::milli>(end-start).count());
          unpack.push_back(std::chrono::duration<double,std::milli>(unpacked-mid).count());}
 }
 std::sort(total.begin(),total.end());std::sort(unpack.begin(),unpack.end());rusage r{};if(getrusage(RUSAGE_SELF,&r))return 1;
 std::printf("%.6f\t%.6f\t%ld\t%016llx\n",total[total.size()/2],unpack[unpack.size()/2],r.ru_maxrss,(unsigned long long)expected);
}
