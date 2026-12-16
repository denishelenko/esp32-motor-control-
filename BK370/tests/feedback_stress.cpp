#include "../src/MotorFeedback.h"
#include <cassert>
#include <iostream>
#include <random>
using namespace bk370;
int main() {
  std::mt19937 rng(370);
  unsigned transient=0,persistent=0,healthy=0;
  for(unsigned n=0;n<150;++n) {
    const int sign=n%2?-1:1;
    const unsigned missing=n%2;
    MotorFeedbackCheck motors[2];
    int64_t counts[2]{};
    const unsigned length=200+rng()%201;
    const unsigned dropout=30+rng()%(length-50), width=8+rng()%10;
    bool suspectSeen=false, recovered=false;
    for(auto& m:motors)m.update(sign*100,0,1000);
    for(unsigned t=1;t<=length;++t) {
      const uint32_t now=1000+t*20;
      for(unsigned i=0;i<2;++i) {
        if(i!=missing||t<dropout||t>=dropout+width)counts[i]+=sign*10;
        int64_t p=0;assert(!motors[i].sample(counts[i],now,p));
      }
      if(motors[missing].suspect())suspectSeen=true;
      if(t>=dropout+width&&!motors[missing].suspect())recovered=true;
      assert(!motors[1-missing].suspect());
    }
    assert(suspectSeen&&recovered);++transient;++healthy;
    for(auto& m:motors)m.reset();
    counts[0]=counts[1]=0;
    for(auto& m:motors)m.update(sign*100,0,20000);
    bool tripped=false;
    for(unsigned t=1;t<=100;++t) {
      const uint32_t now=20000+t*20;
      for(unsigned i=0;i<2;++i) {
        if(i!=missing||t<=20)counts[i]+=sign*10;
        int64_t p=0;
        if(motors[i].sample(counts[i],now,p)) {
          assert(i==missing&&p==0&&t==45);
          tripped=true;
        }
      }
      if(tripped)break;
    }
    assert(tripped);++persistent;
  }
  std::cout<<"PASS: "<<healthy<<" healthy channels; "<<transient<<" transient losses recovered; "<<persistent<<" persistent losses detected\n";
}
