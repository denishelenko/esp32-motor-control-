#pragma once
#include <cmath>
#include <algorithm>

namespace bk370 {
constexpr float SharedMaxKmh = 15.f;
constexpr unsigned SharedMaxPreset = 15;
constexpr float SharedMinimumGapM = .30f;
constexpr float SharedWheelFaultM = .20f;
constexpr float RuntimeCentreReserveM = .30f;
constexpr float CalibrationEndReserveM = .10f;
// Initial engineering estimate; verify braking and body clearance on the real cable.
constexpr float SharedBrakeEstimateMps2 = .8f;
constexpr float SharedReactionSeconds = .25f;
constexpr unsigned SharedFreshMs = 200;
constexpr float CalibrationJogMps = .30f;
constexpr unsigned CalibrationJogTimeoutMs = 400;
// Only the selected carriage may move; unsafe closing motion remains blocked.
inline bool calibrationDirectionAllowed(int node,int direction,bool referenced,bool gapSafe) {
  if ((node!=1 && node!=2) || (direction!=-1 && direction!=1)) return false;
  return !referenced || gapSafe || (node==1 ? direction==-1 : direction==1);
}

struct RuntimeSharedGeometry {
  float length = 0, wheelbase = 0;
  bool valid() const {
    return std::isfinite(length) && std::isfinite(wheelbase) && wheelbase > 0 &&
           length <= 100.f && outer() > inner() + .10f;
  }
  float inner() const { return RuntimeCentreReserveM + wheelbase*.5f; }
  float outer() const { return length*.5f - .50f - wheelbase*.5f; }
  float low(int side) const { return side < 0 ? -outer() : inner(); }
  float high(int side) const { return side < 0 ? -inner() : outer(); }
  bool contains(int side,float x) const {
    return valid() && (side == -1 || side == 1) && std::isfinite(x) &&
           x >= low(side) && x <= high(side);
  }
};

// Calibration may cross virtual zones, but not the estimated physical ends.
inline float calibrationRoom(float leftCentre,float rightCentre,float physicalLimit,int direction) {
  if(!std::isfinite(leftCentre)||!std::isfinite(rightCentre)||
     !std::isfinite(physicalLimit)||physicalLimit<=0||(direction!=1&&direction!=-1))return -INFINITY;
  return direction>0?physicalLimit-std::max(leftCentre,rightCentre):
      std::min(leftCentre,rightCentre)+physicalLimit;
}
// Use both estimates of each inner axle, never their optimistic average.
inline float conservativeAxleGap(float l1,float r1,float l2,float r2,float base) {
  if(!std::isfinite(l1)||!std::isfinite(r1)||!std::isfinite(l2)||!std::isfinite(r2)||
     !std::isfinite(base)||base<=0)return NAN;
  return std::min(l2,r2-base)-std::max(r1,l1+base);
}
// Axles are measured in the shared coordinate system.
inline bool sharedJogRoom(const RuntimeSharedGeometry& g,int side,int direction,
                          float leftAxle,float rightAxle,float margin) {
  if(!g.valid()||(side!=-1&&side!=1)||(direction!=-1&&direction!=1)||
     !std::isfinite(leftAxle)||!std::isfinite(rightAxle)||!std::isfinite(margin))return false;
  const float l=leftAxle+g.wheelbase*.5f,r=rightAxle-g.wheelbase*.5f;
  const float room=direction>0?g.high(side)-std::max(l,r):std::min(l,r)-g.low(side);
  return room>std::max(0.f,margin);
}
inline bool normalizeSharedTarget(const RuntimeSharedGeometry& g,int side,float& x) {
  constexpr float tolerance=.001f;
  if(!g.valid()||(side!=-1&&side!=1)||!std::isfinite(x)||
     x<g.low(side)-tolerance||x>g.high(side)+tolerance)return false;
  x=std::clamp(x,g.low(side),g.high(side));
  return true;
}
inline bool allowedSharedPreset(unsigned code) {
  return code == 5 || code == 75 || code == 10 || code == 15;
}
inline float sharedStopDistance(float v) {
  v=std::max(0.f,v);
  return v*SharedReactionSeconds + v*v/(2.f*SharedBrakeEstimateMps2);
}
// Reserve equal braking room for both nodes, even if one is stationary.
inline float sharedZoneSpeedCap(float gap) {
  if(!std::isfinite(gap)||gap<=SharedMinimumGapM)return 0.f;
  const float room=(gap-SharedMinimumGapM)*.5f;
  const float a=SharedBrakeEstimateMps2,t=SharedReactionSeconds;
  return std::clamp(std::sqrt(a*a*t*t+2.f*a*room)-a*t,0.f,SharedMaxKmh/3.6f);
}
inline bool sharedOdometryGapOk(float gap,float leftTowardRight,float rightTowardLeft) {
  return std::isfinite(gap) && std::isfinite(leftTowardRight) &&
         std::isfinite(rightTowardLeft) &&
         gap >= SharedMinimumGapM + sharedStopDistance(leftTowardRight) +
                sharedStopDistance(rightTowardLeft);
}
}
