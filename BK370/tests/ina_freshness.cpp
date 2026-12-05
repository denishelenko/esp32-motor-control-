#include "../src/InaFreshness.h"
#include <cassert>
#include <iostream>
using bk370::InaFreshness;
int main(){
 InaFreshness s;
 assert(!s.permits(0,true,true,true));
 s.observeBus(100,true,true);s.observeCurrent(100,true);
 assert(s.permits(100,true,false,true));
 s.observeBus(110,false,false);
 s.observeCurrent(200,true);
 assert(!s.permits(200,false,false,true));
 assert(s.permits(200,false,true,true));
 assert(!s.permits(200,false,true,false));
 assert(s.permits(240,false,true,true));
 assert(!s.permits(241,false,true,true));
 s.observeCurrent(350,true);
 assert(s.permits(350,false,true,true));
 assert(!s.permits(351,false,true,true));
 s.observeBus(351,true,false);s.observeCurrent(351,true);
 assert(!s.permits(351,true,true,true));
 s.observeBus(352,true,true);
 assert(s.permits(352,true,false,true));
 s.observeCurrent(353,false);
 assert(!s.permits(392,true,true,true));
 // UINT32 wrap and concurrent sample published just after the caller's now.
 InaFreshness w;
 w.observeBus(UINT32_MAX-10,true,true);w.observeCurrent(UINT32_MAX-10,true);
 assert(w.permits(5,true,false,true));
 assert(w.permits(UINT32_MAX-11,true,false,true));
 assert(!w.permits(31,true,true,true));
 // Repeated short voltage-only gaps with continuously valid current.
 for(uint32_t run=1;run<=100;++run){
  uint32_t t=run*1000;
  s.observeBus(t,true,true);s.observeCurrent(t,true);
  for(uint32_t d=2;d<=200;d+=2){
   s.observeBus(t+d,false,false);s.observeCurrent(t+d,true);
   assert(s.permits(t+d,false,true,true));
   assert(!s.permits(t+d,false,false,true));
  }
  s.observeBus(t+202,true,true);s.observeCurrent(t+202,true);
  assert(s.permits(t+202,true,false,true));
 }
 std::cout<<"PASS INA freshness, 100 voltage gaps, missing current, invalid range, trip priority, rollover\n";
}
