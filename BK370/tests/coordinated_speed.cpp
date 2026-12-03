#include "SpeedController.h"
#include "WheelBalance.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace bk370;
int main(){
 const float target=15.f/3.6f;
 assert(std::fabs(balancedTargetMps(target,.5f)*3.6f-13.2f)<.001f);
 assert(balancedTargetMps(0,.5f)==0);
 assert(balancedTargetMps(.1f,.5f)>.07f);
 float a=0,b=0,ia=0,ib=0;
 for(int n=0;n<200;++n){
  a=wheelDuty(25.f/3.6f,17.75f/3.6f,.219911f,25.f/19.158f,1,0,.05f,a,.05f,ia);
  b=wheelDuty(25.f/3.6f,18.85f/3.6f,.219911f,25.f/19.158f,1,.4f,.05f,b,.05f,ib);
 }
 assert(a>.999f && b>.999f);
 // Synthetic plant, no claim of physical BK370 parameters.
 WheelBalance balance; float v[2]={}, duty[2]={}, integral[2]={};
 float first[2]={};
 for(int step=0;step<500;++step){
  float t=step<200?9.f/3.6f:target;
  balance.updateLinear(v[0],v[1],.05f,.5f);
  for(int i=0;i<2;++i){
   float old=duty[i];
   duty[i]=wheelDuty(t,v[i],.219911f,t/(19.158f/3.6f),1,balance.trim(i),.05f,old,.05f,integral[i]);
   assert(duty[i]>=0&&duty[i]<=1&&duty[i]-old<=.02501f);
   float gain=i==0?5.2f:6.3f;
   float friction=i==0?.1f:.12f;
   v[i]+=.05f/.3f*(std::max(0.f,gain*duty[i]-friction)-v[i]);
  }
  if(step==199){first[0]=duty[0];first[1]=duty[1];assert(std::abs(v[0]*3.6f-9)<.2f&&std::abs(v[1]*3.6f-9)<.2f);}
 }
 for(int i=0;i<2;++i){assert(duty[i]>first[i]);assert(std::abs(v[i]*3.6f-15)<.2f);}
 assert(std::abs(v[0]-v[1])*3.6f<.15f);
 std::cout<<"PASS 9 to 15 km/h synthetic unequal motors: duty "<<first[0]*100<<"/"<<first[1]*100<<" -> "<<duty[0]*100<<"/"<<duty[1]*100<<"; speed "<<v[0]*3.6f<<"/"<<v[1]*3.6f<<" km/h\n";
 std::cout<<"PASS both channels can reach 100% below target despite balance correction; slew and duty ceiling preserved\n";
}
