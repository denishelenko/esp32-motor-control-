#pragma once
#include <stdint.h>

namespace bk370 {
// Feedback supervision counts actual powered time, not wall time at zero PWM.
class MotorFeedbackCheck {
 public:
  static constexpr int MeaningfulDuty=64; // 6.26% of 10-bit PWM.
  static constexpr uint32_t StartupPoweredMs=1600, StartupLoadedMs=900;
  static constexpr uint32_t RunningPoweredMs=1100, RunningLoadedMs=500;
  static constexpr uint32_t WarnPoweredMs=350, WarnLoadedMs=150, ReverseConfirmMs=80;
  static constexpr int64_t ProgressTicks=2, ReverseTicks=4;
  void reset() {
    direction_=0;duty_=0;poweredMs_=loadedMs_=0;
    seenMotion_=reversePending_=false;
  }
  void update(int duty,int64_t count,uint32_t now) {
    advance(now);
    const int8_t sign=(duty>0)-(duty<0);
    if(sign && sign!=direction_) {
      reset();
      direction_=sign;reference_=count;
    }
    if(!sign && duty_)reversePending_=false;
    duty_=duty<0?-duty:duty;
  }
  // Returns true only for confirmed missing or reversed feedback.
  bool sample(int64_t count,uint32_t now,int64_t& progress) {
    advance(now);
    if(!direction_)return false;
    progress=direction_*(count-reference_);
    if(progress>=ProgressTicks) {
      reference_=count;poweredMs_=loadedMs_=0;
      seenMotion_=true;reversePending_=false;return false;
    }
    if(!duty_)return false;
    if(progress<=-ReverseTicks) {
      if(!reversePending_){reversePending_=true;reverseAt_=now;}
      if(now-reverseAt_>=ReverseConfirmMs)return true;
    } else reversePending_=false;
    if(poweredMs_>=(seenMotion_?RunningPoweredMs:StartupPoweredMs) ||
       loadedMs_>=(seenMotion_?RunningLoadedMs:StartupLoadedMs)) {
      progress=0;return true;
    }
    return false;
  }
  bool suspect() const {
    return direction_ && (poweredMs_>=WarnPoweredMs || loadedMs_>=WarnLoadedMs);
  }
  uint32_t poweredMs() const{return poweredMs_;}
  uint32_t loadedMs() const{return loadedMs_;}
  bool motionSeen() const{return seenMotion_;}
 private:
  void advance(uint32_t now) {
    const uint32_t dt=now-at_;at_=now;
    if(!duty_)return;
    const uint32_t step=dt>2000?2000:dt;
    poweredMs_=poweredMs_+step>2000?2000:poweredMs_+step;
    if(duty_>=MeaningfulDuty)loadedMs_=loadedMs_+step>2000?2000:loadedMs_+step;
  }
  int8_t direction_=0;
  int duty_=0;
  uint32_t at_=0,reverseAt_=0,poweredMs_=0,loadedMs_=0;
  int64_t reference_=0;
  bool seenMotion_=false,reversePending_=false;
};
}
