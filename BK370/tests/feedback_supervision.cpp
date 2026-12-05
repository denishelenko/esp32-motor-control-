#include "../src/MotorFeedback.h"
#include <cassert>
#include <iostream>
using namespace bk370;
int main() {
 int64_t p=0;MotorFeedbackCheck f;
 f.update(1,0,100);assert(!f.sample(0,1100,p));
 f.update(80,0,1100);assert(!f.sample(0,1699,p));assert(f.sample(0,1700,p)&&p==0);
 f.reset();f.update(100,0,2000);assert(!f.sample(0,2899,p));assert(f.sample(0,2900,p)&&p==0);
 f.reset();f.update(100,0,3000);assert(!f.sample(2,3100,p));assert(f.motionSeen());
 f.update(0,2,3300);assert(!f.sample(2,3400,p));f.update(100,2,3400);
 assert(!f.sample(2,3699,p));assert(f.sample(2,3700,p)&&p==0);
 f.reset();f.update(-100,0,4000);assert(!f.sample(1,4040,p));assert(!f.sample(4,4080,p));
 assert(!f.sample(4,4159,p));assert(f.sample(4,4160,p)&&p<0);
 f.reset();f.update(100,0,UINT32_MAX-100);assert(!f.sample(0,798,p));assert(f.sample(0,799,p)&&p==0);
 f.reset();f.update(100,0,5000);assert(!f.sample(2,5100,p));f.update(0,2,5200);
 f.update(100,2,5500);assert(!f.motionSeen());assert(!f.sample(2,6399,p));assert(f.sample(2,6400,p)&&p==0);
 std::cout<<"Feedback supervision passed\n";
}
