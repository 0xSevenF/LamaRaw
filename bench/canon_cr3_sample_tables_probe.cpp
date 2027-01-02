/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Independent bounded ISO-BMFF sample-table audit for public CR3 fixtures.
 * Linux read-only mapping; no decoded pixels or stored photo payload output.
 */
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
using U=uint64_t;
struct Bytes{const uint8_t*p;U n;};
struct Box{std::array<char,4>tag;U body,end;};
struct Range{U at,len;};
struct Run{U first,count,description;};
static bool is(const Box&b,const char*t){return std::memcmp(b.tag.data(),t,4)==0;}
static bool fits(U p,U n,U e){return p<=e&&n<=e-p;}
static U be(Bytes d,U p,unsigned n){U v=0;for(unsigned i=0;i<n;++i)v=(v<<8)|d.p[p+i];return v;}
static bool boxes(Bytes d,U p,U e,std::vector<Box>&out,unsigned&budget){
 if(e>d.n)return false;
 while(p<e){if(!budget||!fits(p,8,e))return false;--budget;U n=be(d,p,4),h=8;Box b{};std::memcpy(b.tag.data(),d.p+p+4,4);
  if(n==1){if(!fits(p,16,e))return false;n=be(d,p+8,8);h=16;}else if(n==0)n=e-p;
  if(is(b,"uuid"))h+=16;
  if(n<h||!fits(p,n,e))return false;
  b.body=p+h;b.end=p+n;out.push_back(b);p+=n;
 }return true;
}
static bool one(const std::vector<Box>&v,const char*t,Box&out){unsigned found=0;for(const auto&b:v)if(is(b,t)){out=b;++found;}return found==1;}
static bool child(Bytes d,const Box&p,const char*t,Box&out,unsigned&budget){std::vector<Box> a;return boxes(d,p.body,p.end,a,budget)&&one(a,t,out);}
static bool mdat(const std::vector<Box>&top,U at,U n){unsigned found=0;for(const auto&b:top)if(is(b,"mdat")&&at>=b.body&&fits(at,n,b.end))++found;return found==1;}
static bool overlap(std::vector<Range> v){std::sort(v.begin(),v.end(),[](auto a,auto b){return a.at<b.at;});for(size_t i=1;i<v.size();++i)if(v[i].at<v[i-1].at+v[i-1].len)return true;return false;}
int main(int argc,char**argv){
 if(argc!=2)return 2;
 int fd=open(argv[1],O_RDONLY);if(fd<0)return 2;
 struct stat st{};if(fstat(fd,&st)||st.st_size<=0||uint64_t(st.st_size)>2147483648ull){close(fd);return 2;}
 U len=(U)st.st_size;const void*map=mmap(nullptr,(size_t)len,PROT_READ,MAP_PRIVATE,fd,0);close(fd);
 if(map==MAP_FAILED)return 2;
 Bytes d{(const uint8_t*)map,len};
 unsigned budget=4096;std::vector<Box> top,tracks;if(!boxes(d,0,d.n,top,budget))return 3;Box moov{};if(!one(top,"moov",moov)||!boxes(d,moov.body,moov.end,tracks,budget))return 3;
 std::vector<Range> all;unsigned track=0;
 for(const auto&t:tracks){if(!is(t,"trak"))continue;Box a,b,c;if(!child(d,t,"mdia",a,budget)||!child(d,a,"minf",b,budget)||!child(d,b,"stbl",c,budget))return 4;
  std::vector<Box> list,entries;if(!boxes(d,c.body,c.end,list,budget))return 4;Box stsd{},stsz{},stsc{},off{};
  if(!one(list,"stsd",stsd)||!one(list,"stsz",stsz)||!one(list,"stsc",stsc))return 4;
  unsigned off_count=0;for(const auto&v:list)if(is(v,"stco")||is(v,"co64")){off=v;++off_count;}if(off_count!=1)return 4;bool has32=is(off,"stco");
  if(!fits(stsd.body,8,stsd.end)||be(d,stsd.body+4,4)!=1||!boxes(d,stsd.body+8,stsd.end,entries,budget)||entries.size()!=1)return 4;
  Box entry=entries[0];U ew=0,eh=0,cw=0,ch=0,tw=0,th=0,bits=0,planes=0,levels=0;
  if(is(entry,"CRAW")){if(!fits(entry.body,82,entry.end))return 5;ew=be(d,entry.body+24,2);eh=be(d,entry.body+26,2);std::vector<Box> ext;if(!boxes(d,entry.body+82,entry.end,ext,budget))return 5;Box cmp{};if(one(ext,"CMP1",cmp)){if(!fits(cmp.body,32,cmp.end))return 5;cw=be(d,cmp.body+8,4);ch=be(d,cmp.body+12,4);tw=be(d,cmp.body+16,4);th=be(d,cmp.body+20,4);bits=d.p[cmp.body+24];planes=d.p[cmp.body+25]>>4;levels=d.p[cmp.body+26]&15;}}
  if(!fits(stsz.body,12,stsz.end)||!fits(stsc.body,8,stsc.end)||!fits(off.body,8,off.end))return 6;
  U fixed=be(d,stsz.body+4,4),samples=be(d,stsz.body+8,4),runs=be(d,stsc.body+4,4),chunks=be(d,off.body+4,4);unsigned ow=has32?4:8;
  if(!samples||samples>4096||!chunks||chunks>4096||!runs||runs>4096||(!fixed&&!fits(stsz.body+12,samples*4,stsz.end))||!fits(stsc.body+8,runs*12,stsc.end)||!fits(off.body+8,chunks*ow,off.end))return 6;
  std::vector<Run> map;U minspc=4096,maxspc=0;for(U i=0;i<runs;++i){U p=stsc.body+8+i*12;Run r{be(d,p,4),be(d,p+4,4),be(d,p+8,4)};if(!r.first||r.first>chunks||!r.count||r.count>samples||r.description!=1||(!i&&r.first!=1)||(i&&r.first<=map.back().first))return 7;map.push_back(r);minspc=std::min(minspc,r.count);maxspc=std::max(maxspc,r.count);}
  std::vector<Range> ranges;U run=0,si=0,minlen=UINT64_MAX,maxlen=0;for(U cidx=1;cidx<=chunks;++cidx){while(run+1<map.size()&&map[run+1].first<=cidx)++run;U at=be(d,off.body+8+(cidx-1)*ow,ow);for(U j=0;j<map[run].count;++j){if(si>=samples)return 8;U n=fixed?fixed:be(d,stsz.body+12+si*4,4);if(!n||!mdat(top,at,n))return 8;Range r{at,n};ranges.push_back(r);all.push_back(r);minlen=std::min(minlen,n);maxlen=std::max(maxlen,n);at+=n;++si;}}
  if(si!=samples||overlap(ranges))return 8;
  std::printf("track\t%u\t%.4s\t%llu/%llu\t%llu/%llu\t%llu/%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu/%llu\t%llu\t%llu/%llu",track++,entry.tag.data(),(unsigned long long)ew,(unsigned long long)eh,(unsigned long long)cw,(unsigned long long)ch,(unsigned long long)tw,(unsigned long long)th,(unsigned long long)bits,(unsigned long long)planes,(unsigned long long)levels,(unsigned long long)samples,(unsigned long long)chunks,(unsigned long long)runs,(unsigned long long)minspc,(unsigned long long)maxspc,(unsigned long long)fixed,(unsigned long long)minlen,(unsigned long long)maxlen);
  for(U i: std::array<U,3>{0,samples/2,samples-1}){auto r=ranges[i];std::printf("\t%llu:%llu:%llu",(unsigned long long)i,(unsigned long long)r.at,(unsigned long long)r.len);}std::puts("");
 }
 std::printf("all_track_ranges\t%zu\t%s\tfile_bytes\t%llu\n",all.size(),overlap(all)?"overlap":"nonoverlap",(unsigned long long)d.n);munmap((void*)map,(size_t)len);return 0;
}
