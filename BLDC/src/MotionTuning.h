#pragma once
#include <cstdint>
#include <cmath>
namespace bldc {
// Units: dm, cm, percent, deciseconds, tenths km/h/s.
struct MotionTuning {
  uint8_t holdDm=0, accelDm=10, finalCm=10;
  uint8_t brakeModel=3, approachModel=70; // Packed calibration values.
  float brakeEstimate() const {return .5f+(brakeModel&15)*.1f;}
  unsigned reactionMs() const {return 160U+(brakeModel>>4)*20U;}
  float boundaryFactor() const {return .50f+(approachModel&15)*.05f;}
  float approachGain() const {return .5f+(approachModel>>4)*.1f;}
  bool calibratedModelRequired() const {return (brakeModel&15)>3||(approachModel&15)>6||(approachModel>>4)>4;}
  bool setBrakeModel(float b,unsigned ms,float factor,float gain) {
    if(!std::isfinite(b)||!std::isfinite(factor)||!std::isfinite(gain)||b<.499f||b>2.001f||
       ms<160||ms>460||(ms-160)%20||factor<.499f||factor>.951f||gain<.499f||gain>2.001f)return false;
    brakeModel=uint8_t(std::lround((b-.5f)*10))|uint8_t(((ms-160)/20)<<4);
    approachModel=uint8_t(std::lround((factor-.5f)*20))|uint8_t(std::lround((gain-.5f)*10)<<4);
    return true;
  }
  // Byte 8 is covered by the v2 CRC and radio layout.
  uint8_t startDs=3, accelDkmh=100, decelDkmh=40, reservedV2=50, stopMm=15;
  uint8_t accelShare=15, brakeShare=20;
  constexpr bool valid() const {
    return (approachModel&15)<=9 && accelShare>=10 && brakeShare>=5 && accelShare<=70 && brakeShare<=70 && accelShare+brakeShare<=90 && holdDm<=100 && accelDm>=1 && accelDm<=100 && finalCm>=5 && finalCm<=100 &&
      startDs>=1 && startDs<=30 &&
      accelDkmh>=5 && accelDkmh<=100 && decelDkmh>=5 && decelDkmh<=100 && stopMm>=11 && stopMm<=100 && stopMm<finalCm*10;
  }
};
static_assert(sizeof(MotionTuning)==12, "Compact radio settings");
}
