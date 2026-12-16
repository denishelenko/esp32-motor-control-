#include "../src/EndpointProgress.h"
#include <cassert>
#include <iostream>
using namespace bk370;
int main(){
 EndpointProgress e; EndpointSpeedBalance b;
 for(int dir:{-1,1}){
  int64_t t[2]{0,0};int16_t pwm[2]{int16_t(dir*100),int16_t(dir*100)};
  e.begin(100,t,dir);assert(e.sample(599,t,pwm,true)==0);assert(e.sample(600,t,pwm,true)==3);
  e.begin(1000,t,dir);t[0]+=dir;assert(e.sample(1499,t,pwm,true)==0);
  assert(e.sample(1500,t,pwm,true)==2);
  t[1]+=dir;assert(e.sample(1501,t,pwm,true)==0);
  e.begin(2000,t,dir);t[0]-=dir;t[1]-=dir;
  assert(e.sample(2500,t,pwm,true)==3);
  e.begin(3000,t,dir);pwm[1]=int16_t(dir*99);
  for(unsigned n=1;n<=40;++n){t[0]+=dir;assert(e.sample(3000+20*n,t,pwm,true)==0);}
  pwm[1]=int16_t(dir*100);e.begin(4000,t,dir);assert(e.sample(5500,t,pwm,false)==0);
  e.begin(6000,t,dir);pwm[0]=pwm[1]=0;
  assert(e.sample(6999,t,pwm,true)==0);assert(e.sample(7000,t,pwm,true)==3);
  pwm[0]=pwm[1]=int16_t(dir*100);
  e.begin(UINT32_MAX-249,t,dir);assert(e.sample(249,t,pwm,true)==0);assert(e.sample(250,t,pwm,true)==3);
  b.reset();assert(b.update(100,dir,dir*.15f,dir*.08f,true)==0);
  assert(b.update(249,dir,dir*.15f,dir*.08f,true)==0);
  assert(b.update(250,dir,dir*.15f,dir*.08f,true)==1);
  assert(b.seen()==1);assert(b.update(260,dir,dir*.08f,dir*.15f,true)==0);
  assert(b.update(410,dir,dir*.08f,dir*.15f,true)==2);assert(b.seen()==3);
  assert(b.update(420,dir,dir*.08f,0,true)==0);
  assert(EndpointSpeedBalance::front(dir,true)==(dir>0?0u:1u));
  assert(EndpointSpeedBalance::front(dir,false)==(dir>0?1u:0u));
 }
 assert(EndpointSpeedBalance::limitedTarget(.15f,.08f)<.10f);
 assert(EndpointSpeedBalance::limitedTarget(.15f,.15f)==.15f);
 assert(EndpointProgress::assist(.1f,.1f,.2f,.02f,true)>.1f);
 assert(EndpointProgress::assist(.1f,.3f,.15f,.02f,true)<=.15f);
 for(unsigned n=0;n<150;++n){
  const int dir=n%2?-1:1;const unsigned failed=(n/2)%2;
  int64_t t[2]{};int16_t pwm[2]{int16_t(dir*100),int16_t(dir*100)};
  e.begin(100,t,dir);
  for(unsigned k=1;k<=150;++k){
   for(unsigned i=0;i<2;++i)if(i!=failed||k<20||k>40)t[i]+=dir;
   assert(e.sample(100+k*20,t,pwm,true)==0);
  }
  e.begin(10000,t,dir);
  for(unsigned k=1;k<=25;++k){
   t[1-failed]+=dir;
   assert(e.sample(10000+k*20,t,pwm,true)==(k==25?(1u<<failed):0u));
  }
 }
 std::cout<<"endpoint tests passed: both directions, one tick, threshold, 150 transient and 150 sustained cases\n";
}
