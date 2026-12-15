#pragma once
#include <stdint.h>
namespace bldc {
// Internal control uses 0..1023; nonzero commands use DShot 80..1000.
constexpr uint16_t bldcDshotValue(unsigned duty) {
  return duty==0?0:duty<=10?80:duty>=1023?1000:
    uint16_t(80+((duty-10)*920+506)/1013);
}
constexpr unsigned bldcDutyCeiling(unsigned percent) {
  return percent>=100?1023:percent*1023/100;
}
// Largest internal duty not exceeding a raw DShot ceiling.
constexpr unsigned bldcDutyForDshotCap(uint16_t cap) {
  unsigned duty=0;
  for(unsigned i=1;i<=1023;++i){
    if(bldcDshotValue(i)>cap)break;
    duty=i;
  }
  return duty;
}
constexpr uint32_t ManualJogLowMs=500;
constexpr unsigned ManualJogLowDuty=bldcDutyForDshotCap(100);
constexpr unsigned ManualJogHighDuty=bldcDutyForDshotCap(200);
static_assert(bldcDshotValue(ManualJogLowDuty)==100 && bldcDshotValue(ManualJogHighDuty)==200);
constexpr bool bldcDshotScaleValid() {
  for(unsigned i=1;i<=1023;++i)
    if(bldcDshotValue(i)<80||bldcDshotValue(i)>1000||
       bldcDshotValue(i)<bldcDshotValue(i-1))return false;
  return true;
}
static_assert(bldcDshotValue(0)==0 && bldcDshotValue(bldcDutyCeiling(1))==80 &&
              bldcDshotValue(bldcDutyCeiling(100))==1000 && bldcDshotScaleValid());
}
