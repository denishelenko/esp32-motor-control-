#pragma once
#include <algorithm>
#include <cmath>
namespace bk370 {
inline float calibrationTargetMps(float requestedKmh, float travelledSeconds, float remainingM, bool bench = false) {
  const float goal = std::clamp(requestedKmh, 0.f, bench ? 25.f : 5.f) / 3.6f;
  if (remainingM <= 0 || travelledSeconds < 0) return 0;
  const float ramp = .15f + 1.0f * travelledSeconds;
  const float brake = std::sqrt(.10f * .10f + 2.f * .7f * std::max(0.f, remainingM - .015f));
  return std::min({goal, ramp, brake});
}
}
