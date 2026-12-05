#include "../src/EndpointProgress.h"
#include <cassert>
#include <iostream>
using namespace bk370;
int main(){
 EndpointProgress e;int64_t ticks[2]{100,100};int16_t pwm[2]{100,100};
 for(int dir:{-1,1}){
  e.begin(100,ticks,dir);assert(e.sample(1099,ticks,pwm,true)==0);assert(e.sample(1100,ticks,pwm,true)==3);
  e.begin(2000,ticks,dir);ticks[0]+=2*dir;assert(e.sample(2500,ticks,pwm,true)==0);
  assert(e.sample(3000,ticks,pwm,true)==2);assert(e.travel(0,ticks[0])==2*dir);
  ticks[1]+=2*dir;assert(e.sample(3001,ticks,pwm,true)==0);
  e.reset();assert(!e.active()&&e.sample(9999,ticks,pwm,true)==0);
  e.begin(10000,ticks,dir);pwm[1]=0;
  for(unsigned n=1;n<=60;++n){ticks[0]+=2*dir;assert(e.sample(10000+20*n,ticks,pwm,true)==0);}
  pwm[1]=100;
  e.begin(20000,ticks,dir);
  assert(e.sample(22000,ticks,pwm,false)==0);
  e.reset();
 }
 e.begin(UINT32_MAX-499,ticks,1);assert(e.sample(499,ticks,pwm,true)==0);assert(e.sample(500,ticks,pwm,true)==3);
 assert(EndpointProgress::assist(.1f,.1f,.2f,.02f,true)>.1f);
 assert(EndpointProgress::assist(.1f,.3f,.15f,.02f,true)<=.15f);
 assert(EndpointProgress::assist(.1f,.35f,.8f,.05f,true)==.35f);
 assert(EndpointProgress::assist(.1f,.1f,.8f,.02f,false)==.1f);
 // 150 repeated approaches; healthy pulses, intermittent losses, sustained stall.
 for(unsigned n=0;n<150;++n){
  const int dir=n%2?-1:1;const unsigned failed=n%2;
  ticks[0]=ticks[1]=0;e.begin(100,ticks,dir);
  for(unsigned t=1;t<=150;++t){
   for(unsigned i=0;i<2;++i)if(i!=failed||t<20||t>42)ticks[i]+=dir*3;
   assert(e.sample(100+t*20,ticks,pwm,true)==0);
  }
  e.begin(10000,ticks,dir);
  for(unsigned t=1;t<=50;++t){
   ticks[1-failed]+=dir*3;
   assert(e.sample(10000+t*20,ticks,pwm,true)==(t==50?(1u<<failed):0u));
  }
 }
 std::cout<<"endpoint tests passed: 150 transient and 150 sustained single-channel cases\n";
}
