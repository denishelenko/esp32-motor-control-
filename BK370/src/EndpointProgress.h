#pragma once
#include <stdint.h>
#include <algorithm>
#include <cmath>
namespace bk370 {
// PWM qualifies the watchdog; signed encoder progress proves motion.
class EndpointProgress {
 public:
  static constexpr int CheckPwm=100;
  static constexpr uint32_t TimeoutMs=500, QuietTimeoutMs=1000, WarnMs=150;
  void reset(){active_=false;mask_=0;}
  void begin(uint32_t now,const int64_t* ticks,int direction) {
    active_=true;direction_=direction;mask_=0;sampleAt_=now;
    for(unsigned i=0;i<2;++i){origin_[i]=reference_[i]=ticks[i];last_[i]=now;powered_[i]=strong_[i]=0;}
  }
  bool active()const{return active_;}
  int64_t travel(unsigned i,int64_t ticks)const{return ticks-origin_[i];}
  uint8_t sample(uint32_t now,const int64_t* ticks,const int16_t* pwm,bool driving) {
    if(!active_)return 0;
    const uint32_t dt=std::min(now-sampleAt_,QuietTimeoutMs);sampleAt_=now;
    mask_=0;
    for(unsigned i=0;i<2;++i){
      if(direction_*(ticks[i]-reference_[i])>=1){
        reference_[i]=ticks[i];last_[i]=now;powered_[i]=strong_[i]=0;
      } else {
        if(driving&&direction_*int(pwm[i])>0)powered_[i]=std::min(QuietTimeoutMs,powered_[i]+dt);
        if(driving&&direction_*int(pwm[i])>=CheckPwm)strong_[i]=std::min(TimeoutMs,strong_[i]+dt);
        else strong_[i]=0;
      }
      if(driving&&strong_[i]>=TimeoutMs)mask_|=1u<<i;
    }
    // Both stopped short: separate position timeout, not a motor diagnosis.
    if(driving&&age(0,now)>=QuietTimeoutMs&&age(1,now)>=QuietTimeoutMs)mask_=3;
    return mask_;
  }
  uint32_t age(unsigned i,uint32_t now)const{return now-last_[i];}
  uint32_t powered(unsigned i)const{return powered_[i];}
  uint32_t strong(unsigned i)const{return strong_[i];}
  static float assist(float normal,float previous,float ceiling,float dt,bool allowed) {
    if(!allowed)return normal;
    return std::min(ceiling,std::max(normal,std::min(.35f,previous+.25f*std::clamp(dt,0.f,.05f))));
  }
 private:
  bool active_=false;int direction_=1;uint8_t mask_=0;
  int64_t origin_[2]{},reference_[2]{};
  uint32_t last_[2]{},powered_[2]{},strong_[2]{},sampleAt_=0;
};
// Direction-normalized linear speed, not RPM or PWM difference.
class EndpointSpeedBalance {
 public:
  static constexpr uint32_t ConfirmMs=150;
  void reset(){candidate_=confirmed_=seen_=0;since_=0;peak_=0;}
  uint8_t update(uint32_t now,int sign,float v1,float v2,bool driving) {
    const float a=sign*v1,b=sign*v2;
    uint8_t next=0;
    if(driving&&std::isfinite(a)&&std::isfinite(b)&&std::min(a,b)>=.015f) {
      const float gap=std::fabs(a-b);
      if(gap>=std::max(.025f,.25f*std::min(a,b)))next=a>b?1:2;
    }
    if(next!=candidate_){candidate_=next;since_=now;confirmed_=0;}
    if(candidate_&&now-since_>=ConfirmMs){
      confirmed_=candidate_;seen_|=1u<<(confirmed_-1);
      peak_=std::max(peak_,std::fabs(a-b));
    }
    return confirmed_;
  }
  uint8_t faster()const{return confirmed_;}
  uint8_t seen()const{return seen_;}
  float peak()const{return peak_;}
  static unsigned front(int sign,bool motor1OnRight){return (sign>0)==motor1OnRight?0u:1u;}
  static float limitedTarget(float requested,float slower) {
    return std::min(requested,std::max(requested*.5f,std::max(0.f,slower)+.015f));
  }
 private:
  uint8_t candidate_=0,confirmed_=0,seen_=0;
  uint32_t since_=0;
  float peak_=0;
};
}
