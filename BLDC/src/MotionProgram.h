#pragma once
#include <algorithm>
#include <cstdint>

namespace bldc {
constexpr float oppositePendulumEnd(float currentGoal,float low,float high) {
  return currentGoal==high?low:high;
}

class LadderStep {
 public:
  constexpr void reset(uint16_t maxLevel) {
    maxLevel_=maxLevel;level_=0;ascending_=true;right_=false;
  }
  constexpr float next(float centre,float step,float maxRadius,bool mirrored) {
    const float radius=std::min(maxRadius,step*(level_+1));
    const float point=centre+((right_!=mirrored)?radius:-radius);
    if(right_) {
      if(ascending_) {
        if(level_<maxLevel_)++level_;
        else {ascending_=false;if(level_)--level_;}
      } else if(level_)--level_;
      else {ascending_=true;if(level_<maxLevel_)++level_;}
    }
    right_=!right_;
    return point;
  }
 private:
  uint16_t level_=0,maxLevel_=0;
  bool ascending_=true,right_=false;
};
}
