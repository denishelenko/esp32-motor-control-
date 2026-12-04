#include "SpeedController.h"
#include "WheelBalance.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace bk370;
struct Result {float gap, peak, v[2], duty[2];};
Result run(float max1,float max2,bool use,float initialGap=0) {
  WheelBalance b; float v[2]{},p[2]{},in[2]{},x=initialGap,peak=fabsf(x);
  for(int n=0;n<1500;++n){
    const float dt=.02f, t=n*dt;
    const float goal=std::min(25.f/3.6f,.15f+t);
    if(use){b.updateLinear(v[0],v[1],dt,.5f,x);b.updateSaturation(v[0],v[1],p[0],p[1],1,1,dt);}
    float newp[2];
    for(int i=0;i<2;++i){
      float q=b.reachableTarget(i,goal);
      assert(q<=goal+1e-6f);
      newp[i]=wheelDuty(q,v[i],.219911f,q/(19.158f/3.6f),1,b.controlTrim(i),dt,p[i],dt,in[i]);
      assert(newp[i]>=0&&newp[i]<=1&&newp[i]-p[i]<=.01001f);
    }
    for(int i=0;i<2;++i){p[i]=newp[i];v[i]+=dt/.12f*((i?max2:max1)/3.6f*p[i]-v[i]);}
    x+=(v[0]-v[1])*dt;peak=std::max(peak,fabsf(x));
  }
  return {x,peak,{v[0]*3.6f,v[1]*3.6f},{p[0],p[1]}};
}
int main(){
 for(auto rates:{std::pair<float,float>{22.15f,22.44f},{22.44f,22.15f},{18.f,22.f},{22.f,18.f}}){
   auto off=run(rates.first,rates.second,false);auto on=run(rates.first,rates.second,true);
   std::cout<<rates.first<<"/"<<rates.second<<" OFF gap "<<off.gap<<" ON gap "<<on.gap<<" peak "<<on.peak<<" speed "<<on.v[0]<<"/"<<on.v[1]<<" duty "<<on.duty[0]<<"/"<<on.duty[1]<<"\n";
   assert(fabsf(on.gap)<.03f);assert(fabsf(on.v[0]-on.v[1])<.08f);assert(on.peak<fabsf(off.gap));
   const unsigned slow=rates.first<rates.second?0:1;assert(on.duty[slow]>.98f);assert(on.duty[1-slow]<on.duty[slow]);
 }
 WheelBalance b;for(int n=0;n<8;++n)b.updateSaturation(6.15f,6.23f,1,1,1,1,.02f);
 assert(b.saturationReference()==0);assert(b.reachableTarget(0,7)==7);assert(b.reachableTarget(1,7)<6.16f);assert(b.reachableTarget(1,2)==2);
 // Release when the limiting wheel has usable duty headroom.
 b.updateSaturation(6.15f,6.15f,.90f,.90f,1,1,.02f);
 assert(b.saturationReference()==-1);assert(b.reachableTarget(1,7)==7);
 // No activation during a short duty spike or at a stopped wheel.
 b.reset();b.updateSaturation(3,3,1,1,1,1,.02f);assert(b.saturationReference()==-1);
 for(int n=0;n<20;++n)b.updateSaturation(0,0,1,1,1,1,.02f);
 assert(b.saturationReference()==-1);
 // Normal target below both motor ceilings is unaffected.
 float v[2]{},p[2]{},in[2]{},gap=0;
 b.reset();for(int n=0;n<750;++n){
   b.updateLinear(v[0],v[1],.02f,.5f,gap);
   b.updateSaturation(v[0],v[1],p[0],p[1],1,1,.02f);
   for(int i=0;i<2;++i){const float q=b.reachableTarget(i,15.f/3.6f);
     p[i]=wheelDuty(q,v[i],.219911f,q/(19.158f/3.6f),1,b.controlTrim(i),.02f,p[i],.02f,in[i]);}
   for(int i=0;i<2;++i)v[i]+=.02f/.12f*((i?22.44f:22.15f)/3.6f*p[i]-v[i]);
   gap+=(v[0]-v[1])*.02f;
 }
 assert(b.saturationReference()==-1);assert(fabsf(v[0]*3.6f-15)<.1f&&fabsf(v[1]*3.6f-15)<.1f);
 b.reset();assert(b.saturationReference()==-1);assert(b.reachableTarget(1,7)==7);
 std::cout<<"PASS saturation tests\n";
}
