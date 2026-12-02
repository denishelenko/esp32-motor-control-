#include "SpeedProfile.h"
#include "RunSummary.h"
#include "DriveDiagnostics.h"
#include "Settings.h"
#include <cassert>
#include <iostream>
using namespace bk370;
int main(){
  MotionTuning t;
  assert(t.valid() && t.holdDm==1 && t.accelDm==15 && t.accelShare==33 && t.brakeShare==33);
  assert(MaxMotorOverCurrentTripA==8 && MotorOverCurrentTripA==8);
  for(float length:{.1f,.3f,1.f,2.f,5.f,10.f,20.f}){
    const auto z=motionZones(length,1.5f,t);
    assert(z.hold+z.accel<=length*.33f+.0001f && z.brake<=length*.33f+.0001f);
    assert(length-z.hold-z.accel-z.brake>=length*.34f-.0001f);
    for(float requested:{1.f,2.f,5.f,7.5f,10.f,15.f,20.f,25.f}){
      const float v=plannedCruise(requested/3.6f,2.f/3.6f,1.f/3.6f,z,t,.015f);
      assert(v<=requested/3.6f+.00001f && v>=0);
      // For a viable motion, the approach setpoint stays at the planned peak until the brake zone.
      if(z.brake>.015f){
        assert(std::fabs(tunedEnd(v,1.f/3.6f,z.brake+.001f,z,t,.015f)-v)<.0001f);
        assert(std::fabs(tunedEnd(v,1.f/3.6f,z.brake,z,t,.015f)-v)<.0001f);
      }
      float prev=v;
      for(int n=1000;n>=0;--n){
        float d=z.brake*n/1000.f;
        float x=tunedEnd(v,1.f/3.6f,d,z,t,.015f);
        assert(x>=0 && x<=prev+.0001f);
        assert(x*x<=2*t.decelDkmh/36.f*std::max(0.f,d-.015f)+.0001f);
        prev=x;
      }
      assert(tunedEnd(v,1.f/3.6f,.015f,z,t,.015f)==0);
    }
  }
  auto z=motionZones(5,1.5f,t); assert(std::fabs(z.hold-.1f)<.001f&&std::fabs(z.accel-1.5f)<.001f&&std::fabs(z.brake-1.5f)<.001f);
  std::cout<<"PASS 56 distance/speed combinations, reserved cruise, no early planned braking, monotone stop envelope\n";
  t.accelShare=25;t.brakeShare=40;assert(t.valid());z=motionZones(2,1.5f,t);assert(std::fabs(z.hold+z.accel-.5f)<.001f&&std::fabs(z.brake-.8f)<.001f);
  t.accelShare=60;t.brakeShare=40;assert(!t.valid());
  DriveDiagnostics d;int16_t pwm[2]={100,100};
  assert(!d.update(100,1,pwm,0,.1f));assert(!d.update(349,1,pwm,0,.1f));assert(d.update(350,1,pwm,0,.1f)==1);assert(!d.update(600,1,pwm,0,.1f));
  assert(!d.update(601,1,pwm,.1f,.1f));pwm[0]=pwm[1]=-100;
  assert(!d.update(700,-1,pwm,-.1f,0));assert(d.update(950,-1,pwm,-.1f,0)==2);d.reset();pwm[1]=0;assert(!d.update(1300,-1,pwm,-.1f,0));
  std::cout<<"PASS persistent advisory in both directions, no PWM no warning\n";
  RunSummary r; float speed[2]={4,6},rpm[2]={300,400},duty[2]={25,35},cap[2]={35,50};
  r.update(100,true,true,true,speed,rpm,duty,cap,5,0,0);
  assert(r.active&&r.peakMean==5&&r.pwmAtPeak[1]==35&&r.rpmAtPeak[0]==300);
  r.current(100,3.8f,false); speed[0]=1;speed[1]=2;duty[0]=35;duty[1]=48;
  r.update(200,true,true,true,speed,rpm,duty,cap,3,0,0);
  assert(r.peakMean==5&&r.pwmAtPeak[0]==25&&r.peakPwm[0]==35&&r.peakUse[0]==100);
  r.update(300,false,true,true,speed,rpm,duty,cap,0,3,2);r.current(300,8.19f,true);
  assert(!r.active&&r.seen&&r.fault==3&&r.faultMotor==2&&r.clipped&&r.peakCurrent>8);
  r.update(400,false,true,true,speed,rpm,duty,cap,0,0,0);r.current(400,9,false);assert(r.peakCurrent<9);
  r.update(500,true,false,false,speed,rpm,duty,cap,1,0,0);assert(r.active&&!r.speedValid&&!r.currentValid&&r.samples==1);r.lost();assert(r.incomplete&&!r.active);
  std::cout<<"PASS same-sample speed/PWM/RPM, peak current, reset and disconnect\n";
}
