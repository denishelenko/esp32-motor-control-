#pragma once
#include <algorithm>
#include <cmath>

namespace bldc {
constexpr float sharedDistanceSpeedCeilingMps(float length) {
  return (5.f+2.5f*std::max(0.f,length-3.f))/3.6f;
}
// Independent travel: requested ceiling, not a guaranteed attainable speed.
constexpr float distanceSpeedCeilingMps(float length) {
  if(!std::isfinite(length)||length<=0.f)return 0.f;
  const float kmh=length<=5.f?std::max(1.f,length):
      length<=6.f?5.f+2.5f*(length-5.f):
      length<=10.f?7.5f+1.875f*(length-6.f):
      std::min(20.f,15.f+(length-10.f));
  return kmh/3.6f;
}
// Conservative, distance-aware plan for independent automatic travel.
struct AdaptiveTravel {
  float peak=0.f, brakeZone=0.f, acceleration=0.f, deceleration=0.f;
  float reaction=0.f, factor=0.f, margin=0.f;
  float nominalPeak=0.f, desiredBrakeZone=0.f, length=0.f, accelZone=0.f;
  constexpr float stoppingRoom(float v) const {
    if(deceleration<=0.f||factor<=0.f)return INFINITY;
    v=std::max(0.f,v)/factor;
    return margin+v*reaction+v*v/(2.f*deceleration);
  }
  constexpr float safeSpeed(float remaining) const {
    if(!std::isfinite(remaining)||deceleration<=0.f||factor<=0.f)return 0.f;
    const float room=std::max(0.f,remaining-margin);
    const float at=deceleration*reaction;
    return factor*std::max(0.f,std::sqrt(at*at+2.f*deceleration*room)-at);
  }
  constexpr float nominalDemand(float remaining,float elapsed,float start,float ramp) const {
    if(!std::isfinite(remaining)||!std::isfinite(elapsed)||nominalPeak<=0.f)return 0.f;
    ramp=std::max(.1f,ramp);
    start=std::clamp(start,0.f,nominalPeak);
    const float phase=std::clamp(elapsed/ramp,0.f,1.f);
    const float initial=start*(1.f-std::exp(-2.f*phase))/(1.f-std::exp(-2.f));
    const float zoneAccel=accelZone>0.f?nominalPeak*nominalPeak/(2.f*accelZone):acceleration;
    const float rising=initial+std::min(acceleration,zoneAccel)*std::max(0.f,elapsed-ramp);
    const float spatial=std::sqrt(start*start+2.f*std::min(acceleration,zoneAccel)*std::max(0.f,length-remaining));
    const float fraction=std::clamp((remaining-margin)/std::max(.000001f,brakeZone-margin),0.f,1.f);
    return std::min({rising,spatial,nominalPeak*std::sqrt(fraction)});
  }
  constexpr float demand(float remaining,float elapsed,float start,float ramp) const {
    // The percentage sets the normal profile. Safety remains an independent cap.
    return std::min(nominalDemand(remaining,elapsed,start,ramp),safeSpeed(remaining));
  }
};
constexpr AdaptiveTravel planAdaptiveTravel(float length,float requested,float start,float ramp,
    float a,float b,float reaction,float factor,float desiredShare,float margin,float accelShare=.15f) {
  AdaptiveTravel p;
  if(!std::isfinite(length)||!std::isfinite(requested)||!std::isfinite(start)||!std::isfinite(ramp)||
     !std::isfinite(a)||!std::isfinite(b)||!std::isfinite(reaction)||!std::isfinite(factor)||
     !std::isfinite(desiredShare)||!std::isfinite(margin)||a<=0.f||b<=0.f||factor<=0.f||factor>1.f||
     reaction<0.f||margin<0.f||ramp<=0.f||length<=margin||requested<=0.f)return p;
  p.acceleration=a;p.deceleration=b;p.reaction=reaction;p.factor=factor;p.margin=margin;
  // Integral of the exponential startup ramp.
  const float available=length-margin;
  const float startup=(1.f/(1.f-std::exp(-2.f))-.5f)*std::clamp(start,0.f,requested)*ramp;
  // A short move uses a lower peak instead of spending its full distance on startup.
  const float usable=available-std::min(startup,available*.5f);
  const float A=.5f/a+.5f/(b*factor*factor), B=reaction/factor;
  const float feasible=2.f*usable/(std::sqrt(B*B+4.f*A*usable)+B);
  const float desired=length*std::clamp(desiredShare,0.f,.7f);
  p.length=length;
  p.desiredBrakeZone=desired;
  p.peak=p.nominalPeak=std::min(requested,feasible);
  p.brakeZone=std::min(length,std::max(desired,p.stoppingRoom(p.peak)));
  p.accelZone=std::min(length*std::clamp(accelShare,.1f,.7f),length-p.brakeZone);
  return p;
}

enum class SegmentPhase : unsigned { None, AB, BC, CD };

class TravelSegment {
 public:
  constexpr TravelSegment() = default;
  constexpr TravelSegment(float origin,float goal,const AdaptiveTravel& plan,float start,float ramp)
    : model(plan),a(origin),d(goal),start_(start),ramp_(ramp) {}
  AdaptiveTravel model{};
  float a=0,d=0;
  constexpr bool active() const { return model.peak>0; }
  constexpr int direction() const { return d>=a?1:-1; }
  constexpr float b() const { return a+direction()*model.accelZone; }
  constexpr float c() const { return d-direction()*model.brakeZone; }
  constexpr SegmentPhase phase() const { return phase_; }

  constexpr float update(float remaining,float elapsed,float boundaryRoom) {
    if(!active()||!std::isfinite(remaining))return 0;
    const float available=std::max(0.f,remaining-model.margin);
    const float travelled=model.length-remaining;
    if(phase_!=SegmentPhase::CD&&remaining<=model.brakeZone) {
      phase_=SegmentPhase::CD;
      entryRoom_=available;
      entrySpeed_=previous_>0?previous_:model.demand(remaining,elapsed,start_,ramp_);
      previous_=entrySpeed_;
    } else if(phase_==SegmentPhase::None||phase_==SegmentPhase::AB) {
      phase_=travelled<model.accelZone?SegmentPhase::AB:SegmentPhase::BC;
    }
    float demand=model.demand(remaining,elapsed,start_,ramp_);
    if(phase_==SegmentPhase::CD) {
      const float descent=entryRoom_>0?std::sqrt(std::clamp(available/entryRoom_,0.f,1.f)):0.f;
      demand=std::min({demand,entrySpeed_*descent,previous_});
    }
    previous_=std::min(demand,model.safeSpeed(boundaryRoom));
    return previous_;
  }
 private:
  SegmentPhase phase_=SegmentPhase::None;
  float start_=0,ramp_=0,entryRoom_=0,entrySpeed_=0,previous_=0;
};
}
