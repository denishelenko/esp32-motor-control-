#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <esp_system.h>
#include "Hardware.h"
#include "DeviceIdentity.h"
#include "As5600Reader.h"
#include "As5600Page.h"

namespace bk370 {
class As5600Calibration {
 public:
  void begin() {
    // No motor driver, servo or radio commands in this profile.
    for(const auto& m:Motors) {
      pinMode(m.pwmA,OUTPUT);digitalWrite(m.pwmA,LOW);
      pinMode(m.pwmB,OUTPUT);digitalWrite(m.pwmB,LOW);
    }
    for(uint8_t pin:{ServoPin,StrobePin,GreenPin,RedPin}) {
      pinMode(pin,OUTPUT);digitalWrite(pin,LOW);
    }
    Serial.begin(115200);boot_=esp_random();
    for(unsigned i=0;i<2;++i)encoderOk_[i]=encoders_[i].begin(Motors[i]);
    sensor_.begin();
    deviceName_=loadDeviceName("motor-control",true);
    WiFi.mode(WIFI_AP_STA);
    WiFi.setHostname(deviceName_.c_str());
#ifdef BK_HOME_WIFI
    WiFi.begin(MC_HOME_SSID,MC_WIFI_PASSWORD);
#endif
    WiFi.softAP("BK370-AS5600",Password,Channel);
    server_.on("/",HTTP_GET,[this]{
      server_.sendHeader("Cache-Control","no-store");
      server_.send_P(200,"text/html; charset=utf-8",As5600Page);
    });
    server_.on("/encoder",HTTP_GET,[this]{server_.sendHeader("Location","/");server_.send(302,"text/plain","");});
    server_.on("/encoder/status",HTTP_GET,[this]{serveStatus();});
    server_.begin();
    MDNS.begin(deviceName_.c_str());
    if(OtaPassword[0]){
      ArduinoOTA.setHostname(deviceName_.c_str());
      ArduinoOTA.setPassword(OtaPassword);
      ArduinoOTA.setMdnsEnabled(false);
      ArduinoOTA.begin();otaReady_=true;
    }
    Serial.println("AS5600 diagnostic: SDA=10 SCL=11; AP BK370-AS5600; http://192.168.4.1/");
  }
  void tick(){if(otaReady_)ArduinoOTA.handle();server_.handleClient();delay(1);}
 private:
  void serveStatus() {
    const auto s=sensor_.snapshot();
    JsonDocument d;
    d["boot"]=boot_;d["busReady"]=s.busReady;d["ioOk"]=s.ioOk;
    d["magnet"]=bool(s.status&0x20);d["weak"]=bool(s.status&0x10);d["strong"]=bool(s.status&0x08);
    d["raw"]=s.tracker.raw;d["ticks"]=s.tracker.ticks;d["delta"]=s.tracker.delta;
    d["valid"]=s.tracker.valid;d["epoch"]=s.tracker.epoch;d["samples"]=s.tracker.samples;
    d["gaps"]=s.tracker.gaps;d["errors"]=s.errors;d["ageMs"]=millis()-s.tracker.lastAt;
    for(unsigned i=0;i<2;++i){
      int64_t value=0;const char* key=i?"m2":"m1";
      if(encoderOk_[i]&&encoders_[i].read(value))d[key]=value;else d[key]=nullptr;
    }
    String out;serializeJson(d,out);server_.sendHeader("Cache-Control","no-store");server_.send(200,"application/json",out);
  }
  As5600Reader sensor_;
  Encoder encoders_[2];
  bool encoderOk_[2]{},otaReady_=false;
  uint32_t boot_=0;
  String deviceName_;
  WebServer server_{80};
};
}
