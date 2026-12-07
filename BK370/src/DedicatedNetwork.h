#pragma once
#include <stdint.h>
#include "Settings.h"

namespace bk370 {
// Set the new MAIN station MAC in a separate commissioning commit.
#ifdef BK370_DEDICATED_MAIN_MAC
constexpr uint8_t DedicatedMainMac[6] = BK370_DEDICATED_MAIN_MAC;
#else
constexpr uint8_t DedicatedMainMac[6] = {0,0,0,0,0,0};
#endif
constexpr bool sameStationMac(const uint8_t* a,const uint8_t* b) {
  for(unsigned i=0;i<6;++i)if(a[i]!=b[i])return false;
  return true;
}
constexpr bool dedicatedMacConfigured() {
  const uint8_t zero[6]{};
  return !(DedicatedMainMac[0]&1) && !sameStationMac(DedicatedMainMac,zero) &&
    !sameStationMac(DedicatedMainMac,MainMac) && !sameStationMac(DedicatedMainMac,RemoteMac);
}
constexpr bool dedicatedMotionCommand(const Command& c) {
  switch(c.op) {
    case Op::Start:case Op::Program:case Op::Target:case Op::Jog:
    case Op::Timed:case Op::WheelTest:case Op::Survey:case Op::Park:
    case Op::PairMove:case Op::PairServo:return true;
    case Op::Servo:return c.direction!=0;
    default:return false;
  }
}
constexpr bool dedicatedCommonCommand(const Command& c) {
  switch(c.op) {
    case Op::SharedSetup:case Op::PairArm:case Op::PairMove:case Op::PairServo:
    case Op::PairDisarm:case Op::PairRecover:case Op::Survey:case Op::ClearReference:
    case Op::Park:return true;
    default:return false;
  }
}
}
