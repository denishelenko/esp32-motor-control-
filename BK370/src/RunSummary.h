#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace bk370 {
// Samples received by the web host; maxima are observed, not continuous measurements.
struct RunSummary {
  bool seen=false, active=false, speedValid=false, rpmValid=false, currentValid=false, clipped=false, incomplete=false;
  uint32_t started=0, elapsed=0, samples=0, peakAt=0, endedAt=0;
  float peakMean=0, goalAtPeak=0, peakGoal=0, peakSpeed[2]{}, peakRpm[2]{}, peakPwm[2]{}, peakUse[2]{}, pwmAtPeak[2]{}, rpmAtPeak[2]{}, speedAtPeak[2]{}, capAtPeak[2]{};
  float peakCurrent=0;
  uint8_t fault=0, faultMotor=0;
  void update(uint32_t now,bool running,bool valid,bool rpmOk,const float* speed,const float* rpm,const float* pwm,const float* cap,float goal,uint8_t error,uint8_t motor) {
    if (running && !active) { *this=RunSummary{}; seen=active=true; started=now; }
    if (!active) return;
    elapsed=now-started;
    if (error) { fault=error; faultMotor=motor; }
    if (running) {
      ++samples;
      peakGoal=std::max(peakGoal,std::fabs(goal));
      for(unsigned i=0;i<2;++i) {
        peakPwm[i]=std::max(peakPwm[i],std::fabs(pwm[i]));
        if(cap[i]>0) peakUse[i]=std::max(peakUse[i],std::fabs(pwm[i])/cap[i]*100.f);
        if(valid) peakSpeed[i]=std::max(peakSpeed[i],std::fabs(speed[i]));
        if(rpmOk) peakRpm[i]=std::max(peakRpm[i],std::fabs(rpm[i]));
      }
      if(valid) {
        const float mean=std::fabs((speed[0]+speed[1])*.5f);
        if(!speedValid || mean>peakMean) {
          peakMean=mean; goalAtPeak=goal; rpmValid=rpmOk; peakAt=now;
          for(unsigned i=0;i<2;++i) {
            pwmAtPeak[i]=pwm[i]; rpmAtPeak[i]=rpm[i]; speedAtPeak[i]=speed[i]; capAtPeak[i]=cap[i];
          }
        }
        speedValid=true;
      }
    } else { active=false; endedAt=now; }
  }
  void current(uint32_t now,float peak,bool saturated) {
    if((!active && !(seen && !incomplete && endedAt==now)) || !std::isfinite(peak)) return;
    peakCurrent=std::max(peakCurrent,std::fabs(peak)); currentValid=true; clipped|=saturated;
  }
  void lost() { if(active) { active=false; incomplete=true; } }
};
}
