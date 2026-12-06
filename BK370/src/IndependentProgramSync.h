#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace bk370 {
constexpr float LinkedPositionToleranceM=.002f;
// Bounded settled-position window for independent programs.
constexpr float LinkedStopAcceptanceM=.050f;
inline float linkedStopLead(float toward,float configured,float finalM) {
  return std::max(configured,std::min(finalM*.8f,std::max(0.f,toward)*.10f));
}
inline bool linkedStopAccepted(float remaining,bool safeGeometry) {
  return safeGeometry&&std::isfinite(remaining)&&std::fabs(remaining)<=LinkedStopAcceptanceM;
}

class IndependentProgramGate {
 public:
  void reset(uint32_t seed=0) { seed_=seed;grant_=0;initial_=seed!=0; }
  bool active()const{return seed_!=0;}
  uint32_t seed()const{return seed_;}
  bool initialHold()const{return active()&&initial_;}
  uint32_t waitToken(uint32_t segment,bool waiting)const {
    return !active()?0:initial_?1:waiting?segment+1U:0;
  }
  void grant(uint32_t token,uint32_t expected) {
    if(active()&&token&&token==expected&&token>grant_)grant_=token;
  }
  bool released(uint32_t token)const{return active()&&token&&grant_==token;}
  bool consumeInitial() {
    if(!initialHold()||!released(1))return false;
    initial_=false;return true;
  }
 private:
  uint32_t seed_=0,grant_=0;
  bool initial_=false;
};

// Common normalized targets; each node maps them to its own track.
inline float linkedRandomTarget(uint8_t program,uint32_t seed,uint32_t segment,float previous,float nominalHalfM) {
  uint32_t x=seed^(segment*0x9e3779b9U);
  x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;
  const float distance=(program==3?60U+x%81U:40U+x%31U)*.1f/nominalHalfM;
  float step=(x&0x80000000U)?distance:-distance;
  if(previous+step<-1.f||previous+step>1.f)step=-step;
  if(previous+step<-1.f||previous+step>1.f)step=previous<=0.f?distance:-distance;
  return std::clamp(previous+step,-1.f,1.f);
}
inline float linkedFineSpeed(float remaining,float limit,float boundaryCap,float finish=2.f/3.6f) {
  return remaining<=0.f?0.f:std::max(0.f,std::min({limit,boundaryCap,std::max(1.f/3.6f,finish)}));
}
inline bool linkedFineBrake(float remaining,float toward,float tolerance,float stoppingDistance) {
  return remaining<=tolerance||(toward>.02f&&remaining<=stoppingDistance+.001f);
}
}
