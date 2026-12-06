#include "../src/IndependentProgramSync.h"
#include <cassert>
#include <cmath>
using namespace bk370;
int main() {
  IndependentProgramGate a,b;
  a.reset(7);b.reset(7);
  assert(a.waitToken(1,false)==1 && b.waitToken(1,false)==1);
  a.grant(2,1);assert(!a.consumeInitial());
  a.grant(1,1);b.grant(1,1);
  assert(a.consumeInitial()&&b.consumeInitial());
  assert(a.waitToken(1,true)==2&&b.waitToken(1,false)==0);
  assert(!a.released(2));a.grant(1,2);assert(!a.released(2));
  a.grant(2,2);b.grant(2,2);assert(a.released(2)&&b.released(2));
  a.grant(2,3);assert(!a.released(3));
  a.reset();assert(a.waitToken(2,true)==0&&!a.released(2));
  float x=0,y=0;
  for(unsigned i=1;i<200;++i) {
    x=linkedRandomTarget(3,77,i,x,9.3f);
    y=linkedRandomTarget(3,77,i,y,9.3f);
    assert(x==y&&x>=-1.f&&x<=1.f);
  }
  assert(linkedFineSpeed(.0279f,1.f,1.f)>0.f);
  assert(linkedFineSpeed(.0279f,1.f,1.f)<=.10f);
  assert(linkedFineSpeed(.0279f,1.f,0.f)==0.f);
  assert(!linkedFineBrake(.0279f,0.f,.002f,0.f));
  assert(linkedFineBrake(.001f,0.f,.002f,0.f));
}
