#include <Arduino.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <Network.h>
#include <WiFi.h>
#include <NetworkClientSecure.h>
#include <WiFiClientSecure.h>
#include <Wire.h>
#include <FS.h>
#include <Update.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <WebSocketsServer.h>
#include <MainOtaSettings.h>
#include <BldcCarriage.h>

void setup() { bldc::begin<BLDC_ROLE>(); }
void loop() { bldc::tick<BLDC_ROLE>(); }
