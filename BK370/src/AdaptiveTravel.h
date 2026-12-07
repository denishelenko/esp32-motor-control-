#pragma once
#include <algorithm>
#include <cmath>

namespace bk370 {
// Conservative, distance-aware plan for independent automatic travel.
struct AdaptiveTravel {
  float peak=0.f, brakeZone=0.f, acceleration=0.f, deceleration=0.f;
  float reaction=0.f, factor=0.f, margin=0.f;
  float stoppingRoom(float v) const {
    if(deceleration<=0.f||factor<=0.f)return INFINITY;
    v=std::max(0.f,v)/factor;
    return margin+v*reaction+v*v/(2.f*deceleration);
  }
  float safeSpeed(float remaining) const {
    if(!std::isfinite(remaining)||deceleration<=0.f||factor<=0.f)return 0.f;
    const float room=std::max(0.f,remaining-margin);
    const float at=deceleration*reaction;
    return factor*std::max(0.f,std::sqrt(at*at+2.f*deceleration*room)-at);
  }
  float demand(float remaining,float elapsed,float start,float ramp) const {
    if(!std::isfinite(remaining)||!std::isfinite(elapsed)||peak<=0.f)return 0.f;
    ramp=std::max(.1f,ramp);
    start=std::clamp(start,0.f,peak);
    const float phase=std::clamp(elapsed/ramp,0.f,1.f);
    const float initial=start*(1.f-std::exp(-2.f*phase))/(1.f-std::exp(-2.f));
    const float rising=initial+acceleration*std::max(0.f,elapsed-ramp);
    const float fraction=std::clamp((remaining-margin)/std::max(.001f,brakeZone-margin),0.f,1.f);
    return std::min({peak,rising,peak*std::sqrt(fraction),safeSpeed(remaining)});
  }
};
inline AdaptiveTravel planAdaptiveTravel(float length,float requested,float start,float ramp,
    float a,float b,float reaction,float factor,float desiredShare,float margin) {
  AdaptiveTravel p;
  if(!std::isfinite(length)||!std::isfinite(requested)||!std::isfinite(start)||!std::isfinite(ramp)||
     !std::isfinite(a)||!std::isfinite(b)||!std::isfinite(reaction)||!std::isfinite(factor)||
     !std::isfinite(desiredShare)||!std::isfinite(margin)||a<=0.f||b<=0.f||factor<=0.f||factor>1.f||
     reaction<0.f||margin<0.f||ramp<=0.f||length<=margin||requested<=0.f)return p;
  p.acceleration=a;p.deceleration=b;p.reaction=reaction;p.factor=factor;p.margin=margin;
  const float startup=.5f*std::clamp(start,0.f,requested)*ramp;
  const float usable=std::max(0.f,length-margin-startup);
  const float A=.5f/a+.5f/(b*factor*factor), B=reaction/factor;
  const float feasible=2.f*usable/(std::sqrt(B*B+4.f*A*usable)+B);
  const float desired=length*std::clamp(desiredShare,0.f,.7f);
  const float accelRoom=std::max(0.f,length-std::max(margin,desired)-startup);
  p.peak=std::min({requested,feasible,std::sqrt(2.f*a*accelRoom)});
  p.brakeZone=std::min(length,std::max(desired,p.stoppingRoom(p.peak)));
  return p;
}
}
