#pragma once
#include <algorithm>
#include <cmath>
#include <stdint.h>
namespace bk370 {
constexpr uint32_t BenchDurationMs = 5000;
constexpr uint32_t BenchHeartbeatMs = 2500;
constexpr float BenchMismatchM = .5f;
inline bool benchMismatch(bool enabled, bool both, float m1, float m2) {
  return enabled && both && std::fabs(m1-m2)>BenchMismatchM;
}
inline float benchOpenDuty(float seconds) {
  return std::clamp(seconds*.5f,0.f,1.f);
}
inline float benchTargetMps(float kmh,float seconds) {
  return std::min(kmh/3.6f,std::max(0.f,seconds)*2.f);
}
inline bool benchSpeedStop(bool openLoop,float limitKmh,float m1Kmh,float m2Kmh) {
  const float limit=openLoop?limitKmh:limitKmh+std::max(.5f,limitKmh*.10f);
  return std::max(std::fabs(m1Kmh),std::fabs(m2Kmh))>=limit;
}
}
