#include "../src/PrecisionApproach.h"
#include <cassert>
#include <cmath>
#include <iostream>
using P=bk370::PrecisionApproach;
int main(){
 assert(std::fabs(P::reserve(-14.8584f,14.8584f)-.15f)<1e-6f);
 assert(P::reserve(-.1f,.1f)==.05f);
 assert(P::movingTarget(.19f,1.4f,.033f,.025f)==.25f);
 assert(P::movingTarget(.19f,.20f,.033f,.025f)==.20f);
 assert(P::movingTarget(.19f,1.4f,.02f,.025f)==.19f);
 assert(P::integralSample(.02f,99)==.02f);
 assert(P::integralSample(.02f,100)==0.f);
 assert(P::overspeed(1.851f/3.6f,.25f));
 assert(!P::overspeed(.29f,.25f));
 assert(P::boundaryBrake(.0321f,1.851f/3.6f,.015f));
 assert(!P::boundaryBrake(.1821f,.25f,.015f));
 assert(P::targetBrake(.024f,.25f,.025f,.015f));
 assert(!P::targetBrake(.032f,.25f,.025f,.015f));
 assert(P::recoveryDuty(.12f,.15f,.60f,.02f)>.15f);
 assert(P::recoveryDuty(.50f,.60f,.35f,.02f)==.35f);
 for(int i=0;i<20;++i){
  float duty=.1f;
  for(int j=0;j<20;++j)duty=P::recoveryDuty(.1f,duty,1.f,.02f);
  assert(duty>.19f&&duty<.21f);
 }
 std::cout<<"PASS precision policy: 15 checks and 20 repeated recovery ramps\n";
}
