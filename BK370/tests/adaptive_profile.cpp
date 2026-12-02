#include "SpeedProfile.h"
#include "SharedUiState.h"
#include <cassert>
#include <iostream>
#include <iomanip>
using namespace bk370;
int main(){
 MotionTuning t;
 std::cout<<std::fixed<<std::setprecision(3);
 for(float l:{.1f,.3f,1.f,2.f,5.f,10.f,20.f}){
  for(float req:{1.f,2.f,5.f,7.5f,10.f,15.f,20.f,25.f}){
   auto z=adaptiveMotionZones(l,1.5f,t,req/3.6f,2.f/3.6f,1.f/3.6f,.015f);
   float v=plannedCruise(req/3.6f,2.f/3.6f,1.f/3.6f,z,t,.015f);
   assert(z.hold+z.accel<=l*.33f+.0001f&&z.brake<=l*.33f+.0001f);
   assert(v<=req/3.6f+.0001f&&v>=0);
   float prev=v;
   for(int n=1000;n>=0;--n){float d=z.brake*n/1000.f, x=tunedEnd(v,1.f/3.6f,d,z,t,.015f);assert(x<=prev+.0001f&&x>=0);assert(x*x<=2*t.decelDkmh/36.f*std::max(0.f,d-.015f)+.0001f);prev=x;}
   if(req==20&&l>=1) std::cout<<l<<" m: start+acc="<<z.hold+z.accel<<" cruise="<<l-z.hold-z.accel-z.brake<<" brake="<<z.brake<<" goal="<<v*3.6f<<" km/h\n";
  }
 }
 auto z=adaptiveMotionZones(10,1.5f,t,20/3.6f,2/3.6f,1/3.6f,.015f);
 assert(plannedCruise(20/3.6f,2/3.6f,1/3.6f,z,t,.015f)*3.6f>7);
 assert(segmentTimeoutMs(20,1/3.6f)>72000);assert(segmentTimeoutMs(2,5/3.6f)==30000);
 MotionLease lease;assert(lease.acquire(1,100));lease.heartbeat(2,1000);assert(!lease.allowed(2));assert(!lease.disconnected(2));assert(!lease.expired(1599));lease.heartbeat(1,1600);assert(lease.expired(1600));lease.release();assert(lease.acquire(2,1700));
 assert(!SharedUiState::valid(SharedUiState::StartPwm,35));assert(!SharedUiState::valid(SharedUiState::RisePct,50));
 std::cout<<"PASS 56 adaptive distance/speed combinations, safety envelope, time budget, viewer isolation, expired heartbeat, legacy PWM disabled\n";
}
