/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Shared test-only synthetic fixture, extracted from test_cr2_reduced.cpp.
 */
using Bytes=std::vector<uint8_t>;
using Shape=std::array<uint64_t,14>;
static void put16(Bytes &b,size_t p,uint16_t x){b.at(p)=uint8_t(x);b.at(p+1)=uint8_t(x>>8);}
static void put32(Bytes &b,size_t p,uint32_t x){put16(b,p,uint16_t(x));put16(b,p+2,uint16_t(x>>16));}
static void entry(Bytes &b,size_t p,uint16_t tag,uint16_t type,uint32_t count,uint32_t val){
    put16(b,p,tag);put16(b,p+2,type);put32(b,p+4,count);put32(b,p+8,val);}
static void segment(Bytes &j,uint8_t marker,const Bytes &v){
    j.push_back(255);j.push_back(marker);j.push_back(uint8_t((v.size()+2)>>8));j.push_back(uint8_t(v.size()+2));
    j.insert(j.end(),v.begin(),v.end());
}
struct BitWriter {
    Bytes &b; unsigned count=0; uint8_t byte=0;
    void bit(unsigned x){byte=uint8_t((byte<<1)|(x&1));if(++count==8){b.push_back(byte);if(byte==255)b.push_back(0);count=0;byte=0;}}
    void put(unsigned x,unsigned n){while(n)bit(x>>(--n));}
    void finish(){while(count)bit(1);}
};
static uint16_t truth(unsigned group,unsigned i){
    const uint16_t values[]={0,32767,1,32766,16384,8192,21,30000,1900,23000,16383};
    return values[(group*5+i*3)%11];
}
struct Fixture{
    Bytes file,ref;Shape shape{};
    size_t slice=0,strip=0,len_field=0,recorded_width=0,sof_width=0,sos_first_id=0,entropy=0;
};
static Fixture synth(unsigned v,bool equal_slices,bool recorded,bool bad_predictor=false){
    Fixture f;const unsigned lum=2*v,words=lum+2,gw=4,gh=2,w=gw*2,h=gh*v,sw=4,sh=4*v;
    const unsigned left=equal_slices?2:1,right=gw-left;
    Bytes j={255,216};
    Bytes dht;
    for(unsigned table=0;table<2;table++){
        dht.push_back(uint8_t(table));
        for(unsigned length=1;length<=16;length++)dht.push_back(length==5?16:0);
        for(unsigned k=0;k<16;k++)dht.push_back(uint8_t(table?15-k:k));
    }
    segment(j,196,dht);
    f.sof_width=512+j.size()+8; // SOF width low byte
    const Bytes sof={15,0,uint8_t(sh),0,uint8_t(sw),3,1,uint8_t(v==1?33:34),0,2,17,0,3,17,0};
    segment(j,195,sof);
    f.sos_first_id=512+j.size()+5;
    segment(j,218,Bytes{3,1,0,2,16,3,16,1,0,0});
    f.entropy=512+j.size();
    BitWriter bw{j};
    const unsigned scan_cols=sw/2;
    for(unsigned g=0;g<gw*gh;g++){
        for(unsigned k=0;k<words;k++){
            int pred=16384;
            // Derive predictor from independent known source-raster indices,
            // not any decoded value or mutable state from the decoder.
            if(k>0&&k<lum)pred=truth(g,k-1);
            else if(g%scan_cols)pred=truth(g-1,k==0?lum-1:k);
            else if(g>=scan_cols)pred=truth(g-scan_cols,k);
            int diff=int(truth(g,k))-pred;
            if(bad_predictor&&g==0&&k==0)diff=32767;
            unsigned magnitude=unsigned(diff<0?-diff:diff),cat=0;
            while(magnitude){cat++;magnitude>>=1;}
            bw.put(k<lum?cat:15-cat,5);
            if(cat)bw.put(unsigned(diff<0?diff+int((1u<<cat)-1):diff),cat);
        }
    }
    bw.finish();j.insert(j.end(),{255,217});
    f.strip=512;f.file.resize(f.strip+j.size(),0);
    auto &d=f.file;d[0]=73;d[1]=73;d[2]=42;d[8]=67;d[9]=82;d[10]=2;
    put32(d,4,16);put32(d,12,128);
    put16(d,16,2);entry(d,18,271,2,6,64);
    const char *model="LamaRaw Reduced Test";
    entry(d,30,272,2,uint32_t(std::strlen(model)+1),80);put32(d,42,128);
    std::memcpy(d.data()+64,"Canon",5);std::memcpy(d.data()+80,model,std::strlen(model));
    // Single IFD with explicit raw strip and Canon slice widths.
    const unsigned cnt=recorded?6:4;put16(d,128,uint16_t(cnt));size_t p=130;
    if(recorded){entry(d,p,256,3,1,w);f.recorded_width=p+8;p+=12;entry(d,p,257,3,1,h);p+=12;}
    entry(d,p,259,3,1,6);p+=12;entry(d,p,273,4,1,uint32_t(f.strip));p+=12;
    entry(d,p,279,4,1,uint32_t(j.size()));f.len_field=p+8;p+=12;
    f.slice=128+2+12*cnt+4;
    entry(d,p,50752,3,3,uint32_t(f.slice));
    put32(d,128+2+12*cnt,0);put16(d,f.slice,1);put16(d,f.slice+2,uint16_t(left*words));put16(d,f.slice+4,uint16_t(right*words));
    std::copy(j.begin(),j.end(),d.begin()+f.strip);
    f.ref.resize(size_t(gw)*gh*words*2);
    // Independently reassemble the two slices by destination coordinate.
    for(unsigned y=0;y<gh;y++)for(unsigned x=0;x<gw;x++){
        const unsigned source=x<left?y*left+x:left*gh+y*right+(x-left);
        for(unsigned k=0;k<words;k++)put16(f.ref,2*((y*gw+x)*words+k),truth(source,k));
    }
    f.shape={w,h,sw,sh,15,2,v,words,uint64_t(gw)*gh*words,recorded?w:0,recorded?h:0,0,0,v};
    return f;
}
