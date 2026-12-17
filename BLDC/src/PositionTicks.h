#pragma once
#include <cmath>
#include <cstdint>

namespace bldc {
struct PositionTickError {
  double actualM;
  double controlM;
};

constexpr int64_t directedGoalTick(double ticks, int sign) {
  return int64_t(sign > 0 ? std::floor(ticks) : std::ceil(ticks));
}

constexpr double centralPositionM(double markM,int64_t raw,int64_t origin,double metresPerTick) {
  return markM+double(raw-origin)*metresPerTick;
}
constexpr PositionTickError centralTargetError(double offsetM,int sign,int64_t relative,double stepM) {
  const int64_t goal=directedGoalTick(offsetM/stepM,sign);
  return {sign*(offsetM-double(relative)*stepM),sign*double(goal-relative)*stepM};
}
constexpr bool withinTrackCentre(double position,double length,double halfWheelbase) {
  const double limit=length*.5-halfWheelbase;
  return limit>0&&std::isfinite(position)&&std::fabs(position)<=limit+0.00001;
}

// Quantize toward the starting side, never beyond the requested coordinate.
inline PositionTickError positionTickError(double offsetM, int sign,
                                           const int64_t (&ticks)[2],
                                           const float (&stepM)[2], int axle) {
  if (axle >= 0) {
    const double step = stepM[axle];
    const int64_t goal = directedGoalTick(offsetM / step, sign);
    return {sign * (offsetM - double(ticks[axle]) * step),
            sign * double(goal - ticks[axle]) * step};
  }
  const double a = stepM[0], b = stepM[1];
  const double actual = sign * (offsetM - (double(ticks[0]) * a + double(ticks[1]) * b) * .5);
  if (a == b) {
    const int64_t goal = directedGoalTick(2.0 * offsetM / a, sign);
    return {actual, sign * double(goal - ticks[0] - ticks[1]) * a * .5};
  }
  const int64_t goalA = directedGoalTick(offsetM / a, sign);
  const int64_t goalB = directedGoalTick(offsetM / b, sign);
  return {actual, sign * (double(goalA - ticks[0]) * a + double(goalB - ticks[1]) * b) * .5};
}
}
