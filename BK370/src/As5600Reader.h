#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "As5600Tracker.h"

namespace bk370 {
constexpr uint8_t As5600Sda=10,As5600Scl=11,As5600Address=0x36;
struct As5600Snapshot {
  As5600Tracker tracker;
  bool busReady=false,ioOk=false;
  uint8_t status=0,agc=0;
  uint16_t magnitude=0;
  bool diagnosticsOk=false;
  uint32_t errors=0;
};
class As5600Reader {
 public:
  bool begin() {
    if(!Wire1.begin(As5600Sda,As5600Scl,100000))return false;
    Wire1.setTimeOut(4);
    snapshot_.busReady=true;
    if(xTaskCreate(task,"as5600",3072,this,1,nullptr)!=pdPASS) {
      snapshot_.busReady=false;return false;
    }
    return true;
  }
  As5600Snapshot snapshot() {
    portENTER_CRITICAL(&lock_);const auto s=snapshot_;portEXIT_CRITICAL(&lock_);
    return s;
  }
 private:
  static void task(void* arg) {
    auto* self=static_cast<As5600Reader*>(arg);
    for(;;){self->sample();vTaskDelay(pdMS_TO_TICKS(10)?pdMS_TO_TICKS(10):1);}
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
  void sample() {
    // Read only: STATUS and RAW ANGLE.
    uint8_t status=0,angle[2]{};
    const bool ok=read(0x0B,&status,1)&&read(0x0C,angle,2);
    uint8_t diag[3]{};
    const bool diagnosticOk=ok&&read(0x1A,diag,3);
    const uint16_t raw=uint16_t(((angle[0]&15)<<8)|angle[1]);
    const uint32_t now=millis();
    portENTER_CRITICAL(&lock_);
    snapshot_.ioOk=ok;snapshot_.status=status;
    snapshot_.diagnosticsOk=diagnosticOk;snapshot_.agc=diag[0];
    snapshot_.magnitude=uint16_t(((diag[1]&15)<<8)|diag[2]);
    if(!ok)++snapshot_.errors;
    snapshot_.tracker.observe(raw,now,ok&&(status&0x38)==0x20);
    portEXIT_CRITICAL(&lock_);
  }
  portMUX_TYPE lock_=portMUX_INITIALIZER_UNLOCKED;
  As5600Snapshot snapshot_;
};
}
