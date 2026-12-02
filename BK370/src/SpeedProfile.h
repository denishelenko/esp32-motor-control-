#pragma once
#include <cmath>
#include <algorithm>
#include "MotionTuning.h"

namespace bk370 {
inline float speedEase(float fraction) {
  const float t = std::max(0.0f, std::min(1.0f, fraction));
  return t * t * (3.0f - 2.0f * t);
}
// Acceleration includes the startup distance. A separate cruise zone is reserved.
struct MotionZones { float hold, accel, brake, final; };
inline MotionZones motionZones(float length, float brake, const MotionTuning& t) {
  MotionZones z{t.holdDm/10.f,t.accelDm/10.f,brake,t.finalCm/100.f};
  if (std::isfinite(length)) {
    length=std::max(0.f,length);
    const float startLength=z.hold+z.accel;
    const float startScale=std::min(1.f,length*t.accelShare/100.f/std::max(.001f,startLength));
    const float brakeScale=std::min(1.f,length*t.brakeShare/100.f/std::max(.001f,z.brake));
    z.hold*=startScale; z.accel*=startScale;
    z.brake*=brakeScale; z.final*=brakeScale;
  }
  z.final=std::min(z.final,z.brake*.8f);
  return z;
}
// Limit the planned peak before motion. Smoothstep on squared speed has
// maximum derivative 1.5, so this cap respects the configured spatial deceleration.
inline float feasibleFinish(float finish,const MotionZones& z,const MotionTuning& t,float stopDistance) {
  return std::min(finish,std::sqrt(2.f*(t.decelDkmh/36.f)*std::max(0.f,z.final-stopDistance)));
}
inline float plannedCruise(float requested,float start,float finish,const MotionZones& z,const MotionTuning& t,float stopDistance,bool limitAccel=true) {
  const float a=t.accelDkmh/36.f, b=t.decelDkmh/36.f;
  finish=feasibleFinish(std::min(finish,requested),z,t,stopDistance);
  const float brakeCap=std::sqrt(finish*finish+(4.f/3.f)*b*std::max(0.f,z.brake-std::max(z.final,stopDistance)));
  const float accelCap=std::sqrt(start*start+(4.f/3.f)*a*std::max(0.f,z.accel));
  return std::min(requested,limitAccel?std::min(brakeCap,accelCap):brakeCap);
}
inline float tunedStart(float cruise,float start,float travelled,float seconds,const MotionZones& z,const MotionTuning& t) {
  start=std::min(start,cruise);
  const float ramp=t.startDs/10.f;
  const float spatial=std::sqrt(start*start+(cruise*cruise-start*start)*speedEase((travelled-z.hold)/std::max(.001f,z.accel)));
  const float initial=start*std::clamp(seconds/ramp,0.f,1.f);
  return std::min(spatial,initial+(t.accelDkmh/36.f)*std::max(0.f,seconds-ramp));
}
inline float tunedEnd(float cruise,float finish,float remaining,const MotionZones& z,const MotionTuning& t,float stopDistance) {
  finish=feasibleFinish(std::min(finish,cruise),z,t,stopDistance);
  const float blend=speedEase((remaining-z.final)/std::max(.001f,z.brake-z.final));
  const float spatial=std::sqrt(finish*finish+(cruise*cruise-finish*finish)*blend);
  // Final stopping envelope remains an independent safety limit.
  const float decel=t.decelDkmh/36.f;
  const float toStop=std::max(0.f,remaining-stopDistance);
  return std::min(spatial,std::sqrt(2*decel*toStop));
}
}
