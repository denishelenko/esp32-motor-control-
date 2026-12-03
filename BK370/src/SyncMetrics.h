#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace bk370 {
// Signed encoder travel in direction of motion. Never changes encoder references.
struct SyncMetrics {
  static constexpr uint32_t Unseen=UINT32_MAX;
  uint32_t firstMotion[2]{Unseen,Unseen}, firstSync=Unseen, stableSince=Unseen;
  uint32_t samples=0, correctionMs=0, lastMs=0;
  float peakStartupDelta=0, peakStartupLead=0, peakLead=0, finalLead=0;
  float leadAtOneSecond=0, peakDelta=0, peakSignedLead=0, peakStartupSignedLead=0;
  bool oneSecondSeen=false;
  void reset(){*this=SyncMetrics{};}
  void sample(uint32_t ms,float v1,float v2,float lead,float trim1,float trim2){
    const uint32_t dt=ms-lastMs;
    if(dt==0 && samples) return;
    ++samples; lastMs=ms; finalLead=lead;
    const float diff=std::fabs(v1-v2);
    peakDelta=std::max(peakDelta,diff);
    if(std::fabs(lead)>peakLead){peakLead=std::fabs(lead);peakSignedLead=lead;}
    if(ms<=2000){
      peakStartupDelta=std::max(peakStartupDelta,diff);
      if(std::fabs(lead)>peakStartupLead){peakStartupLead=std::fabs(lead);peakStartupSignedLead=lead;}
    }
    if(!oneSecondSeen && ms>=1000){oneSecondSeen=true;leadAtOneSecond=lead;}
    if(v1>=.05f && firstMotion[0]==Unseen)firstMotion[0]=ms;
    if(v2>=.05f && firstMotion[1]==Unseen)firstMotion[1]=ms;
    // Require motion on both wheels, not simply two stationary encoders.
    if(v1>=.10f && v2>=.10f && diff<=std::max(.05f,.02f*(v1+v2)*.5f)){
      if(stableSince==Unseen || dt>100)stableSince=ms;
      if(firstSync==Unseen && ms-stableSince>=200)firstSync=ms;
    } else stableSince=Unseen;
    if(std::max(trim1,trim2)>.005f && dt<=100)correctionMs+=dt;
  }
};
}
