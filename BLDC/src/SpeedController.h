#pragma once
#include <algorithm>
#include <cmath>
#include "Settings.h"
#include "MotionTuning.h"
namespace bldc {
// Hard limit stays immediate; hysteresis and slower recovery prevent repeated bursts.
class SpeedCapGuard {
 public:
  constexpr void reset(){held_=false;targetScale_=1.f;}
  constexpr float update(float raw,float filtered,float cap,float dt,float approachBand=INFINITY) {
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
    return std::clamp((cap-filtered)/std::min(cap*.25f,approachBand),0.f,1.f);
  }
  float targetScale() const {return targetScale_;}
  constexpr bool held() const {return held_;}
 private:
  bool held_=false;
  float targetScale_=1.f;
};
// Common PI feedback in m/s; feed-forward is deliberately zero.
constexpr float encoderSpeedDuty(float target,float measured,float ceiling,
                              float sampleSeconds,float applied,float updateSeconds,
                              float& integral,float riseRate,float fallRate=INFINITY) {
  if(!std::isfinite(target)||!std::isfinite(measured)||!std::isfinite(ceiling)||
     !std::isfinite(sampleSeconds)||!std::isfinite(applied)||!std::isfinite(updateSeconds)||
     !std::isfinite(integral)||!std::isfinite(riseRate)||riseRate<0||std::isnan(fallRate)||fallRate<0||
     sampleSeconds<0||updateSeconds<0||target<=0||ceiling<=0) {
    integral=0;return 0;
  }
  const float error=target-measured;
  const float base=SpeedKp*error;
  const float slew=std::clamp(applied+riseRate*updateSeconds,0.f,ceiling);
  integral=std::clamp(integral,-ceiling,ceiling);
  const float floor=std::isfinite(fallRate)?std::min(slew,std::max(0.f,applied-fallRate*updateSeconds)):0.f;
  const float next=base+integral;
  if((error>0&&next<slew)||(error<0&&next>floor))
    integral=std::clamp(integral+SpeedKi*error*sampleSeconds,-ceiling,ceiling);
  return std::clamp(base+integral,floor,slew);
}
}
