#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "MotionTuning.h"

namespace bk370 {
struct PrecisionApproach {
  static constexpr float ZoneM=.80f, FinalZoneM=.30f, EdgeReserveM=.15f;
  static constexpr float MinMovingMps=.25f, BrakeEstimateMps2=.8f, ReactionSeconds=.16f;
  static constexpr uint32_t FreezeIntegralMs=100;
  static float reserve(float low,float high) {
    return std::min(EdgeReserveM,std::max(0.f,high-low)*.25f);
  }
  static float stoppingDistance(float speed) {
    const float v=std::max(0.f,speed);
    return v*ReactionSeconds+v*v/(2.f*BrakeEstimateMps2);
  }
  static float movingTarget(float nominal,float limit,float remaining,float tolerance) {
    if(remaining<=tolerance)return std::min(nominal,limit);
    return std::min(limit,std::max(nominal,MinMovingMps));
  }
  static float boundarySpeed(float room,float margin) {
    const float at=BrakeEstimateMps2*ReactionSeconds;
    const float available=std::max(0.f,room-margin-.04f);
    return .80f*std::max(0.f,std::sqrt(at*at+2.f*BrakeEstimateMps2*available)-at);
  }
  static float approachSpeed(float remaining) {
    return std::sqrt(MinMovingMps*MinMovingMps+.90f*std::max(0.f,remaining-FinalZoneM));
  }
  // Continuous envelope; endpoint activation must not change the speed cap.
  static float travelCap(float remaining,float room,float margin) {
    return std::min(approachSpeed(std::min(remaining,room)),boundarySpeed(room,margin));
  }
  // Calibrated model for independent travel only.
  static float stoppingDistance(float speed,const MotionTuning& t) {
    const float v=std::max(0.f,speed);
    return v*t.reactionMs()/1000.f+v*v/(2.f*t.brakeEstimate());
  }
  static float boundarySpeed(float room,float margin,const MotionTuning& t) {
    const float b=t.brakeEstimate(), at=b*t.reactionMs()/1000.f;
    const float available=std::max(0.f,room-margin-.04f);
    return t.boundaryFactor()*std::max(0.f,std::sqrt(at*at+2.f*b*available)-at);
  }
  static float travelCap(float remaining,float room,float margin,const MotionTuning& t) {
    const float approach=std::sqrt(MinMovingMps*MinMovingMps+t.approachGain()*std::max(0.f,std::min(remaining,room)-FinalZoneM));
    return std::min(approach,boundarySpeed(room,margin,t));
  }
  static bool boundaryBrake(float room,float speed,float margin,const MotionTuning& t) {
    return room<=margin+stoppingDistance(speed,t);
  }
  static bool boundaryBrake(float room,float speed,float margin) {
    return room<=margin+stoppingDistance(speed);
  }
  static bool targetBrake(float remaining,float speed,float tolerance,float lead) {
    return remaining<=std::max(lead,std::min(tolerance,stoppingDistance(speed)));
  }
  static bool overspeed(float speed,float target) {
    return speed>std::max(target*1.5f,target+.10f);
  }
  static float recoveryDuty(float normal,float previous,float ceiling,float dt) {
    return std::min(ceiling,std::max(normal,previous+.25f*std::clamp(dt,0.f,.05f)));
  }
  static float integralSample(float sample,uint32_t noProgressMs) {
    return noProgressMs>=FreezeIntegralMs?0.f:sample;
  }
};
}
