#pragma once
#include <atomic>
#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <esp_system.h>
namespace bldc {
struct NetworkView {
  bool connected=false;
  int rssi=-127,channel=0;
  IPAddress ip;
};
// Event callbacks run on a separate FreeRTOS task.
struct NetworkDiagnostics {
  std::atomic<uint32_t> disconnects{0}, gotIp{0}, reason{0};
  uint32_t wsOpened=0, wsClosed=0, leaseTimeouts=0, lastTick=0, maxLoopGap=0, frames=0, lastBroadcast=0, maxBroadcastGap=0;
  uint32_t maxHttpServiceMs=0,maxWsServiceMs=0,maxSendMs=0;
  uint32_t maxWifiServiceMs=0,maxOtaServiceMs=0;
  void begin(bool station) {
    if (!station) return;
    WiFi.onEvent([this](WiFiEvent_t, WiFiEventInfo_t info) {
      reason.store(info.wifi_sta_disconnected.reason); ++disconnects;
    }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
    WiFi.onEvent([this](WiFiEvent_t, WiFiEventInfo_t) { ++gotIp; }, ARDUINO_EVENT_WIFI_STA_GOT_IP);
  }
  void tick(uint32_t now) {
    if(lastTick && now-lastTick>maxLoopGap) maxLoopGap=now-lastTick;
    lastTick=now;
  }
  void broadcast(uint32_t now) {
    if(lastBroadcast && now-lastBroadcast>maxBroadcastGap) maxBroadcastGap=now-lastBroadcast;
    lastBroadcast=now; ++frames;
  }
  void serialize(JsonDocument &d,bool station,uint32_t boot,unsigned clients,const NetworkView* view=nullptr) const {
    d["boot"]=boot; d["uptime_ms"]=millis(); d["mode"]=station?"STA":"AP";
    const bool connected=view?view->connected:(!station||WiFi.status()==WL_CONNECTED);
    d["wifi_connected"]=connected;
    if(station&&connected)d["rssi_dbm"]=view?view->rssi:WiFi.RSSI();
    d["channel"]=view?view->channel:WiFi.channel();
    d["ip"]=(view?view->ip:(station?WiFi.localIP():WiFi.softAPIP())).toString();
    d["wifi_disconnects"]=disconnects.load(); d["got_ip"]=gotIp.load(); d["last_wifi_reason"]=reason.load();
    d["ws_opened"]=wsOpened; d["ws_closed"]=wsClosed; d["ws_clients"]=clients;
    d["operator_timeouts"]=leaseTimeouts; d["max_loop_gap_ms"]=maxLoopGap;
    d["frames"]=frames; d["last_broadcast_ms"]=lastBroadcast; d["max_broadcast_gap_ms"]=maxBroadcastGap;
    d["max_http_service_ms"]=maxHttpServiceMs; d["max_ws_service_ms"]=maxWsServiceMs; d["max_ws_send_ms"]=maxSendMs;
    d["max_wifi_service_ms"]=maxWifiServiceMs; d["max_ota_service_ms"]=maxOtaServiceMs;
    d["free_heap"]=ESP.getFreeHeap(); d["min_free_heap"]=ESP.getMinFreeHeap(); d["reset_reason"]=int(esp_reset_reason());
  }
};
}
