#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <driver/gpio.h>
#include "Mt6826sProtocol.h"
#include "Mt6826sTracker.h"
namespace bk370 {
constexpr uint8_t Mt6826sMosi=10,Mt6826sSck=11,Mt6826sMiso=12,Mt6826sCs=13;
struct Mt6826sSnapshot {
  Mt6826sTracker tracker;
  Mt6826sFrame frame;
  bool busReady=false,ioOk=false,initializing=false,confirmed=false;
  bool idleHigh=false;
  uint32_t errors=0,crcErrors=0,formatErrors=0,polls=0,lastPollAt=0,initCount=0;
};
class Mt6826sReader {
 public:
  bool begin() {
    pinMode(Mt6826sCs,OUTPUT);digitalWrite(Mt6826sCs,HIGH);
    snapshot_.initializing=true;pending_=true;
    taskReady_=xTaskCreate(task,"mt6826s",4096,this,1,nullptr)==pdPASS;
    if(!taskReady_){snapshot_.initializing=false;pending_=false;}
    return taskReady_;
  }
  Mt6826sSnapshot snapshot() {
    portENTER_CRITICAL(&lock_);const auto s=snapshot_;portEXIT_CRITICAL(&lock_);return s;
  }
  bool requestReinit() {
    bool accepted=false;
    portENTER_CRITICAL(&lock_);
    if(taskReady_&&!snapshot_.initializing){
      snapshot_.initializing=true;snapshot_.tracker.invalidate();
      snapshot_.ioOk=false;snapshot_.confirmed=false;pending_=true;accepted=true;
    }
    portEXIT_CRITICAL(&lock_);return accepted;
  }
 private:
  static void task(void* arg) {
    auto* self=static_cast<Mt6826sReader*>(arg);
    for(;;){
      if(self->takeReinit())self->initialize();
      if(self->busReady_)self->sample();
      vTaskDelay(pdMS_TO_TICKS(5)?pdMS_TO_TICKS(5):1);
    }
  }
  bool takeReinit() {
    portENTER_CRITICAL(&lock_);const bool p=pending_;pending_=false;portEXIT_CRITICAL(&lock_);return p;
  }
  void initialize() {
    if(busReady_)spi_.end();
    digitalWrite(Mt6826sCs,HIGH);
    spi_.begin(Mt6826sSck,Mt6826sMiso,Mt6826sMosi,-1);
    // MISO is high impedance when CSN is high.
    gpio_pullup_en(static_cast<gpio_num_t>(Mt6826sMiso));
    delay(10);busReady_=true;confirmed_=false;
    portENTER_CRITICAL(&lock_);
    snapshot_.busReady=true;snapshot_.initializing=false;++snapshot_.initCount;
    portEXIT_CRITICAL(&lock_);
  }
  void sample() {
    const bool idleHigh=gpio_get_level(static_cast<gpio_num_t>(Mt6826sMiso))!=0;
    uint8_t bytes[4]{};
    spi_.beginTransaction(SPISettings(1000000,MSBFIRST,SPI_MODE3));
    digitalWrite(Mt6826sCs,LOW);delayMicroseconds(1);
    spi_.transfer(0xA0);spi_.transfer(0x03);
    for(auto& b:bytes)b=spi_.transfer(0);
    delayMicroseconds(1);digitalWrite(Mt6826sCs,HIGH);spi_.endTransaction();
    const auto frame=mt6826sDecode(bytes);const uint32_t now=millis();
    // Require a nonzero valid-format response before trusting zero.
    const bool integrity=idleHigh&&frame.crcOk&&frame.formatOk;
    if(!integrity)confirmed_=false;
    else if(!frame.allZero)confirmed_=true;
    const bool ioOk=integrity&&confirmed_;
    portENTER_CRITICAL(&lock_);
    if(!snapshot_.initializing){
      snapshot_.frame=frame;snapshot_.idleHigh=idleHigh;
      snapshot_.ioOk=ioOk;snapshot_.confirmed=confirmed_;
      ++snapshot_.polls;snapshot_.lastPollAt=now;
      if(!ioOk)++snapshot_.errors;
      if(!frame.crcOk)++snapshot_.crcErrors;
      if(!frame.formatOk)++snapshot_.formatErrors;
      snapshot_.tracker.observe(frame.angle,now,ioOk&&frame.valid());
    }
    portEXIT_CRITICAL(&lock_);
  }
  SPIClass spi_{FSPI};
  portMUX_TYPE lock_=portMUX_INITIALIZER_UNLOCKED;
  Mt6826sSnapshot snapshot_;
  bool taskReady_=false,pending_=false,busReady_=false,confirmed_=false;
};
}
