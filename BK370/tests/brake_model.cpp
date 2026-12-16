#include "../src/PrecisionApproach.h"
#include <cassert>
#include <cmath>
using namespace bk370;
int main(){
 MotionTuning t; assert(t.valid());
 for(float r:{.15f,1.f,5.f,20.f}) assert(std::fabs(PrecisionApproach::travelCap(r,r+.15f,.015f,t)-PrecisionApproach::travelCap(r,r+.15f,.015f))<.0001f);
 for(float b:{.5f,.8f,1.5f,2.f})for(unsigned ms:{160U,300U,460U})for(float factor:{.5f,.8f,.95f}){
 assert(t.setBrakeModel(b,ms,factor,1.2f)&&t.valid());
 for(int i=1;i<2000;++i){float room=.1f+i*.01f;float v=PrecisionApproach::boundarySpeed(room,.015f,t);assert(!PrecisionApproach::boundaryBrake(room,v,.015f,t));}
 }
 assert(!t.setBrakeModel(0,160,.8f,.9f));
 assert(!t.setBrakeModel(.8f,100,.8f,.9f));
}
