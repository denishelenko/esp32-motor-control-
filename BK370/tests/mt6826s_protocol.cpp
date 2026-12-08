#include "../src/Mt6826sProtocol.h"
#include "../src/Mt6826sTracker.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace bk370;
 const uint8_t check[]={'1','2','3','4','5','6','7','8','9'};
 assert(mt6826sCrc(check,9)==0xF4);
 for(unsigned angle=0;angle<32768;++angle){
  for(unsigned status=0;status<8;++status){
   uint8_t b[]={uint8_t(angle>>7),uint8_t(angle<<1),uint8_t(status),0};
   b[3]=mt6826sCrc(b,3);
   auto f=mt6826sDecode(b);
   assert(f.angle==angle&&f.status==status&&f.crcOk&&f.formatOk&&f.valid()==(status==0));
   b[0]^=1;assert(!mt6826sDecode(b).crcOk);
  }
 }
 uint8_t bad[]={0,1,0,0};bad[3]=mt6826sCrc(bad,3);assert(!mt6826sDecode(bad).formatOk);
 Mt6826sTracker t;t.observe(32760,1,true);t.observe(8,6,true);assert(t.ticks==16);
 t.observe(32760,11,true);assert(t.ticks==0);
 for(unsigned i=1;i<=32;++i)t.observe(uint16_t((32760+i*1024)%32768),11+i*5,true);
 assert(t.ticks==32768);t.observe(32760,200,false);assert(!t.valid&&t.gaps==1);
 std::cout<<"PASS protocol and tracker\n";
}
