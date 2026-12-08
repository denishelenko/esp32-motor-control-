#pragma once
#include <stdint.h>
namespace bk370 {
inline uint8_t mt6826sCrc(const uint8_t* bytes, unsigned size) {
  uint8_t crc=0;
  for(unsigned i=0;i<size;++i) {
    crc^=bytes[i];
    for(unsigned bit=0;bit<8;++bit)crc=uint8_t((crc<<1)^((crc&0x80)?0x07:0));
  }
  return crc;
}
struct Mt6826sFrame {
  uint16_t angle=0;
  uint8_t status=0,receivedCrc=0,expectedCrc=0;
  bool crcOk=false,formatOk=false,allZero=false;
  bool valid() const {return crcOk&&formatOk&&status==0;}
};
inline Mt6826sFrame mt6826sDecode(const uint8_t* b) {
  Mt6826sFrame f;
  f.angle=uint16_t((uint16_t(b[0])<<7)|(b[1]>>1));
  f.status=b[2]&7;f.receivedCrc=b[3];f.expectedCrc=mt6826sCrc(b,3);
  f.crcOk=f.receivedCrc==f.expectedCrc;
  f.formatOk=!(b[1]&1)&&!(b[2]&0xF8);
  f.allZero=!(b[0]|b[1]|b[2]|b[3]);
  return f;
}
}
