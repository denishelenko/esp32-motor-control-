#include "PwmHistory.h"
#include <cassert>
#include <iostream>
using namespace bk370;
int main() {
  PwmHistory<4> history;
  assert(history.end()==0 && history.resume(20)==0);
  history.record(100,0,100,-200,0,0,210,-220,200,true);
  history.record(120,1,-300,-400,0,0);
  history.record(200,0,0,0,3,2);
  assert(history.at(0).m1==100 && history.at(0).m2==-200);assert(history.at(0).speed1==210&&history.at(0).speed2==-220&&history.at(0).targetSpeed==200&&history.at(0).speedValid);
  assert(history.at(1).carriage==1 && history.at(1).m1==-300);
  assert(history.at(2).fault==3 && history.at(2).faultMotor==2);
  history.record(220,1,0,0,0,0);
  history.record(300,0,0,0,0,0);
  assert(history.oldest()==1 && history.end()==5);
  assert(history.resume(0)==1 && history.resume(99)==1 && history.resume(3)==3 && history.resume(5)==5);
  assert(history.at(4).at==300 && history.at(1).at==120);
  std::cout << "PASS signed PWM, carriage separation, fault metadata and ring cursor/overwrite\n";
}
