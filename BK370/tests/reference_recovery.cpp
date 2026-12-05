#include "Motion_host.h"
#include <cassert>
#include <iostream>
#include <string>
using namespace bk370;
void tick(MotorGroup& m,uint32_t now){clockMs=now;m.tick(now,true);}
void prepare(){clockMs=0;encoderCount[0]=encoderCount[1]=0;encoderOk[0]=encoderOk[1]=true;pwmOk=true;batteryAllowed=true;}
void mismatch(MotorGroup& m){
 tick(m,350); assert(m.zero(350));
 assert(m.jog(Direction::Right,350));tick(m,400);
 assert(!m.canZero(400) && !m.zero(400));
 encoderCount[0]=1100;tick(m,450); // ~0.59 m difference
 assert(m.fault==MotorFault::WheelMismatch && m.mode==Mode::Idle && !m.applied[0] && !m.applied[1]);
}
int main(){
 prepare(); MotorGroup m; m.begin(0,false);
 assert(!m.canZero(349)); mismatch(m);
 assert(!m.ready()&&!m.canZero(799)&&!m.zero(799));
 tick(m,800); assert(m.canZero(800));
 assert(!m.resetFault(1000)); // Old mismatch remains until re-referencing.
 encoderCount[1]=1;assert(!m.zero(1000)); // Fresh motion after published canZero.
 tick(m,1350); assert(m.zero(1350));
 assert(m.ready() && m.mode==Mode::Idle && !m.applied[0] && !m.applied[1]);
 assert(m.position==0 && m.target==0 && m.countFromReference(0)==0 && m.countFromReference(1)==0);
 assert(m.countsPerSecond[0]==0 && m.countsPerSecond[1]==0);
 assert(m.jog(Direction::Right,1350));tick(m,1400);
 encoderCount[0]+=1100;tick(m,1450);assert(m.fault==MotorFault::WheelMismatch); // Protection remains armed.
 std::cout<<"PASS mismatch, quiet window, fresh reads, reset, retrip\n";
 prepare(); MotorGroup error;error.begin(0,false);mismatch(error);tick(error,800);
 encoderOk[1]=false;assert(!error.zero(800));assert(error.faulted());
 encoderOk[1]=true;tick(error,801);assert(!error.canZero(1150));tick(error,1151);assert(error.zero(1151));
 std::cout<<"PASS read failure cannot be hidden by reference reset\n";
 prepare(); MotorGroup hard;hard.begin(0,false);tick(hard,350);assert(hard.zero(350));
 for(auto f:{MotorFault::EncoderRead,MotorFault::PwmOutput,MotorFault::Reversed}){
  hard.fault=f;assert(!hard.canZero(1000));assert(!hard.zero(1000));assert(hard.fault==f);
 }
 std::cout<<"PASS hardware and reversal faults are not cleared by zero\n";
 for(auto f:{MotorFault::NoFeedback,MotorFault::TargetNotReached,MotorFault::WheelMismatch}){
  hard.fault=f;hard.faultMotor=2;
  assert(hard.canZero(1000)&&hard.zero(1000));
  assert(hard.ready()&&hard.centered&&hard.faultMotor==0);
  assert(hard.countFromReference(0)==0&&hard.countFromReference(1)==0);
  assert(hard.mode==Mode::Idle&&!hard.applied[0]&&!hard.applied[1]);
 }
 std::cout<<"PASS recoverable motor faults permit a stationary reference reset\n";
 prepare();pwmOk=false;MotorGroup badPwm;badPwm.begin(0,false);tick(badPwm,350);
 assert(!badPwm.canZero(350)&&!badPwm.zero(350)&&!badPwm.ready());
 std::cout<<"PASS failed PWM initialization blocks re-reference\n";
 prepare();MotorGroup shared;shared.begin(-1,false);tick(shared,350);assert(shared.zero(350));
 shared.fault=MotorFault::WheelMismatch;assert(!shared.zero(700));
 assert(shared.clearReference(700));assert(shared.faulted()&&!shared.centered&&!shared.surveyed());
 assert(!shared.resetFault(1000));assert(shared.zero(1000));assert(shared.ready()&&!shared.surveyed());
 assert(shared.position==-SharedOuterM && !shared.startProgram(1,1000));
 std::cout<<"PASS shared cable requires explicit new edge and survey\n";
 prepare();Carriage<true> c;c.begin(0,false);clockMs=350;c.tick(350,true);
 Command z;z.op=Op::Zero;assert(c.execute(z,350));
 batteryAllowed=false;clockMs=700;c.tick(700,true);assert(c.status(700).canZero && !c.status(700).ready);
 assert(c.execute(z,700)); Command move;move.op=Op::Jog;move.direction=1;
 assert(!c.execute(move,700)); // Reference reset never overrides battery safety.
 std::cout<<"PASS battery interlock survives reference reset\n";
 prepare();MotorGroup wheel;wheel.begin(0,false);
 encoderCount[0]=120;encoderCount[1]=212;tick(wheel,20);tick(wheel,400);
 assert(wheel.zero(400));tick(wheel,420);
 const auto turn=llround(wheel.traceTicksPerTurn(0));
 assert(wheel.startWheelTest(0,420));
 tick(wheel,440);assert(wheel.applied[0]>0 && wheel.applied[1]==0);
 encoderCount[0]=120+turn;tick(wheel,460);
 assert(wheel.mode==Mode::WheelTest && !wheel.applied[0] && !wheel.applied[1]);
 tick(wheel,900);tick(wheel,920);assert(wheel.applied[0]<0 && wheel.applied[1]==0);
 encoderCount[0]=120;tick(wheel,940);tick(wheel,1400);
 assert(wheel.mode==Mode::Idle && !wheel.applied[0] && !wheel.applied[1]);
 assert(wheel.count[0]==120 && wheel.count[1]==212 && wheel.centered);
 assert(wheel.countFromReference(0)==0 && wheel.countFromReference(1)==0);
 assert(std::string(wheel.lastStopReason)=="wheel returned to starting count");
 std::cout<<"PASS single wheel outward and return without re-zeroing the encoders\n";
}
