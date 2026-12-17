#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace bldc {
// Samples received by the web host; maxima are observed, not continuous measurements.
struct RunSummary {
  bool seen=false, active=false, speedValid=false, currentValid=false, clipped=false, incomplete=false;
  uint32_t started=0, elapsed=0, samples=0, peakAt=0, endedAt=0;
  float peakSpeed=0, goalAtPeak=0, peakGoal=0;
  unsigned peakDshot[2]{};
  float peakCurrent=0;
  uint8_t fault=0, faultMotor=0;
  void update(uint32_t now,bool running,bool valid,float speed,const unsigned (&dshot)[2],
              float goal,uint8_t error,uint8_t motor) {
    if(running&&!active) { *this=RunSummary{}; seen=active=true; started=now; }
    if(!active)return;
    elapsed=now-started;
    if(error) { fault=error; faultMotor=motor; }
    if(!running) { active=false; endedAt=now; return; }
    ++samples;
    peakGoal=std::max(peakGoal,std::fabs(goal));
    for(unsigned i=0;i<2;++i)peakDshot[i]=std::max(peakDshot[i],dshot[i]);
    if(valid&&(!speedValid||std::fabs(speed)>peakSpeed)) {
      peakSpeed=std::fabs(speed);goalAtPeak=goal;peakAt=now;speedValid=true;
    }
  }
  void current(uint32_t now,float peak,bool saturated) {
    if((!active && !(seen && !incomplete && endedAt==now)) || !std::isfinite(peak)) return;
    peakCurrent=std::max(peakCurrent,std::fabs(peak)); currentValid=true; clipped|=saturated;
  }
  void lost() { if(active) { active=false; incomplete=true; } }
};
}
