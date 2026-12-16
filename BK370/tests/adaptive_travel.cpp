#include "AdaptiveTravel.h"
#include <cassert>
#include <iostream>
using namespace bk370;
int main(){
 for(float l:{ .5f,1.f,2.f,5.f,10.f,17.f,18.f,19.f,25.f})for(float k:{5.f,7.5f,10.f,15.f,20.f})for(float factor:{.5f,.8f,.95f})for(float share:{.05f,.10f,.15f,.25f}){
  const auto p=planAdaptiveTravel(l,k/3.6f,2.f/3.6f,.3f,10.f/3.6f,.8f,.16f,factor,share,.015f);
  assert(std::isfinite(p.peak)&&p.peak>=0&&p.peak<=k/3.6f);
  assert(std::abs(p.desiredBrakeZone-l*share)<1e-5f);
  assert(p.brakeZone>=p.desiredBrakeZone-1e-5f&&p.brakeZone<=l+1e-5f);
  assert(p.nominalPeak>=p.peak&&p.nominalPeak<=k/3.6f);
  assert(p.peak*p.peak/(2*p.acceleration)+p.stoppingRoom(p.peak)+(1.f/(1.f-std::exp(-2.f))-.5f)*std::min(2.f/3.6f,k/3.6f)*.3f<=l+1e-4f);
  assert(p.demand(l,0,2.f/3.6f,.3f)==0.f);
  float previous=0;
  for(int n=0;n<=1000;n++){
   const float d=l*n/1000.f,v=p.demand(d,100,2.f/3.6f,.3f);
   assert(std::isfinite(v)&&v>=0&&v<=p.nominalPeak+1e-5f);
   assert(v+1e-5f>=previous);previous=v;
   if(v>0)assert(p.stoppingRoom(v)<=d+1e-4f);
  }
  assert(p.demand(0,100,2.f/3.6f,.3f)==0);
  assert(std::abs(p.nominalDemand(l,100,2.f/3.6f,.3f)-p.nominalPeak)<1e-4f);
  assert(std::abs(p.nominalDemand(p.desiredBrakeZone,100,2.f/3.6f,.3f)-p.nominalPeak)<1e-4f);
  assert(p.demand(l,100,2.f/3.6f,.3f)>=p.peak-1e-4f);
  assert(p.nominalDemand(p.desiredBrakeZone*.5f,100,2.f/3.6f,.3f)<p.nominalPeak);
 }
 assert(planAdaptiveTravel(0,5,0,.3,2,.8,.16,.8,.15,.015).peak==0);
 for(float l:{.5f,1.f,5.f,10.f,18.f,19.f}){
  const auto p=planAdaptiveTravel(l,20.f/3.6f,2.f/3.6f,.3f,10.f/3.6f,.8f,.16f,.95f,.15f,.015f);
  std::cout<<l<<" m: peak "<<p.peak*3.6f<<" km/h; brake "<<p.brakeZone<<" m\n";
 }
 std::cout<<"PASS 540 plan combinations, 540540 speed points\n";
}
