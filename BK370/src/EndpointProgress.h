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
    active_=true;direction_=direction;mask_=0;
    for(unsigned i=0;i<2;++i){origin_[i]=reference_[i]=ticks[i];last_[i]=now;}
  }
  bool active()const{return active_;}
  int64_t travel(unsigned i,int64_t ticks)const{return ticks-origin_[i];}
  uint8_t sample(uint32_t now,const int64_t* ticks) {
    if(!active_)return 0;
    mask_=0;
    for(unsigned i=0;i<2;++i){
      if(direction_*(ticks[i]-reference_[i])>=2){reference_[i]=ticks[i];last_[i]=now;}
      if(now-last_[i]>=TimeoutMs)mask_|=1u<<i;
    }
    return mask_;
  }
  uint32_t age(unsigned i,uint32_t now)const{return now-last_[i];}
  static float assist(float normal,float previous,float ceiling,float dt,bool allowed) {
    if(!allowed)return normal;
    // At most 35% duty for the extra assist, never above the existing ceiling.
    return std::min(ceiling,std::max(normal,std::min(.35f,previous+.25f*std::clamp(dt,0.f,.05f))));
  }
 private:
  bool active_=false;int direction_=1;uint8_t mask_=0;
  int64_t origin_[2]{},reference_[2]{};
  uint32_t last_[2]{};
};
}
