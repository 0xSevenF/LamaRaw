// SPDX-License-Identifier: LGPL-2.1-or-later
// Independent scalar NEF code/curve oracle extension, NOT runtime decoder.
// Canonical codebook numeric constants are those already documented in
// LamaRaw nef_huffman.blood, cross-checked against both pinned LibRaw
// decoders_dcraw.cpp nikon_load_raw tables (cf02d66e and 42f89c16).
// Scalar implementation: bit-at-a-time matching, signed checked predictor
// math and explicit recorded-domain policy; no shared runtime LUT/parser.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using Bytes=std::vector<uint8_t>;
using I=std::int64_t;
using U=std::uint64_t;
static constexpr unsigned counts[6][16]={
 {0,1,5,1,1,1,1,1,1,2},
 {0,1,5,1,1,1,1,1,1,2},
 {0,1,4,2,3,1,2},
 {0,1,4,3,1,1,1,1,1,2},
 {0,1,5,1,1,1,1,1,1,1,2},
 {0,1,4,2,2,3,1,2},
};
static constexpr unsigned symbols[6][16]={
 {5,4,3,6,2,7,1,0,8,9,11,10,12},
 {0x39,0x5a,0x38,0x27,0x16,5,4,3,2,1,0,11,12,12},
 {5,4,6,3,7,2,8,1,9,0,10,11,12},
 {5,6,4,7,8,3,9,2,1,0,10,11,12,13,14},
 {8,0x5c,0x4b,0x3a,0x29,7,6,5,4,3,2,1,0,13,14},
 {7,6,8,5,9,4,10,3,11,12,2,0,1,13,14},
};
[[noreturn]] static void fail(const char *s){throw std::runtime_error(s);}
static void need(bool ok,const char *s){if(!ok)fail(s);}
struct Code { unsigned length, word, value; };
using Table=std::vector<Code>;
static Table make_codes(unsigned tree){
 need(tree<6,"unknown scalar Nikon tree");
 Table table;
 unsigned next=0,index=0;
 for(unsigned n=1;n<=16;n++){
  const unsigned limit=1u<<n;
  need(next<=limit&&counts[tree][n-1]<=limit-next,"oversubscribed Nikon codebook");
  for(unsigned j=0;j<counts[tree][n-1];j++){
   need(index<16,"Nikon codebook symbols exhausted");
   const unsigned val=symbols[tree][index++],full=val&15u,shift=val>>4;
   need(full<=14&&shift<=full,"invalid Nikon shifted length");
   table.push_back({n,next++,val});
  }
  next*=2u;
 }
 need(!table.empty(),"empty Nikon table");return table;
}
struct Reader {
 const Bytes& bytes; U bit=0;
 unsigned get(unsigned n){
  need(n<=24,"scalar bit request too wide");
  need(bit<=U(bytes.size())*8&&n<=U(bytes.size())*8-bit,"scalar entropy exhausted");
  unsigned val=0;
  for(unsigned i=0;i<n;i++,bit++)val=2u*val+((bytes[size_t(bit/8)]>>(7-bit%8))&1u);
  return val;
 }
};
// Derive the signed residual mathematically. A shifted sample represents
// midpoint of its discarded low-bit bin, not zero-fill. This is equivalent
// to native signed code convention, but uses explicit powers and subtraction
// with wider signed math rather than the production table's bit extension.
static int signed_symbol(unsigned raw,unsigned full,unsigned shift){
 need(full<=14&&shift<=full,"invalid scalar residual length");
 if(!full){need(shift==0&&raw==0,"bad zero symbol");return 0;}
 const unsigned kept=full-shift;
 need(raw<(1u<<kept),"scalar residual payload overflow");
 const I magnitude=I(raw)*(I(1)<<shift)+(shift?(I(1)<<(shift-1)):0);
 const I midpoint=I(1)<<(full-1);
 const I value=magnitude>=midpoint?magnitude:magnitude-((I(1)<<full)-(shift==0?1:0));
 need(value>=-16383&&value<=16383,"scalar residual range");
 return static_cast<int>(value);
}
static int next_residual(Reader& reader,const Table& table){
 unsigned prefix=0;
 for(unsigned n=1;n<=16;n++){
  prefix=prefix*2u+reader.get(1);
  for(const auto& c:table)if(c.length==n&&c.word==prefix){
   const unsigned full=c.value&15u,shift=c.value>>4;
   return signed_symbol(reader.get(full-shift),full,shift);
  }
 }
 fail("invalid canonical Nikon entropy code");
}
struct Plan {
 unsigned bits=0, major=0, minor=0, domain=0, tree=0, split=0, count=0;
 unsigned trim_limit=0;
 bool regular=false,identity=false,has_endpoint=false;
 uint16_t endpoint=0;
 std::array<std::array<I,2>,2> vertical{};
 std::vector<uint16_t> curve;
};
static unsigned u16(const Bytes& a,size_t at,bool le){
 need(at<=a.size()&&a.size()-at>=2,"curve metadata truncated");
 return le?unsigned(a[at])+256u*a[at+1]:256u*a[at]+a[at+1];
}
static Plan plan(const Bytes& m,unsigned bits,unsigned height,bool le){
 need(bits==12||bits==14,"only 12/14-bit NEF scalar layouts");
 need(height>0&&m.size()>=12&&m.size()<=65536,"bounded Nikon metadata required");
 Plan p;p.bits=bits;p.major=m[0];p.minor=m[1];
 const bool displaced=p.major==0x44&&p.minor==0x58;
 const size_t extra=displaced?2110u:0u;
 if(displaced)need(bits==12&&!le&&m.size()==3290,"unverified displaced direct curve layout");
 p.count=u16(m,10+extra,le);
 if(displaced)need(p.count==567,"unverified displaced direct curve count");
 // Gate only explicit observed header families. 0x49/0x58 shifted metadata,
 // 0x44/0x40 nonregular/fallback tables and reduced color4 layouts are NOT
 // interpreted by this oracle. Unknown layout is an unresolved investigation.
 const bool direct=p.major==0x44&&(p.minor==0x10||displaced);
 p.identity=p.major==0x46&&(p.minor==0x00||p.minor==0x30);
 p.regular=p.major==0x44&&(p.minor==0x20||p.minor==0x40);
 need(direct||p.identity||p.regular,"unknown scalar curve version");
 // Observed nominal12 and prior nominal14 4440 use the same quarter-domain
 // convention; entropy table family still follows nominal precision.
 unsigned real_bits=p.regular&&p.minor==0x40?bits-2:bits;
 p.domain=1u<<real_bits;
 const unsigned ceiling=(1u<<bits)-1u;
 p.tree=(p.identity?2u:0u)+(bits==14?3u:0u);
 if(direct){
  need(p.count>0&&p.count<=p.domain,"direct recorded curve count");
  need(size_t(p.count)*2<=m.size()-12-extra,"direct recorded curve truncated");
  p.domain=p.count;
  for(unsigned i=0;i<p.count;i++){
   unsigned v=u16(m,12+extra+2u*i,le);
   need(v<=ceiling&&(i==0||v>=p.curve.back()),"direct curve outside range or nonmonotone");
   p.curve.push_back(uint16_t(v));
  }
 }else if(p.regular){
  need(m.size()>=564,"regular curve/split metadata truncated");
  need(p.count>=2&&p.count<=p.domain+1&&p.domain%(p.count-1)==0,
       "nonregular Nikon grid not established");
  need(12u+2u*p.count<=562u,"curve overlaps declared split row");
  p.split=u16(m,562,le);
  need(p.split<=height,"split row outside raster");
  // split==height means no row is switched; retain observed value.
  std::vector<unsigned> knots;
  for(unsigned i=0;i<p.count;i++){
   unsigned v=u16(m,12+2u*i,le);
   need(v<=ceiling+1u&&(i==0||v>=knots.back()),"curve knot outside range or nonmonotone");
   knots.push_back(v);
  }
  const unsigned step=p.domain/(p.count-1);
  for(unsigned x=0;x<p.domain;x++){
   const unsigned i=x/step,off=x%step;
   const U a=U(knots[i])*(step-off),b=U(knots[i+1])*off;
   const U v=(a+b)/step;
   need(v<=ceiling,"interpolated value outside output precision");
   p.curve.push_back(uint16_t(v));
  }
  // The final knot is explicitly recorded even if not emitted in strict
  // domain. Keep it separately for a possible diagnostic reference policy.
  p.has_endpoint=true;p.endpoint=uint16_t(knots.back());
 }else{
  // Identity 0x46 code family. Count is recorded but curve not interpolated.
  // Model eligibility remains independent of oracle candidate semantics.
  for(unsigned i=0;i<p.domain;i++)p.curve.push_back(uint16_t(i));
 }
 need(p.curve.size()==p.domain&&p.domain>0&&p.domain<=16384,"invalid scalar domain");
 for(unsigned y=0;y<2;y++)for(unsigned x=0;x<2;x++){
  p.vertical[y][x]=u16(m,2+extra+2*(y*2+x),le);
  need(p.vertical[y][x]<I(p.domain),"initial predictor outside declared domain");
 }
 p.trim_limit=p.domain;
 if(p.regular)while(p.trim_limit>2&&p.curve[p.trim_limit-2]==p.curve[p.trim_limit-1])--p.trim_limit;
 return p;
}

enum class Policy { StrictNative, ReferenceSplitHalo };
struct Stats {
 U bits=0, samples=0, below=0, above=0, after_split=0, reference_range_flags=0;
 U final_two_nonzero=0;
 I min=std::numeric_limits<I>::max(),max=std::numeric_limits<I>::min();
};
// The optional diagnostic policy is explicitly separate from strict
// deterministic native domain. Pinned LibRaw uses a trimmed curve limit
// and admits a +/-16 signed predictor halo after split. We will not fill
// unspecified curve entries; below-zero values project to recorded zero,
// 14-bit index clips at 0x3fff (reference lookup), and the only permitted
// beyond-domain index is an explicitly recorded endpoint. No extrapolation.
static uint16_t direct_value(const Plan& p,I code,unsigned row,Policy policy,Stats& st){
 const bool switched=p.split!=0&&row>=p.split;
 if(code<0)++st.below;
 if(code>=I(p.domain))++st.above;
 const I lo=switched?-16:0,hi=I(p.trim_limit)+(switched?16:0);
 if(p.regular&&(code<lo||code>=hi))++st.reference_range_flags;
 if(policy==Policy::StrictNative){
  need(code>=0&&code<I(p.domain),"predictor outside recorded native domain");
  return p.curve[size_t(code)];
 }
 need(p.regular&&p.split!=0,"halo policy only for observed regular split");
 need(code>=lo&&code<hi,"predictor outside diagnostic reference admitted range");
 I at=std::min<I>(16383,std::max<I>(0,code));
 if(at<I(p.domain))return p.curve[size_t(at)];
 if(at==I(p.domain)&&p.has_endpoint&&p.endpoint<=((1u<<p.bits)-1u))return p.endpoint;
 fail("diagnostic reference would require an unrecorded curve entry");
}
// Rawler 0.9.0 1da3b500 dither observation, separately labelled.
// Only offered for strict-domain output, never used to alter direct values.
static uint16_t dither_value(const Plan& p,unsigned index,uint32_t& state){
 const unsigned center=p.curve.at(index),lo=p.curve[index?index-1:0],
                hi=p.curve[std::min<size_t>(index+1,p.curve.size()-1)];
 const unsigned span=hi>=lo?hi-lo:0,quarter=(span+2)/4,base=center>=quarter?center-quarter:0;
 const unsigned adjusted=base+((span*(state&2047u)+1024u)/4096u);
 state=15700u*(state%65536u)+state/65536u;
 return uint16_t(std::min(adjusted,65535u));
}
template<class Sink>
static Stats decode(const Bytes& src,Plan p,unsigned w,unsigned h,Policy policy,bool want_dither,Sink emit){
 need(w>=2&&w<=65536&&h>0&&h<=65536&&U(w)*h<=200000000,"scalar raster bound");
 need(!src.empty(),"empty scalar entropy");
 need(!want_dither||(policy==Policy::StrictNative&&src.size()>=3&&(w%2)==0),
      "dither observation requires strict even-width stream and 24-bit seed");
 const auto first=make_codes(p.tree);
 const auto other=p.split&&p.split<h?make_codes(p.tree+1):Table{};
 Reader reader{src};
 uint32_t seed=want_dither?((unsigned(src[0])<<16)+(unsigned(src[1])<<8)+src[2]):0;
 Stats st;
 for(unsigned y=0;y<h;y++){
  const bool switched=p.split!=0&&y>=p.split;
  const auto& table=switched?other:first;
  std::array<I,2> left{};
  for(unsigned x=0;x<w;x++){
   const unsigned c=x%2;
   // Checked mathematical signed accumulation. A valid strict predictor
   // or bounded diagnostic halo never requires 16/32-bit wrap.
   I value=(x<2?p.vertical[y%2][c]:left[c])+next_residual(reader,table);
   need(value>=std::numeric_limits<int32_t>::min()&&value<=std::numeric_limits<int32_t>::max(),
        "scalar signed predictor overflow");
   const uint16_t direct=direct_value(p,value,y,policy,st);
   if(x<2)p.vertical[y%2][c]=value;
   left[c]=value;
   st.min=std::min(st.min,value);st.max=std::max(st.max,value);
   if(switched)++st.after_split;
   if(y+2>=h&&direct)++st.final_two_nonzero;
   const uint16_t dither=want_dither?dither_value(p,unsigned(value),seed):uint16_t(0);
   emit(value,direct,dither);++st.samples;
  }
 }
 st.bits=reader.bit;
 need(st.samples==U(w)*h,"scalar sample coverage");
 return st;
}

// Synthetic fixtures use independently known literal codewords, not an
// encoder generated from make_codes(), so the tests check codeword/shift.
struct Writer {
 Bytes data;unsigned n=0;
 void put(unsigned val,unsigned width){
  for(unsigned i=width;i>0;i--){
   if(n==0)data.push_back(0);
   data.back()|=((val>>(i-1))&1u)<<(7-n);
   n=(n+1)%8;
  }
 }
};
static void set16(Bytes& d,size_t at,unsigned v,bool le){
 need(at+2<=d.size()&&v<=65535,"synthetic metadata bounds");
 d[at+(le?0:1)]=uint8_t(v);d[at+(le?1:0)]=uint8_t(v>>8);
}
static Bytes regular_meta(unsigned minor,unsigned predictor,unsigned step,unsigned split,bool le){
 Bytes m(624,0);m[0]=0x44;m[1]=uint8_t(minor);
 for(unsigned i=0;i<4;i++)set16(m,2+2*i,predictor,le);
 set16(m,10,257,le);
 for(unsigned i=0;i<257;i++)set16(m,12+2*i,i*step,le);
 set16(m,562,split,le);return m;
}
static Bytes identity_meta(unsigned a,unsigned b,bool le){
 Bytes m(46,0);m[0]=0x46;m[1]=0x30;
 set16(m,2,a,le);set16(m,4,b,le);set16(m,6,a,le);set16(m,8,b,le);
 set16(m,10,32,le);return m;
}
static std::pair<std::vector<uint16_t>,Stats> test_values(const Bytes& src,Plan p,unsigned w,unsigned h,Policy policy=Policy::StrictNative){
 std::vector<uint16_t> out;
 auto st=decode(src,p,w,h,policy,false,[&](I,uint16_t v,uint16_t){out.push_back(v);});
 return {out,st};
}
template<class F>static void must_fail(F f){bool failed=false;try{f();}catch(const std::runtime_error&){failed=true;}need(failed,"synthetic invalid fixture unexpectedly decoded");}
static void selftest(){
 // Direct recorded type1 curve, odd tail and exact no-split zero symbols.
 Bytes dm(18,0);dm[0]=0x44;dm[1]=0x10;
 set16(dm,2,1,false);set16(dm,4,2,false);set16(dm,6,1,false);set16(dm,8,2,false);
 set16(dm,10,3,false);set16(dm,12,0,false);set16(dm,14,10,false);set16(dm,16,20,false);
 Writer dw;dw.put(0x1e,5);dw.put(0x1e,5);dw.put(0x1e,5);
 auto dp=plan(dm,12,1,false);auto direct_test=test_values(dw.data,dp,3,1);
 need(direct_test.first==std::vector<uint16_t>({10,20,10})&&direct_test.second.bits==15,"12-bit direct odd-width tail");
 uint32_t seed=0;need(dither_value(dp,1,seed)==5&&seed==0,"separate dither observation math");
 // Independent literal fixture for the physically observed D1X
 // displaced BE direct curve. The omitted 2110 bytes are not predictors.
 Bytes lm(3290,0);lm[0]=0x44;lm[1]=0x58;
 set16(lm,2,65535,false);set16(lm,10,1,false); // misleading unshifted words
 set16(lm,2112,1,false);set16(lm,2114,2,false);set16(lm,2116,1,false);set16(lm,2118,2,false);
 set16(lm,2120,567,false);
 for(unsigned i=0;i<567;i++)set16(lm,2122+2*i,5*i,false);
 auto dp_displaced=plan(lm,12,1,false);auto dtest=test_values(dw.data,dp_displaced,3,1);
 need(dp_displaced.domain==567&&dtest.first==std::vector<uint16_t>({5,10,5})&&dtest.second.bits==15,"legacy displaced direct curve");
 must_fail([&]{plan(lm,12,1,true);});
 auto lm_bad=lm;lm_bad.pop_back();must_fail([&]{plan(lm_bad,12,1,false);});
 lm_bad=lm;set16(lm_bad,2120,566,false);must_fail([&]{plan(lm_bad,12,1,false);});
 lm_bad=lm;set16(lm_bad,2112,567,false);must_fail([&]{plan(lm_bad,12,1,false);});
 lm_bad=lm;set16(lm_bad,2122+2*20,0,false);must_fail([&]{plan(lm_bad,12,1,false);});
 // Prior exact synthetic long-code 12-bit identity positive/negative.
 auto p12=plan(identity_meta(1000,2000,false),12,1,false);
 auto a=test_values({0xfb,0xff,0xf8,0x00},p12,2,1);
 need(a.first==std::vector<uint16_t>({2023,977})&&a.second.bits==32,"12-bit long-code regression");
 must_fail([&]{test_values({0xfb,0xff,0xf8},p12,2,1);});
 // Prior exact 14-bit tree5: length-8 code plus long 14-bit payload.
 auto p14=plan(identity_meta(0,16383,true),14,1,true);
 auto b=test_values({0xff,0xff,0xff,0xfc,0,0},p14,2,1);
 need(b.first==std::vector<uint16_t>({16383,0})&&b.second.bits==44,"14-bit lossless long code");
 must_fail([&]{test_values({0xff,0xff,0xff,0xfc,0},p14,2,1);});
 // 12-bit type2 regular split. Tree0 symbol0 code 11110; tree1
 // shifted 0x39 code 00, six payload bits: 32=>+260,31=>-260.
 Writer x;x.put(0x1e,5);x.put(0x1e,5);x.put(0,2);x.put(32,6);x.put(0,2);x.put(31,6);
 auto p=plan(regular_meta(0x20,1000,16,1,true),12,2,true);
 auto c=test_values(x.data,p,2,2);
 need(c.first==std::vector<uint16_t>({1000,1000,1260,740})&&c.second.bits==26&&c.second.after_split==2,"12-bit split tree/shift");
 auto short_x=x.data;short_x.pop_back();must_fail([&]{test_values(short_x,p,2,2);});
 // Tree0 symbol1 code 1110 then positive/negative payload. Switching
 // codebook on row1 must retain row0 parity predictors for row2.
 Writer cont;cont.put(0xe,4);cont.put(1,1);cont.put(0xe,4);cont.put(0,1);
 for(unsigned row=1;row<3;row++){cont.put(0,2);cont.put(32,6);cont.put(0,2);cont.put(31,6);}
 auto pc=plan(regular_meta(0x20,1000,16,1,true),12,3,true);
 auto cv=test_values(cont.data,pc,2,3);
 need(cv.first==std::vector<uint16_t>({1001,999,1260,740,1261,739})&&cv.second.bits==42,"split preserves vertical parity state");
 // Distinct near-start/near-end switches, with manually derived parity sums.
 Writer early;early.put(0x1e,5);early.put(0x1e,5);
 for(unsigned row=1;row<5;++row){early.put(0,2);early.put(32,6);early.put(0,2);early.put(31,6);}
 auto pe=plan(regular_meta(0x20,1000,16,1,true),12,5,true);
 auto ev=test_values(early.data,pe,2,5);
 need(ev.first==std::vector<uint16_t>({1000,1000,1260,740,1260,740,1520,480,1520,480})&&ev.second.after_split==8&&ev.second.bits==74,"split near start");
 Writer late;for(unsigned i=0;i<8;++i)late.put(0x1e,5);late.put(0,2);late.put(32,6);late.put(0,2);late.put(31,6);
 auto pl=plan(regular_meta(0x20,1000,16,4,false),12,5,false);
 auto lv=test_values(late.data,pl,2,5);
 need(lv.first==std::vector<uint16_t>({1000,1000,1000,1000,1000,1000,1000,1000,1260,740})&&lv.second.after_split==2&&lv.second.bits==56,"split near end");
 late.data.pop_back();must_fail([&]{test_values(late.data,pl,2,5);});
 // 14-bit ordinary regular-grid split. Tree3 symbol0 code 111110;
 // tree4 shifted 0x5c code 010, seven payload bits 64=>+2064,63=>-2064.
 Writer y;y.put(0x3e,6);y.put(0x3e,6);y.put(2,3);y.put(64,7);y.put(2,3);y.put(63,7);
 auto q=plan(regular_meta(0x20,5000,64,1,false),14,2,false);
 auto d=test_values(y.data,q,2,2);
 need(d.first==std::vector<uint16_t>({5000,5000,7064,2936})&&d.second.bits==32,"14-bit split tree/shift");
 auto short_y=y.data;short_y.pop_back();must_fail([&]{test_values(short_y,q,2,2);});
 // 0x4440 nominal14 coded12 regular grid: 4096 domain, output x*4.
 Writer z;z.put(0x3e,6);z.put(0x3e,6);
 auto q40=plan(regular_meta(0x40,4095,64,0,true),14,1,true);
 auto e=test_values(z.data,q40,2,1);
 need(q40.domain==4096&&e.first==std::vector<uint16_t>({16380,16380}),"nominal14 coded12 domain");
 // Nominal12 0x4440 encodes a 10-bit domain; the 12-bit Huffman table
 // remains in use. At step4, recorded knots 16 apart map x to 4*x.
 Writer z12;z12.put(0x1e,5);z12.put(0x1e,5);
 auto q10=plan(regular_meta(0x40,1023,16,0,true),12,1,true);
 auto e10=test_values(z12.data,q10,2,1);
 need(q10.domain==1024&&q10.tree==0&&e10.first==std::vector<uint16_t>({4092,4092}),"nominal12 coded10 domain");
 must_fail([&]{plan(regular_meta(0x40,1024,16,0,true),12,1,true);});
 Writer over10;over10.put(0xe,4);over10.put(1,1);over10.put(0x1e,5);
 must_fail([&]{test_values(over10.data,q10,2,1);});
 // Strict rejection versus explicitly diagnostic lower split halo.
 Writer t;t.put(0x1e,5);t.put(0x1e,5);t.put(0,2);t.put(31,6);t.put(0,2);t.put(32,6);
 auto h=plan(regular_meta(0x20,250,16,1,true),12,2,true);
 must_fail([&]{test_values(t.data,h,2,2);});
 auto halo=test_values(t.data,h,2,2,Policy::ReferenceSplitHalo);
 need(halo.first==std::vector<uint16_t>({250,250,0,510})&&halo.second.below==1,"labelled reference halo");
 // An admissible reference range does not authorize extrapolated curve.
 auto h_top=plan(regular_meta(0x20,3840,16,1,true),12,2,true);
 must_fail([&]{test_values(x.data,h_top,2,2,Policy::ReferenceSplitHalo);});
 // Full coded14 domain diagnostic upper index clips to last recorded word,
 // unlike an unrecorded extension of the reduced coded12 curve.
 auto top14=plan(regular_meta(0x20,14326,64,1,false),14,2,false);
 must_fail([&]{test_values(y.data,top14,2,2);});
 auto ht=test_values(y.data,top14,2,2,Policy::ReferenceSplitHalo);
 need(ht.first==std::vector<uint16_t>({14326,14326,16383,12262})&&ht.second.above==1,"labelled upper14 reference projection");
 // Bounds and malformed header controls.
 auto bad=regular_meta(0x20,1000,16,3,true);
 must_fail([&]{plan(bad,12,2,true);});
 bad=regular_meta(0x20,1000,16,0,true);set16(bad,10,256,true);
 must_fail([&]{plan(bad,12,2,true);});
 bad=regular_meta(0x20,1000,16,0,true);set16(bad,14,65535,true);
 must_fail([&]{plan(bad,12,2,true);});
 need(signed_symbol(32,9,3)==260&&signed_symbol(31,9,3)==-260&&
      signed_symbol(64,12,5)==2064&&signed_symbol(63,12,5)==-2064,"literal shifted residuals");
 std::puts("NEF scalar v2 synthetic direct 12/14-bit, split, coded12, halo and malformed checks: ok");
}
struct FileCloser{void operator()(FILE* f)const noexcept{if(f)std::fclose(f);}};
using File=std::unique_ptr<FILE,FileCloser>;
static File create_file(const std::string& name){return File(std::fopen(name.c_str(),"wbx"));}
static void emit16(FILE *f,uint16_t x){need(std::fputc(x&255,f)!=EOF&&std::fputc(x>>8,f)!=EOF,"u16 output write failure");}
static void emit32(FILE *f,int32_t x){
 const uint32_t u=static_cast<uint32_t>(x);
 for(unsigned i=0;i<4;i++)need(std::fputc((u>>(8*i))&255u,f)!=EOF,"i32 output write failure");
}
static void close_output(File& f){
 if(f)need(std::fclose(f.release())==0,"output close failure");
}
int main(int argc,char**argv){
 try{
  if(argc==2&&std::string(argv[1])=="--self-test"){selftest();return 0;}
  // input entropy_off entropy_len meta_off meta_len w h bits le|be prefix
  // strict|split-reference-halo [dither]
  if(argc!=12&&argc!=13)return 2;
  auto num=[&](int i)->U{size_t end=0;const std::string s=argv[i];need(!s.empty()&&s[0]!='-',"negative number");U n=std::stoull(s,&end);need(end==s.size(),"bad numeric argument");return n;};
  const U off=num(2),len=num(3),mo=num(4),ml=num(5),ww=num(6),hh=num(7),bits=num(8);
  need(ww>=2&&ww<=65536&&hh>0&&hh<=65536&&ww*hh<=200000000&&(bits==12||bits==14),"scalar input geometry/precision");
  const std::string endian=argv[9],prefix=argv[10],name=argv[11];
  need(endian=="le"||endian=="be","invalid metadata byte order");
  need(!prefix.empty()&&(name=="strict"||name=="split-reference-halo"),"explicit scalar stage required");
  const Policy policy=name=="strict"?Policy::StrictNative:Policy::ReferenceSplitHalo;
  const bool want_dither=argc==13&&std::string(argv[12])=="dither";
  need(argc!=13||want_dither,"unknown stage option");
  need(!want_dither||policy==Policy::StrictNative,"dither is separate strict-domain stage");
  std::ifstream in(argv[1],std::ios::binary|std::ios::ate);need(bool(in),"input open failed");
  const auto end=in.tellg();need(end>0,"empty input");const U size=static_cast<U>(end);
  need(len>0&&len<=536870912&&ml>=12&&ml<=65536&&off<=size&&len<=size-off&&mo<=size&&ml<=size-mo,"input slice bounds");
  need((off<=mo&&len<=mo-off)||(mo<=off&&ml<=off-mo),"entropy and linearization ranges overlap");
  auto read=[&](U o,U n){Bytes b(static_cast<size_t>(n));in.seekg(static_cast<std::streamoff>(o));need(bool(in.read(reinterpret_cast<char*>(b.data()),static_cast<std::streamsize>(n))),"bounded input read failure");return b;};
  const Bytes src=read(off,len),meta=read(mo,ml);
  const auto p=plan(meta,unsigned(bits),unsigned(hh),endian=="le");
  need(policy==Policy::StrictNative||(p.regular&&p.split>0&&p.split<hh),"diagnostic halo requires actual split");
  // Decode to scratch-prefix files only, never overwrite an existing file
  // intentionally; partial artifacts on failure are explicitly unusable.
  auto codes=create_file(prefix+".codes.i32le");
  auto narrow=policy==Policy::StrictNative?create_file(prefix+".codes.u16le"):File(nullptr);
  auto direct=create_file(prefix+(policy==Policy::StrictNative?".direct.u16le":".reference-halo.u16le"));
  auto dither=want_dither?create_file(prefix+".dither.u16le"):File(nullptr);
  need(bool(codes)&&bool(direct)&&(policy!=Policy::StrictNative||bool(narrow))&&(!want_dither||bool(dither)),"output open failure");
  const auto s=decode(src,p,unsigned(ww),unsigned(hh),policy,want_dither,[&](I code,uint16_t v,uint16_t di){
   emit32(codes.get(),int32_t(code));if(narrow)emit16(narrow.get(),uint16_t(code));
   emit16(direct.get(),v);if(dither)emit16(dither.get(),di);
  });
  close_output(codes);close_output(narrow);close_output(direct);close_output(dither);
  std::cout<<"stage="<<name<<" bits="<<bits<<" domain="<<p.domain<<" tree="<<p.tree<<" split="<<p.split
   <<" curve_count="<<p.count<<" trim_limit="<<p.trim_limit<<" samples="<<s.samples
   <<" entropy_bits_used="<<s.bits<<" entropy_bits_available="<<U(src.size())*8
   <<" min_code="<<s.min<<" max_code="<<s.max<<" below="<<s.below<<" above="<<s.above
   <<" reference_range_flags="<<s.reference_range_flags<<" after_split="<<s.after_split
   <<" final_two_nonzero="<<s.final_two_nonzero<<" separate_dither="<<want_dither<<"\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<"scalar oracle rejected: "<<e.what()<<"; discard partial outputs\n";return 1;}
}
