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
// Extend zones when the requested speed requires more distance; never shrink the safety envelope.
inline MotionZones adaptiveMotionZones(float length,float brake,const MotionTuning& t,
                                      float requested,float start,float finish,float stopDistance) {
  auto z=motionZones(length,brake,t);
  if (!std::isfinite(length) || length<=0) return z;
  const float a=t.accelDkmh/36.f,b=t.decelDkmh/36.f;
  const float startBudget=length*t.accelShare/100.f;
  const float brakeBudget=length*t.brakeShare/100.f;
  const float needAccel=.75f*std::max(0.f,requested*requested-start*start)/a;
  const float finalSpeed=feasibleFinish(std::min(finish,requested),z,t,stopDistance);
  const float needBrake=std::max(z.final,stopDistance)+.75f*std::max(0.f,requested*requested-finalSpeed*finalSpeed)/b;
  z.accel=std::min(std::max(0.f,startBudget-z.hold),std::max(z.accel,needAccel));
  z.brake=std::min(brakeBudget,std::max(z.brake,needBrake));
  return z;
}
// Long, slow segments need more than the previous fixed 30 s.
inline uint32_t segmentTimeoutMs(float length,float requestedMps) {
  const float seconds=10.f+2.f*std::max(0.f,length)/std::max(.10f,requestedMps);
  return uint32_t(std::clamp(seconds*1000.f,30000.f,180000.f));
}
// Manual jog: time-based startup, independent of automatic distance settings.
inline float jogStart(float cruise,uint32_t elapsedMs) {
  constexpr float startMps=3.f/3.6f, accelMps2=1.75f;
  constexpr uint32_t rampMs=200;
  cruise=std::max(0.f,cruise);
  const float initial=std::min(startMps,cruise);
  if (elapsedMs<=rampMs) return initial*float(elapsedMs)/float(rampMs);
  return std::min(cruise,initial+accelMps2*float(elapsedMs-rampMs)/1000.f);
}
// Time-limited startup; distance does not cap cruise speed.
inline float responsiveStart(float cruise,float start,float travelled,float seconds,const MotionTuning& t) {
  cruise=std::max(0.f,cruise);
  start=std::min(start,cruise);
  const float ramp=std::max(.1f,t.startDs/10.f);
  const float phase=std::clamp(seconds/ramp,0.f,1.f);
  const float initial=start*(1.f-std::exp(-2.f*phase))/(1.f-std::exp(-2.f));
  const float spatial=std::clamp((travelled-t.holdDm/10.f)/std::max(.1f,t.accelDm/10.f),0.f,1.f);
  return std::min(cruise,initial+(t.accelDkmh/36.f)*(.85f+.15f*spatial)*std::max(0.f,seconds-ramp));
}
// Twenty percent is nominal; the stopping envelope takes priority.
inline float responsiveEnd(float cruise,float finish,float remaining,float length,float baseBrake,const MotionTuning& t,float stopDistance) {
  const float b=std::min(t.decelDkmh/36.f,4.f/3.6f);
  const float budget=std::max(0.f,length*.20f);
  const float nominal=std::min(budget,std::max(baseBrake,cruise*cruise/(2.f*b)+stopDistance));
  const float final=std::min(t.finalCm/100.f,nominal*.8f);
  finish=std::min(std::min(finish,cruise),std::sqrt(2.f*b*std::max(0.f,final-stopDistance)));
  const float blend=std::clamp((remaining-final)/std::max(.001f,nominal-final),0.f,1.f);
  const float spatial=std::sqrt(finish*finish+(cruise*cruise-finish*finish)*blend);
  return std::min(spatial,std::sqrt(2.f*b*std::max(0.f,remaining-stopDistance)));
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
