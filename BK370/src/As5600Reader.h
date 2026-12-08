#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "As5600Tracker.h"
#include "As5600Config.h"

namespace bk370 {
constexpr uint8_t As5600Sda=10,As5600Scl=11,As5600Address=0x36;
struct As5600Snapshot {
  As5600Tracker tracker;
  bool busReady=false,ioOk=false,statusOk=false,rawOk=false;
  bool initializing=false,configVerified=false,configBeforeOk=false,configAfterOk=false;
  uint8_t status=0,agc=0;
  uint16_t magnitude=0,rawLive=0,configBefore=0,configAfter=0;
  bool diagnosticsOk=false;
  uint32_t errors=0,diagnosticErrors=0,configErrors=0,initCount=0,polls=0,lastPollAt=0;
};
class As5600Reader {
 public:
  bool begin() {
    snapshot_.initializing=true;pending_=true;
    taskReady_=xTaskCreate(task,"as5600",4096,this,1,nullptr)==pdPASS;
    if(!taskReady_){snapshot_.initializing=false;pending_=false;}
    return taskReady_;
  }
  As5600Snapshot snapshot() {
    portENTER_CRITICAL(&lock_);const auto s=snapshot_;portEXIT_CRITICAL(&lock_);
    return s;
  }
  bool requestReinit() {
    bool accepted=false;
    portENTER_CRITICAL(&lock_);
    if(taskReady_&&!snapshot_.initializing) {
      snapshot_.initializing=true;snapshot_.configVerified=false;
      snapshot_.tracker.invalidate();snapshot_.ioOk=false;
      snapshot_.statusOk=snapshot_.rawOk=snapshot_.diagnosticsOk=false;
      pending_=true;accepted=true;
    }
    portEXIT_CRITICAL(&lock_);
    return accepted;
  }
 private:
  static void task(void* arg) {
    auto* self=static_cast<As5600Reader*>(arg);
    for(;;) {
      if(self->takeReinit())self->initialize();
      if(self->busReady_)self->sample();
      vTaskDelay(pdMS_TO_TICKS(10)?pdMS_TO_TICKS(10):1);
    }
  }
  bool takeReinit() {
    portENTER_CRITICAL(&lock_);const bool pending=pending_;pending_=false;portEXIT_CRITICAL(&lock_);
    return pending;
  }
  static bool read(uint8_t reg,uint8_t* out,uint8_t size) {
    Wire1.beginTransmission(As5600Address);Wire1.write(reg);
    if(Wire1.endTransmission(false)!=0)return false;
    if(Wire1.requestFrom(As5600Address,size)!=size) {
      while(Wire1.available())Wire1.read();
      return false;
    }
    for(uint8_t i=0;i<size;++i){const int v=Wire1.read();if(v<0)return false;out[i]=uint8_t(v);}
    return true;
  }
  static bool readWord(uint8_t reg,uint16_t& value) {
    uint8_t bytes[2]{};
    if(!read(reg,bytes,2))return false;
    value=uint16_t((uint16_t(bytes[0])<<8)|bytes[1]);return true;
  }
  static bool writeConf(uint16_t value) {
    // Only volatile CONF; never touch BURN (0xFF).
    Wire1.beginTransmission(As5600Address);
    Wire1.write(uint8_t(0x07));Wire1.write(uint8_t(value>>8));Wire1.write(uint8_t(value));
    return Wire1.endTransmission()==0;
  }
  void initialize() {
    // Wire1 belongs to this task; INA226 uses Wire.
    if(busReady_)Wire1.end();
    busReady_=Wire1.begin(As5600Sda,As5600Scl,100000);
    uint16_t before=0,after=0;
    bool beforeOk=false,afterOk=false,verified=false;
    if(busReady_) {
      Wire1.setTimeOut(4);delay(20);
      beforeOk=readWord(0x07,before);
      if(beforeOk) {
        const uint16_t target=as5600NormalConf(before);
        const bool wrote=(before&As5600ConfMask)==target||writeConf(target);
        delay(10);
        afterOk=readWord(0x07,after);
        verified=wrote&&afterOk&&as5600ConfVerified(before,after);
      }
    }
    portENTER_CRITICAL(&lock_);
    snapshot_.busReady=busReady_;snapshot_.initializing=false;
    snapshot_.configBefore=before;snapshot_.configAfter=after;
    snapshot_.configBeforeOk=beforeOk;snapshot_.configAfterOk=afterOk;
    snapshot_.configVerified=verified;++snapshot_.initCount;
    if(!verified)++snapshot_.configErrors;
    portEXIT_CRITICAL(&lock_);
  }
  void sample() {
    // Explicit register pointers; diagnostic failures are independent.
    uint8_t status=0,agc=0;uint16_t angle=0,magnitude=0;
    const bool statusOk=read(0x0B,&status,1);
    const bool angleOk=readWord(0x0C,angle);
    const bool agcOk=read(0x1A,&agc,1);
    const bool magnitudeOk=readWord(0x1B,magnitude);
    const bool ok=statusOk&&angleOk;
    const uint32_t now=millis();
    portENTER_CRITICAL(&lock_);
    if(!snapshot_.initializing) {
      snapshot_.ioOk=ok;snapshot_.statusOk=statusOk;snapshot_.status=status;
      snapshot_.rawOk=angleOk;snapshot_.rawLive=angle&0x0FFF;
      snapshot_.diagnosticsOk=agcOk&&magnitudeOk;
      snapshot_.agc=agc;snapshot_.magnitude=magnitude&0x0FFF;
      ++snapshot_.polls;snapshot_.lastPollAt=now;
      if(!ok)++snapshot_.errors;
      if(!snapshot_.diagnosticsOk)++snapshot_.diagnosticErrors;
      snapshot_.tracker.observe(snapshot_.rawLive,now,ok&&snapshot_.configVerified&&(status&0x38)==0x20);
    }
    portEXIT_CRITICAL(&lock_);
  }
  portMUX_TYPE lock_=portMUX_INITIALIZER_UNLOCKED;
  As5600Snapshot snapshot_;
  bool taskReady_=false,pending_=false,busReady_=false;
};
}
