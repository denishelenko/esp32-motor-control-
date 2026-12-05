#include "../src/EndpointProgress.h"
#include <cassert>
#include <iostream>
using namespace bk370;
int main(){
 EndpointProgress e;int64_t ticks[2]{100,100};
 for(int dir:{-1,1}){
  e.begin(100,ticks,dir);assert(e.sample(1099,ticks)==0);assert(e.sample(1100,ticks)==3);
  e.begin(2000,ticks,dir);ticks[0]+=2*dir;assert(e.sample(2500,ticks)==0);
  assert(e.sample(3000,ticks)==2);assert(e.travel(0,ticks[0])==2*dir);
  ticks[1]+=2*dir;assert(e.sample(3001,ticks)==0);
  e.reset();assert(!e.active()&&e.sample(9999,ticks)==0);
 }
 e.begin(UINT32_MAX-499,ticks,1);assert(e.sample(499,ticks)==0);assert(e.sample(500,ticks)==3);
 assert(EndpointProgress::assist(.1f,.1f,.2f,.02f,true)>.1f);
 assert(EndpointProgress::assist(.1f,.3f,.15f,.02f,true)<=.15f);
 assert(EndpointProgress::assist(.1f,.35f,.8f,.05f,true)==.35f);
 assert(EndpointProgress::assist(.1f,.1f,.8f,.02f,false)==.1f);
 std::cout<<"endpoint tests passed\n";
}
