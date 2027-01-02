/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Shared test-only synthetic fixture, extracted from test_cr2_indexed.cpp.
 */
using Bytes=std::vector<uint8_t>;
static void put16(Bytes &d,size_t p,uint16_t x){d.at(p)=uint8_t(x);d.at(p+1)=uint8_t(x>>8);}
static void put32(Bytes &d,size_t p,uint32_t x){put16(d,p,uint16_t(x));put16(d,p+2,uint16_t(x>>16));}
static void entry(Bytes &d,size_t p,uint16_t t,uint16_t ty,uint32_t n,uint32_t v){
    put16(d,p,t);put16(d,p+2,ty);put32(d,p+4,n);put32(d,p+8,v);
}
static Bytes jpeg(bool secondary){
    Bytes j={255,216,255,195,0,20,14,0,2,0,2,4,1,17,0,2,17,0,3,17,0,4,17,0,
        255,196,0,21,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,
        255,218,0,14,4,1,0,2,0,3,0,4,0,1,0,0};
    if(secondary)j.insert(j.end(),{182,208,0});
    else j.insert(j.end(),{0,0});
    j.insert(j.end(),{255,217});
    return j;
}
static Bytes synth(){
    const Bytes a=jpeg(false),b=jpeg(true);
    const size_t p=1024,q=p+a.size();
    Bytes d(q+b.size(),0);
    d[0]=73;d[1]=73;d[2]=42;d[8]=67;d[9]=82;d[10]=2;put32(d,4,16);put32(d,12,128);
    put16(d,16,2);entry(d,18,271,2,6,64);entry(d,30,272,2,21,80);put32(d,42,128);
    std::memcpy(d.data()+64,"Canon",5);std::memcpy(d.data()+80,"Canon EOS 5D Mark IV",20);
    for(unsigned i=0;i<2;i++){
        const size_t at=i?256:128,n=i?10:9,slice=i?382:242;
        put16(d,at,uint16_t(n));
        const uint16_t tags[]={256,257,259,273,279,50648,50656,50752,50885};
        const uint16_t types[]={3,3,3,4,4,4,4,3,4};
        const uint32_t vals[]={8,2,6,uint32_t(i?q:p),uint32_t(i?b.size():a.size()),1,1,uint32_t(slice),1};
        for(unsigned k=0;k<9;k++)entry(d,at+2+12*k,tags[k],types[k],k==7?3:1,vals[k]);
        if(i)entry(d,at+2+12*9,50909,3,256,400);
        put32(d,at+2+12*n,i?0:256);
        put16(d,slice,1);put16(d,slice+2,4);put16(d,slice+4,4);
    }
    std::copy(a.begin(),a.end(),d.begin()+p);std::copy(b.begin(),b.end(),d.begin()+q);
    return d;
}
