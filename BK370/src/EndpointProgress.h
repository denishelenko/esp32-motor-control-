#pragma once
#include <stdint.h>
#include <algorithm>
#include <cmath>
namespace bk370 {
// Per-wheel progress during deceleration; counters are never rewritten.
class EndpointProgress {
 public:
  static constexpr uint32_t TimeoutMs=1000, WarnMs=150;
  void reset(){active_=false;mask_=0;}
  void begin(uint32_t now,const int64_t* ticks,int direction) {
    active_=true;direction_=direction;mask_=0;sampleAt_=now;
    for(unsigned i=0;i<2;++i){origin_[i]=reference_[i]=ticks[i];last_[i]=now;powered_[i]=0;}
  }
  bool active()const{return active_;}
  int64_t travel(unsigned i,int64_t ticks)const{return ticks-origin_[i];}
  uint8_t sample(uint32_t now,const int64_t* ticks,const int16_t* pwm,bool driving) {
    if(!active_)return 0;
    const uint32_t dt=std::min(now-sampleAt_,TimeoutMs);sampleAt_=now;
    mask_=0;
    for(unsigned i=0;i<2;++i){
      if(direction_*(ticks[i]-reference_[i])>=2){reference_[i]=ticks[i];last_[i]=now;powered_[i]=0;}
      else if(driving&&pwm[i])powered_[i]=std::min(TimeoutMs,powered_[i]+dt);
      if(driving&&powered_[i]>=TimeoutMs)mask_|=1u<<i;
    }
    // A stationary carriage cannot wait forever even if the speed regulator outputs zero.
    if(driving&&age(0,now)>=TimeoutMs&&age(1,now)>=TimeoutMs)mask_=3;
    return mask_;
  }
  uint32_t age(unsigned i,uint32_t now)const{return now-last_[i];}
  uint32_t powered(unsigned i)const{return powered_[i];}
  static float assist(float normal,float previous,float ceiling,float dt,bool allowed) {
    if(!allowed)return normal;
    // At most 35% duty for the extra assist, never above the existing ceiling.
    return std::min(ceiling,std::max(normal,std::min(.35f,previous+.25f*std::clamp(dt,0.f,.05f))));
  }
 private:
  bool active_=false;int direction_=1;uint8_t mask_=0;
  int64_t origin_[2]{},reference_[2]{};
  uint32_t last_[2]{},powered_[2]{},sampleAt_=0;
};
}
