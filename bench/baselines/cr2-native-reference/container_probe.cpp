// Read-only TIFF/CR2 structure report. No camera identity or EXIF content.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <set>
#include <fstream>
#include <stdexcept>
#include <limits>
using namespace std;
vector<uint8_t>b; bool le;
uint16_t u16(size_t x){if(x>b.size()||b.size()-x<2)throw runtime_error("u16 bounds");return le?uint16_t(b[x]|b[x+1]<<8):uint16_t(b[x]<<8|b[x+1]);}
uint32_t u32(size_t x){if(x>b.size()||b.size()-x<4)throw runtime_error("u32 bounds");return le?uint32_t(b[x])|uint32_t(b[x+1])<<8|uint32_t(b[x+2])<<16|uint32_t(b[x+3])<<24:uint32_t(b[x])<<24|uint32_t(b[x+1])<<16|uint32_t(b[x+2])<<8|b[x+3];}
uint16_t be16(size_t x){if(x>b.size()||b.size()-x<2)throw runtime_error("JPEG bounds");return uint16_t(b[x]<<8|b[x+1]);}
vector<uint32_t> val(size_t e){unsigned t=u16(e+2),n=u32(e+4);unsigned k=t==3?2:t==4||t==13?4:t==1?1:0;if(!k||n>64)throw runtime_error("unsupported selected field type/count");size_t a=(uint64_t)n*k<=4?e+8:u32(e+8);if(a>b.size()||uint64_t(n)*k>b.size()-a)throw runtime_error("field bounds");vector<uint32_t>out;for(unsigned i=0;i<n;i++)out.push_back(k==1?b[a+i]:k==2?u16(a+i*2):u32(a+i*4));return out;}
void jpeg(size_t off,size_t len){if(off>b.size()||len>b.size()-off||len<2)throw runtime_error("invalid strip bounds");size_t end=off+len,p=off;if(be16(p)!=0xffd8){printf("    not JPEG SOI\n");return;}p+=2;for(unsigned i=0;i<256&&p+2<end;i++){if(b[p++]!=0xff)throw runtime_error("invalid marker");while(p<end&&b[p]==0xff)p++;if(p==end)throw runtime_error("marker bounds");unsigned marker=b[p++];if(marker==0xd9)return;unsigned n=be16(p);if(n<2||n>end-p)throw runtime_error("JPEG segment bounds");if(marker==0xc3){if(n<8)throw runtime_error("SOF short");unsigned c=b[p+7];if(n!=8+3*c)throw runtime_error("SOF components");printf("    SOF3 %ux%u precision=%u components=%u",be16(p+5),be16(p+3),b[p+2],c);for(unsigned j=0;j<c;j++)printf(" id=%u sampling=%u:%u",b[p+8+3*j],b[p+9+3*j]>>4,b[p+9+3*j]&15);puts("");}
else if(marker==0xda){if(n<6)throw runtime_error("SOS short");unsigned c=b[p+2];if(n!=6+2*c)throw runtime_error("SOS components");printf("    SOS comps=%u predictor=%u point-transform=%u\n",c,b[p+3+2*c],b[p+5+2*c]&15);return;}
p+=n;}}
set<uint32_t> seen;
void ifd(uint32_t a,unsigned depth){if(!a||seen.count(a))return;if(depth>16||seen.size()>128)throw runtime_error("IFD bounds");seen.insert(a);unsigned n=u16(a);if(n>512||uint64_t(a)+2+12ull*n+4>b.size())throw runtime_error("IFD entry bounds");printf("IFD offset=%u entries=%u depth=%u\n",a,n,depth);vector<uint32_t> sub,offs,lens;for(unsigned i=0;i<n;i++){size_t e=a+2+12ull*i;unsigned t=u16(e);if(t==256||t==257||t==258||t==259||t==262||t==273||t==277||t==278||t==279||t==284||t==330||t==0xc640){auto v=val(e);printf("  tag=%04x type=%u count=%zu values",t,u16(e+2),v.size());for(auto x:v)printf(" %u",x);puts("");if(t==273)offs=v;else if(t==279)lens=v;else if(t==330)sub=v;}}
if(offs.size()==lens.size())for(size_t i=0;i<offs.size();i++)jpeg(offs[i],lens[i]);
uint32_t next=u32(a+2+12ull*n);printf("  next=%u\n",next);for(auto x:sub)ifd(x,depth+1);ifd(next,depth);}
int main(int argc,char**argv){if(argc!=2)return 2;try{ifstream f(argv[1],ios::binary|ios::ate);auto n=f.tellg();if(n<16||n>500000000)return 1;b.resize((size_t)n);f.seekg(0);f.read((char*)b.data(),n);if(!f)return 1;le=b[0]=='I'&&b[1]=='I';if(!le&&!(b[0]=='M'&&b[1]=='M'))return 1;if(u16(2)!=42||b[8]!='C'||b[9]!='R'||b[10]!=2||b[11]!=0)throw runtime_error("not CR2");printf("CR2 %s first_ifd=%u header_raw_ifd=%u size=%zu\n",le?"LE":"BE",u32(4),u32(12),b.size());ifd(u32(4),0);if(!seen.count(u32(12)))ifd(u32(12),0);return 0;}catch(const exception&e){fprintf(stderr,"%s\n",e.what());return 1;}}
