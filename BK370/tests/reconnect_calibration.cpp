#include "SharedUiState.h"
#include "CalibrationSpeed.h"
#include "SpeedController.h"
#include <cassert>
#include <iostream>
using namespace bk370;
int main() {
  MotionLease l;
  assert(l.acquire(1,100,true));
  assert(!l.allowed(2));
  l.heartbeat(2,500);
  assert(!l.expired(1000));
  assert(!l.drop(2)); // Viewer disconnect never stops the run.
  assert(!l.drop(1)); // Autonomous owner disconnect is not a stop.
  assert(l.owner==MotionLease::None && l.active && l.autonomous);
  assert(!l.expired(120499));
  assert(l.remaining(120499)==1);
  assert(l.heartbeat(3,120499)); // Reconnect before expiry.
  assert(!l.expired(120500));
  assert(l.remaining(120499)==120000);
  assert(l.expired(240499));
  assert(!l.heartbeat(1,240499)); // No late revival.
  l.release();
  assert(!l.active && !l.expired(240500));
  assert(l.acquire(1,250000,true));
  l.heartbeat(2,251000);
  assert(l.expireOwner(251500));
  assert(l.allowed(2));
  assert(l.remaining(251500)==119500);
  l.release();
  assert(l.acquire(1,300000,false));
  l.heartbeat(2,301000);
  assert(l.expired(301500)); // Viewers cannot extend manual movement.
  assert(l.drop(1));
  l.release();
  assert(l.acquire(1,UINT32_MAX-10,true));
  assert(l.remaining(9)==119980);
  assert(!l.expired(119988));
  assert(l.expired(119989));
  std::cout<<"PASS autonomous grace, 3 clients, expiry, reconnect, manual fail-safe, wrap\n";
  CalibrationUiState ui;
  assert(ui.field("startM1")==-1 && ui.field("approachM1")==-1);
  assert(ui.field("smooth")==-1 && ui.field("balance")==-1);
  assert(!ui.set(CalibrationUiState::Speed,35,false));
  assert(ui.set(CalibrationUiState::Speed,5,false));
  assert(!ui.set(CalibrationUiState::Speed,2,true));
  assert(SharedUiState::field("balancePct")==-1);
  for(float k:{1.f,2.f,5.f}) {
    float previous=0;
    for(int i=0;i<1000;++i){float t=calibrationTargetMps(k,i*.01f,10);assert(t>=previous && t<=k/3.6f);previous=t;}
    previous=calibrationTargetMps(k,10,10);
    for(int i=999;i>=0;--i){float t=calibrationTargetMps(k,10,i*.01f);assert(t<=previous+.00001f);previous=t;}
    assert(previous==0);
  }
  std::cout<<"PASS calibration speed presets, bounded ramp and brake, no editable PWM\n";
}
