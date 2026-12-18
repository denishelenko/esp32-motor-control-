#pragma once
#include <cstddef>
#include "MotionTuning.h"
#include "Settings.h"

namespace bldc {
struct MotionProfile {
  uint8_t start=DefaultStartSpeedDkmh,finish=DefaultFinishSpeedDkmh,decel=DefaultDecelDm;
  MotionTuning tuning{};
  constexpr bool valid() const {
    return start>=MinProfileSpeedDkmh&&start<=MaxProfileSpeedDkmh&&
        finish>=MinProfileSpeedDkmh&&finish<=MaxProfileSpeedDkmh&&
        decel>=MinDecelDm&&decel<=MaxDecelDm&&tuning.valid()&&tuning.finalCm<decel*10;
  }
};
static_assert(sizeof(MotionProfile)==15,"Profile payload layout");

struct MotionProfileRecord {
  static constexpr uint8_t Version=2;
  uint8_t version=Version;
  MotionProfile profile;
  uint8_t crc=0;
  static constexpr uint8_t checksum(const MotionProfile& value) {
    const auto& t=value.tuning;
    const uint8_t bytes[]={value.start,value.finish,value.decel,t.holdDm,t.accelDm,t.finalCm,
        t.brakeModel,t.approachModel,t.startDs,t.accelDkmh,t.decelDkmh,t.reservedV2,t.stopMm,t.accelShare,t.brakeShare};
    static_assert(sizeof(bytes)==sizeof(value));
    uint8_t result=Version;
    for(uint8_t byte:bytes) {
      result^=byte;
      for(unsigned bit=0;bit<8;++bit)result=uint8_t((result<<1)^((result&0x80)?0x07:0));
    }
    return result;
  }
  constexpr bool valid() const { return version==Version&&profile.valid()&&crc==checksum(profile); }
};
static_assert(sizeof(MotionProfileRecord)==17,"Profile v2 layout");
}
