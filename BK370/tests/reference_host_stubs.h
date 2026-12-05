#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <initializer_list>
#include "Settings.h"
#include "MotorFeedback.h"
using std::max; using std::min; using std::isfinite;
template<class T> T constrain(T x, T a, T b) { return std::clamp(x,a,b); }
inline uint32_t clockMs=0;
inline uint32_t millis(){return clockMs;}
inline long random(long n){return n/2;}
inline long random(long a,long b){return (a+b)/2;}
constexpr int INPUT=0,OUTPUT=1,LOW=0;
inline void pinMode(int,int){}
inline int gpioDuty[64]{};
inline int failedPin=-1;
inline bool pwmOk=true;
inline void digitalWrite(int pin,int duty){gpioDuty[pin]=duty;}
inline bool ledcAttachChannel(int,int,int,int){return pwmOk;}
inline bool ledcWrite(int pin,int duty){if(!pwmOk||pin==failedPin)return false;gpioDuty[pin]=duty;return true;}
inline void ledcDetach(int){}
namespace bk370 {
// Actual fault values; simulated I/O only.
enum class MotorFault : uint8_t {None, EncoderRead, PwmOutput, NoFeedback, Reversed, WheelMismatch, TrackOverrun};
inline const char* motorFaultMessage(MotorFault){return "fault";}
inline void log(const char*,const char*,...){}
inline int64_t encoderCount[2]{};
inline bool encoderOk[2]{true,true};
struct Encoder {
 unsigned index=0;
 bool begin(const MotorSettings& cfg){index=cfg.pwmA==Motors[0].pwmA?0:1;return encoderOk[index];}
 bool read(int64_t& value) const {value=encoderCount[index];return encoderOk[index];}
};
enum class InaFailure : uint8_t {None,OverCurrent,LowVoltage,BusInvalid,CurrentInvalid,Stale,Locked};
struct InaPeaks {float interval=0,startup=0;uint16_t sequence=0;uint8_t flags=0;};
inline bool batteryAllowed=true;
struct BatteryMonitor {
 bool valid=true,locked=false,currentValid=true,overCurrent=false;
 uint16_t millivolts=12000; float amps=0,tripAmps=0; InaPeaks peaks;
 void begin(){} void tick(uint32_t){} void motorPwm(uint32_t,bool){}
 bool batteryLow() const{return false;}
 bool batteryCritical() const{return false;}
 uint16_t minBatchMv() const{return millivolts;}
 uint16_t voltageTripMv() const{return 0;}
 uint32_t sampleAge(uint32_t) const{return 0;}
 InaFailure failure(uint32_t) const{return batteryAllowed?InaFailure::None:InaFailure::Locked;}
 bool allowed(uint32_t) const{return batteryAllowed;}
 bool runningAllowed(uint32_t,bool) const{return batteryAllowed;}
 uint32_t currentAge(uint32_t) const{return 0;}
 uint32_t busAge(uint32_t) const{return 0;}
 bool ready(uint32_t) const{return batteryAllowed;}
 bool reset(uint32_t){return batteryAllowed;}
 bool setOverCurrentLimit(float){return true;}
 float overCurrentLimit() const{return MotorOverCurrentTripA;}
};
struct ServoOutput {
 uint8_t angle=0,selected=90,closedAngle=0; bool enabled=false;
 uint16_t openDwellMs=ServoOpenDwellMs,closedDwellMs=ServoClosedDwellMs;
 void begin(){} void off(){enabled=false;} void close(uint32_t){enabled=false;}
 bool configure(uint8_t,uint8_t){return true;} bool setCycleTiming(uint16_t,uint16_t){return true;}
 bool moving(uint32_t) const{return false;} bool cycling() const{return false;}
 bool hold(uint8_t,uint32_t,uint32_t){return true;} bool openPreset(uint8_t,bool,uint32_t){return true;}
 bool cycle(uint8_t,uint32_t){return true;} void tick(uint32_t){}
};
}
