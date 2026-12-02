#pragma once
#include <algorithm>
#include <cmath>
#include "Settings.h"
#include "MotionTuning.h"
namespace bk370 {
// Per-wheel PI with conditional integration and bounded feed-forward.
inline float wheelDuty(float target,float measured,float metresPerTurn,float feedForward,float ceiling,
                       float trim,float sampleSeconds,bool startAssist,float applied,float updateSeconds,
                       const MotionTuning& tune,float& integral) {
  if (target<=0 || ceiling<=0) { integral=0; return 0; }
  const float error=(target-measured)/std::max(.001f,metresPerTurn);
  const float base=feedForward+SpeedKp*error;
  const float iLimit=ceiling;
  integral=std::clamp(integral,-ceiling,iLimit);
  const float next=base+integral;
  // Small trims must not prevent both wheels from reaching a common target.
  const float gain=error>0 ? std::max(0.f,1.f-trim/.2f) : 1.f;
  if ((error>0 && next<ceiling && gain>0) || (error<0 && next>0))
    integral=std::clamp(integral+SpeedKi*error*sampleSeconds*gain,-ceiling,iLimit);
  // Legacy tuning fields remain on the wire but do not drive PWM.
  (void)startAssist; (void)tune;
  const float requested=std::clamp(base+integral,0.f,ceiling)*(1.f-trim);
  const float slew=applied+DriverDutyRisePerSecond*updateSeconds;
  return std::min(requested,slew);
}
}
