#include <Arduino.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <Wire.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <WebSocketsServer.h>
#include <MainOtaSettings.h>
#include <BK370Carriage.h>

void setup() { bk370::begin<1>(); }
void loop() { bk370::tick<1>(); }
