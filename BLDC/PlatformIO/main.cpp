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
#include <BK370Carriage.h>

void setup() { bk370::begin<1>(); }
void loop() { bk370::tick<1>(); }
