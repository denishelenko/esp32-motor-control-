#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>
#include "RuntimeSharedGeometry.h"

namespace bk370 {
// Experimental limits; measure the real body overhang and braking before testing.
constexpr float PairBodyOverhangM=.10f, PairPositionErrorM=.05f;
constexpr float PairClearanceM=.30f, PairStageReserveM=.25f;
constexpr float PairLeadM=1.f, PairFollowM=2.f, PairGoalM=1.f;
constexpr float SharedAlignMarginM=.08f;
constexpr float PairTestMaxMps=1.00f, PairSettleM=.03f;
constexpr float PairWheelFaultM=SharedWheelFaultM, PairWheelWarnM=.02f, PairWheelSlowM=.12f;
constexpr float PairBrakeMps2=.8f, PairLatencyS=.25f;
constexpr uint32_t PairPhaseTimeoutMs=120000, PairQuietMs=350;

struct PairGeometry {
  float length=0, wheelbase=0;
  float outer() const { return length*.5f-.5f-wheelbase*.5f; }
  float inner() const { return RuntimeCentreReserveM+wheelbase*.5f; }
  float alignPosition() const { return inner()+SharedAlignMarginM; }
  float rightStart() const { return outer()-.15f; }
  float startGap() const { return wheelbase+2*PairBodyOverhangM+PairClearanceM+PairPositionErrorM+PairStageReserveM; }
  float leftStart() const { return rightStart()-PairFollowM; }
  float leadTarget() const { return leftStart()-PairLeadM; }
  float restoreLeft() const { return -inner()-.15f; }
  bool valid() const {
    return std::isfinite(length)&&std::isfinite(wheelbase)&&wheelbase>0&&length>4.f&&length<=100&&outer()>alignPosition()+.10f&&
      rightStart()>PairGoalM&&leadTarget()>-PairGoalM+PairSettleM&&
      PairFollowM>startGap()&&restoreLeft()>-outer()+PairSettleM;
  }
};
inline float pairStopDistance(float v) {
  v=std::max(0.f,v);return v*PairLatencyS+v*v/(2*PairBrakeMps2);
}
inline float pairClosingCap(float space) {
  if(!std::isfinite(space)||space<=0)return 0;
  return std::sqrt(PairBrakeMps2*PairBrakeMps2*PairLatencyS*PairLatencyS+2*PairBrakeMps2*space)-PairBrakeMps2*PairLatencyS;
}
inline float pairMinAxleGap() {return PairClearanceM+2*PairBodyOverhangM+PairPositionErrorM;}
inline bool pairGapSafe(float gap,float vLeft,float vRight) {
  return std::isfinite(gap)&&std::isfinite(vLeft)&&std::isfinite(vRight)&&
    gap>=pairMinAxleGap()+pairStopDistance(vLeft)+pairStopDistance(-vRight);
}
inline float pairFollowCap(unsigned i,float centreGap,int direction=-1) {
  if(!std::isfinite(centreGap))return 0.f;
  const float error=centreGap-PairFollowM;
  const float correction=(i==0?-1.f:1.f)*direction*error;
  return std::clamp(PairTestMaxMps-.5f*std::max(0.f,correction-.05f),.30f,PairTestMaxMps);
}
// Closing motion reserves braking room for the other node and a tracking margin.
inline float pairDirectionalCap(unsigned i,int direction,float gap,float otherClosing) {
  if(!std::isfinite(gap)||!std::isfinite(otherClosing)||gap<pairMinAxleGap())return 0.f;
  if((i==0&&direction<0)||(i==1&&direction>0)||direction==0)return PairTestMaxMps;
  return std::min(PairTestMaxMps,pairClosingCap(gap-pairMinAxleGap()-pairStopDistance(otherClosing)-.08f));
}

enum class PairPhase:uint8_t { Idle, Arm, StageRight, StageLeft, Ready, SoloCenter,
  SoloOpen, SoloClose, SoloReturn, Lead, Pass, PairOpen, PairClose, ReturnRight,
  ReturnLeft, Done, RestoreArm, RestoreRight, RestoreLeft, Disarm, Fault, AlignArm, AlignLeftOut, AlignRight, AlignLeft, AlignDisarm };
enum class PairAction:uint8_t { None, Arm, Move, Open, Close, Disarm };
struct PairStep { PairAction action[2]{}; float target[2]{}; PairPhase next=PairPhase::Fault; };
inline bool pairActive(PairPhase p) {return p!=PairPhase::Idle&&p!=PairPhase::Done&&p!=PairPhase::Fault;}
inline bool pairFollowerStart(float origin,float x,float gap) {
  return std::isfinite(origin)&&std::isfinite(x)&&std::isfinite(gap)&&origin-x>=PairLeadM && gap>=PairFollowM-.10f;
}
// Tracking is a setpoint limit, never an instantaneous PWM cutoff.
inline float pairTrackingCap(PairPhase phase,unsigned i,float x1,float x2,int dir1,int dir2,float hardCap) {
  if(!std::isfinite(hardCap)||hardCap<=0||!std::isfinite(x1)||!std::isfinite(x2))return 0.f;
  if((phase==PairPhase::StageRight||phase==PairPhase::Pass)&&dir1!=0&&dir1==dir2)
    return std::min(hardCap,pairFollowCap(i,x2-x1,dir1));
  return hardCap;
}
inline float pairWheelTargetCap(float error) {
  if(!std::isfinite(error)||std::fabs(error)>=PairWheelFaultM)return 0.f;
  const float fraction=std::clamp((std::fabs(error)-PairWheelWarnM)/(PairWheelSlowM-PairWheelWarnM),0.f,1.f);
  return PairTestMaxMps-(PairTestMaxMps-.25f)*fraction;
}
inline bool pairAligning(PairPhase p) {
  return p>=PairPhase::AlignArm && p<=PairPhase::AlignDisarm;
}
inline PairStep pairStep(PairPhase p,const PairGeometry& g,float alignLeftOut=0.f) {
  using P=PairPhase;using A=PairAction;
  switch(p) {
    case P::AlignArm:return {{A::Arm,A::Arm},{0,0},P::AlignRight};
    case P::AlignLeftOut:return {{A::Move,A::None},{std::min(alignLeftOut,-g.alignPosition()),0},P::AlignRight};
    case P::AlignRight:return {{A::Move,A::Move},{-g.alignPosition(),g.alignPosition()},P::AlignDisarm};
    case P::AlignLeft:return {{A::Move,A::None},{-g.alignPosition(),0},P::AlignDisarm};
    case P::AlignDisarm:return {{A::Disarm,A::Disarm},{0,0},P::Idle};
    case P::Arm:return {{A::Arm,A::Arm},{0,0},P::StageRight};
    case P::StageRight:return {{A::Move,A::Move},{g.leftStart(),g.rightStart()},P::Ready};
    case P::StageLeft:return {{A::Move,A::None},{g.leftStart(),0},P::Ready};
    case P::Ready:return {{A::None,A::None},{0,0},P::Pass};
    case P::SoloCenter:return {{A::Move,A::None},{0,0},P::SoloOpen};
    case P::SoloOpen:return {{A::Open,A::None},{0,0},P::SoloClose};
    case P::SoloClose:return {{A::Close,A::None},{0,0},P::SoloReturn};
    case P::SoloReturn:return {{A::Move,A::None},{g.leftStart(),0},P::Lead};
    case P::Lead:return {{A::Move,A::None},{g.leadTarget(),0},P::Pass};
    case P::Pass:return {{A::Move,A::Move},{-PairGoalM,PairGoalM},P::PairOpen};
    case P::PairOpen:return {{A::Open,A::Open},{0,0},P::PairClose};
    case P::PairClose:return {{A::Close,A::Close},{0,0},P::ReturnRight};
    case P::ReturnRight:return {{A::Move,A::Move},{-g.rightStart(),g.rightStart()},P::ReturnLeft};
    case P::ReturnLeft:return {{A::Disarm,A::Disarm},{0,0},P::Done};
    case P::RestoreArm:return {{A::Arm,A::Arm},{0,0},P::RestoreRight};
    case P::RestoreRight:return {{A::None,A::Move},{0,g.rightStart()},P::RestoreLeft};
    case P::RestoreLeft:return {{A::Move,A::None},{g.restoreLeft(),0},P::Disarm};
    case P::Disarm:return {{A::Disarm,A::Disarm},{0,0},P::Idle};
    default:return {};
  }
}
struct PairObservation {float x=0;bool quiet=false,corridor=false,servoOpen=false,servoClosed=false;};
inline bool pairStepComplete(const PairStep& s,const PairObservation (&o)[2]) {
  for(unsigned i=0;i<2;++i) {
    if(!o[i].quiet)return false;
    switch(s.action[i]) {
      case PairAction::Arm:if(!o[i].corridor||!o[i].servoClosed)return false;break;
      case PairAction::Disarm:if(o[i].corridor)return false;break;
      case PairAction::Move:if(!std::isfinite(o[i].x)||std::fabs(o[i].x-s.target[i])>PairSettleM)return false;break;
      case PairAction::Open:if(!o[i].servoOpen)return false;break;
      case PairAction::Close:if(!o[i].servoClosed)return false;break;
      default:break;
    }
  }
  return true;
}
}
