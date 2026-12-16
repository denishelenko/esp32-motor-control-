#pragma once
#include <algorithm>
#include <cmath>
#include "Settings.h"
#include "MotionTuning.h"
namespace bldc {
// Trim is a bounded speed correction, not a PWM multiplier.
inline float balancedTargetMps(float target,float trim,float fraction=.25f) {
  const float offset=std::min(std::max(0.f,target)*fraction,std::clamp(trim,0.f,.5f));
  return std::max(0.f,target-offset);
}
// Hard limit stays immediate; hysteresis and slower recovery prevent repeated bursts.
class SpeedCapGuard {
 public:
  void reset(){held_=false;targetScale_=1.f;}
  float update(float raw,float filtered,float cap,float dt) {
    if(!std::isfinite(raw)||!std::isfinite(filtered)||std::isnan(cap)||cap<=0) {
      held_=true;targetScale_=.60f;return 0.f;
    }
    if(!std::isfinite(cap)){reset();return 1.f;}
    if(raw>=cap||filtered>=cap){held_=true;targetScale_=std::min(targetScale_,.60f);}
    if(held_) {
      if(raw>cap*.80f||filtered>cap*.88f)return 0.f;
      held_=false;
    }
    targetScale_=std::min(1.f,targetScale_+.10f*std::clamp(dt,0.f,.10f));
    return std::clamp((cap-filtered)/(cap*.25f),0.f,1.f);
  }
  float targetScale() const {return targetScale_;}
  bool held() const {return held_;}
 private:
  bool held_=false;
  float targetScale_=1.f;
};
// Each wheel retains its own PI correction while the common target rises.
inline float wheelDuty(float target,float measured,float metresPerTurn,float feedForward,float ceiling,
                       float trim,float sampleSeconds,float applied,float updateSeconds,
                       float& integral,float fraction=.25f,float fallRate=INFINITY,float riseRate=DriverDutyRisePerSecond) {
  if (target<=0 || ceiling<=0) { integral=0; return 0; }
  const float effective=balancedTargetMps(target,trim,fraction);
  const float error=(effective-measured)/std::max(.001f,metresPerTurn);
  const float base=std::clamp(feedForward*effective/target,0.f,ceiling)+SpeedKp*error;
  integral=std::clamp(integral,-ceiling,ceiling);
  const float slew=std::clamp(applied+riseRate*updateSeconds,0.f,ceiling);
  const float next=base+integral;
  // Conditional integration against the output limits.
  if ((error>0 && next<std::min(ceiling,slew)) || (error<0 && next>0))
    integral=std::clamp(integral+SpeedKi*error*sampleSeconds,-ceiling,ceiling);
  const float duty=std::clamp(base+integral,0.f,slew);
  const float floor=std::min(slew,std::max(0.f,applied-fallRate*updateSeconds));
  return std::max(duty,floor);
}

// Common PI feedback in m/s; feed-forward is deliberately zero.
inline float encoderSpeedDuty(float target,float measured,float ceiling,
                              float sampleSeconds,float applied,float updateSeconds,
                              float& integral,float riseRate) {
  if(!std::isfinite(target)||!std::isfinite(measured)||!std::isfinite(ceiling)||
     !std::isfinite(sampleSeconds)||!std::isfinite(applied)||!std::isfinite(updateSeconds)||
     !std::isfinite(integral)||!std::isfinite(riseRate)||riseRate<0||
     sampleSeconds<0||updateSeconds<0||target<=0||ceiling<=0) {
    integral=0;return 0;
  }
  return wheelDuty(target,measured,1.f,0.f,ceiling,0.f,sampleSeconds,applied,
                   updateSeconds,integral,.25f,INFINITY,riseRate);
}
}
