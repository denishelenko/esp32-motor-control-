#pragma once
#include <stdint.h>
namespace bk370 {
// Internal control uses 0..1023; nonzero commands use DShot 80..1000.
constexpr uint16_t bldcDshotValue(unsigned duty) {
  return duty==0?0:duty<=10?80:duty>=1023?1000:
    uint16_t(80+((duty-10)*920+506)/1013);
}
constexpr unsigned bldcDutyCeiling(unsigned percent) {
  return percent>=100?1023:percent*1023/100;
}
constexpr bool bldcDshotScaleValid() {
  for(unsigned i=1;i<=1023;++i)
    if(bldcDshotValue(i)<80||bldcDshotValue(i)>1000||
       bldcDshotValue(i)<bldcDshotValue(i-1))return false;
  return true;
}
static_assert(bldcDshotValue(0)==0 && bldcDshotValue(bldcDutyCeiling(1))==80 &&
              bldcDshotValue(bldcDutyCeiling(100))==1000 && bldcDshotScaleValid());
}
