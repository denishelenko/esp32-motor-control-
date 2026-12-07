#include "Motion_host.h"
#include "SharedUiState.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace bk370;
void tick(MotorGroup& m,uint32_t now){clockMs=now;m.tick(now,true);}
void prepare(){clockMs=0;encoderCount[0]=encoderCount[1]=0;encoderOk[0]=encoderOk[1]=true;pwmOk=true;failedPin=-1;batteryAllowed=true;std::fill(std::begin(gpioDuty),std::end(gpioDuty),0);}
void center(MotorGroup& m){m.begin(0,false);tick(m,350);assert(m.zero(350));}
void pins(int dir){
 for(unsigned i=0;i<2;++i){const auto& cfg=Motors[i];assert(gpioDuty[cfg.pwmA]>=0&&gpioDuty[cfg.pwmB]>=0);assert(!(gpioDuty[cfg.pwmA]&&gpioDuty[cfg.pwmB]));if(dir>0)assert(gpioDuty[cfg.pwmB]==0);if(dir<0)assert(gpioDuty[cfg.pwmA]==0);if(!dir)assert(!gpioDuty[cfg.pwmA]&&!gpioDuty[cfg.pwmB]);}
}
void healthyDirection(Direction dir){
 prepare();MotorGroup m;center(m);assert(m.jog(dir,350));
 int powered=0;for(uint32_t t=360;t<=2300;t+=10){
  if((t-360)%160==0)assert(m.jog(dir,t));
  for(int i=0;i<2;i++)if(m.applied[i])encoderCount[i]+=int8_t(dir);
  tick(m,t);pins(int8_t(dir));assert(!m.faulted());if(m.applied[0]&&m.applied[1])powered++;
 }
 assert(powered>100);m.stop(2310,"test");pins(0);
}
int main(){
 for(auto dir:{Direction::Left,Direction::Right})healthyDirection(dir);
 std::cout<<"PASS production MotorGroup.h left/right, both PWM legs, feedback and stop\n";
 for(auto dir:{Direction::Left,Direction::Right}){
  prepare();MotorGroup m;center(m);assert(m.jog(dir,350));
  for(uint32_t t=360;t<=2300&&!m.faulted();t+=10){
   if((t-360)%160==0)assert(m.jog(dir,t));
   if(m.applied[0])encoderCount[0]+=int8_t(dir);
   tick(m,t);
  }
  assert(m.fault==MotorFault::NoFeedback&&m.faultMotor==2);pins(0);assert(!m.canZero(clockMs+500));
  const uint32_t resetAt=clockMs+600;tick(m,resetAt);assert(m.resetFault(resetAt));assert(m.ready());pins(0);
 }
 std::cout<<"PASS M2 stall in each direction, fault persists, explicit reset does not restart\n";
 for(auto dir:{Direction::Left,Direction::Right}){
  prepare();MotorGroup m;center(m);assert(m.jog(dir,350));
  for(uint32_t t=360;t<=2300&&!m.faulted();t+=10){
   if((t-360)%160==0)assert(m.jog(dir,t));
   if(m.applied[0])encoderCount[0]+=int8_t(dir);
   if(m.applied[1])encoderCount[1]-=int8_t(dir);
   tick(m,t);
  }
  assert(m.fault==MotorFault::Reversed&&m.faultMotor==2);pins(0);
 }
 std::cout<<"PASS wrong M2 encoder sign in both directions produces Reversed, not NoFeedback\n";
 prepare();MotorGroup deadman;center(deadman);assert(deadman.jog(Direction::Right,350));
 for(uint32_t t=360;t<=860;t+=10){if(deadman.applied[0]){++encoderCount[0];++encoderCount[1];}tick(deadman,t);}
 assert(deadman.mode==Mode::Idle&&!deadman.faulted());pins(0);
 std::cout<<"PASS jog release timeout leaves both legs LOW without false feedback fault\n";

 prepare();MotorGroup rev;center(rev);assert(rev.jog(Direction::Right,350));
 for(uint32_t t=360;t<=550;t+=10){if(t==520)assert(rev.jog(Direction::Right,t));if(rev.applied[0]){encoderCount[0]++;encoderCount[1]++;}tick(rev,t);}
 assert(rev.applied[0]>0);assert(rev.jog(Direction::Left,550));pins(0);
 for(uint32_t t=560;t<=1000;t+=10){if(t<=650){encoderCount[0]++;encoderCount[1]++;}if(t%160==0)assert(rev.jog(Direction::Left,t));tick(rev,t);pins(0);}
 for(uint32_t t=1010;t<=1080;t+=10){if(rev.applied[0]){encoderCount[0]--;encoderCount[1]--;}tick(rev,t);pins(-1);}
 assert(rev.applied[0]<0&&rev.applied[1]<0&&!rev.faulted());
 std::cout<<"PASS reversal waits until 350 ms of encoder quiet; opposite leg stays low\n";
 prepare();MotorGroup fail;center(fail);failedPin=Motors[1].pwmB;assert(fail.jog(Direction::Left,350));
 for(uint32_t t=360;t<=500&&!fail.faulted();t+=10)tick(fail,t);
 assert(fail.fault==MotorFault::PwmOutput&&fail.faultMotor==2);pins(0);
 std::cout<<"PASS simulated M2 GPIO write failure differs from no feedback\n";
 prepare();MotorGroup mismatch;center(mismatch);encoderCount[0]=1100;assert(!mismatch.jog(Direction::Right,351));assert(mismatch.fault==MotorFault::WheelMismatch);pins(0);
 std::cout<<"PASS fresh encoder mismatch rejected before any motor power\n";
 MotorFeedbackCheck f;int64_t progress=99;
 f.update(1,0,100);assert(!f.sample(0,1100,progress));
 f.update(80,0,1100);assert(!f.sample(0,1699,progress));
 assert(f.sample(0,1700,progress)&&progress==0);
 f.reset();f.update(100,0,2000);assert(!f.sample(0,2899,progress));assert(f.sample(0,2900,progress)&&progress==0);
 f.reset();f.update(100,0,3000);assert(!f.sample(2,3100,progress));assert(f.motionSeen());
 f.update(0,2,3300);assert(!f.sample(2,3400,progress));f.update(100,2,3400);
 assert(!f.sample(2,3699,progress));assert(f.sample(2,3700,progress)&&progress==0);
 f.reset();f.update(-100,0,4000);assert(!f.sample(1,4040,progress));assert(!f.sample(4,4080,progress));
 assert(!f.sample(4,4159,progress));assert(f.sample(4,4160,progress)&&progress<0);
 f.reset();f.update(100,0,UINT32_MAX-100);assert(!f.sample(0,798,progress));assert(f.sample(0,799,progress)&&progress==0);
 SpeedCapGuard cap;assert(cap.update(.70f,.70f,1.f,.02f)==1.f);
 assert(cap.update(1.f,.90f,1.f,.02f)==0.f&&cap.held());
 assert(cap.update(.90f,.85f,1.f,.02f)==0.f);
 assert(cap.update(.79f,.84f,1.f,.02f)>0.f&&!cap.held()&&cap.targetScale()<.65f);
 assert(cap.update(.1f,.1f,0.f,.02f)==0.f);
 std::cout<<"PASS feedback supervision, short PWM interruptions, reversal, rollover and cap hysteresis\n";
 for(auto &cfg:Carriage2Motors)for(int command:{-123,0,123}){
  std::vector<std::pair<int,int>> writes;
  assert(writeDirectionalPwm(cfg,command,[&](int pin,int duty){writes.emplace_back(pin,duty);return true;}));
  assert(writes.size()==2&&writes[0].second==0&&writes[1].second==std::abs(command));
  if(command)assert(writes[1].first==((cfg.reverseMotor?-command:command)>0?cfg.pwmA:cfg.pwmB));
 }
 std::vector<int> cleared;
 assert(!writeDirectionalPwm(Motors[1],0,[&](int pin,int){cleared.push_back(pin);return pin!=Motors[1].pwmA;}));assert(cleared.size()==2);
 std::cout<<"PASS remote reverseMotor mapping and both zero writes attempted on error\n";
 // Test production profile and compact units.
 MotionTuning tune;const float cruise=5.f/3.6f,start=2.f/3.6f,finish=1.f/3.6f;
 const auto zones=motionZones(10,1.5f,tune);
 assert(std::fabs(tunedStart(cruise,start,0,.5f,zones,tune)-start)<.0001f);
 assert(std::fabs(tunedStart(cruise,start,.1f,3,zones,tune)-start)<.0001f);
 assert(std::fabs(tunedStart(cruise,start,1.6f,3,zones,tune)-cruise)<.0001f);
 auto end=[&](float d){return tunedEnd(cruise,finish,d,zones,tune,FinalBrakeM);};
 float prev=cruise;
 for(int cm=300;cm>=0;--cm){float v=end(cm/100.f);assert(v>=0&&v<=prev+.00001f);prev=v;}
 assert(end(FinalBrakeM)==0);
 assert(tunedEnd(25.f/3.6f,finish,1.5f,zones,tune,FinalBrakeM)<25.f/3.6f);
 const auto shortZones=motionZones(2,1.5f,tune);
 assert(std::fabs(shortZones.hold+shortZones.accel-.66f)<.0001f);
 assert(std::fabs(shortZones.brake-.66f)<.0001f);
 assert(2-shortZones.hold-shortZones.accel-shortZones.brake>.67f);
 assert(shortZones.final<shortZones.brake);
 assert(presetCode(0)==-1 && DefaultSpeedPreset==5);
 assert(presetCode(7.5f)==75&&presetKmh(75)==7.5f&&presetCode(7.4f)==-1);
 assert(presetCode(1)==-1 && presetCode(2)==-1 && presetCode(25)==-1);
 assert(!speedPreset(1) && !speedPreset(2) && !speedPreset(25));
 assert(presetCode(5)==5 && presetCode(10)==10 && presetCode(15)==15 && presetCode(20)==20);
 assert(DefaultStartSpeedDkmh==20 && DefaultFinishSpeedDkmh==20);
 assert(std::fabs(jogStart(ManualJogMaxMps,200)-3.f/3.6f)<.0001f);
 assert(jogStart(UnreferencedJogMaxMps,1000)<=UnreferencedJogMaxMps);
 assert(jogStart(SharedJogMaxMps,1000)<=SharedJogMaxMps);
 assert(jogStart(ManualJogMaxMps,0)==0.f);
 for(float length:{.5f,1.f,2.f,5.f,10.f,20.f}) {
  const float req=20.f/3.6f;
  const auto plan=travelPlan(length,1.5f,req,3.5f/3.6f,3.f/3.6f,tune,.015f);
  assert(plan.peak>=0.f&&plan.peak<=req);
  assert(travelStart(plan.peak,3.5f/3.6f,length,10.f,plan.zones,tune)==plan.peak); // Legacy spatial profile.
  for(int n=0;n<=100;++n){const float d=length*n/100.f;const float v=travelEnd(plan.peak,3.f/3.6f,d,plan.zones,tune,.015f);assert(v>=0.f&&v<=plan.peak&&v*v<=2.f*(tune.decelDkmh/36.f)*std::max(0.f,d-.015f)+.0001f);}
 }
 float slowIntegral=0.f,fastIntegral=0.f;
 const float slowDuty=wheelDuty(1.f,0.f,.22f,.9f,1.f,0.f,.01f,0.f,.01f,slowIntegral);
 const float fastDuty=wheelDuty(1.f,0.f,.22f,.9f,1.f,0.f,.01f,0.f,.01f,fastIntegral,.25f,INFINITY,TravelDutyRisePerSecond);
 assert(fastDuty>slowDuty && fastDuty<=TravelDutyRisePerSecond*.01f+.0001f);
 WheelBalance balance;for(int n=0;n<20;++n)balance.updateLinear(.7f,.4f,.05f,.3f);
 assert(balance.trim(0)>0&&balance.trim(0)<=.3f&&balance.trim(1)==0);
 balance.reset();for(int n=0;n<20;++n)balance.updateLinear(.2f,.7f,.05f,.3f);
 assert(balance.trim(1)>0&&balance.trim(0)==0);
 float integral=0;float duty=0;
 for(int n=0;n<100;++n)duty=wheelDuty(start,0,.22f,.1f,.45f,0,.01f,duty,.01f,integral);
 assert(duty>.40f&&duty<=.45f);
 assert(wheelDuty(0,0,.22f,0,.45f,0,.01f,duty,.01f,integral)==0);
 std::cout<<"PASS tuned zones, short path, 7.5 km/h, linear balance, bounded startup duty\n";
 // Illustrative plant: two different gains and friction; not a BK370 physical model.
 WheelBalance coupled; float velocity[2]{}, output[2]{}, sums[2]{};
 for(int step=0;step<400;++step){
  coupled.updateLinear(velocity[0],velocity[1],.05f,.5f);
  for(unsigned i=0;i<2;++i){
   output[i]=wheelDuty(.6f,velocity[i],.22f,.6f/5.3f,.65f,coupled.trim(i),.05f,output[i],.05f,sums[i]);
   const float gain=i==0?4.5f:3.2f;
   const float steady=std::max(0.f,gain*output[i]-(i==0?.08f:.18f));
   velocity[i]+=.05f/.3f*(steady-velocity[i]);
   assert(output[i]>=0&&output[i]<=.65001f);
  }
 }
 assert(std::fabs(velocity[0]-velocity[1])<.08f);
 assert(std::fabs(velocity[0]-.6f)<.1f&&std::fabs(velocity[1]-.6f)<.1f);
 std::cout<<"PASS illustrative unequal-load plant: both wheels settle near common setpoint within duty cap\n";

 prepare();MotorGroup uphill;center(uphill);assert(uphill.setSpeedProfile(20,10,1.5f));
 assert(uphill.setSpeedProfile(10,20,1.5f));assert(uphill.setSpeedProfile(20,10,1.5f));assert(!uphill.setSpeedProfile(20,10,.1f));
 assert(uphill.moveTo(.45f,350));assert(!uphill.setSpeedProfile(25,10,1.5f));
 int maxDuty=0;
 for(uint32_t t=360;t<=4350;t+=10){
  if(uphill.applied[0])++encoderCount[0];
  if(uphill.applied[1])++encoderCount[1];
  tick(uphill,t);assert(!uphill.faulted());maxDuty=std::max(maxDuty,int(uphill.applied[0]));
 }
 assert(maxDuty>int(.35f*1023)&&maxDuty<=int(DriverPwmCeilingPercent/100.f*1023));
 uphill.stop(4360,"test");pins(0);
 std::cout<<"PASS slow synthetic wheel feedback exceeds old 35% cap: "<<100.f*maxDuty/1023.f<<"%\n";
 prepare();MotorGroup approach;center(approach);assert(approach.moveTo(.3f,350));
 for(uint32_t t=360;t<=550;t+=10)tick(approach,t);
 const int64_t nearTarget=std::llround(.288f*NominalCountsPerWheel/(WheelCircumferenceMm/1000.0f));
 encoderCount[0]=encoderCount[1]=nearTarget;tick(approach,560);pins(0);
 for(uint32_t t=570;t<=1200;t+=10){tick(approach,t);pins(0);}
 assert(approach.mode==Mode::Idle&&!approach.faulted());
 std::cout<<"PASS normal target near stop: no brake-and-restart creep\n";
 // Directional integer target and quiet short stop.
 assert(directedGoalTick(3721.497,1)==3721);
 assert(directedGoalTick(-3721.497,-1)==-3721);
 const float steps[2]{.0005f,.0005f};
 const int64_t counts[2]{100,101}, negative[2]{-100,-101};
 const double offset=100.75*double(steps[0]);
 auto e=positionTickError(offset,1,counts,steps,-1);
 assert(e.actualM>0 && e.controlM==0);
 auto reverse=positionTickError(-offset,-1,negative,steps,-1);
 assert(reverse.actualM>0 && reverse.controlM==0);
 const float unequal[2]{.0005f,.0006f};
 const int64_t unequalCounts[2]{100,83};
 auto mixed=positionTickError(.0501,1,unequalCounts,unequal,-1);
 assert(mixed.actualM>0 && mixed.controlM==0);
 for (auto dir:{Direction::Left,Direction::Right}) {
   prepare();MotorGroup m;center(m);
   const int sign=int8_t(dir);
   assert(m.moveTo(sign*.3f,350));
   for(uint32_t t=360;t<=550;t+=10)tick(m,t);
   const int64_t near=std::llround(.282f*m.traceCountsPerM(0));
   encoderCount[0]=encoderCount[1]=sign*near;
   for(uint32_t t=560;t<=1200;t+=10)tick(m,t);
   assert(m.mode==Mode::Idle&&!m.faulted());
   assert(std::string(m.lastStopReason)=="at target, wheels stopped");
   assert(sign*m.position<=.3f);
   pins(0);
 }
 std::cout<<"PASS integer goals and quiet 18 mm short stop in both directions\n";
 SharedUiState ui;assert(ui.selected==1);assert(ui.set(1,SharedUiState::Start,2.5f));assert(ui.drafts[0].has(SharedUiState::Start)&&!ui.drafts[1].has(SharedUiState::Start));assert(MotorOverCurrentTripA == 8.0f);assert(ui.set(2,SharedUiState::CurrentA,8));assert(!ui.set(2,SharedUiState::CurrentA,8.1f));assert(!ui.set(2,SharedUiState::CurrentA,10));assert(ui.set(1,SharedUiState::AccelShare,33));assert(ui.set(1,SharedUiState::BrakeShare,33));assert(!ui.set(1,SharedUiState::AccelShare,71));assert(!ui.set(2,SharedUiState::CurrentA,.4f));assert(!ui.set(1,SharedUiState::RampCm,NAN));assert(!ui.set(0,SharedUiState::Start,2.0f));assert(!ui.set(1,SharedUiState::ClosedMs,123));
 ui.reconcile(1,SharedUiState::Start,2.0f);assert(ui.drafts[0].has(SharedUiState::Start));ui.reconcile(1,SharedUiState::Start,2.5f);assert(!ui.drafts[0].has(SharedUiState::Start));
 MotionLease lease;lease.heartbeat(7,100);assert(lease.owner==MotionLease::None);assert(lease.acquire(8,200));assert(!lease.acquire(7,201));lease.heartbeat(7,1400);assert(lease.expired(1700));lease.heartbeat(8,1600);assert(!lease.expired(1700));assert(lease.disconnected(8)&&!lease.disconnected(7));lease.release();assert(lease.acquire(7,1700));
 CalibrationUiState cal;const auto initial=cal.revision;assert(cal.set(CalibrationUiState::Motors,3,false));assert(cal.revision==initial+1);assert(!cal.set(CalibrationUiState::Speed,101,false));assert(!cal.set(CalibrationUiState::Speed,10,true));assert(cal.set(CalibrationUiState::SettingsOpen,1,true));assert(cal.set(CalibrationUiState::TicksM2,409.25,false));assert(cal.values[CalibrationUiState::TicksM2]==409.25);
 std::cout<<"PASS shared drafts, validation, viewer heartbeat, operator lease and calibration revision\n";
}
