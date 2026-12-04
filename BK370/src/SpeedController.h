#pragma once
#include <algorithm>
#include <cmath>
#include "Settings.h"
#include "MotionTuning.h"
namespace bk370 {
// Trim is a bounded speed correction, not a PWM multiplier.
inline float balancedTargetMps(float target,float trim,float fraction=.25f) {
  const float offset=std::min(std::max(0.f,target)*fraction,std::clamp(trim,0.f,.5f));
  return std::max(0.f,target-offset);
}
// Each wheel retains its own PI correction while the common target rises.
inline float wheelDuty(float target,float measured,float metresPerTurn,float feedForward,float ceiling,
                       float trim,float sampleSeconds,float applied,float updateSeconds,
                       float& integral,float fraction=.25f,float fallRate=INFINITY) {
  if (target<=0 || ceiling<=0) { integral=0; return 0; }
  const float effective=balancedTargetMps(target,trim,fraction);
  const float error=(effective-measured)/std::max(.001f,metresPerTurn);
  const float base=std::clamp(feedForward*effective/target,0.f,ceiling)+SpeedKp*error;
  integral=std::clamp(integral,-ceiling,ceiling);
  const float slew=std::clamp(applied+DriverDutyRisePerSecond*updateSeconds,0.f,ceiling);
  const float next=base+integral;
  // Conditional integration against the output limits.
  if ((error>0 && next<std::min(ceiling,slew)) || (error<0 && next>0))
    integral=std::clamp(integral+SpeedKi*error*sampleSeconds,-ceiling,ceiling);
  const float duty=std::clamp(base+integral,0.f,slew);
  const float floor=std::min(slew,std::max(0.f,applied-fallRate*updateSeconds));
  return std::max(duty,floor);
}
}
