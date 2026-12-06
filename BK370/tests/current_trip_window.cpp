#include "CurrentTripWindow.h"
#include <cassert>
#include <initializer_list>
using namespace bk370;
int main() {
  constexpr auto none = CurrentTripCause::None;
  constexpr auto sustained = CurrentTripCause::Sustained;
  constexpr auto clipped = CurrentTripCause::Clipped;
  CurrentTripWindow w;
  auto read = [&](uint32_t t, uint32_t ua, bool valid = true, bool clip = false, uint32_t limit = 8000000U) {
    return w.observe(t, valid, clip, ua, limit, 500U, 40U);
  };
  // Short and isolated peaks are permitted.
  for (uint32_t t = 0; t < 500; t += 2) assert(read(t, 8100000U) == none);
  assert(read(500, 7999000U) == none);
  assert(w.completedPeak().valid&&w.completedPeak().durationMs==498);
  assert(w.completedPeak().peakUa==8100000U&&w.completedPeak().lastAt==498);
  for (uint32_t t = 502; t < 1002; t += 2) assert(read(t, 8000000U) == none);
  assert(read(1002, 8000000U) == sustained);
  assert(w.durationMs()==500&&!w.completedPeak().valid);
  // Invalid samples and long gaps break continuity.
  assert(read(1004, 8100000U, false) == none);
  assert(read(1006, 8100000U) == none);
  assert(read(1600, 8100000U) == none);
  assert(read(1602, 8192000U, true, true) == clipped);
  assert(w.durationMs()==2&&!w.completedPeak().valid);
  // A new threshold starts a new timing window.
  for (uint32_t t = 2000; t < 2500; t += 2) assert(read(t, 8100000U) == none);
  assert(read(2500, 8100000U, true, false, 7900000U) == none);
  // Runtime confirmation choices, including immediate mode.
  for(uint32_t delay: {500U,1000U,3000U,5000U,10000U}) {
    CurrentTripWindow configured;
    for(uint32_t dt=0;dt<delay;++dt)
      assert(configured.observe(dt,true,false,8100000U,8000000U,delay,40U)==none);
    assert(configured.observe(delay,true,false,8100000U,8000000U,delay,40U)==sustained);
    assert(configured.durationMs()==delay);
    CurrentTripWindow saturated;
    assert(saturated.observe(0,true,true,8192000U,8000000U,delay,40U)==clipped);
  }
  // Independent high-current guard wins over a long configured delay.
  CurrentTripWindow configured,guard;
  for(uint32_t dt=0;dt<3000;++dt){
    assert(configured.observe(dt,true,false,8000000U,8000000U,10000U,40U)==none);
    assert(guard.observe(dt,true,false,8000000U,6000000U,3000U,40U)==none);
  }
  assert(configured.observe(3000,true,false,8000000U,8000000U,10000U,40U)==none);
  assert(guard.observe(3000,true,false,8000000U,6000000U,3000U,40U)==sustained);
  // Unsigned elapsed time survives millis rollover.
  assert(read(2502, 0) == none);
  constexpr uint32_t start = UINT32_MAX - 200U;
  for (uint32_t dt = 0; dt < 500; dt += 2) assert(read(start + dt, 8000000U) == none);
  assert(read(start + 500U, 8000000U) == sustained);
  assert(w.durationMs()==500);
  assert(read(start+502U,0)==none&&!w.completedPeak().valid);
  assert(read(400,8100000U)==none);
  assert(read(402,7000000U)==none);
  assert(w.completedPeak().valid&&w.completedPeak().durationMs==0);
  assert(read(404,8100000U)==none);
  assert(read(450,7000000U)==none&&!w.completedPeak().valid);
}
