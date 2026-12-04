"""Exercise production INA latch and Carriage interlock with mock hardware."""
from pathlib import Path
import tempfile
import subprocess
root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as d:
    tmp = Path(d)
    hw = (root / 'tests/reference_host_stubs.h').read_text()
    start = hw.index('enum class InaFailure')
    end = hw.index('struct ServoOutput', start)
    hw = hw[:start] + hw[end:]
    hw = hw.replace('bool cycle(uint8_t,uint32_t){return true;}', 'bool cycle(uint8_t,uint32_t){enabled=true;return true;}')
    hw += '''\nusing portMUX_TYPE=int;
#define portMUX_INITIALIZER_UNLOCKED 0
inline void portENTER_CRITICAL(int*){} inline void portEXIT_CRITICAL(int*){}
using TickType_t=uint32_t;
#define pdMS_TO_TICKS(x) (x)
constexpr int pdFALSE=0;
inline void xTaskCreate(void(*)(void*),const char*,int,void*,int,void*){}
inline void vTaskDelay(int){} inline TickType_t xTaskGetTickCount(){return 0;}
inline int xTaskDelayUntil(TickType_t*,TickType_t){return 1;}
'''
    (tmp / 'mock_hardware.h').write_text(hw)
    (tmp / 'Wire.h').write_text('''#pragma once
#include <cstdint>
struct WireMock {bool begin(int,int,int){return true;} void setTimeOut(int){} void beginTransmission(uint8_t){} void write(uint8_t){} int endTransmission(bool=true){return 0;} int requestFrom(uint8_t,uint8_t){return 2;} int read(){return 0;}};
inline WireMock Wire;
''')
    source = (root / 'src/BatteryMonitor.h').read_text().replace('#include "Hardware.h"', '#include "mock_hardware.h"')
    (tmp / 'Battery_host.h').write_text(source)
    (tmp / 'test.cpp').write_text('''#include "mock_hardware.h"
#include <atomic>
#include <cassert>
#include <iostream>
#define private public
#include "Battery_host.h"
#include "CarriageControl.h"
#undef private
using namespace bk370;
void sample(BatteryMonitor& b,uint32_t t,float amps,bool valid=true,bool clipped=false){
 clockMs=t; b.updateCurrentProtection(t,valid,clipped,amps);
 if(valid){b.batch_.busValid=true;b.batch_.busRaw=9600;b.batch_.peak=amps;b.batch_.clipped=clipped;
 if(!clipped){b.batch_.sum+=amps;++b.batch_.count;}}
}
int main(){
 BatteryMonitor voltage;
 assert(voltage.cutoffMv()==9000&&voltage.recoveryMv()==10200);
 assert(batteryChargePercent(9000)==0&&batteryChargePercent(12400)==100);
 sample(voltage,100,1.f);voltage.batch_.busRaw=8001;voltage.tick(100);
 assert(voltage.allowed(100)&&!voltage.batteryLow());
 sample(voltage,200,1.f);voltage.batch_.busRaw=8000;voltage.tick(200);
 assert(voltage.allowed(200)&&voltage.batteryLow()&&(voltage.peaks.flags&InaBatteryLow));
 sample(voltage,300,1.f);voltage.batch_.minBusRaw=7200;voltage.tick(300);
 assert(!voltage.allowed(300)&&voltage.failure(300)==InaFailure::LowVoltage);
 assert(voltage.voltageTripMv()==9000&&(voltage.peaks.flags&InaBatteryCritical));
 sample(voltage,400,1.f);voltage.batch_.busRaw=8159;voltage.tick(400);
 assert(voltage.batteryCritical()&&!voltage.reset(400));
 for(uint32_t t=500;t<2500;t+=100){sample(voltage,t,1.f);voltage.tick(t);assert(!voltage.allowed(t));}
 sample(voltage,2500,1.f);voltage.tick(2500);
 assert(voltage.allowed(2500)&&!voltage.batteryLow()&&!voltage.batteryCritical());
 sample(voltage,2600,8.f);voltage.batch_.busRaw=7200;voltage.tick(2600);
 for(uint32_t t=2700;t<=4700;t+=100){sample(voltage,t,1.f);voltage.tick(t);}
 assert(!voltage.batteryCritical()&&voltage.overCurrent&&!voltage.allowed(4700));
 std::cout<<"PASS 10 V warning, 9 V trip, 10.2 V recovery, overcurrent remains latched\n";
 BatteryMonitor missing;missing.tick(100);assert(missing.failure(100)==InaFailure::BusInvalid);
 missing.batch_.busValid=true;missing.batch_.busRaw=9600;missing.tick(200);assert(missing.failure(200)==InaFailure::CurrentInvalid);
 sample(missing,300,1.f);missing.tick(300);assert(missing.failure(1051)==InaFailure::Stale);
 std::cout<<"PASS bus/current/stale diagnostic separation\\n";
 BatteryMonitor b;
 sample(b,100,7.99975f);b.tick(100);assert(b.allowed(100));
 sample(b,102,8.0f);assert(!b.allowed(102));
 sample(b,104,2.f);b.tick(104);assert(b.overCurrent&&b.locked&&b.tripAmps==8.f);
 sample(b,600,2.f);b.tick(600);assert(!b.reset(600));
 sample(b,1200,2.f);b.tick(1200);assert(b.overCurrent&&!b.allowed(1200));
 sample(b,1201,0,false);assert(!b.reset(1201));
 sample(b,1202,2.f);b.tick(1202);assert(!b.reset(1202));
 sample(b,1800,2.f);b.tick(1800);assert(b.reset(1800));assert(b.allowed(1800)&&!b.overCurrent&&b.tripAmps==0);
 sample(b,1802,-8.f);b.tick(1802);assert(b.overCurrent&&!b.allowed(1802));
 BatteryMonitor clipped;sample(clipped,100,8.19175f,true,true);clipped.tick(100);assert(clipped.overCurrent&&!clipped.allowed(100));
 std::cout<<"PASS 7.99975 A allowed; 8.000 A and clipped trip immediately; invalid recovery blocked; manual reset only\\n";
 Carriage<true> c;clockMs=0;c.begin(0,false);sample(c.battery,350,2.f);c.tick(350,true);
 Command zero;zero.op=Op::Zero;assert(c.execute(zero,350));
 Command start;start.op=Op::Start;start.speed=5;assert(c.execute(start,350));assert(c.servo.enabled);
 for(uint32_t t=360;t<=500;t+=10){sample(c.battery,t,2.f);c.tick(t,true);}
 assert(c.motors.mode!=Mode::Idle&&c.motors.applied[0]&&c.motors.applied[1]);
 sample(c.battery,502,8.f);c.tick(502,true);
 assert(c.motors.mode==Mode::Idle&&!c.servo.enabled&&c.motors.applied[0]==0&&c.motors.applied[1]==0);
 for(auto& cfg:Motors)assert(!gpioDuty[cfg.pwmA]&&!gpioDuty[cfg.pwmB]);
 assert(c.status(502).overCurrent&&!c.execute(start,503));
 sample(c.battery,1000,1.f);c.tick(1000,true);sample(c.battery,1600,1.f);c.tick(1600,true);assert(c.status(1600).overCurrent);
 Command reset;reset.op=Op::Reset;assert(c.execute(reset,1600));assert(c.motors.mode==Mode::Idle&&!c.servo.enabled);
 assert(c.execute(start,1600));
 sample(c.battery,1700,2.f);c.battery.batch_.busRaw=7200;c.tick(1700,true);
 assert(c.motors.mode==Mode::Idle&&!c.servo.enabled&&c.motors.applied[0]==0&&c.motors.applied[1]==0);
 Command servo;servo.op=Op::Servo;servo.direction=1;
 assert(!c.execute(servo,1700)&&!c.execute(start,1700)&&!c.execute(zero,1700));
 for(uint32_t t=1800;t<=3800;t+=100){sample(c.battery,t,1.f);c.tick(t,true);}
 assert(c.motors.mode==Mode::Idle&&!c.servo.enabled&&!c.status(3800).locked);
 assert(c.motors.maxPwm==100);Carriage<false> noIna;assert(noIna.motors.maxPwm==35);
 std::cout<<"PASS running program cancelled; both motor outputs zero; servo off; no auto restart; monitored/full and unmonitored caps\\n";
}
''')
    subprocess.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-I',str(tmp),'-I',str(root/'src'),str(tmp/'test.cpp'),'-o',str(tmp/'test')],check=True)
    subprocess.run([str(tmp/'test')],check=True)
