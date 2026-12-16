#pragma once
#include <stdint.h>

namespace bk370 {
enum class CurrentTripCause : uint8_t { None, Sustained, Clipped, HighCurrentGuard };

struct CurrentPeak {
  uint32_t durationMs=0, peakUa=0, lastAt=0;
  bool valid=false;
};

class CurrentTripWindow {
 public:
  uint32_t durationMs() const { return durationMs_; }
  const CurrentPeak& completedPeak() const { return completed_; }

  CurrentTripCause observe(uint32_t now, bool valid, bool clipped,
                           uint32_t measuredUa, uint32_t limitUa,
                           uint32_t confirmMs, uint32_t maxGapMs) {
    completed_={};
    const bool continuous=active_&&now-last_<=maxGapMs&&limitUa==limit_;
    if (!valid) { active_=false;durationMs_=0;return CurrentTripCause::None; }
    if (clipped) {
      durationMs_=continuous?now-since_:0;
      active_=false;
      return CurrentTripCause::Clipped;
    }
    if (measuredUa < limitUa) {
      if(continuous&&last_-since_<confirmMs)
        completed_={last_-since_,peakUa_,last_,true};
      active_=false;durationMs_=0;
      return CurrentTripCause::None;
    }
    // Never count missing measurements or a previous threshold.
    if (!continuous) {
      active_=true;since_=now;limit_=limitUa;peakUa_=measuredUa;
    } else if(measuredUa>peakUa_) peakUa_=measuredUa;
    last_=now;
    durationMs_=now-since_;
    return durationMs_>=confirmMs ? CurrentTripCause::Sustained : CurrentTripCause::None;
  }
 private:
  bool active_=false;
  uint32_t since_=0,last_=0,limit_=0,peakUa_=0,durationMs_=0;
  CurrentPeak completed_{};
};
}
