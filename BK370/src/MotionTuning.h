#pragma once
#include <cstdint>
#include <cmath>
namespace bk370 {
// Units: dm, cm, percent, deciseconds, tenths km/h/s.
struct MotionTuning {
  uint8_t holdDm=1, accelDm=20, finalCm=10;
  uint8_t reserved[2]{35,50}; // Keep radio layout.
  uint8_t startDs=3, accelDkmh=100, decelDkmh=40, balancePct=50, stopMm=15;
  uint8_t accelShare=30, brakeShare=20;
  bool valid() const {
    return accelShare>=10 && brakeShare>=10 && accelShare<=70 && brakeShare<=70 && accelShare+brakeShare<=90 && holdDm<=100 && accelDm>=1 && accelDm<=100 && finalCm>=5 && finalCm<=100 &&
      startDs>=1 && startDs<=30 &&
      accelDkmh>=5 && accelDkmh<=100 && decelDkmh>=5 && decelDkmh<=100 && balancePct>=5 && balancePct<=50 && stopMm>=11 && stopMm<=100 && stopMm<finalCm*10;
  }
};
static_assert(sizeof(MotionTuning)==12, "Compact radio settings");
}
