// SPDX-License-Identifier: LGPL-2.1-or-later
// Independent narrowly scoped file-native metadata observation, no private tags printed.
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <vector>
#include <iterator>
#include <algorithm>
using U=uint64_t;
void req(bool b,const char*s){if(!b)throw std::runtime_error(s);}
struct T{std::vector<uint8_t>d; U u(U off,U n)const{req(n<=4&&off<=d.size()&&n<=d.size()-off,"range");U v=0;for(U i=0;i<n;i++)v|=U(d[off+i])<<(8*i);return v;}struct E{U type,n,slot;};using I=std::map<U,E>;I ifd(U off)const{auto n=u(off,2);req(n>0&&n<=4096&&off<=d.size()&&2+n*12+4<=d.size()-off,"IFD bounds");I m;for(U j=0;j<n;j++){auto p=off+2+j*12;req(m.emplace(u(p,2),E{u(p+2,2),u(p+4,4),p+8}).second,"duplicate");}return m;}U off(E e)const{static const U w[]={0,1,1,2,4,8,1,1,2,4,4,4,8};req(e.type>0&&e.type<13&&e.n<=d.size()/w[e.type],"type/count");auto n=e.n*w[e.type],p=n>4?u(e.slot,4):e.slot;req(p<=d.size()&&n<=d.size()-p,"field range");return p;}U word(E e,U idx)const{req(e.type==3&&idx<e.n,"short index");return u(off(e)+2*idx,2);}U scalar(const I&i,U tag)const{auto e=i.at(tag);req(e.n==1&&(e.type==3||e.type==4),"scalar");return u(off(e),e.type==3?2:4);}explicit T(const char*f){std::ifstream s(f,std::ios::binary);req(bool(s),"open");d.assign(std::istreambuf_iterator<char>(s),{});req(d.size()>=16&&u(0,2)==0x4949&&u(2,2)==42&&u(8,2)==0x5243,"CR2");}}
;
int main(int ac,char**av){try{req(ac==2,"usage");T t(av[1]);auto r=t.ifd(t.u(4,4)),ex=t.ifd(t.scalar(r,34665));auto nr=ex.at(37500);auto m=t.ifd(t.off(nr));auto si=m.at(224),cd=m.at(16385);auto raw=t.ifd(t.u(12,4));std::cout<<"SensorInfo="<<si.type<<'/'<<si.n<<" geometry="<<t.word(si,1)<<'/'<<t.word(si,2)<<" crop_ltrb=";for(U j=5;j<9;j++)std::cout<<(j==5?"":"/")<<t.word(si,j);std::cout<<" optical_ltrb=";for(U j=9;j<13;j++)std::cout<<(j==9?"":"/")<<t.word(si,j);std::cout<<" orientation="<<t.scalar(r,274)<<" raw_cfa_tag="<<t.scalar(raw,50656)<<" ColorData="<<cd.type<<'/'<<cd.n<<'/'<<t.u(t.off(cd),2);auto ver=t.u(t.off(cd),2);if(cd.type==7&&cd.n==5120&&(ver==65533||ver==65532)){auto p=t.off(cd);std::cout<<" WB=";for(U j=0;j<4;j++)std::cout<<(j?"/":"")<<t.u(p+2*(71+j),2);std::cout<<" black=";auto bo=ver==65533?264:333;for(U j=0;j<4;j++)std::cout<<(j?"/":"")<<t.u(p+2*(bo+j),2);if(ver==65532)std::cout<<" specular_word="<<t.u(p+2*1386,2);else std::cout<<" explicit_white=absent";}else std::cout<<" ColorData_layout_uninterpreted";std::cout<<"\n";return 0;}catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
