#pragma once
#include <Arduino.h>
#include <atomic>
#include "Motion.h"
#include "As5600Reader.h"

namespace bk370 {
// Dedicated motor loop; HTTP never writes PWM.
class As5600Bench {
 public:
  struct Result {
    bool ready=false,active=false,powerReady=false,encoderReady=false,measurementValid=false;
    uint8_t motor=0,fault=0;
    int8_t direction=0;
    uint32_t run=0;
    int64_t counts[2]{},motorTicks=0,asTicks=0;
    float amps=0,volts=0,pwm=0;
    const char* message="Очікуємо живлення";
  };
  void begin(As5600Reader& sensor) {
    sensor_=&sensor;
    motors_.begin(0,false);
    battery_.begin();
    taskReady_=xTaskCreate(task,"as5600_bench",8192,this,2,nullptr)==pdPASS;
  }
  Result snapshot() {
    portENTER_CRITICAL(&lock_);const Result result=published_;portEXIT_CRITICAL(&lock_);
    return result;
  }
  bool busy() const {return busy_.load();}
  uint32_t request(unsigned motor,int direction) {
    if(motor>1||(direction!=1&&direction!=-1)||!taskReady_)return 0;
    uint32_t token=0;
    const uint32_t now=millis();
    portENTER_CRITICAL(&lock_);
    if(published_.ready&&!busy_.load()&&!stopRequested_.load()&&int32_t(now-stopAt_.load())>=500) {
      if(++nextRun_==0)++nextRun_;
      token=nextRun_;runId_.store(token);heartbeatAt_.store(now);
      requestedMotor_=motor;requestedDirection_=direction;pending_=true;
      busy_.store(true);published_.ready=false;
    }
    portEXIT_CRITICAL(&lock_);
    return token;
  }
  void heartbeat(uint32_t token) {
    if(token&&busy_.load()&&runId_.load()==token)heartbeatAt_.store(millis());
  }
  void stop(){stopAt_.store(millis());stopRequested_.store(true);}
 private:
  static constexpr uint32_t DeadlineMs=8000,HeartbeatMs=800;
  static void task(void* arg) {
    auto* self=static_cast<As5600Bench*>(arg);
    for(;;){self->service();vTaskDelay(pdMS_TO_TICKS(5)?pdMS_TO_TICKS(5):1);}
  }
  static bool fresh(const As5600Snapshot& s,uint32_t now) {
    return !s.initializing&&s.configVerified&&s.tracker.valid&&s.ioOk&&uint32_t(now-s.tracker.lastAt)<=As5600Tracker::MaxGapMs;
  }
  void finish(uint32_t now,const char* why,bool completed) {
    motors_.stop(now,why);
    result_.message=why;result_.active=false;
    result_.measurementValid=completed;
    finishedAt_=now;
  }
  void service() {
    const auto sensor=sensor_->snapshot();const uint32_t now=millis();
    battery_.tick(now);
    if(!limitSet_&&battery_.ready(now))limitSet_=battery_.setOverCurrentLimit(3.f,500);
    const bool power=limitSet_&&battery_.ready(now)&&battery_.millivolts>=10000;
    const bool valid=fresh(sensor,now);
    bool stopped=stopRequested_.exchange(false);
    bool pending=false;unsigned motor=0;int direction=0;uint32_t token=0;
    portENTER_CRITICAL(&lock_);
    if(pending_){pending=true;pending_=false;motor=requestedMotor_;direction=requestedDirection_;token=runId_.load();}
    portEXIT_CRITICAL(&lock_);
    if(result_.active) {
      if(stopped||stopRequested_.load())finish(now,"STOP",false);
      else if(!power)finish(now,"Захист INA226 / живлення",false);
      else if(!valid||sensor.tracker.epoch!=epoch_)finish(now,"Втрачено дані AS5600",false);
      else if(int32_t(now-heartbeatAt_.load())>=int32_t(HeartbeatMs))finish(now,"Втрачено зв’язок зі сторінкою",false);
      else if(now-startedAt_>=DeadlineMs)finish(now,"Перевищено час тесту",false);
      else if(fabsf(motors_.wheelMps(result_.motor-1))*3.6f>1.5f)finish(now,"Перевищено швидкість",false);
    }
    motors_.tick(now,power&&!stopRequested_.load());
    if(result_.active) {
      result_.motorTicks=motors_.count[result_.motor-1]-motorOrigin_;
      if(valid&&sensor.tracker.epoch==epoch_)result_.asTicks=sensor.tracker.ticks-asOrigin_;
      if(motors_.mode==Mode::Idle) {
        const bool ok=!motors_.faulted()&&!strcmp(motors_.lastStopReason,"single wheel turn settled")&&valid&&sensor.tracker.epoch==epoch_;
        finish(now,ok?"Один оберт завершено":motors_.lastStopReason,ok);
      }
    }
    if(pending) {
      result_.run=token;result_.motor=motor+1;result_.direction=direction;
      result_.motorTicks=result_.asTicks=0;result_.measurementValid=false;
      if(stopped||stopRequested_.load()||!power||!valid||int32_t(now-heartbeatAt_.load())>=int32_t(HeartbeatMs)||
         !motors_.startWheelTest(motor,now,direction,false)) {
        finish(now,"Старт відхилено: перевірте магніт, INA226, енкодери та нерухомість коліс",false);
      } else {
        result_.active=true;result_.message="Оберт…";startedAt_=now;
        motorOrigin_=motors_.count[motor];asOrigin_=sensor.tracker.ticks;epoch_=sensor.tracker.epoch;
      }
    }
    battery_.motorPwm(now,motors_.applied[0]||motors_.applied[1]);
    result_.powerReady=power;result_.encoderReady=motors_.ready();
    result_.fault=uint8_t(motors_.fault);
    result_.counts[0]=motors_.count[0];result_.counts[1]=motors_.count[1];
    result_.amps=battery_.amps;result_.volts=battery_.millivolts/1000.f;
    result_.pwm=result_.motor?fabsf(motors_.applied[result_.motor-1])*100.f/1023.f:0.f;
    result_.ready=!result_.active&&power&&valid&&motors_.wheelTestReady(now)&&now-finishedAt_>=350;
    portENTER_CRITICAL(&lock_);
    if(!result_.active&&!pending_)busy_.store(false);
    published_=result_;
    if(busy_.load())published_.ready=false;
    portEXIT_CRITICAL(&lock_);
  }
  As5600Reader* sensor_=nullptr;
  MotorGroup motors_{35};
  BatteryMonitor battery_;
  Result result_,published_;
  portMUX_TYPE lock_=portMUX_INITIALIZER_UNLOCKED;
  std::atomic<bool> busy_{false},stopRequested_{false};
  std::atomic<uint32_t> heartbeatAt_{0},runId_{0},stopAt_{0};
  uint32_t nextRun_=0,startedAt_=0,finishedAt_=0,epoch_=0;
  bool taskReady_=false,limitSet_=false,pending_=false;
  unsigned requestedMotor_=0;int requestedDirection_=0;
  int64_t motorOrigin_=0,asOrigin_=0;
};
}
