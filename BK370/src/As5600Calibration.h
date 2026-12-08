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
#include "As5600Bench.h"

namespace bk370 {
class As5600Calibration {
 public:
  void begin() {
    // Bench-only motor commands; no radio or servo control.
    for(const auto& m:Motors) {
      pinMode(m.pwmA,OUTPUT);digitalWrite(m.pwmA,LOW);
      pinMode(m.pwmB,OUTPUT);digitalWrite(m.pwmB,LOW);
    }
    for(uint8_t pin:{ServoPin,StrobePin,GreenPin,RedPin}) {
      pinMode(pin,OUTPUT);digitalWrite(pin,LOW);
    }
    eventLog.begin(1);boot_=esp_random();
    sensor_.begin();bench_.begin(sensor_);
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
    server_.on("/encoder/reinit",HTTP_POST,[this]{
      if(bench_.busy()||!sensor_.requestReinit()){server_.send(409,"text/plain","Busy");return;}
      server_.send(202,"text/plain","Accepted");
    });
    server_.on("/encoder/turn",HTTP_POST,[this]{
      const String motor=server_.arg("motor"),dir=server_.arg("direction");
      if((motor!="1"&&motor!="2")||(dir!="1"&&dir!="-1")||server_.arg("bench")!="1") {
        server_.send(400,"text/plain","Invalid command");return;
      }
      const auto s=sensor_.snapshot();
      if(s.initializing||!s.configVerified||!s.tracker.valid||millis()-s.tracker.lastAt>As5600Tracker::MaxGapMs) {
        server_.send(409,"text/plain","AS5600 invalid");return;
      }
      const uint32_t token=bench_.request(unsigned(motor.toInt()-1),int(dir.toInt()));
      server_.send(token?200:409,"text/plain",String(token));
    });
    server_.on("/encoder/heartbeat",HTTP_POST,[this]{
      bench_.heartbeat(uint32_t(strtoul(server_.arg("run").c_str(),nullptr,10)));
      server_.send(200,"text/plain","");
    });
    server_.on("/encoder/stop",HTTP_POST,[this]{bench_.stop();server_.send(200,"text/plain","");});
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
  void tick(){if(otaReady_&&!bench_.busy())ArduinoOTA.handle();server_.handleClient();delay(1);}
 private:
  void serveStatus() {
    const auto s=sensor_.snapshot();const auto b=bench_.snapshot();
    JsonDocument d;
    d["boot"]=boot_;d["busReady"]=s.busReady;d["ioOk"]=s.ioOk;
    d["magnet"]=bool(s.status&0x20);d["weak"]=bool(s.status&0x10);d["strong"]=bool(s.status&0x08);
    d["statusByte"]=s.status;d["statusOk"]=s.statusOk;
    d["initializing"]=s.initializing;d["configVerified"]=s.configVerified;
    if(s.configBeforeOk)d["configBefore"]=s.configBefore;else d["configBefore"]=nullptr;
    if(s.configAfterOk){d["configAfter"]=s.configAfter;d["powerMode"]=s.configAfter&3;d["watchdog"]=bool(s.configAfter&0x2000);}
    else {d["configAfter"]=nullptr;d["powerMode"]=nullptr;d["watchdog"]=nullptr;}
    if(s.rawOk)d["rawLive"]=s.rawLive;else d["rawLive"]=nullptr;
    d["polls"]=s.polls;d["pollAgeMs"]=millis()-s.lastPollAt;
    d["initCount"]=s.initCount;d["configErrors"]=s.configErrors;d["diagnosticErrors"]=s.diagnosticErrors;
    if(s.diagnosticsOk){d["agc"]=s.agc;d["magnitude"]=s.magnitude;}else{d["agc"]=nullptr;d["magnitude"]=nullptr;}
    d["raw"]=s.tracker.raw;d["ticks"]=s.tracker.ticks;d["delta"]=s.tracker.delta;
    d["valid"]=s.tracker.valid;d["epoch"]=s.tracker.epoch;d["samples"]=s.tracker.samples;
    d["gaps"]=s.tracker.gaps;d["errors"]=s.errors;d["ageMs"]=millis()-s.tracker.lastAt;
    for(unsigned i=0;i<2;++i){const char* key=i?"m2":"m1";if(b.encoderReady)d[key]=b.counts[i];else d[key]=nullptr;}
    auto t=d["bench"].to<JsonObject>();
    t["ready"]=b.ready&&!bench_.busy();t["active"]=bench_.busy();t["powerReady"]=b.powerReady;
    t["encoderReady"]=b.encoderReady;t["run"]=b.run;t["motor"]=b.motor;t["direction"]=b.direction;
    t["motorTicks"]=b.motorTicks;t["asTicks"]=b.asTicks;t["measurementValid"]=b.measurementValid;
    t["message"]=b.message;t["fault"]=b.fault;t["volts"]=b.volts;t["amps"]=b.amps;t["pwm"]=b.pwm;
    String out;serializeJson(d,out);server_.sendHeader("Cache-Control","no-store");server_.send(200,"application/json",out);
  }
  As5600Reader sensor_;
  As5600Bench bench_;
  bool otaReady_=false;
  uint32_t boot_=0;
  String deviceName_;
  WebServer server_{80};
};
}
