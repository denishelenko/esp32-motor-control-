#include "../src/As5600Config.h"
#include <cassert>
#include <iostream>
int main() {
  using namespace bk370;
  for(unsigned n=0;n<65536;++n) {
    const auto normal=as5600NormalConf(uint16_t(n));
    assert((normal&0x2003)==0);
    assert((normal&0x1FFC)==(n&0x1FFC));
    assert(as5600ConfVerified(uint16_t(n),normal));
    assert(!as5600ConfVerified(uint16_t(n),normal|1));
    assert(!as5600ConfVerified(uint16_t(n),normal|0x2000));
    assert(!as5600ConfVerified(uint16_t(n),normal^4));
  }
  std::cout<<"PASS 65536 CONF values\n";
}
