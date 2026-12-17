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

constexpr double centralPositionM(double markM,int64_t ticks,double metresPerTick) {
  return markM+double(ticks)*metresPerTick;
}
constexpr PositionTickError centralTargetError(double offsetM,int sign,int64_t relative,double stepM) {
  const int64_t goal=directedGoalTick(offsetM/stepM,sign);
  return {sign*(offsetM-double(relative)*stepM),sign*double(goal-relative)*stepM};
}
constexpr float trackCentreLimit(float length,float halfWheelbase) {
  return length*.5f-halfWheelbase;
}

constexpr bool withinTrackCentre(float position,float length,float halfWheelbase) {
  const float limit=trackCentreLimit(length,halfWheelbase);
  return limit>0&&std::isfinite(position)&&std::fabs(position)<=limit;
}

class CentreSpeedSample {
 public:
  constexpr void reset(int64_t ticks,uint32_t now) {
    ticks_=ticks;
    at_=now;
    countsPerSecond_=period_=0;
  }
  constexpr void update(int64_t ticks,uint32_t now) {
    const uint32_t elapsed=now-at_;
    if(elapsed<20)return;
    countsPerSecond_=float(ticks-ticks_)*1000.f/elapsed;
    period_=(elapsed<100?elapsed:100)/1000.f;
    ticks_=ticks;
    at_=now;
  }
  constexpr float countsPerSecond() const { return countsPerSecond_; }
  constexpr uint32_t age(uint32_t now) const { return now-at_; }
  constexpr float takePeriod() {
    const float period=period_;
    period_=0;
    return period;
  }
 private:
  int64_t ticks_=0;
  uint32_t at_=0;
  float countsPerSecond_=0,period_=0;
};
}
