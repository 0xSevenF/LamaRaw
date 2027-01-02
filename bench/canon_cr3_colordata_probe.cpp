/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Observe bounded public CTMD ColorData native words and independent LibRaw
 * fields. No payload, serial number, artist, GPS or arbitrary tag export.
 */
#include <libraw/libraw.h>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string_view>
#include <vector>
using U=uint64_t;
using Bytes=std::vector<uint8_t>;
struct Box {std::array<char,4> tag;U body,end;};
static bool is(const Box&b,const char*t){return std::memcmp(b.tag.data(),t,4)==0;}
static bool fits(U p,U n,U e){return p<=e&&n<=e-p;}
static U load(const Bytes&d,U p,unsigned n,bool le){U v=0;for(unsigned i=0;i<n;++i)v=(v<<8)|d[p+(le?n-1-i:i)];return v;}
static bool boxes(const Bytes&d,U p,U e,std::vector<Box>&out,unsigned&budget){
 while(p<e){if(!budget||!fits(p,8,e))return false;--budget;U n=load(d,p,4,false),h=8;Box b{};std::memcpy(b.tag.data(),d.data()+p+4,4);
  if(n==1){if(!fits(p,16,e))return false;n=load(d,p+8,8,false);h=16;}else if(n==0)n=e-p;
  if(is(b,"uuid"))h+=16;
  if(n<h||!fits(p,n,e))return false;
  b.body=p+h;b.end=p+n;out.push_back(b);p+=n;
 }return true;
}
static bool child(const Bytes&d,const Box&p,const char*tag,Box&result,unsigned&budget){std::vector<Box> a;if(!boxes(d,p.body,p.end,a,budget))return false;unsigned count=0;for(const auto&t:a)if(is(t,tag)){result=t;++count;}return count==1;}
struct Span{U at,len;};
static bool ctmd(const Bytes&d,Span&range){
 unsigned budget=4096;std::vector<Box> top,tracks;if(!boxes(d,0,d.size(),top,budget))return false;Box moov{};unsigned nm=0;
 for(const auto&t:top)if(is(t,"moov")){moov=t;++nm;}
 if(nm!=1||!boxes(d,moov.body,moov.end,tracks,budget))return false;
 unsigned found=0;
 for(const auto&t:tracks){if(!is(t,"trak"))continue;Box a,b,c;
  if(!child(d,t,"mdia",a,budget)||!child(d,a,"minf",b,budget)||!child(d,b,"stbl",c,budget))continue;
  std::vector<Box> list,entries;if(!boxes(d,c.body,c.end,list,budget))return false;Box stsd{},stsz{},offset{};unsigned nsd=0,nsz=0,noff=0;
  for(const auto&v:list){if(is(v,"stsd")){stsd=v;++nsd;}if(is(v,"stsz")){stsz=v;++nsz;}if(is(v,"stco")||is(v,"co64")){offset=v;++noff;}}
  if(nsd!=1||!fits(stsd.body,8,stsd.end)||load(d,stsd.body+4,4,false)!=1||!boxes(d,stsd.body+8,stsd.end,entries,budget)||entries.size()!=1||!is(entries[0],"CTMD"))continue;
  if(nsz!=1||noff!=1||!fits(stsz.body,12,stsz.end)||load(d,stsz.body+8,4,false)!=1||!fits(offset.body,8,offset.end)||load(d,offset.body+4,4,false)!=1)return false;
  U len=load(d,stsz.body+4,4,false);if(!len){if(!fits(stsz.body,16,stsz.end))return false;len=load(d,stsz.body+12,4,false);}unsigned w=is(offset,"co64")?8:4;if(!fits(offset.body+8,w,offset.end))return false;U at=load(d,offset.body+8,w,false);
  if(!len||len>1048576||!fits(at,len,d.size()))return false;
  unsigned within=0;for(const auto&v:top)if(is(v,"mdat")&&at>=v.body&&fits(at,len,v.end))++within;
  if(within!=1)return false;
  range={at,len};++found;
 }return found==1;
}
static bool words(const Bytes&d,U p,U n){
 if(n<8)return false;
 bool le=d[p]=='I'&&d[p+1]=='I',be=d[p]=='M'&&d[p+1]=='M';
 if((!le&&!be)||load(d,p+2,2,le)!=42)return false;
 U ifd=load(d,p+4,4,le);if(!fits(ifd,2,n))return false;U count=load(d,p+ifd,2,le);if(count>4096||!fits(ifd+2,count*12,n))return false;
 unsigned found=0;
 for(U i=0;i<count;++i){U ent=p+ifd+2+12*i;if(load(d,ent,2,le)!=0x4001)continue;if(load(d,ent+2,2,le)!=3)return false;U ct=load(d,ent+4,4,le),at=load(d,ent+8,4,le);if(ct!=3778||!fits(at,ct*2,n))return false;U data=p+at,ver=load(d,data,2,le);if(ver!=65&&ver!=66)return false;
  auto word=[&](U k){return (unsigned)load(d,data+2*k,2,le);};auto quad=[&](U k){std::printf("%u/%u/%u/%u",word(k),word(k+1),word(k+2),word(k+3));};
  std::printf("native_words\t%llu\t%llu\t",(unsigned long long)ct,(unsigned long long)ver);quad(0x69);std::printf("\t");quad(0x290);std::printf("\t");quad(0x17f);std::printf("\t%u\t%u\n",word(0x294),word(0x295));++found;
 }return found==1;
}
static void ref(const LibRaw&r,const char*stage){auto&c=r.imgdata.makernotes.canon;auto&p=r.imgdata.color;auto&s=r.imgdata.sizes;printf("%s\t%d\t%d\t%d\t%d\t%d/%d/%d/%d\t%d\t%u/%u/%u/%u\t%.9g/%.9g/%.9g/%.9g\t%u\t%u\t%u/%u/%u/%u\t%u/%u/%u/%u\n",stage,c.ColorDataVer,c.ColorDataSubVer,c.NormalWhiteLevel,c.SpecularWhiteLevel,c.ChannelBlackLevel[0],c.ChannelBlackLevel[1],c.ChannelBlackLevel[3],c.ChannelBlackLevel[2],c.AverageBlackLevel,p.linear_max[0],p.linear_max[1],p.linear_max[3],p.linear_max[2],p.cam_mul[0],p.cam_mul[1],p.cam_mul[3],p.cam_mul[2],p.maximum,p.black,p.cblack[0],p.cblack[1],p.cblack[3],p.cblack[2],s.left_margin,s.top_margin,s.width,s.height);}
int main(int argc,char**argv){
 if(argc==2&&std::strcmp(argv[1],"--version")==0){puts(LibRaw::version());return 0;}if(argc!=2)return 2;
 std::ifstream f(argv[1],std::ios::binary|std::ios::ate);auto end=f.tellg();if(end<=0||end>536870912)return 2;Bytes d((size_t)end);f.seekg(0);if(!f.read((char*)d.data(),end))return 2;Span s{};if(!ctmd(d,s)){fputs("unique bounded CTMD missing\n",stderr);return 3;}
 unsigned found=0;for(U p=s.at,e=s.at+s.len;p<e;){if(!fits(p,6,e))return 4;U n=load(d,p,4,true),kind=load(d,p+4,2,true);if(n<6||!fits(p,n,e))return 4;
  if((kind==7||kind==8)&&n>=12){for(U at=p+12;at<p+n;){if(!fits(at,8,p+n))return 4;U nn=load(d,at,4,true),tag=load(d,at+4,4,true);if(nn<8||!fits(at,nn,p+n))return 4;if(tag==0x927c&&words(d,at+8,nn-8))++found;at+=nn;}}p+=n;}
 if(found!=1){fprintf(stderr,"expected one native ColorData observation, got %u\n",found);return 5;}
 LibRaw r;int e=r.open_file(argv[1]);if(e){fprintf(stderr,"open failed:%d\n",e);return 6;}ref(r,"ref_open");e=r.unpack();if(e){fprintf(stderr,"unpack failed:%d\n",e);return 7;}ref(r,"ref_unpack");return 0;
}
