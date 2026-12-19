#pragma once
#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include "DeviceIdentity.h"
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_system.h>
#include <esp_sleep.h>
#include <driver/gpio.h>
#include "Motion.h"
#include "LightControl.h"
#include "RecoveryPolicy.h"
#include "WebUi.h"
#include "LogPage.h"
#include "PwmHistory.h"
#include "RunSummary.h"
#include "SharedUiState.h"
#include "SharedPairSequence.h"
#include "NetworkDiagnostics.h"
#include "ControlQueue.h"
#include "NetworkHistory.h"
#include "NetworkPage.h"
#include "LastRunPage.h"
#include "SharedLogPage.h"
#include "SharedRunTrace.h"
#ifndef MC_HOME_SSID
#define MC_HOME_SSID ""
#endif
#ifndef MC_WIFI_PASSWORD
#define MC_WIFI_PASSWORD ""
#endif
#ifdef BLDC_MIXED_GAN
#include <PairSettings.h>
#if BLDC_ROLE == 2
#include <GanCarriage.h>
#endif
#endif

namespace bldc {
constexpr uint32_t RadioMagic = 0x424c4431; // Both nodes must use matching firmware.
constexpr char RemoteHostName[] = "carriage-01";
constexpr char SiteHostName[] = "motor-control";
#ifdef BLDC_HOME_WIFI
constexpr bool HomeWifi = true;
#else
constexpr bool HomeWifi = false;
#endif
#ifdef BLDC_SHARED_CABLE
constexpr bool SharedCable = true;
#else
constexpr bool SharedCable = false;
#endif
#ifdef BLDC_MIXED_GAN
constexpr bool MixedGan = true;
constexpr auto &StationSsid = pair::WifiSsid;
constexpr auto &StationPassword = pair::WifiPassword;
#else
constexpr bool MixedGan = false;
constexpr const char *StationSsid = MC_HOME_SSID;
constexpr const char *StationPassword = MC_WIFI_PASSWORD;
#endif
static_assert(!MixedGan || !SharedCable, "The GAN requires a separate cable");
constexpr uint8_t PairProfile = (HomeWifi ? 1 : 0) | (SharedCable ? 2 : 0) | (MixedGan ? 4 : 0) | rolePairBit() | (MixedGan ? 0 : 224);
constexpr uint32_t LinkTimeout = 600;

constexpr size_t RadioLogLineSize = EventLineSize - 36;
struct Packet {
  uint32_t magic = RadioMagic, sender = 0, receiver = 0, sequence = 0;
  Command command{};
  Status status{};
  uint32_t logSequence = 0;
  uint8_t statusPacket = 0, accepted = 0, profile = PairProfile, pairPermit = 0;
  char logLine[RadioLogLineSize]{};
};
static_assert(sizeof(Packet) <= 250, "ESP-NOW packet exceeds the v1 payload limit");
struct Frame { Packet packet; uint32_t receivedAt; int8_t rssi; };

template<int Role, bool UseIna226>
class Firmware {
  static constexpr bool SplitTasks=Role==0&&HomeWifi&&!MixedGan&&!BLDC_ENABLE_RADIO;
 public:
  void begin() {
    eventLog.begin(Role == 2 ? 2 : 1);
    if constexpr(Role==1 && !MixedGan && !SharedCable && UseIna226) {
      void* mem=heap_caps_malloc(sizeof(SharedRunTrace),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
      if(mem)sharedTrace_=new(mem) SharedRunTrace;
      else log("WARN","Shared trace unavailable: no PSRAM allocation");
    }
    log("BOOT", "role=%d Wi-Fi=%s Matek=%s serial=115200", Role, HomeWifi ? "STA" : "AP", UseIna226 ? "on" : "off");
    log("BOOT", "reset reason=%d", int(esp_reset_reason()));
#ifndef BLDC_MIXED_GAN
    releaseSleepOutputs();
#endif
    local_.begin(SharedCable && Role != 0 ? (Role == 1 ? -1 : 1) : 0, physicalCarriage2(Role == 2));
    boot_ = esp_random() | 1U;
    deviceName_ = loadDeviceName(SwapCarriageRoles?
        (physicalCarriage2(Role==2)?RemoteHostName:SiteHostName):(Role==2?RemoteHostName:SiteHostName),
        SwapCarriageRoles);
    if constexpr (HomeWifi) WiFi.setHostname(deviceName_.c_str());
    log("OTA", "device=%s.local", deviceName_.c_str());
    networkDiag_.begin(HomeWifi);
    WiFi.mode(HomeWifi ? WIFI_STA : WIFI_AP_STA);
    WiFi.setSleep(false);
    const String mac = WiFi.macAddress();
    log("WIFI", "station MAC=%s", mac.c_str());
    if constexpr(Role!=0&&!MixedGan&&BLDC_ENABLE_RADIO) {
      uint8_t actual[6]{}, unset[6]{};
      const bool configured=memcmp(roleMac(Role==2),unset,6)!=0&&memcmp(roleMac(Role!=2),unset,6)!=0;
      identityOk_=configured&&esp_wifi_get_mac(WIFI_IF_STA,actual)==ESP_OK&&memcmp(actual,roleMac(Role==2),6)==0;
      if(!identityOk_)log("FAULT","BLDC radio identity invalid; operation blocked; OTA recovery available");
    } else log("BOOT","Local mode; fixed MAC not required");
    if constexpr (HomeWifi) {
      WiFi.setAutoReconnect(true);
      if (StationSsid[0]) {
        log("WIFI","Connecting to SSID=%s",StationSsid);
        WiFi.begin(StationSsid, StationPassword);
      }
      else log("WIFI", "%s", MixedGan ? "set WifiSsid and WifiPassword in PairSettings.h" :
          "set MC_HOME_SSID and MC_WIFI_PASSWORD in secrets.local.h");
    } else {
      // AP profiles keep STA enabled for ESP-NOW, but must not reuse saved home credentials.
      WiFi.setAutoReconnect(false);
      WiFi.disconnect(false, true);
    }
    if constexpr (!HomeWifi) {
      bool apStarted = false;
      if constexpr (Role == 2) {
        const IPAddress ip(192, 168, 5, 1);
        apStarted = WiFi.softAPConfig(ip, ip, IPAddress(255, 255, 255, 0)) &&
                    WiFi.softAP(RemoteSSID, Password, Channel);
      } else {
        apStarted = WiFi.softAP(SSID, Password, Channel);
      }
      if (apStarted) {
        if constexpr (!MixedGan) {
          apStandbyEnabled_ = true;
          lastApUseAt_ = millis();
          activeCpuMHz_ = getCpuFrequencyMhz();
        }
        startMdns();
        startOta();
      } else {
        log("WIFI", "AP startup failed; OTA unavailable");
        if constexpr (Role == 2) esp_wifi_set_channel(Channel, WIFI_SECOND_CHAN_NONE);
      }
    }
#if !defined(BLDC_MIXED_GAN) || BLDC_ROLE != 2
#ifndef BLDC_MIXED_GAN
    if constexpr(!SplitTasks) server_.addMiddleware([this](WebServer &server, Middleware::Callback next) -> bool {
      if (criticalStandby_) {
        // Read-only diagnostics remain available during battery lock.
        const String uri=server.uri();
        if(server.method()==HTTP_GET && (uri=="/battery/status" || uri=="/logs2" ||
            uri=="/logs2/meta" || uri=="/logs2/data" || uri=="/logs" || uri=="/logs/events")) return next();
        if(server.method()==HTTP_POST && uri=="/battery/restart")return next();
        serveBatteryPage();return true;
      }
      return next();
    });
    registerHttp("/battery/status", HTTP_GET, [this] { serveBatteryStatus(); });
    registerHttp("/battery/restart", HTTP_POST, [this] {
      if(!criticalStandby_ || !local_.batteryRestartReady(millis())) {
        httpSend(409,"text/plain; charset=utf-8","Потрібні стабільна напруга вище порога відновлення та нерухомі приводи.");return;
      }
      httpSend(200,"text/plain; charset=utf-8","Перезапуск. Повторно позначте фізичний центр перед рухом.");
      batteryRestartAt_=millis();batteryRestartRequested_=true;
    });
#endif
    registerHttp("/logs2", HTTP_GET, [this] { serveRunPage(); });
    registerHttp("/logs2/meta", HTTP_GET, [this] { serveRunMeta(); });
    registerHttp("/logs2/data", HTTP_GET, [this] { serveRunData(); });
    if constexpr (Role == 2) {
      registerHttp("/logs", HTTP_GET, [this] {
        String html(LOG_HTML);
        html.replace("Журнал BLDC","Журнал BLDC · K2");
        html.replace("<a href=\"/\">Керування</a>","<a href=\"/logs2\">Останній запуск K2</a> · <a href=\"/battery/status\">Живлення</a>");
        httpHeader("Cache-Control","no-store");httpSend(200,"text/html; charset=utf-8",html);
      });
      registerHttp("/logs/events",HTTP_GET,[this]{serveEventLog();});
      registerHttp("/logs/network",HTTP_GET,[this]{serveNetworkHistory();});
      registerHttp("/network", HTTP_GET, [this] { serveNetworkPage(); });
      registerHttp("/network/status", HTTP_GET, [this] { serveNetworkStatus(); });
    }
    if constexpr (Role == 2) {
#ifndef BLDC_MIXED_GAN
      registerHttp("/", HTTP_GET, [this] {
        if (criticalStandby_) { serveBatteryPage(); return; }
        if constexpr(HomeWifi) {
          const String target=String("http://")+(SwapCarriageRoles?RemoteHostName:SiteHostName)+".local/?carriage=2";
          httpHeader("Location",target);httpHeader("Cache-Control","no-store");
          httpSend(302,"text/plain; charset=utf-8","Керування K2 через головну каретку");
        } else {
          httpSend(200,"text/html; charset=utf-8","<meta charset='utf-8'><p>Для керування підключіться до Wi-Fi головної каретки.</p><a href='http://192.168.4.1/?carriage=2'>Керування K2</a> · <a href='/logs'>Журнал K2</a> · <a href='/logs2'>Останній запуск</a> · <a href='/battery/status'>Живлення</a> · <a href='/network'>Мережа</a>");
        }
      });
#endif
      if constexpr (!HomeWifi && !MixedGan) server_.addMiddleware([this](WebServer &, Middleware::Callback next) {
        wakeApStandby(millis()); return next();
      });
      server_.begin();
    }
#endif
    if constexpr (Role != 2) {
      ui_.calibrationOpen = SharedCable;
      if constexpr (!HomeWifi && !MixedGan) {
        server_.addMiddleware([this](WebServer &, Middleware::Callback next) {
          wakeApStandby(millis());
          return next();
        });
      }
      registerHttp("/", [this] { httpHeader("Cache-Control", "no-store"); String html(WEB_HTML); html.replace("__SINGLE__", Role == 0 ? "true" : "false"); html.replace("__MIXED_GAN__", MixedGan ? "true" : "false"); html.replace("__SHARED__", SharedCable && Role != 0 ? "true" : "false");
        if constexpr(SwapCarriageRoles) {
          html.replace("<h1>Дві каретки</h1>","<h1>Дві каретки · 2/1</h1>");
          html.replace("data-carriage=\"1\"","data-carriage=\"1\" title=\"K1 · фізична каретка 2\"");
          html.replace("data-carriage=\"2\"","data-carriage=\"2\" title=\"K2 · фізична каретка 1\"");
        }
        html.replace("<a class=\"logLink\" href=\"/logs\" target=\"_blank\" rel=\"noopener\">Журнал</a>",
          "<a class=\"logLink\" href=\"/logs\" target=\"_blank\" rel=\"noopener\">Журнал</a><a class=\"logLink\" href=\"/logs2\" target=\"_blank\" rel=\"noopener\">Останній запуск</a>"); httpSend(200, "text/html; charset=utf-8", html); });
      registerHttp("/logs", HTTP_GET, [this] { httpHeader("Cache-Control", "no-store"); String html(LOG_HTML); html.replace("<a href=\"/\">Керування</a>","<a href=\"/\">Керування</a> · <a href=\"/logs2\">Останній запуск</a>"); httpSend(200, "text/html; charset=utf-8", html); });
      registerHttp("/logs/events", HTTP_GET, [this] { serveEventLog(); });
      registerHttp("/logs/shared", HTTP_GET, [this] {
        httpHeader("Cache-Control","no-store");
        httpSend(200,"text/html; charset=utf-8",SHARED_LOG_HTML);
      });
      registerHttp("/logs/shared/data", HTTP_GET, [this] { serveSharedLog(); });
      registerHttp("/logs/shared/run/meta", HTTP_GET, [this] { serveSharedRunMeta(); });
      registerHttp("/logs/shared/run/data", HTTP_GET, [this] { serveSharedRunData(); });
      registerHttp("/logs/network", HTTP_GET, [this] { serveNetworkHistory(); });
      registerHttp("/network", HTTP_GET, [this] { serveNetworkPage(); });
      registerHttp("/network/status", HTTP_GET, [this] { serveNetworkStatus(); });
      server_.begin();
      socket_.begin();
      socket_.onEvent([this](uint8_t client, WStype_t type, uint8_t *data, size_t length) {
        if(splitEnabled()){enqueueUi(client,type,data,length);return;}
        if constexpr (!HomeWifi && !MixedGan) {
          if (type == WStype_CONNECTED || type == WStype_TEXT) wakeApStandby(millis());
        }
        if (type == WStype_CONNECTED) {
          ++networkDiag_.wsOpened;
          log("NET", "WS client %u connected; owner=%u", client, lease_.owner);
        }
        if (type == WStype_DISCONNECTED) {
          ++networkDiag_.wsClosed;
          log("NET", "WS client %u disconnected; owner=%u", client, lease_.owner);
        }
        if (type == WStype_TEXT) receiveUi(client, data, length);
        else if (type == WStype_DISCONNECTED && lease_.disconnected(client)) {
          if (lease_.drop(client)) {
            stopBoth(millis(), "operator disconnected");
            lease_.release();
            notifyClient("Ручне керування: оператор відключився. Рух зупинено.");
          } else {
            log("NET", "Autonomous run continues; remaining grace %lu ms", (unsigned long)lease_.remaining(millis()));
          }
        }
      });
      if constexpr (!HomeWifi) log("WEB", "http://%s.local/ or http://192.168.4.1/", deviceName_.c_str());
    }
    if constexpr (Role != 0 && BLDC_ENABLE_RADIO) {
      if(identityOk_)startRadio();
    } else log("RADIO","ESP-NOW disabled; local Wi-Fi active");
    if constexpr(SplitTasks) {
#ifndef BLDC_MIXED_GAN
      server_.onNotFound([this]{
        if(criticalStandby_&&splitEnabled())dispatchHttp([this]{serveBatteryPage();});
        else if(criticalStandby_)serveBatteryPage();
        else server_.send(404,"text/plain","Not found");
      });
#endif
      startSplitTasks();
    }
  }

  void tick() {
    if(splitEnabled()){delay(1000);return;}
    tickCore();
  }
 private:
  void tickCore() {
#ifndef BLDC_MIXED_GAN
    if constexpr (UseIna226 && InaMeasuresBatteryFeed) {
      if (criticalStandby_) { tickCriticalStandby(); return; }
    }
#endif
    networkDiag_.tick(millis());
    if(!splitEnabled()) {
      if constexpr (HomeWifi) {
        const uint32_t at=millis();serviceHomeWifi();
        networkDiag_.maxWifiServiceMs=std::max(networkDiag_.maxWifiServiceMs,uint32_t(millis()-at));
      }
      if (otaReady_) {
        const uint32_t at=millis();ArduinoOTA.handle();
        networkDiag_.maxOtaServiceMs=std::max(networkDiag_.maxOtaServiceMs,uint32_t(millis()-at));
      }
    }
    if(!identityOk_){
      // Diagnostics remain available; command handlers reject operation.
      if constexpr (Role!=2) {
        if(!splitEnabled()){server_.handleClient();socket_.loop();}
        if(millis()-broadcastAt_>=200)broadcast(millis());
      }
      delay(1);return;
    }
    if constexpr (Role != 2) {
      expireOperator(millis());
      if(!splitEnabled()){
        uint32_t at=millis();
        if (!sharedInterlockActive() || sharedHttpSafe(millis())) server_.handleClient();
        networkDiag_.maxHttpServiceMs=std::max(networkDiag_.maxHttpServiceMs,uint32_t(millis()-at));
        expireOperator(millis());
        at=millis();
        socket_.loop();
        networkDiag_.maxWsServiceMs=std::max(networkDiag_.maxWsServiceMs,uint32_t(millis()-at));
      }
    }
    const uint32_t now = millis();
    if constexpr (Role != 2) expireOperator(now);
    if constexpr (Role != 0) {
      if (networkReady()) receiveRadio(now);
    }
    const bool online = networkReady() && remoteBoot_ && now - radioAt_ < LinkTimeout;
    if constexpr (Role == 2) {
      if (!online) remoteArmed_ = false;
      const bool permit=online && remoteArmed_ && (!SharedCable || pairPermit_) &&
          (!runtimeShared_ || (pairPermit_ && now-radioAt_<=SharedFreshMs));
      if constexpr (MixedGan) local_.tick(now,permit);
      else local_.tick(now,permit,runtimeShared_?remotePairCap_:INFINITY,
          runtimeShared_ && online && remoteArmed_,runtimeShared_?remotePairTrackingCap_:INFINITY);
      recordSharedDiagnostics(now);
      if constexpr(!MixedGan) {
        if(now-pwmAt_>=100 || !pwmHistory_.end()) {pwmAt_=now;recordPwm(1,local_.status(now),now);}
        if constexpr(UseIna226) recordPower(1,local_.status(now),now);
      }
      if (enterCriticalStandby(now)) return;
      if (now - sentAt_ >= 80) sendStatus(now);
#if !defined(BLDC_MIXED_GAN) || BLDC_ROLE != 2
      // No bulk HTTP while this carriage is moving.
      const auto runState=local_.status(now);
      if(runState.mode==Mode::Idle && !runState.pwm[0] && !runState.pwm[1] &&
          (!runtimeShared_ || (local_.pairQuiet(now) && (!online || (remoteHttpSafe_ && now-radioAt_<=SharedFreshMs))))) {
        const uint32_t at=millis();
        server_.handleClient();
        networkDiag_.maxHttpServiceMs=std::max(networkDiag_.maxHttpServiceMs,uint32_t(millis()-at));
      }
#endif
    } else {
      if constexpr (Role == 1) {
        if (!online && wasOnline_) {
          log("RADIO", "BK2 disconnected");
          runs_[1].lost();
          lightPending_=false;
          if (linked_ || sharedInterlockActive()) stopBoth(now, "paired carriage lost");
          linked_ = false;
          pending_ = Command{};
          sequence_++;
        }
        if (pending_.op != Op::Idle && pending_.op != Op::Abort && now - pendingAt_ >= 500) {
          log("CMD_REJECT","K2 ACK_TIMEOUT op=%u seq=%lu radioAge=%lu",unsigned(pending_.op),(unsigned long)sequence_,(unsigned long)(now-radioAt_));
          notifyClient("K2: немає підтвердження команди (ACK_TIMEOUT)");
          if (linked_ || sharedInterlockActive()) stopBoth(now, "command acknowledgment timeout");
          linked_ = false;
          pending_ = Command{};
          pending_.op = Op::Abort;
          sequence_++;
        }
        if(lightPending_&&now-lightRequestedAt_>=1500U){lightPending_=false;notifyClient("K2: немає підтвердження LED");}
        if constexpr (!MixedGan && !SharedCable && UseIna226) {
          // Negotiate shared mode once both nodes are stopped. Never start movement here.
          if(!online)trackSyncAttempted_=false;
          const bool setupNeeded=trackSyncNeeded_?!trackSyncAttempted_:(!runtimeShared_&&!remoteRuntimeShared_);
          // A first-session length confirmation precedes automatic pairing.
          if(trackConfirmed_ && setupNeeded && online && remoteHandshake_ && now-radioAt_<=SharedFreshMs &&
              pending_.op==Op::Idle && now-sharedInitAt_>=1000 && local_.pairQuiet(now) &&
              remotePairQuiet_ && !local_.status(now).servo && !remoteState_.servo &&
              !local_.pairServoMoving(now) && !remotePairServoMoving_) {
            sharedInitAt_=now;
            if(configureRuntimePair(true,local_.trackLength(),now,true,false)&&trackSyncNeeded_)
              trackSyncAttempted_=true;
          }
        }
        if (now - sentAt_ >= 45) sendCommand(now);
      }
      if constexpr (Role==1 && !MixedGan) {
        if(calJogSettling_ && pending_.op==Op::Idle && online &&
            local_.pairQuiet(now) && remotePairQuiet_) calJogSettling_=false;
      }
      if(calJogNode_) if(const char* reason=sharedJogBlock(now,calJogNode_,calJogDir_,true)) {
        log("SHARED","JOG STOP K%d %s",calJogNode_,reason);
        stopBoth(now,"calibration jog timeout or interlock");
      }
      const bool runtimeSafe=!calJogSettling_ &&
          (calJogNode_ ? sharedJogPermit(now,calJogNode_,calJogDir_,true) : runtimePairHealthy(now));
      if constexpr (Role == 1 && !MixedGan && !SharedCable) {
        if (sharedInterlockActive() && !runtimeSafe && !runtimeFault_ && !calJogSettling_) {
          const auto own=local_.status(now);
          if (own.mode!=Mode::Idle || own.pwm[0] || own.pwm[1] || own.servo ||
              remoteState_.mode!=Mode::Idle || remoteState_.pwm[0] || remoteState_.pwm[1] || remoteState_.servo) {
            const char* reason=calJogNode_?sharedJogBlock(now,calJogNode_,calJogDir_,true):runtimePairBlock(now);
            log("SHARED","STOP %s",diagReason(reason));
            captureSharedFailure(now,diagReason(reason));
            runtimeFault_=true;
            stopBoth(now,"shared odometry/telemetry interlock");
            notifyClient("Спільний трос: захист зупинив обидві каретки. Перевірте позиції та повторно підтвердьте режим.");
          }
        }
      }
      const bool permit = (!SharedCable || Role == 0 || (online && remoteHandshake_ && remoteState_.powered)) &&
          (!(runtimeShared_ || remoteRuntimeShared_) || (runtimeSafe && (!calJogNode_ || calJogNode_==1)));
      if constexpr (MixedGan) local_.tick(now,permit);
      else local_.tick(now,permit,runtimeShared_?sharedMotionCap(0,now):INFINITY,runtimeShared_,
          runtimeShared_?sharedTrackingCap(0,now):INFINITY);
      if constexpr (Role==1 && !MixedGan && !SharedCable && UseIna226) servicePair(now);
      serviceSharedTrace(now);
      if constexpr(Role==1 && !MixedGan && !SharedCable && UseIna226) {
        // Restore limits only after both nodes are healthy and stationary.
        if((voltageRecoveryPending_||pairStopRecoveryPending_) &&
           local_.status(now).ready && remoteState_.ready && recoverSharedPair(now)) {
          voltageRecoveryPending_=pairStopRecoveryPending_=false;
          log("SHARED","Recovery sent after power/STOP; new motion command required");
        }
      }
      recordSharedDiagnostics(now);
      if (enterCriticalStandby(now)) return;
      if (now - pwmAt_ >= 100 || !pwmHistory_.end()) {
        pwmAt_ = now;
        recordPwm(0, local_.status(now), now);
      }
      if constexpr (UseIna226) recordPower(0, local_.status(now), now);
      if constexpr (Role == 1 && SharedCable) {
        if (surveying_ && pending_.op != Op::Survey) {
          const auto s = local_.status(now);
          if (s.surveyed && remoteState_.surveyed) {
            surveying_ = false;
            notifyClient("Обидві каретки завершили калібрування.");
          } else if ((s.mode != Mode::Survey && !s.surveyed) ||
                     (remoteState_.mode != Mode::Survey && !remoteState_.surveyed)) {
            stopBoth(now, "shared cable survey interrupted");
            notifyClient("Калібрування перервано. Поверніть обидві каретки до крайніх міток.");
          }
        }
      }
      if constexpr (Role == 1) {
        const auto localState = local_.status(now);
        if constexpr(!MixedGan){
          const Status states[2]={localState,remoteState_};
          bool freshWarning=false;
          for(unsigned i=0;i<2;++i){
            if(i==1&&(!online||!remoteHandshake_))continue;
            const auto v=states[i].remainingMs;
            if(states[i].mode==Mode::Idle&&(v&RecoveryWarning)){
              const auto serial=v&RecoverySerialMask;
              if(serial&&serial!=endpointSeen_[i]){endpointSeen_[i]=serial;freshWarning=true;}
            }
          }
          if(freshWarning&&(linked_||sharedInterlockActive())&&!pairActive(pairPhase_)){
            stopBoth(now,"endpoint warning; synchronized stop");lease_.release();
          }
        }
        if constexpr(!MixedGan&&!SharedCable) serviceLinkedProgram(now,online);
        if (linked_ && (!localState.powered || !remoteState_.powered)) {
          stopBoth(now, "linked interlock");
          linked_ = false;
        }
      }
      if constexpr (Role == 1 && SharedCable) serviceParking(now, online && remoteHandshake_);
      if (!motionActive(now)) lease_.release();
      if (now - broadcastAt_ >= 200) broadcast(now);
    }
    if constexpr (Role!=2 || !MixedGan) sampleNetwork(now, online && (Role==2 ? remoteArmed_ : remoteHandshake_));
    if constexpr (Role != 0) {
      const bool radioOnline = diagnosticRadioOnline(now);
      if (diagnosticWasOnline_ && !radioOnline) ++radioDisconnects_;
      diagnosticWasOnline_ = radioOnline;
    }
    wasOnline_ = online;
    if constexpr (!HomeWifi && !MixedGan) {
      serviceApStandby(now);
      if (apStandby_) delay(5);
    }
  }
 private:
#if !defined(BLDC_MIXED_GAN) || BLDC_ROLE != 2
  void runError(int code,const char *message) {
    httpHeader("Cache-Control", "no-store");
    httpSend(code,"text/plain; charset=utf-8",message);
  }
  bool runDownloadSafe(uint32_t now) const {
    if constexpr(Role==1) if(sharedInterlockActive())return sharedHttpSafe(now);
    const auto own=local_.status(now);
    if(own.mode!=Mode::Idle || own.pwm[0] || own.pwm[1])return false;
    if constexpr(Role==1) {
      if(remoteHandshake_ && remoteBoot_ && now-radioAt_<LinkTimeout &&
          (remoteState_.mode!=Mode::Idle || remoteState_.pwm[0] || remoteState_.pwm[1]))return false;
      if(pending_.op!=Op::Idle && pending_.op!=Op::Stop && pending_.op!=Op::Abort)return false;
    }
    return true;
  }
  void serveRunPage() {
    String html(LAST_RUN_HTML),nav;
    if constexpr(Role!=2) {
      nav="<a href=\"/\">Керування</a><a href=\"/logs\">Журнал</a><a href=\"/logs/shared\">Спільні логи</a><a href=\"/network\">Мережа</a>";
      if constexpr(Role==1 && !MixedGan) {
        nav+= HomeWifi ? "<a href=\"http://carriage-02.local/logs2\">Каретка 2</a><a href=\"http://carriage-02.local/network\">Мережа каретки 2</a>" : "<a href=\"http://192.168.5.1/logs2\">Каретка 2 (її Wi-Fi)</a><a href=\"http://192.168.5.1/network\">Мережа каретки 2</a>";
      }
    } else nav="<a href=\"/logs2\">Оновити сторінку</a><a href=\"/network\">Мережа</a>";
    html.replace("__NAV__",nav);
    html.replace("__DEVICE__",Role==2?"BK2 · Remote":"BK1 · Main / Single");
    httpHeader("Cache-Control","no-store");httpSend(200,"text/html; charset=utf-8",html);
  }
  const LastRunTrace* completedRun() {
    if(!runDownloadSafe(millis())){runError(409,"Завантаження заблоковано під час руху.");return nullptr;}
    const auto id=strtoul(httpArg("run").c_str(),nullptr,10);
    const auto *r=local_.runTrace(id);
    if(!r){runError(503,"Журнал недоступний: не виділено PSRAM.");return nullptr;}
    if(!r->id) {
      String message="Ще немає прийнятого запуску двигунів.";
      if(local_.dshotFault()!=DshotFault::None)message+=" "+String(dshotFaultText(local_.dshotFault()));
      if(local_.lastFaultReset())message+=" "+String(local_.lastFaultReset());
      runError(404,message.c_str());
      return nullptr;
    }
    if(!r->complete){runError(409,"Запис ще триває: дочекайтеся зупинки.");return nullptr;}
    return r;
  }
  void serveRunMeta() {
    if(httpArg("history")=="1") {
      if(!runDownloadSafe(millis())){runError(409,"Зупиніть каретку.");return;}
      JsonDocument list;list["capacity"]=local_.traceCapacity();list["boot"]=boot_;
      auto rows=list["runs"].to<JsonArray>();
      for(size_t i=0;i<local_.traceCapacity();++i) {
        const auto* r=local_.historyAt(i);if(!r)continue;
        auto item=rows.add<JsonObject>();item["run"]=r->id;item["command"]=r->commandId;
        item["rows"]=r->rowCount();item["reason"]=r->reason;
      }
      String body;serializeJson(list,body);httpHeader("Cache-Control","no-store");httpSend(200,"application/json",body);return;
    }
    const auto *r=completedRun();if(!r)return;
    JsonDocument d; d["run"]=r->id;d["commandId"]=r->commandId;d["boot"]=boot_;d["rows"]=r->rowCount();d["duration"]=r->duration();
    d["peakA"]=r->peakCurrent;d["minV"]=r->minVoltage;
    d["hasIna"]=UseIna226;d["reason"]=r->reason;
    if(local_.lastFaultReset())d["resetResult"]=local_.lastFaultReset();
    String header; header.reserve(2100);char line[512];
    snprintf(line,sizeof(line),"BLDC last run | version=6 | carriage=%u | boot=%lu | reset=%d | run=%lu\n",Role==2?2U:1U,(unsigned long)boot_,int(esp_reset_reason()),(unsigned long)r->id);header+=line;
    snprintf(line,sizeof(line),"command=%u; dir=%d; value=%u; speedPreset=%.1f; requestedMetres=%.4f; requestedDurationMs=%lu; trackM=%.4f; startPositionM=%.4f\n",unsigned(r->command.op),int(r->command.direction),unsigned(r->command.value),double(presetKmh(r->command.speed)),double(r->command.metres),(unsigned long)r->command.duration,double(r->trackLength),double(r->startPosition));header+=line;
    snprintf(line,sizeof(line),"startedAt=%lu; stopAfterMs=%lu; durationMs=%lu; samples=%lu; maxSampleGapMs=%lu; settled=%d; bodyOverwritten=%lu; startupOverwritten=%lu\n",(unsigned long)r->startedAt,(unsigned long)(r->stoppedAt-r->startedAt),(unsigned long)r->duration(),(unsigned long)r->samples,(unsigned long)r->maxSampleGapMs,int(r->settled),(unsigned long)r->droppedBody(),(unsigned long)r->droppedStartup());header+=line;
    snprintf(line,sizeof(line),"Result: %s; fault=%u; minBatchV=%.3f; peakA=%.3f\n",
        r->reason,unsigned(r->finalFault),double(r->minVoltage),double(r->peakCurrent));header+=line;
    if(local_.dshotFault()!=DshotFault::None) {
      snprintf(line,sizeof(line),"DShot fault: %s\n",dshotFaultText(local_.dshotFault()));header+=line;
    }
    snprintf(line,sizeof(line),"Timing maxima since boot: loopMs=%lu wsMs=%lu jsonUs=%lu encoderUs=%lu powerTickUs=%lu nvsUs=%lu rmtFrameUs=%lu logAppendUs=%lu\n",
        (unsigned long)networkDiag_.maxLoopGap,(unsigned long)networkDiag_.maxWsServiceMs,(unsigned long)maxJsonUs_,
        (unsigned long)local_.maxEncoderUs(),(unsigned long)local_.maxPowerUs(),(unsigned long)local_.maxNvsUs(),
        (unsigned long)local_.maxRmtUs(),(unsigned long)eventLog.maxAppendUs());header+=line;
    snprintf(line,sizeof(line),"Network timing maxima: httpMs=%lu wsMs=%lu sendMs=%lu wifiMs=%lu otaMs=%lu motionGapMs=%lu queueDrop=%lu stale=%lu replyDrop=%lu\n",
        (unsigned long)networkDiag_.maxHttpServiceMs,(unsigned long)networkDiag_.maxWsServiceMs,
        (unsigned long)networkDiag_.maxSendMs,(unsigned long)networkDiag_.maxWifiServiceMs,
        (unsigned long)networkDiag_.maxOtaServiceMs,(unsigned long)control_.motionGapMs.load(),
        (unsigned long)control_.dropped.load(),(unsigned long)control_.stale.load(),(unsigned long)control_.replyDrops.load());header+=line;
    snprintf(line,sizeof(line),"DShot timing maxima: commandGapMs=%lu completedFrameGapMs=%lu\n",
        (unsigned long)local_.maxCommandGapMs(),(unsigned long)local_.maxDshotGapMs());header+=line;
    if(local_.lastFaultReset()) {
      snprintf(line,sizeof(line),"Latest reset attempt (boot ms %lu): %s %s\n",
          (unsigned long)local_.lastFaultResetAt(),local_.lastResetDshotCause(),local_.lastFaultReset());header+=line;
    }
    if(local_.lastReject()) {
      snprintf(line,sizeof(line),"Latest rejected command (boot ms %lu): %s\n",
          (unsigned long)local_.lastRejectAt(),local_.lastReject());header+=line;
    }
    snprintf(line,sizeof(line),"Central encoder: countsPerM=%.4f; ticksPerTurn=%.1f; startRaw=%lld; firstTickMs=%ld\n",
        double(CentreCountsPerM),double(BLDC_ENCODER_COUNTS_PER_TURN),(long long)r->startRaw,
        r->firstTickMs==UINT32_MAX?-1L:long(r->firstTickMs));header+=line;
    if(r->endpoint.valid) {
      const auto& e=r->endpoint;
      if(e.brakeAt) {
        snprintf(line,sizeof(line),"DShot cut: %s; atMs=%lu; positionM=%+.4f; speedKmh=%+.3f\n",
            e.boundaryBrake?"physical boundary safety cut":"final target stop",(unsigned long)(e.brakeAt-r->startedAt),
            double(e.brakePosition),double(e.brakeKmh));header+=line;
      }
      snprintf(line,sizeof(line),"ENDPOINT atMs=%lu; targetM=%+.4f; positionM=%+.4f; remainingM=%+.4f; centreTicks=%lld; centreKmh=%.3f\n",
          (unsigned long)(e.at-r->startedAt),double(e.target),double(e.position),double(e.remaining),
          (long long)e.ticks,double(e.speedKmh));header+=line;
    }
    header+="DShot values are commands. The single measuring wheel cannot identify individual drive speed or slip.\n";
    header+="MotorFault: 0=none 1=encoder_read 2=dshot_output 3=no_feedback 4=reversed 5=reserved 6=track_overrun 7=target_not_reached.\n";
    header+="Mode: 0=Idle 1=Target 2=Program 3=Jog 4=reserved 5=Survey 6=Park. Phase: 0=Drive 1=Brake 2=RadioCorrection 3=ReversalWait 4=SegmentWait. PowerReason: 0=none 1=overcurrent 2=low_voltage 3=bus_invalid 4=current_invalid 5=stale 6=locked.\n";
    header+="Sampling: 20ms nominal, body 500ms. Sections may overlap; sensor ages and validity are explicit. Pre-stop power uses the stop observation, not an earlier raw sample. Position uses the calibrated cable centre.\n";
    header+="Segment phase: 0=none 1=A-B 2=B-C 3=C-D. Output cause records the controller action, not an ESC measurement.\n";
    header+=LastRunTrace::CsvHeader;d["header"]=header;
    String body;serializeJson(d,body);httpHeader("Cache-Control","no-store");httpSend(200,"application/json",body);
  }
  void serveRunData() {
    const auto *r=completedRun();if(!r)return;
    const auto boot=strtoul(httpArg("boot").c_str(),nullptr,10),run=strtoul(httpArg("run").c_str(),nullptr,10);
    if(boot!=boot_ || run!=r->id){runError(409,"Звіт змінився; завантажте заново.");return;}
    const size_t after=strtoul(httpArg("after").c_str(),nullptr,10);
    if(after>=r->rowCount()){runError(400,"Некоректний курсор.");return;}
    String body;body.reserve(12*420);char line[512];
    for(size_t i=after;i<std::min(r->rowCount(),after+12);++i){const int n=r->csvRow(line,sizeof(line),i);if(n<0 || size_t(n)>=sizeof(line)){runError(500,"Рядок CSV не помістився в буфер.");return;}body+=line;}
    httpHeader("Cache-Control","no-store");httpSend(200,"text/plain; charset=utf-8",body);
  }
#endif
  bool enterCriticalStandby(uint32_t now) {
#ifndef BLDC_MIXED_GAN
    if constexpr (UseIna226 && InaMeasuresBatteryFeed) {
      // Recoverable undervoltage keeps HTTP, ESP-NOW and OTA running.
      if (!local_.batteryShutdown()) return false;
      criticalStandby_ = true;
      criticalAt_ = now;
      if constexpr (Role == 2) {
        local_.stop(now, "critical battery standby");
        remoteArmed_ = false;
      } else {
        stopBoth(now, "critical battery standby");
        lease_.release();
        linked_ = false;
      }
      local_.enterBatteryStandby();
      if(!splitEnabled()){
        if (otaReady_) { ArduinoOTA.end(); otaReady_ = false; }
        if constexpr (HomeWifi) WiFi.setSleep(true);
      }
      if (getCpuFrequencyMhz() > 80 && !setCpuFrequencyMhz(80))
        log("POWER", "Critical standby: CPU clock unchanged");
      log("POWER", "Battery standby K%d: trip=%u mV current=%u mV",Role,unsigned(local_.batteryTripMv()),unsigned(local_.status(now).mv));
      if constexpr (Role == 2) sendStatus(now);
      else {
        String notice = "{\"type\":\"battery_standby\"}";
        publishSocket(notice);
      }
      return true;
    }
#endif
    return false;
  }
#ifndef BLDC_MIXED_GAN
  void serveBatteryStatus() {
    const uint32_t now=millis();
    const auto s=local_.status(now);
    JsonDocument d;
    d["role"]=Role;d["boot"]=boot_;d["uptimeMs"]=now;
    d["build"]=__DATE__ " " __TIME__;
    d["resetReason"]=int(esp_reset_reason());
    d["voltageProtectionEnabled"]=EnableBatteryVoltageProtection;
    d["batteryCells"]=BLDC_BATTERY_CELLS;d["cutoffMv"]=CutoffMv;d["shutdownMv"]=ShutdownMv;d["recoveryMv"]=RecoveryMv;
    d["cutoffConfirmMs"]=BatteryCutoffConfirmMs;d["shutdownConfirmMs"]=BatteryShutdownConfirmMs;
    d["voltageMv"]=s.mv;d["voltageBasis"]="mean of valid samples per 100ms";d["currentA"]=s.amps;d["currentValid"]=s.currentValid;
    d["locked"]=s.locked;d["overCurrent"]=s.overCurrent;d["tripA"]=s.tripAmps;
    d["criticalStandby"]=criticalStandby_.load();d["shutdownRequested"]=local_.batteryShutdown();
    d["sag"]=local_.batterySag();
    d["restartReady"]=local_.batteryRestartReady(now);
    const auto p=local_.sharedPower(now);
    d["minimumMv"]=p.minimumMv;d["maximumMv"]=local_.batteryMaxBatchMv();
    d["tripMv"]=p.tripMv;d["sampleAgeMs"]=p.age;d["lowSamples"]=p.lowSamples;
    d["powerReason"]=inaFailureName(static_cast<InaFailure>(p.reason));
    String body;serializeJson(d,body);httpHeader("Cache-Control","no-store");
    httpSend(200,"application/json; charset=utf-8",body);
  }
  void serveBatteryPage() {
    const auto status = local_.status(millis());
    String html = "<!doctype html><html lang='uk'><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Замініть батарею</title><style>body{margin:0;min-height:100vh;display:grid;place-items:center;background:#171D19;color:#F2EDE3;font:16px system-ui;text-align:center}section{padding:24px}h1{font-size:clamp(28px,6vw,48px);margin:12px 0}strong{font-size:28px;color:#D99A50}p{color:#BAC2B2}</style><section><svg width='64' height='38' viewBox='0 0 64 38' fill='none' stroke='#D99A50' stroke-width='3'><rect x='2' y='3' width='54' height='32' rx='5'/><path d='M57 13h5v12h-5M29 10v12M29 26v2'/></svg><h1>Замініть батарею</h1>";
    if (status.mv) { html += "<strong>"; html += String(status.mv/1000.f, 2); html += " В</strong>"; }
    if (local_.batteryTripMv()) { html += "<p>Напруга спрацювання: "; html += String(local_.batteryTripMv()/1000.f, 2); html += " В</p>"; }
    html += "<p>Режим енергозбереження. Приводи заблоковані.</p><p>При порозі 6S зв’язок вимкнеться. Після відновлення живлення можна перезапустити каретку через кнопку нижче. Перед рухом повторно позначте центр.</p><form method='post' action='/battery/restart'><button type='submit'>Перезапустити після відновлення напруги</button></form><p><a style='color:#D99A50' href='/battery/status'>Діагностика живлення (JSON)</a> · <a style='color:#D99A50' href='/logs2'>Останній запуск</a></p></section></html>";
    httpHeader("Cache-Control", "no-store");
    httpSend(200, "text/html; charset=utf-8", html);
  }
  template<class Fn> static void eachSleepOutput(Fn fn) {
    for(uint8_t pin:{uint8_t(4),uint8_t(5)})fn(pin);
    for (uint8_t pin : {ServoPin, StrobePin, GreenPin, RedPin}) fn(pin);
  }
  void releaseSleepOutputs() {
    // Configure LOW before releasing any previous hold.
    eachSleepOutput([](uint8_t pin) {
      const auto gpio = static_cast<gpio_num_t>(pin);
      gpio_set_level(gpio, 0); gpio_set_direction(gpio, GPIO_MODE_OUTPUT); gpio_hold_dis(gpio);
    });
    gpio_deep_sleep_hold_dis();
  }
  void enterBatteryDeepSleep(uint32_t now) {
    local_.stop(now, "battery shutdown");
    bool held = true;
    DshotPair::shutdownActive();
    eachSleepOutput([&held](uint8_t pin) {
      const auto gpio = static_cast<gpio_num_t>(pin);
      const bool levelOk = gpio_set_level(gpio, 0) == ESP_OK;
      const bool directionOk = gpio_set_direction(gpio, GPIO_MODE_OUTPUT) == ESP_OK;
      const bool holdOk = gpio_hold_en(gpio) == ESP_OK;
      held &= levelOk && directionOk && holdOk;
    });
    if constexpr (Role != 0) { if (radioReady_) esp_now_deinit(); radioReady_ = false; }
    if(splitEnabled())control_.networkShutdown=true;
    else {MDNS.end();WiFi.mode(WIFI_OFF);}
    if (!held) {
      // Stay locked with the radio off if a safe hold cannot be established.
      shutdownFallback_ = true;
      log("POWER", "GPIO hold failed; manual power-off required");
      return;
    }
    gpio_deep_sleep_hold_en();
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    log("POWER", "Battery shutdown: deep sleep until external reset");
    esp_deep_sleep_start();
  }
  void tickCriticalStandby() {
    if (shutdownFallback_) { delay(100); return; }
    const uint32_t now = millis();
    local_.tick(now, false);
    if(batteryRestartRequested_ && now-batteryRestartAt_>=250) {
      batteryRestartRequested_=false;
      if(local_.batteryRestartReady(now)) ESP.restart();
    }
    if (local_.batteryShutdown() && now - criticalAt_ >= 650U) {
      enterBatteryDeepSleep(now); return;
    }
    if(!splitEnabled())if constexpr (HomeWifi) serviceHomeWifi();
    if constexpr (Role == 2) {
      // Report the locked state to Main; never permit motion.
      if (networkReady()) receiveRadio(now);
      if (now - sentAt_ >= 200U) sendStatus(now);
    } else {
      // Main issued an abort on entry; absent commands also trip the remote watchdog.
      if constexpr (Role == 1) {
        if (radioReady_ && now - criticalAt_ >= 650U) { esp_now_deinit(); radioReady_ = false; }
      }
      if(!splitEnabled())socket_.loop();
      if (socketClients() && now - criticalNoticeAt_ >= 500U) {
        criticalNoticeAt_ = now;
        String notice = "{\"type\":\"battery_standby\"}";
        publishSocket(notice);
      }
    }
    if(!splitEnabled())server_.handleClient();
    delay(10);
  }
#endif
  void wakeApStandby(uint32_t now) {
    if (criticalStandby_) return;
    lastApUseAt_ = now;
    if (!apStandby_) return;
    apStandby_ = false;
    local_.setStandby(false);
    if (getCpuFrequencyMhz() != activeCpuMHz_ && !setCpuFrequencyMhz(activeCpuMHz_))
      log("POWER", "AP standby: could not restore active CPU clock");
    log("POWER", "AP standby ended; CPU=%lu MHz", (unsigned long)getCpuFrequencyMhz());
  }
  void serviceApStandby(uint32_t now) {
    if (!apStandbyEnabled_ || now - apStandbyCheckAt_ < 250) return;
    apStandbyCheckAt_ = now;
    const bool browserConnected = Role != 2 && socketClients() != 0;
    if (WiFi.softAPgetStationNum() || browserConnected || motionActive(now) || !local_.standbyReady(now)) {
      wakeApStandby(now);
      return;
    }
    if (apStandby_ || now - lastApUseAt_ < 120000) return;
    if (activeCpuMHz_ > 80 && !setCpuFrequencyMhz(80))
      log("POWER", "AP standby: could not reduce CPU clock");
    local_.setStandby(true);
    apStandby_ = true;
    log("POWER", "AP standby started; Wi-Fi available; CPU=%lu MHz", (unsigned long)getCpuFrequencyMhz());
  }
  bool expireOperator(uint32_t now) {
    if (lease_.expireOwner(now)) log("NET", "Command owner released; autonomous run continues");
    if (!lease_.expired(now)) return false;
    ++networkDiag_.leaseTimeouts;
    stopBoth(now, lease_.autonomous ? "link: operator absence 120 s" : "link: operator heartbeat timeout"); lease_.release();
    notifyClient("Втрачено зв’язок з оператором. Рух зупинено.");
    return true;
  }
  bool networkReady() const { return !HomeWifi || (splitEnabled()?control_.wifiUp.load():WiFi.status()==WL_CONNECTED); }
  bool diagnosticRadioOnline(uint32_t now) const {
    if constexpr (Role == 0) return false;
    return radioReady_ && networkReady() && remoteBoot_ && now-radioAt_<LinkTimeout &&
        (Role == 2 ? remoteArmed_ : remoteHandshake_);
  }
  void recordRadioRx(uint32_t at, int8_t rssi) {
    if (radioRxPackets_ && int32_t(at-radioAt_) >= 0)
      radioMaxGapMs_=std::max(radioMaxGapMs_,uint32_t(at-radioAt_));
    ++radioRxPackets_;
    remoteRssi_=rssi;
    radioAt_=at;
  }
  void serveNetworkPage() {
    httpHeader("Cache-Control", "no-store");
    httpSend(200, "text/html; charset=utf-8", NETWORK_HTML);
  }
  void serveNetworkStatus() {
    JsonDocument d;
    unsigned clients=0;
    if constexpr (Role != 2) clients=socketClients();
    NetworkView view;
    if(splitEnabled()){
      view.connected=control_.wifiUp.load();view.rssi=control_.rssi.load();
      view.channel=control_.wifiChannel.load();view.ip=IPAddress(control_.wifiIp.load());
    }
    networkDiag_.serialize(d,HomeWifi,boot_,clients,splitEnabled()?&view:nullptr);
#if !defined(BLDC_MIXED_GAN) || BLDC_ROLE != 2
    d["max_state_json_us"]=maxJsonUs_;
    d["max_encoder_us"]=local_.maxEncoderUs();
    d["max_power_tick_us"]=local_.maxPowerUs();
    d["max_nvs_us"]=local_.maxNvsUs();
    d["max_rmt_frame_us"]=local_.maxRmtUs();
    d["max_dshot_completed_frame_gap_ms"]=local_.maxDshotGapMs();
    d["max_dshot_command_gap_ms"]=local_.maxCommandGapMs();
    d["max_log_append_us"]=eventLog.maxAppendUs();
#endif
    d["split_tasks"]=splitEnabled();d["max_motion_gap_ms"]=control_.motionGapMs.load();
    d["command_queue_drops"]=control_.dropped.load();d["stale_commands"]=control_.stale.load();
    d["socket_reply_drops"]=control_.replyDrops.load();
    d["role"]=Role; d["mixed"]=MixedGan; d["identity_ok"]=identityOk_;
    d["fixed_mac_required"]=bool(BLDC_ENABLE_RADIO)&&Role!=0&&!MixedGan;
    if constexpr (Role != 0) {
      const uint32_t now=millis();
      const bool online=diagnosticRadioOnline(now);
      d["radio_ready"]=radioReady_; d["radio_online"]=online;
      d["radio_rx_packets"]=radioRxPackets_; d["radio_disconnects"]=radioDisconnects_;
      d["radio_max_gap_ms"]=radioMaxGapMs_; d["radio_timeout_ms"]=LinkTimeout;
      if(radioRxPackets_) d["radio_age_ms"]=now-radioAt_;
      if(online && remoteRssi_>-127 && remoteRssi_<0) d["radio_rssi_dbm"]=remoteRssi_;
    }
    String body; serializeJson(d,body);
    httpHeader("Cache-Control", "no-store");
    httpSend(200, "application/json", body);
  }
  void startMdns() {
    const char *host = deviceName_.c_str();
    if (!MDNS.begin(host)) {
      log("WIFI", "mDNS failed for %s.local; use the IP address", host);
      return;
    }
#if !defined(BLDC_MIXED_GAN) || BLDC_ROLE != 2
    MDNS.addService("http", "tcp", 80);
#endif
    if (OtaPassword[0]) MDNS.enableArduino(3232, true);
  }
  void startOta() {
    if (criticalStandby_) return;
    if (!OtaPassword[0]) {
      log("OTA", "disabled: set MC_OTA_PASSWORD in the firmware configuration; flash once over USB");
      return;
    }
    ArduinoOTA.setHostname(deviceName_.c_str());
    ArduinoOTA.setPort(3232);
    ArduinoOTA.setPassword(OtaPassword);
    ArduinoOTA.setMdnsEnabled(false); // The HTTP server and OTA share the mDNS instance above.
    ArduinoOTA.onStart([this] {
      if(splitEnabled()){
        control_.otaActive=true;
        DshotPair::shutdownActive();
        enqueueUrgent(UiEventKind::Ota);
        log("OTA","update started; motor output locked");
        return;
      }
      const uint32_t now = millis();
      if constexpr (!HomeWifi && !MixedGan) wakeApStandby(now);
      if constexpr (Role == 2) {
        local_.stop(now, "OTA update");
        remoteArmed_ = false;
      } else {
        stopBoth(now, "OTA update");
      }
      DshotPair::shutdownActive();
      log("OTA", "update started; motors stopped");
    });
    ArduinoOTA.onEnd([] { log("OTA", "update complete; restarting"); });
    ArduinoOTA.onError([](ota_error_t error) { log("OTA", "update failed, error=%u", unsigned(error)); });
    ArduinoOTA.begin();
    otaReady_ = true;
    log("OTA", "ready on %s:3232", (HomeWifi ? WiFi.localIP() : WiFi.softAPIP()).toString().c_str());
  }
  void serviceHomeWifi() {
    const IPAddress current = networkReady() ? WiFi.localIP() : IPAddress();
    const uint32_t now=millis();
    if(current==IPAddress() && now-wifiReportAt_>=5000U){
      wifiReportAt_=now;
      log("WIFI","Waiting SSID=%s status=%d reason=%lu",StationSsid,int(WiFi.status()),(unsigned long)networkDiag_.reason.load());
    }
    if (current == homeIp_) return;
    if (homeIp_ != IPAddress()) {
      if (otaReady_) {
        ArduinoOTA.end();
        otaReady_ = false;
      }
      MDNS.end();
    }
    if (current != IPAddress()) {
      startMdns();
      startOta();
    }
    homeIp_ = current;
    if (current == IPAddress()) log("WIFI", "BK%d home Wi-Fi disconnected", Role == 2 ? 2 : 1);
    else {
      log("WIFI", "BK%d IP=%s SSID=%s channel=%ld", Role == 2 ? 2 : 1,
          current.toString().c_str(), WiFi.SSID().c_str(), WiFi.channel());
      if constexpr (Role != 2) log("WEB", "main site http://%s.local/ or http://%s/", deviceName_.c_str(), current.toString().c_str());
    }
  }
  static constexpr const uint8_t *peer() {
#ifdef BLDC_MIXED_GAN
    return Role == 1 ? pair::GanMac : pair::BkMac;
#else
    return roleMac(Role==1);
#endif
  }
  static inline QueueHandle_t frames_ = nullptr;
  static void onRadio(const esp_now_recv_info_t *info, const uint8_t *data, int length) {
    if (!frames_ || !info || !data || length != sizeof(Packet) ||
        memcmp(info->src_addr, peer(), 6) != 0) return;
    Frame frame{};
    memcpy(&frame.packet, data, sizeof(Packet));
    if (frame.packet.magic != RadioMagic || !frame.packet.sender || frame.packet.profile != PairProfile) return;
    frame.receivedAt = millis();
    frame.rssi = info->rx_ctrl ? info->rx_ctrl->rssi : -127;
    xQueueSend(frames_, &frame, 0);
  }
  void startRadio() {
    const uint8_t empty[6]{};
    if (memcmp(peer(), empty, 6) == 0) {
      log("RADIO", "set station MAC addresses in Settings.h");
      return;
    }
    frames_ = xQueueCreate(10, sizeof(Frame));
    if (!frames_ || esp_now_init() != ESP_OK) return;
    esp_now_peer_info_t p{};
    memcpy(p.peer_addr, peer(), 6);
    p.channel = HomeWifi ? 0 : Channel;
    p.ifidx = WIFI_IF_STA;
    radioReady_ = esp_now_add_peer(&p) == ESP_OK &&
      esp_now_register_recv_cb(onRadio) == ESP_OK;
    log("RADIO", "ready=%d", radioReady_);
  }
  void send(Packet &packet, uint32_t now) {
    sentAt_ = now;
    if (!radioReady_ || !networkReady()) return;
    packet.sender = boot_;
    packet.receiver = remoteBoot_;
    esp_now_send(peer(), reinterpret_cast<const uint8_t *>(&packet), sizeof(packet));
  }
  void sendCommand(uint32_t now) {
    if (!remoteBoot_) return;
    Packet p;
    p.sequence = sequence_;
    p.command = pending_;
    p.logSequence = remoteLogSequence_;
    p.pairPermit = local_.status(now).powered && remoteHandshake_ && now - radioAt_ < LinkTimeout &&
        (!(runtimeShared_ || remoteRuntimeShared_) ||
          (!calJogSettling_ && (calJogNode_ ? calJogNode_==2 && sharedJogPermit(now,2,calJogDir_,true) : runtimePairHealthy(now))));
    if constexpr (!MixedGan) {
      p.status.maxMps=sharedMotionCap(1,now);
      // Command packets carry the granted independent-program barrier.
      p.status.centreCount=linkedProgramActive_?int32_t(linkedProgramGrant_):0;
      // Command packets reuse target for the soft tracking cap in m/s.
      p.status.target=sharedTrackingCap(1,now);
      // Command packets use this spare flag to allow stationary remote HTTP.
      p.status.ready=sharedHttpSafe(now) && pending_.op==Op::Idle;
      // Independent lighting request, no motion sequence changes.
      if(lightPending_&&remoteHandshake_){p.status.lightState=lightDesired_;p.status.remainingMs=lightRevision_;}
    }
    send(p, now);
  }
  void sendStatus(uint32_t now) {
    Packet p;
    p.statusPacket = 1;
    p.sequence = appliedSeq_;
    p.accepted = commandAccepted_;
    p.status = local_.status(now);
    // Status packets do not execute commands; reuse the spare value for confirmed geometry.
    if constexpr (!MixedGan) {
      p.command.metres = local_.trackLength();
      p.command.value = (runtimeShared_ ? 1 : 0) | (local_.pairCorridor()?2:0) |
          (local_.pairQuiet(now)?4:0) | (local_.pairServoMoving(now)?8:0);
      // Status-only fields transport the actual INA226 diagnostic without growing the packet.
      const auto power=local_.sharedPower(now);
      p.command.duration=power.age;p.command.direction=int8_t(power.reason);p.command.speed=power.lowSamples;
      p.command.servoClosed=uint8_t(power.minimumMv);p.command.servoOpen=uint8_t(power.minimumMv>>8);
      p.command.servoOpenTicks=uint8_t(power.tripMv);p.command.servoClosedTicks=uint8_t(power.tripMv>>8);
      // Tuning is unused in status packets; echo the LED revision.
      memcpy(&p.command.tuning,&lightAppliedRevision_,sizeof(lightAppliedRevision_));
#if !defined(BLDC_MIXED_GAN) || BLDC_ROLE != 2
      const uint16_t confirm=local_.currentConfirmMs();
      memcpy(reinterpret_cast<uint8_t*>(&p.command.tuning)+4,&confirm,sizeof(confirm));
#endif
    }
    char line[EventLineSize]{};
    p.logSequence = eventLog.next(acknowledgedLogSequence_, line);
    if (p.logSequence) {
      snprintf(p.logLine, sizeof(p.logLine), "%s", line);
      // Do not end a truncated UTF-8 message in the middle of a character.
      const size_t n=strlen(p.logLine);
      if (line[n] && (uint8_t(line[n]) & 0xC0)==0x80) {
        size_t end=n;
        while (end && (uint8_t(line[end]) & 0xC0)==0x80) --end;
        p.logLine[end]=0;
      }
    }
    send(p, now);
  }
  void receiveRadio(uint32_t now) {
    Frame f{};
    if (!frames_) return;
    for (unsigned i = 0; i < 10 && xQueueReceive(frames_, &f, 0) == pdTRUE; ++i) {
      if (int32_t(now - f.receivedAt) > 200) continue;
      const uint32_t receivedAt = int32_t(now - f.receivedAt) < 0 ? now : f.receivedAt;
      const auto &p = f.packet;
      if constexpr (Role == 2) {
        if (p.statusPacket || p.receiver != boot_) continue;
        if (p.sender != remoteBoot_ || !remoteArmed_) {
          if (p.command.op != Op::Idle && p.command.op != Op::Stop && p.command.op != Op::Abort) continue;
          local_.stop(now, "radio session established");
          remoteBoot_ = p.sender;
          acknowledgedLogSequence_ = 0;
          appliedSeq_ = p.sequence;
          lightAppliedRevision_=0;
          remoteArmed_ = true;
          commandAccepted_ = true;
        }
        if (int32_t(p.sequence - appliedSeq_) < 0) continue;
        recordRadioRx(receivedAt, f.rssi);
        pairPermit_ = p.pairPermit;
        remoteHttpSafe_=p.status.ready;
        remotePairCap_=std::isfinite(p.status.maxMps)?std::clamp(p.status.maxMps,0.f,SharedMaxKmh/3.6f):0.f;
        remotePairTrackingCap_=std::isfinite(p.status.target)?std::clamp(p.status.target,0.f,remotePairCap_):0.f;
        if (p.logSequence <= eventLog.latest()) acknowledgedLogSequence_ = p.logSequence;
#if !defined(BLDC_MIXED_GAN) || BLDC_ROLE != 2
        if constexpr(!MixedGan) {
          const uint8_t requested=uint8_t(p.status.lightState);
          if(validLight(requested)&&newerLightRevision(p.status.remainingMs,lightAppliedRevision_)) {
            if(local_.setLights(requested,now))lightAppliedRevision_=p.status.remainingMs;
          }
        }
#endif
        if (p.sequence == appliedSeq_) {
          if constexpr(!MixedGan&&!SharedCable)
            if(p.command.op==Op::Idle&&p.status.centreCount>0)
              local_.releaseLinkedPass(uint32_t(p.status.centreCount),now);
          continue;
        }
        appliedSeq_ = p.sequence;
        if constexpr (!HomeWifi && !MixedGan) {
          if (p.command.op != Op::Idle) wakeApStandby(now);
        }
        const bool pairDrive=p.command.op==Op::PairMove || p.command.op==Op::PairServo ||
            (runtimeShared_ && p.command.op==Op::Jog);
        commandAccepted_ = p.command.op == Op::Idle ||
          ((!pairDrive || (pairPermit_ && now-radioAt_<=SharedFreshMs)) && local_.execute(p.command, now));
        if constexpr(!MixedGan&&!SharedCable)
          if(commandAccepted_&&p.command.op==Op::Idle&&p.status.centreCount>0)
            local_.releaseLinkedPass(uint32_t(p.status.centreCount),now);
        if (commandAccepted_ && p.command.op==Op::SharedSetup) runtimeShared_=p.command.value==1;
        if (!commandAccepted_) log("RADIO", "rejected operation=%u", unsigned(p.command.op));
      } else {
        if (!p.statusPacket || (p.receiver != 0 && p.receiver != boot_)) continue;
        remoteHandshake_ = p.receiver == boot_;
        if (remoteBoot_ != p.sender) {
          if (linked_ || sharedInterlockActive() || soloConfirmed_) local_.stop(now, "peer discovered or restarted");
          soloConfirmed_=false;
          if (pairActive(pairPhase_) || remotePairCorridor_) {pairPhase_=PairPhase::Fault;runtimeFault_=true;}
          surveying_ = false;
          parking_ = false;
          armParking(false);
          linked_ = false;
          remoteBoot_ = p.sender;
          endpointSeen_[1]=0;
          lightPending_=false;
          trackLengthM_[1] = 2 * TrackHalfLengthM;
          ui_.metricPreset[1] = 5;
          remoteLogSequence_ = 0;
          powerSeq_[1] = 0;
          runs_[1] = RunSummary{};
          log("RADIO", "BK2 session online");
          pending_ = Command{};
          sequence_++;
        }
        if (p.logSequence > remoteLogSequence_) {
          if(p.logSequence-remoteLogSequence_>1)
            log("RADIO","BK2 log gap: %lu..%lu",(unsigned long)(remoteLogSequence_+1),(unsigned long)(p.logSequence-1));
          remoteLogSequence_ = p.logSequence;
          eventLog.append(p.logLine);
        }
        remoteState_ = p.status;
        if constexpr (!MixedGan) {
          uint32_t lightAck=0;memcpy(&lightAck,&p.command.tuning,sizeof(lightAck));
          uint16_t confirm=0;
          memcpy(&confirm,reinterpret_cast<const uint8_t*>(&p.command.tuning)+4,sizeof(confirm));
          remoteConfirmMs_=confirm>=MinOverCurrentConfirmMs&&confirm<=MaxOverCurrentConfirmMs?confirm:OverCurrentConfirmMs;
          if(lightPending_&&p.receiver==boot_&&lightAck==lightRevision_&&lightPreference(uint8_t(p.status.lightState))==lightDesired_)lightPending_=false;
          remoteRuntimeShared_=(p.command.value&1)!=0;
          remotePairCorridor_=(p.command.value&2)!=0;
          remotePairQuiet_=(p.command.value&4)!=0;
          remotePairServoMoving_=(p.command.value&8)!=0;
          remoteSharedPower_.age=p.command.duration;remoteSharedPower_.reason=uint8_t(p.command.direction);
          remoteSharedPower_.lowSamples=p.command.speed;
          remoteSharedPower_.minimumMv=uint16_t(p.command.servoClosed)|(uint16_t(p.command.servoOpen)<<8);
          remoteSharedPower_.tripMv=uint16_t(p.command.servoOpenTicks)|(uint16_t(p.command.servoClosedTicks)<<8);
        }
        if (isfinite(p.command.metres) && p.command.metres >= MinTrackLengthM && p.command.metres <= MaxTrackLengthM)
          trackLengthM_[1] = p.command.metres;
        recordPwm(1, remoteState_, receivedAt);
        recordPower(1, remoteState_, receivedAt);
        recordRadioRx(receivedAt, f.rssi);
        if (p.receiver == boot_ && p.sequence == sequence_ && pending_.op != Op::Idle) {
          if(sharedInterlockActive() && pending_.op!=Op::Jog)
            log("RADIO","BK2 ack op=%u seq=%lu ok=%u",unsigned(pending_.op),(unsigned long)sequence_,unsigned(p.accepted));
          const bool alignNow=pending_.op==Op::SharedSetup && alignAfterSetup_ && p.accepted && runtimeShared_ && remoteRuntimeShared_;
          if (pending_.op==Op::SharedSetup) {
            alignAfterSetup_=false;runtimeFault_=!p.accepted || remoteRuntimeShared_!=runtimeShared_;
            if constexpr(requireTrackConfirmation) trackConfirmed_=!runtimeFault_&&fabsf(local_.trackLength()-trackLengthM_[1])<.001f;
            if(trackSyncNeeded_) {
              const bool confirmed=!runtimeFault_&&fabsf(local_.trackLength()-trackLengthM_[1])<.001f;
              if(confirmed) {
                trackSyncNeeded_=false;trackSyncAttempted_=false;
                runtimeFault_=trackSyncHadFault_;trackSyncHadFault_=false;
                notifyClient("Довжина троса підтверджена K1/K2.");
              } else {
                runtimeFault_=true;
                notifyClient("K2 не підтвердила довжину. Перевірте межі та повторіть застосування.");
              }
            }
          }
          if(pending_.op==Op::Reset && pending_.value==2 && p.accepted) {
            if(runtimeShared_&&runtimeFault_)pairStopRecoveryPending_=true;
            notifyClient("K2: ручне калібрування доступне. Рух лише при утриманні кнопки.");
          }
          if(pending_.op==Op::Reset && pending_.value==1) {
            if(p.accepted) {
              if(runtimeShared_)pairStopRecoveryPending_=true;
              notifyClient(runtimeShared_?
                "Помилки позиціонування скинуто; очікуємо закриття парного коридору.":
                "K2: помилку енкодера скинуто. Центр збережено. Подайте нову команду.");
            } else notifyClient("K2: відновлення відхилено; перевірте межі, живлення та енкодери.");
          }
          if(pending_.op==Op::PairRecover) {
            runtimeFault_=!p.accepted||pairCorridorActive();
            if(!runtimeFault_) {
              setPairPhase(PairPhase::Idle,now);
              notifyClient("Парний захист скинуто. Координати збережено. Перевірте центри та зони.");
            }
          }
          if (!p.accepted) {
            log("CMD_REJECT","K2 op=%u seq=%lu fault=%u power=%u ready=%u center=%u",unsigned(pending_.op),(unsigned long)sequence_,unsigned(remoteState_.fault),unsigned(remoteSharedPower_.reason),unsigned(remoteState_.ready),unsigned(remoteState_.centered));
            notifyClient(pending_.op == Op::Zero || pending_.op == Op::ClearReference ?
                "Каретка 2: мітку не змінено. Зупиніть каретку та перевірте енкодер й етап калібрування." :
                "K2: команда відхилена; причина у журналі CMD_REJECT");
            if (linked_ || sharedInterlockActive()) {
              stopBoth(now, "remote rejected command");
              linked_ = false;
              continue;
            }
          }
          if(p.accepted&&pending_.op==Op::Reset&&pending_.value==0){
            if(runtimeShared_&&runtimeFault_)pairStopRecoveryPending_=true;
            notifyClient("K2: захист перевірено. Координати не обнулено; нова команда потрібна.");
          }
          if (pending_.op == Op::TrackLength) {
            if(p.accepted) {trackLengthM_[1]=pending_.metres;notifyClient("Довжина троса підтверджена K1/K2.");}
            else notifyClient("K2 відхилила довжину. Повторіть застосування для обох.");
          }
          if (p.accepted && pending_.op == Op::Speed && speedPreset(pending_.speed))
            ui_.metricPreset[1] = pending_.speed;
          if (p.accepted && pending_.op == Op::Zero) {
            if(runtimeShared_&&runtimeFault_)pairStopRecoveryPending_=true;
            notifyClient(SharedCable ? "Каретка 2: край позначено." : "Каретка 2: мітку встановлено, відліки оновлено.");
          }
          if (p.accepted && pending_.op == Op::ClearReference)
            notifyClient("Каретка 2: мітку скинуто. Встановіть каретку на зовнішню мітку.");
          pending_ = Command{};
          sequence_++;
          if(alignNow && !beginPair(now,false,true))
            rejectShared("Вирівнювання",1,diagReason(pairStartBlock(now)));
        }
      }
    }
  }
  struct PowerPoint {
    uint32_t at;
    float amps;
    InaPeaks peaks;
    uint16_t mv;
    uint8_t carriage;
    bool averageValid;
  };
  static constexpr uint32_t PowerCapacity = Role==2?(MixedGan?1:640):1280;  // At least 60 s at 10 Hz from each carriage.

  void recordPower(uint8_t index, const Status &s, uint32_t now) {
    if (!s.hasIna226 || s.inaPeaks.sequence == powerSeq_[index]) return;
    powerSeq_[index] = s.inaPeaks.sequence;
    powerHistory_[powerEnd_ % PowerCapacity] = {now, s.amps, s.inaPeaks, s.mv, index, s.currentValid};
    ++powerEnd_;
    if(s.inaPeaks.flags & InaInterval) runs_[index].current(now,s.inaPeaks.interval, (s.inaPeaks.flags & InaClipped)!=0);
  }

  void serializePower(JsonDocument &result, bool sameBoot) {
    const uint8_t sources = (UseIna226 ? (Role==2 ? 2 : 1) : 0) | (Role == 1 && remoteState_.hasIna226 ? 2 : 0);
    result["inaSources"] = sources;
    if (!sources) return;
    auto rows = result["power"].to<JsonArray>();
    uint32_t cursor = sameBoot ? strtoul(httpArg("powerAfter").c_str(), nullptr, 10) : 0;
    const uint32_t oldest = powerEnd_ > PowerCapacity ? powerEnd_ - PowerCapacity : 0;
    result["powerGap"] = sameBoot && (cursor < oldest || cursor > powerEnd_);
    cursor = cursor <= powerEnd_ ? max(cursor, oldest) : oldest;
    for (uint8_t i = 0; i < 48 && cursor < powerEnd_; ++i, ++cursor) {
      const auto &point = powerHistory_[cursor % PowerCapacity];
      auto row = rows.add<JsonArray>();
      row.add(point.at);
      row.add(point.carriage);
      if (point.averageValid) row.add(point.amps); else row.add(nullptr);
      if (point.peaks.flags & InaInterval) row.add(point.peaks.interval); else row.add(nullptr);
      if (point.mv) row.add(point.mv / 1000.0f); else row.add(nullptr);
      if (point.peaks.flags & InaStartup) row.add(point.peaks.startup); else row.add(nullptr);
      row.add(point.peaks.flags);
      if (point.mv && (point.peaks.flags & InaBatteryFeed)) row.add(batteryChargePercent(point.mv));
      else row.add(nullptr);
    }
    result["powerCursor"] = cursor;
    result["powerPending"] = cursor < powerEnd_;
  }

  void recordPwm(uint8_t index, const Status &s, uint32_t now) {
    const bool valid=s.calibrated&&s.fault!=MotorFault::EncoderRead&&isfinite(s.centreMps)&&!(MixedGan&&index==1);
    const int16_t actual=valid?int16_t(std::lround(std::clamp(s.centreMps*360.f,-32767.f,32767.f))):0;
    pwmHistory_.record(now,index,s.pwm[0],uint8_t(s.fault),
        actual,int16_t(std::lround(presetKmh(s.speed)*100.f)),s.targetCentiKmh,valid);
    const unsigned dshot=bldcDshotValue(unsigned(abs(s.pwm[0])));
    runs_[index].update(now,s.mode!=Mode::Idle,valid,s.centreMps*3.6f,dshot,
        s.targetCentiKmh/100.f,uint8_t(s.fault));
  }

  void serializeRun(JsonObject obj,uint8_t index) {
    const auto &r=runs_[index];
    obj["seen"]=r.seen;
    if(!r.seen) return;
    obj["active"]=r.active; obj["incomplete"]=r.incomplete; obj["elapsed"]=r.elapsed;
    obj["samples"]=r.samples; obj["peakGoal"]=r.peakGoal; obj["fault"]=r.fault;
    if(r.speedValid) { obj["peakKmh"]=r.peakSpeed; obj["goalAtPeak"]=r.goalAtPeak; obj["peakAt"]=r.peakAt; }
    if(r.currentValid) { obj["peakA"]=r.peakCurrent; obj["clipped"]=r.clipped; }
    obj["peakDshot"]=r.peakDshot;
  }

  void serializePwm(JsonDocument &result, bool sameBoot) {
    result["pwmSources"] = (Role==2 ? 2 : 1) | (Role == 1 && remoteBoot_ ? 2 : 0);
    auto rows = result["pwm"].to<JsonArray>();
    const uint32_t requested = sameBoot ? strtoul(httpArg("pwmAfter").c_str(), nullptr, 10) : 0;
    uint32_t cursor = pwmHistory_.resume(requested);
    result["pwmGap"] = sameBoot && requested != cursor;
    for (uint8_t i = 0; i < 48 && cursor < pwmHistory_.end(); ++i, ++cursor) {
      const auto &point = pwmHistory_.at(cursor);
      auto row = rows.add<JsonArray>();
      row.add(point.at);
      row.add(point.carriage);
      row.add((point.command<0?-1:1)*int(bldcDshotValue(unsigned(abs(point.command)))));
      row.add(point.fault);
      if(point.speedValid)row.add(point.actual/100.f);else row.add(nullptr);
      row.add(point.requested/100.f);row.add(point.profile/100.f);
    }
    result["pwmCursor"] = cursor;
    result["pwmPending"] = cursor < pwmHistory_.end();
    auto runData=result["runs"].to<JsonArray>();
    serializeRun(runData.add<JsonObject>(),0);
    serializeRun(runData.add<JsonObject>(),1);
  }

  void sampleNetwork(uint32_t now, bool radioOnline) {
    if (networkHistory_.end() && now - networkSampleAt_ < 1000) return;
    networkSampleAt_ = now;
    const bool wifiUp = HomeWifi ? networkReady() : (WiFi.getMode() & WIFI_AP) != 0;
    const auto &n = networkDiag_;
    NetworkPoint point{now,n.disconnects.load(),n.gotIp.load(),n.wsOpened,n.wsClosed,n.leaseTimeouts,n.reason.load(),n.maxLoopGap,n.maxBroadcastGap,ESP.getFreeHeap(),
      Role != 0 && remoteBoot_ ? now-radioAt_ : UINT32_MAX,
      int16_t(HomeWifi && wifiUp ? (splitEnabled()?control_.rssi.load():WiFi.RSSI()) : -127),int16_t(Role != 0 && radioOnline ? remoteRssi_ : -127),
      uint16_t(Role==2?0:socketClients()),uint8_t(wifiUp),uint8_t(Role != 0 && radioOnline)};
    networkHistory_.push(point);
  }
  void serializeNetworkHistory(JsonObject d, uint32_t requestedBoot, uint32_t requestedAfter) {
    uint32_t after = requestedBoot == boot_ ? requestedAfter : 0;
    const uint32_t first = networkHistory_.begin(), end = networkHistory_.end();
    const bool truncated = after < first || after > end;
    if (truncated) after = first;
    d["boot"] = boot_; d["truncated"] = truncated; d["mode"] = HomeWifi ? "STA" : "AP"; d["radio"] = Role != 0;
    auto rows = d["rows"].to<JsonArray>();
    for (unsigned count=0; after<end && count<20; ++count,++after) {
      const auto &p = networkHistory_.at(after); auto r=rows.add<JsonArray>();
      r.add(p.at); if(p.wifiRssi > -127 && p.wifiRssi < 0) r.add(p.wifiRssi); else r.add(nullptr);
      if(p.radioRssi > -127 && p.radioRssi < 0) r.add(p.radioRssi); else r.add(nullptr);
      r.add(p.wifiUp); r.add(p.radioUp); r.add(p.wifiDrops); r.add(p.gotIp); r.add(p.wsOpen); r.add(p.wsClose); r.add(p.leaseTimeout); r.add(p.reason); r.add(p.loopGap); r.add(p.broadcastGap); r.add(p.heap); r.add(p.clients);
      if(p.remoteAge != UINT32_MAX) r.add(p.remoteAge); else r.add(nullptr);
    }
    d["cursor"]=after; d["pending"]=after<end;
  }
  void serveNetworkHistory() {
    JsonDocument d;
    serializeNetworkHistory(d.to<JsonObject>(), strtoul(httpArg("boot").c_str(), nullptr, 10),
                            strtoul(httpArg("after").c_str(), nullptr, 10));
    String body; serializeJson(d,body); httpHeader("Cache-Control","no-store"); httpSend(200,"application/json; charset=utf-8",body);
  }
  void serveEventLog() {
    const auto requestedBoot = strtoul(httpArg("boot").c_str(), nullptr, 10);
    uint32_t cursor = requestedBoot == boot_ ? strtoul(httpArg("after").c_str(), nullptr, 10) : 0;
    if (cursor > eventLog.latest()) cursor = 0;
    JsonDocument result;
    result["boot"] = boot_;
    result["eventGap"] = requestedBoot == boot_ && eventLog.latest() > EventLogCapacity && cursor < eventLog.latest() - EventLogCapacity;
    auto lines = result["lines"].to<JsonArray>();
    for (uint8_t i = 0; i < 24; ++i) {
      char line[EventLineSize]{};
      const uint32_t next = eventLog.next(cursor, line);
      if (!next) break;
      lines.add(String(line));
      cursor = next;
    }
    result["cursor"] = cursor;
    result["eventPending"] = cursor < eventLog.latest();
    if (httpArg("network") == "1") {
      serializeNetworkHistory(result["network"].to<JsonObject>(), requestedBoot,
                              strtoul(httpArg("networkAfter").c_str(), nullptr, 10));
    }
    serializePower(result, requestedBoot == boot_);
    serializePwm(result, requestedBoot == boot_);
    String body;
    serializeJson(result, body);
    httpHeader("Cache-Control", "no-store");
    httpSend(200, "application/json; charset=utf-8", body);
  }
  void serveSharedLog() {
    const uint32_t now=millis();
    JsonDocument d;
    const uint32_t requestedBoot=strtoul(httpArg("boot").c_str(),nullptr,10);
    uint32_t cursor=requestedBoot==boot_?strtoul(httpArg("after").c_str(),nullptr,10):0;
    if(cursor>eventLog.latest())cursor=0;
    d["boot"]=boot_;d["remoteBoot"]=remoteBoot_;d["uptimeMs"]=now;
    d["radioAgeMs"]=remoteBoot_?now-radioAt_:0;d["remoteOnline"]=diagnosticRadioOnline(now);
    d["rssi"]=remoteRssi_;d["mainShared"]=runtimeShared_;d["remoteShared"]=remoteRuntimeShared_;
    d["faultLatched"]=runtimeFault_;d["pairPhase"]=unsigned(pairPhase_);
    d["lastSharedFault"]=lastSharedFault_;
    d["traceId"]=sharedTrace_?sharedTrace_->id:0;
    d["traceRows"]=sharedTrace_?sharedTrace_->size():0;
    d["traceComplete"]=sharedTrace_&&sharedTrace_->complete;
    d["faultTraceId"]=faultTrace_?faultTrace_->id:0;
    d["faultTraceRows"]=faultTrace_?faultTrace_->size():0;
    d["pendingOp"]=unsigned(pending_.op);d["pendingAgeMs"]=pending_.op==Op::Idle?0:now-pendingAt_;
    d["sequence"]=sequence_;d["linked"]=linked_;d["jogNode"]=calJogNode_;d["settling"]=calJogSettling_;
    d["leaseOwner"]=lease_.owner;d["leaseAgeMs"]=lease_.age(now);
    d["httpSafe"]=sharedHttpSafe(now);d["notice"]=notice_;d["lastStop"]=lastSystemStop_;
    d["autoBlock"]=diagReason(runtimePairBlock(now));
    auto jog=d["jog"].to<JsonArray>();
    for(int i=1;i<=2;++i) {
      auto a=jog.add<JsonObject>();a["left"]=diagReason(sharedJogBlock(now,i,-1,calJogNode_==i));
      a["right"]=diagReason(sharedJogBlock(now,i,1,calJogNode_==i));
    }
    const Status own=local_.status(now);
    const Status samples[2]={own,remoteState_};
    auto nodes=d["nodes"].to<JsonArray>();
    for(unsigned i=0;i<2;++i) {
      const auto& s=samples[i];auto n=nodes.add<JsonObject>();
      n["online"]=i?diagnosticRadioOnline(now):true;
      n["mode"]=unsigned(s.mode);n["ready"]=s.ready;n["powered"]=s.powered;
      n["centered"]=s.centered;n["calibrated"]=s.calibrated;n["surveyed"]=s.surveyed;
      n["canZero"]=s.canZero;n["fault"]=unsigned(s.fault);
      n["locked"]=s.locked;n["overCurrent"]=s.overCurrent;n["currentValid"]=s.currentValid;
      n["volts"]=s.mv/1000.f;n["amps"]=s.amps;n["servo"]=s.servo;
      n["position"]=s.position;n["target"]=s.target;n["trackM"]=i?trackLengthM_[1]:local_.trackLength();
      n["centreMps"]=s.centreMps;
      n["centreCount"]=s.centreCount;
      n["dshot"]=bldcDshotValue(unsigned(abs(s.pwm[0])));
      if constexpr(!MixedGan) {
        const auto power=i?remoteSharedPower_:local_.sharedPower(now);
        n["powerReason"]=power.reason;n["powerAgeMs"]=power.age;n["minMv"]=power.minimumMv;
        n["tripMv"]=power.tripMv;n["peakA"]=s.inaPeaks.interval;n["tripA"]=s.tripAmps;
      }
      if constexpr(!MixedGan) {
        n["quiet"]=i?remotePairQuiet_:local_.pairQuiet(now);
        n["corridor"]=i?remotePairCorridor_:local_.pairCorridor();
      }
    }
    if(own.centered&&remoteState_.centered)d["gapM"]=innerAxleGap(own.position,remoteState_.position,WheelbaseMm/1000.f);
    d["eventGap"]=eventLog.latest()>EventLogCapacity&&cursor<eventLog.latest()-EventLogCapacity;
    auto lines=d["lines"].to<JsonArray>();
    for(unsigned i=0;i<24;++i) {
      char line[EventLineSize]{};const uint32_t next=eventLog.next(cursor,line);
      if (!next) {
        break;
      }
      lines.add(String(line));
      cursor = next;
    }
    d["cursor"]=cursor;d["pending"]=cursor<eventLog.latest();
    String body;serializeJson(d,body);httpHeader("Cache-Control","no-store");
    httpSend(200,"application/json; charset=utf-8",body);
  }
  SharedNodeTrace makeSharedNode(const Status& s,const SharedPowerTrace& power,bool online,bool quiet,bool corridor) const {
    SharedNodeTrace n;
    n.power=power;n.position=s.position;n.target=s.target;n.left=s.leftAxle;n.right=s.rightAxle;
    n.amps=s.amps;n.peakA=s.inaPeaks.interval;n.startPeakA=s.inaPeaks.startup;n.tripA=s.tripAmps;n.limitA=s.currentLimitA;
    n.mv=s.mv;n.powerFlags=s.inaPeaks.flags;n.targetCentiKmh=s.targetCentiKmh;
    n.mode=uint8_t(s.mode);n.fault=uint8_t(s.fault);n.servoAngle=s.servoTarget;
    n.flags=(online?1:0)|(s.ready?2:0)|(s.powered?4:0)|(s.centered?8:0)|(s.calibrated?16:0)|
        (s.surveyed?32:0)|(s.currentValid?64:0)|(s.locked?128:0)|(s.overCurrent?256:0)|
        (s.servo?512:0)|(quiet?1024:0)|(corridor?2048:0);
    n.centreCount=s.centreCount;n.centreCps=s.centreCps;n.centreVelocity=s.centreMps;
    n.command=s.pwm[0];
    return n;
  }
  void captureSharedTrace(uint32_t now,const char* event="",bool force=false) {
    if constexpr(Role==1 && !MixedGan && !SharedCable && UseIna226) {
      if(!sharedTrace_||!sharedTrace_->collecting||(!force&&!sharedTrace_->due(now)))return;
      SharedTraceRow row;
      row.at=now;row.radioAge=remoteBoot_?now-radioAt_:UINT32_MAX;row.radioPackets=radioRxPackets_;
      row.remoteBoot=remoteBoot_;row.sequence=sequence_;row.phase=uint8_t(pairPhase_);row.pending=uint8_t(pending_.op);
      row.jog=uint8_t(calJogNode_);row.flags=(runtimeShared_?1:0)|(remoteRuntimeShared_?2:0)|
        (runtimeFault_?4:0)|(calJogSettling_?8:0)|(linked_?16:0)|(pairActive(pairPhase_)?32:0);
      row.rssi=remoteRssi_;row.cap1=sharedMotionCap(0,now);
      row.cap2=sharedMotionCap(1,now);
      row.block=diagReason(calJogNode_?sharedJogBlock(now,calJogNode_,calJogDir_,true):runtimePairBlock(now));
      row.event=event;
      row.node[0]=makeSharedNode(local_.status(now),local_.sharedPower(now),networkReady(),local_.pairQuiet(now),local_.pairCorridor());
      row.node[1]=makeSharedNode(remoteState_,remoteSharedPower_,diagnosticRadioOnline(now),remotePairQuiet_,remotePairCorridor_);
      sharedTrace_->add(row,force);
    }
  }
  bool startSharedTrace(uint32_t now) {
    if(!sharedTrace_)return false;
    if(sharedTrace_==faultTrace_) {
      if(!spareTrace_) {
        void* mem=heap_caps_malloc(sizeof(SharedRunTrace),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(mem)spareTrace_=new(mem) SharedRunTrace;
        else return false;
      }
      sharedTrace_=spareTrace_;spareTrace_=nullptr;
    }
    sharedTrace_->id=sharedTraceSerial_;
    sharedTrace_->begin(now);sharedTraceSerial_=sharedTrace_->id;
    traceFaultPending_=false;
    return true;
  }
  void captureSharedFailure(uint32_t now,const char* reason) {
    lastSharedFault_=reason;
    if constexpr(Role==1 && !MixedGan && !SharedCable && UseIna226) {
      const auto own=local_.status(now);
      const auto recoverable=[](uint8_t code) {
        return code==uint8_t(InaFailure::None)||code==uint8_t(InaFailure::LowVoltage)||
          code==uint8_t(InaFailure::BusInvalid)||code==uint8_t(InaFailure::CurrentInvalid)||
          code==uint8_t(InaFailure::Stale);
      };
      voltageRecoveryPending_=!runtimeFault_ && own.fault==MotorFault::None &&
        remoteState_.fault==MotorFault::None && !own.overCurrent && !remoteState_.overCurrent &&
        ((!strcmp(reason,"K1_POWER") && recoverable(local_.sharedPower(now).reason)) ||
         (!strcmp(reason,"K2_POWER") && recoverable(remoteSharedPower_.reason)));
      pairStopRecoveryPending_=false;
    }
    if(sharedTrace_) {
      if(!sharedTrace_->collecting && !startSharedTrace(now))return;
      traceFaultPending_=true;
      sharedTrace_->stopReason(reason);captureSharedTrace(now,reason,true);
    }
  }
  void serviceSharedTrace(uint32_t now) {
    if constexpr(Role==1 && !MixedGan && !SharedCable && UseIna226) {
      if(!sharedTrace_)return;
      const bool active=motionActive(now)||!statusStill(local_.status(now))||
          (diagnosticRadioOnline(now)&&!statusStill(remoteState_));
      if(runtimeShared_&&active&&!sharedTrace_->collecting && startSharedTrace(now))
        captureSharedTrace(now,"RUN_START",true);
      if(sharedTrace_->collecting) {
        captureSharedTrace(now);sharedTrace_->service(now,active);
        if(traceFaultPending_&&sharedTrace_->complete) {
          if(faultTrace_&&faultTrace_!=sharedTrace_)spareTrace_=faultTrace_;
          faultTrace_=sharedTrace_;traceFaultPending_=false;
        }
      }
    }
  }
  void serveSharedRunMeta() {
    if(!sharedHttpSafe(millis())) {runError(409,"Зупиніть обидві каретки.");return;}
    const auto* trace=httpArg("kind")=="fault"?faultTrace_:sharedTrace_;
    if(!trace) {runError(404,"Запис недоступний.");return;}
    const auto& t=*trace;
    if(!t.id||!t.size()) {runError(404,"Спільний запуск ще не записано.");return;}
    if(!t.complete) {runError(409,"Запис ще триває; дочекайтеся зупинки.");return;}
    JsonDocument d;
    d["boot"]=boot_;d["run"]=t.id;d["rows"]=t.size();d["dropped"]=t.dropped();d["durationMs"]=t.finishedAt-t.startedAt;
    d["maxGapMs"]=t.maxGap;d["reason"]=t.reason;d["lastSharedFault"]=lastSharedFault_;
    String header="BLDC shared last run | version=3 | main boot=";
    header+=String(boot_);header+=" | run=";header+=String(t.id);header+="\n";
    header+="Rows=";header+=String(t.size());header+="; dropped=";header+=String(t.dropped());
    header+="; maxSampleGapMs=";header+=String(t.maxGap);header+="; durationMs=";header+=String(t.finishedAt-t.startedAt);
    header+="\nStop: ";header+=t.reason;header+="\n";
    header+="Main sampling 20ms nominal; K2 status typically 80ms. Repeated radioPackets means repeated K2 sample. radioAgeMs measures receive age, not sensor timestamp.\n";
    header+="Node flags: 1 online, 2 ready, 4 powered, 8 centered, 16 calibrated, 32 zone, 64 currentValid, 128 locked, 256 overCurrent, 512 servo, 1024 quiet, 2048 corridor.\n";
    header+="Run flags: 1 mainShared, 2 remoteShared, 4 latched, 8 settling, 16 linked, 32 pairActive. PowerReason: 0 none, 1 overcurrent, 2 low_voltage, 3 bus_invalid, 4 current_invalid, 5 stale, 6 locked. DShot displays the command. Counts are relative to the calibration mark.\n";
    header+="Axle coordinates are derived from carriage centres and wheelbase. Gap requires both references. Coordinator speed caps are separate from measured speeds.\n";
    header+="elapsedMs,mainMs,radioAgeMs,radioPackets,remoteBoot,commandSeq,pairPhase,pendingOp,jogNode,runFlags,rssi,capK1Kmh,capK2Kmh,block,event";
    for(unsigned i=1;i<=2;++i) {
      const char* p=SharedRunTrace::NodeHeader();
      while(*p){header+=",K";header+=String(i);header+="_";while(*p&&*p!=',')header+=*p++;if(*p==',')++p;}
    }
    header+=",axleGapM,centreGapM\n";d["header"]=header;
    String body;serializeJson(d,body);httpHeader("Cache-Control","no-store");httpSend(200,"application/json; charset=utf-8",body);
  }
  void serveSharedRunData() {
    if(!sharedHttpSafe(millis())) {runError(409,"Зупиніть обидві каретки.");return;}
    const auto* trace=httpArg("kind")=="fault"?faultTrace_:sharedTrace_;
    if(!trace||!trace->complete) {runError(409,"Немає завершеного запису.");return;}
    const auto& t=*trace;
    if(strtoul(httpArg("boot").c_str(),nullptr,10)!=boot_||
        strtoul(httpArg("run").c_str(),nullptr,10)!=t.id) {runError(409,"Запис змінився.");return;}
    const size_t after=strtoul(httpArg("after").c_str(),nullptr,10);
    if(after>=t.size()){runError(400,"Некоректний курсор.");return;}
    String body;body.reserve(64*700);char row[1600];
    for(size_t i=after;i<std::min(t.size(),after+64);++i) {
      if(t.csvRow(row,sizeof(row),i)<0){runError(500,"Рядок CSV перевищив буфер.");return;}
      body+=row;
    }
    httpHeader("Cache-Control","no-store");httpSend(200,"text/plain; charset=utf-8",body);
  }
  bool recoverSharedPair(uint32_t now) {
    if constexpr(Role==1 && !MixedGan && !SharedCable && UseIna226) {
      if(!runtimeShared_||!remoteRuntimeShared_||(!runtimeFault_&&!pairCorridorActive())||pairActive(pairPhase_)||
          !diagnosticRadioOnline(now)||now-radioAt_>SharedFreshMs||pending_.op!=Op::Idle||
          !local_.pairQuiet(now)||!remotePairQuiet_||local_.pairServoMoving(now)||remotePairServoMoving_||
          local_.status(now).servo||remoteState_.servo)return false;
      Command c;c.op=Op::PairRecover;
      if(!local_.execute(c,now))return false;
      pending_=c;pendingAt_=now;++sequence_;sendCommand(now);
      log("PAIR","recovery requested; motion remains blocked until ACK");
      return true;
    }
    return false;
  }
  void notifyClient(const char *msg) {
    log("NOTICE", "%s", msg);
    notice_ = msg;
    JsonDocument d;
    d["type"] = "notice";
    d["message"] = msg;
    String payload;
    serializeJson(d, payload);
    publishSocket(payload);
  }
  void rejectShared(const char* operation,int node,const char* reason) {
    char message[180];
    snprintf(message,sizeof(message),"K%d · %s: %s",node,operation,reason?reason:"OK");
    notifyClient(message);
    log("SHARED","REJECT K%d %s %s",node,operation,reason?reason:"OK");
  }
  static constexpr bool requireTrackConfirmation=Role==1&&!MixedGan&&!SharedCable&&UseIna226;
  bool soloReady() const {
    return requireTrackConfirmation&&trackConfirmed_&&soloConfirmed_&&!remoteBoot_&&!runtimeShared_&&!remoteRuntimeShared_;
  }
  bool sharedInterlockActive() const { return SharedCable || runtimeShared_ || remoteRuntimeShared_; }
  // A single predicate supplies both control decisions and diagnostic reasons.
  const char* sharedBaseBlock(uint32_t now,bool explicitRetry=false) const {
    if constexpr(Role!=1 || MixedGan || SharedCable || !UseIna226) return "PROFILE";
    if(!runtimeShared_ || !remoteRuntimeShared_)return "MODE_MISMATCH";
    if constexpr(requireTrackConfirmation) if(!trackConfirmed_)return "LENGTH_MISMATCH";
    if(trackSyncNeeded_)return "LENGTH_MISMATCH";
    if(runtimeFault_&&!explicitRetry)return "LATCHED";
    if(!networkReady()||!remoteHandshake_||!remoteBoot_)return "RADIO_SESSION";
    if(now-radioAt_>SharedFreshMs)return "RADIO_STALE";
    if(pending_.op==Op::SharedSetup)return "SETUP_ACK";
    if(fabsf(local_.trackLength()-trackLengthM_[1])>.001f)return "LENGTH_MISMATCH";
    return nullptr;
  }
  const char* sharedJogBlock(uint32_t now,int node,int direction,bool active=false) const {
    if(node<1||node>2||(direction!=-1&&direction!=1))return "ARGUMENT";
    // A prior shared latch blocks automatic commands, not supervised calibration.
    if(const char* b=sharedBaseBlock(now,true))return b;
    if(calJogSettling_)return "JOG_SETTLING";
    if(pairCorridorActive()||pairActive(pairPhase_))return "PAIR_CORRIDOR";
    if(calJogNode_&&calJogNode_!=node)return "OTHER_JOG";
    if(active&&now-calJogAt_>=CalibrationJogTimeoutMs)return "JOG_TIMEOUT";
    const auto own=local_.status(now);
    const auto& moving=node==1?own:remoteState_;
    const auto& other=node==1?remoteState_:own;
    if(own.fault!=MotorFault::None)return "K1_MOTOR_FAULT";
    if(remoteState_.fault!=MotorFault::None)return "K2_MOTOR_FAULT";
    if(!own.powered)return "K1_POWER";
    if(!remoteState_.powered)return "K2_POWER";
    if(!own.ready)return "K1_NOT_READY";
    if(!remoteState_.ready)return "K2_NOT_READY";
    if(own.servo||remoteState_.servo)return "SERVO_ACTIVE";
    if(other.mode!=Mode::Idle||other.pwm[0]||other.pwm[1]||
        !std::isfinite(other.centreMps)||fabsf(other.centreMps)>.02f)return "OTHER_MOVING";
    if(moving.mode!=Mode::Idle&&moving.mode!=Mode::Jog)return "SELECTED_BUSY";
    if(!active&&pending_.op!=Op::Idle&&!(calJogNode_==node&&pending_.op==Op::Jog))return "COMMAND_ACK";
    if(!moving.calibrated)return "MOTOR_CALIBRATION"; // Encoder geometry only.
    if(!(moving.maxMps>0))return "SELECTED_BUSY";
    if(moving.centered) {
      const float base=WheelbaseMm/1000.f;
      const float limit=local_.trackLength()*.5f-base*.5f-CalibrationEndReserveM;
      const float margin=std::max(.015f,moving.tuning.stopMm/1000.f);
      if(calibrationRoom(moving.position,limit,direction)<=margin)return "PHYSICAL_END";
    }
    if(!own.centered||!remoteState_.centered)return nullptr;
    if(!own.calibrated||!remoteState_.calibrated)return "MOTOR_CALIBRATION";
    const float gap=innerAxleGap(own.position,remoteState_.position,WheelbaseMm/1000.f);
    const float v1=own.centreMps,v2=remoteState_.centreMps;
    if(!std::isfinite(gap)||!std::isfinite(v1)||!std::isfinite(v2))return "ODOMETRY_INVALID";
    const bool gapSafe=pairGapSafe(gap,v1,v2);
    if(!gapSafe&&(v1>.02f||v2<-.02f))return "CLOSING_WHILE_NEAR";
    // Reserve room for the commanded jog before the first encoder update.
    const float nextV1=node==1&&direction>0?std::max(v1,CalibrationJogMps):v1;
    const float nextV2=node==2&&direction<0?std::min(v2,-CalibrationJogMps):v2;
    return calibrationDirectionAllowed(node,direction,true,pairGapSafe(gap,nextV1,nextV2))?
        nullptr:"GAP_TOO_SMALL";
  }
  bool sharedJogPermit(uint32_t now,int node,int direction,bool active=false) const {
    return sharedJogBlock(now,node,direction,active)==nullptr;
  }
  const char* runtimePairBlock(uint32_t now,bool explicitRetry=false,bool alignment=false) const {
    alignment=alignment||pairAligning(pairPhase_)||pairPhase_==PairPhase::Arm;
    if(const char* b=sharedBaseBlock(now,explicitRetry))return b;
    if(calJogNode_)return "MANUAL_JOG";
    if(calJogSettling_)return "JOG_SETTLING";
    const auto own=local_.status(now);
    if(own.fault!=MotorFault::None)return "K1_MOTOR_FAULT";
    if(remoteState_.fault!=MotorFault::None)return "K2_MOTOR_FAULT";
    if(!own.powered)return "K1_POWER";
    if(!remoteState_.powered)return "K2_POWER";
    if(!own.ready)return "K1_NOT_READY";
    if(!remoteState_.ready)return "K2_NOT_READY";
    if(!own.centered)return "K1_NO_CENTRE";
    if(!remoteState_.centered)return "K2_NO_CENTRE";
    const float base=WheelbaseMm/1000.f;
    if(!std::isfinite(own.position)||!std::isfinite(remoteState_.position)||
       !std::isfinite(own.centreMps)||!std::isfinite(remoteState_.centreMps))return "ODOMETRY_INVALID";
    if(!alignment && !own.surveyed)return "K1_OUTSIDE_ZONE";
    if(!alignment && !remoteState_.surveyed)return "K2_OUTSIDE_ZONE";
    const float gap=innerAxleGap(own.position,remoteState_.position,WheelbaseMm/1000.f);
    const float v1=own.centreMps;
    const float v2=remoteState_.centreMps;
    if constexpr(!MixedGan) {
      if(local_.pairCorridor()||remotePairCorridor_||pairActive(pairPhase_)||alignment) {
        const bool transition=pairPhase_==PairPhase::Arm||pairPhase_==PairPhase::RestoreArm||pairPhase_==PairPhase::Disarm||pairPhase_==PairPhase::AlignArm||pairPhase_==PairPhase::AlignDisarm||pairPhase_==PairPhase::ReturnLeft;
        if(!transition&&local_.pairCorridor()!=remotePairCorridor_)return "CORRIDOR_MISMATCH";
        if(!std::isfinite(own.position)||!std::isfinite(remoteState_.position))return "ODOMETRY_INVALID";
        if(alignment) {
          const PairGeometry g{local_.trackLength(),base};
          if(!g.valid()||g.outer()<g.alignPosition()+.10f||
             own.position<-g.outer()||
             remoteState_.position>g.outer())return "ALIGN_OUTSIDE_SAFE_TRACK";
        }
        return pairGapSafe(gap,v1,v2)?nullptr:"PAIR_GAP";
      }
    }
    return sharedOdometryGapOk(gap,v1,-v2)?nullptr:"ZONE_GAP";
  }
  bool runtimePairHealthy(uint32_t now,bool explicitRetry=false) const {
    return runtimePairBlock(now,explicitRetry)==nullptr;
  }
  const char* sharedTargetBlock(uint32_t now) const {
    if(pairActive(pairPhase_)||pairCorridorActive())return "PAIR_CORRIDOR";
    if(const char* reason=runtimePairBlock(now))return reason;
    if(pending_.op!=Op::Idle)return "COMMAND_ACK";
    return nullptr;
  }
  static const char* diagReason(const char* reason) {return reason?reason:"OK";}
  static bool statusStill(const Status& s) {
    return s.mode==Mode::Idle&&!s.pwm[0]&&!s.pwm[1]&&!s.servo&&
      fabsf(s.centreMps)<=.02f;
  }
  bool sharedHttpSafe(uint32_t now) const {
    if(!statusStill(local_.status(now))||calJogNode_||pairActive(pairPhase_)||surveying_||parking_)return false;
    if constexpr(Role==1) {
      if(remoteBoot_&&now-radioAt_<LinkTimeout&&!statusStill(remoteState_))return false;
      switch(pending_.op) {
        case Op::Idle:case Op::Stop:case Op::Abort:case Op::MotorStop:
        case Op::SharedSetup:case Op::PairRecover:case Op::Reset:case Op::Zero:case Op::ClearReference:
        case Op::Speed:case Op::TrackLength:case Op::SpeedProfile:case Op::ServoTiming:case Op::ServoAngles:case Op::CurrentLimit:
          break;
        default:return false;
      }
    }
    return true;
  }
  void recordSharedDiagnostics(uint32_t now) {
    if constexpr(MixedGan||SharedCable||Role==0)return;
    if(!sharedInterlockActive()) {diagWasShared_=false;return;}
    if(diagWasShared_&&now-diagAt_<250)return;
    diagAt_=now;
    const auto own=local_.status(now);
    if constexpr(Role==1) {
      const char* reasons[5]={diagReason(runtimePairBlock(now)),
        diagReason(sharedJogBlock(now,1,-1,calJogNode_==1)),
        diagReason(sharedJogBlock(now,1,1,calJogNode_==1)),
        diagReason(sharedJogBlock(now,2,-1,calJogNode_==2)),
        diagReason(sharedJogBlock(now,2,1,calJogNode_==2))};
      const char* names[5]={"AUTO","K1 LEFT","K1 RIGHT","K2 LEFT","K2 RIGHT"};
      for(unsigned i=0;i<5;++i) {
        if(!diagWasShared_||strcmp(diagLast_[i],reasons[i])) {
          diagLast_[i]=reasons[i];
          log("SHARED","%s %s",names[i],reasons[i]);
        }
      }
      const unsigned flags=(own.centered?1:0)|(own.surveyed?2:0)|
        (remoteState_.centered?4:0)|(remoteState_.surveyed?8:0)|
        (remotePairQuiet_?16:0)|(calJogSettling_?32:0)|(runtimeFault_?64:0);
      if(!diagWasShared_||flags!=diagFlags_) {
        diagFlags_=flags;
        log("SHARED","flags=%u x1=%+.2f x2=%+.2f age=%lu",flags,
          double(own.position),double(remoteState_.position),(unsigned long)(now-radioAt_));
      }
    } else {
      const unsigned flags=(pairPermit_?1:0)|(own.ready?2:0)|(own.centered?4:0)|
        (own.surveyed?8:0)|(own.powered?16:0)|(remoteHttpSafe_?32:0);
      if(!diagWasShared_||flags!=diagFlags_) {
        diagFlags_=flags;
        log("SHARED","permit=%u ready=%u ref=%u zone=%u http=%u",
          unsigned(pairPermit_),unsigned(own.ready),unsigned(own.centered),unsigned(own.surveyed),unsigned(remoteHttpSafe_));
      }
    }
    diagWasShared_=true;
  }
  bool pairCorridorActive() const {
    if constexpr (!MixedGan) return local_.pairCorridor() || remotePairCorridor_;
    return false;
  }
  float sharedMotionCap(unsigned i,uint32_t now) const {
    if constexpr(MixedGan || Role!=1)return 0.f;
    if(!runtimeShared_)return SharedMaxKmh/3.6f;
    if(calJogSettling_)return 0.f;
    if(calJogNode_)return calJogNode_==i+1 &&
      sharedJogPermit(now,int(i+1),calJogDir_,true)?CalibrationJogMps:0.f;
    if(!runtimePairHealthy(now))return 0.f;
    if(pairCorridorActive())return pairSpeedCap(i,now);
    const auto own=local_.status(now);
    return sharedZoneSpeedCap(innerAxleGap(own.position,remoteState_.position,WheelbaseMm/1000.f));
  }
  float pairSpeedCap(unsigned i,uint32_t now) const {
    if constexpr (MixedGan || Role!=1) return 0.f;
    if (!runtimePairHealthy(now)) return 0.f;
    const auto own=local_.status(now);
    const float gap=innerAxleGap(own.position,remoteState_.position,WheelbaseMm/1000.f);
    const float other=i==0?-remoteState_.centreMps:
        own.centreMps;
    const PairGeometry g{local_.trackLength(),WheelbaseMm/1000.f};
    const auto step=pairStep(pairPhase_,g,alignLeftOut_);
    const float x[2]={own.position,remoteState_.position};
    int direction[2]={0,0};
    for(unsigned n=0;n<2;++n)if(step.action[n]==PairAction::Move) {
      const float error=step.target[n]-x[n];
      if(!std::isfinite(error))return 0.f;
      direction[n]=error>PairSettleM?1:error<-PairSettleM?-1:0;
    }
    // Preserve the closing envelope during the final approach as well.
    const int closingDirection=direction[i]?direction[i]:(i==0?1:-1);
    const float cap=pairDirectionalCap(i,closingDirection,gap,other);
    // Alignment is deliberately slower than the paired passage.
    return pairAligning(pairPhase_)?std::min(cap,.50f):cap;
  }
  float sharedTrackingCap(unsigned i,uint32_t now) const {
    const float hard=sharedMotionCap(i,now);
    if constexpr(MixedGan||Role!=1)return hard;
    if(!pairCorridorActive()||!pairActive(pairPhase_)||hard<=0)return hard;
    const auto own=local_.status(now);
    const PairGeometry g{local_.trackLength(),WheelbaseMm/1000.f};
    const auto step=pairStep(pairPhase_,g,alignLeftOut_);
    const float x[2]={own.position,remoteState_.position};
    int direction[2]={0,0};
    for(unsigned n=0;n<2;++n)if(step.action[n]==PairAction::Move) {
      const float error=step.target[n]-x[n];
      if(!std::isfinite(error))return 0.f;
      direction[n]=error>PairSettleM?1:error<-PairSettleM?-1:0;
    }
    return pairTrackingCap(pairPhase_,i,x[0],x[1],direction[0],direction[1],hard);
  }
  const char* pairStartBlock(uint32_t now) const {
    if constexpr (Role==1 && !MixedGan && !SharedCable && UseIna226) {
      const PairGeometry g{local_.trackLength(),WheelbaseMm/1000.f};
      const auto own=local_.status(now);
      if(!g.valid())return "PAIR_TRACK_GEOMETRY";
      if(pairActive(pairPhase_))return "PAIR_ACTIVE";
      if(pending_.op!=Op::Idle)return "COMMAND_ACK";
      if(const char* reason=runtimePairBlock(now,false,true))return reason;
      if(own.servo||remoteState_.servo||local_.pairServoMoving(now)||remotePairServoMoving_)return "SERVO_ACTIVE";
      if(!local_.pairQuiet(now)||!remotePairQuiet_)return "WAIT_QUIET";
      if(!pairGapSafe(innerAxleGap(own.position,remoteState_.position,WheelbaseMm/1000.f),0,0))return "PAIR_GAP";
      return nullptr;
    }
    return "PROFILE";
  }
  bool pairStartAllowed(uint32_t now,bool /*alignment*/=false) const {
    return pairStartBlock(now)==nullptr;
  }
  void setPairPhase(PairPhase p,uint32_t now) {
    pairPhase_=p;pairIssued_=false;pairAt_=now;pairAckAt_=0;pairAcked_=false;
    pairFollowerIssued_=false;
    log("PAIR","phase=%u",unsigned(p));
    if(p==PairPhase::StageRight)notifyClient("Парна робота: одночасна підготовка праворуч, дистанція 2 м.");
    else if(p==PairPhase::AlignRight)notifyClient("Одночасне вирівнювання K1 / K2.");
    else if(p==PairPhase::Ready)notifyClient("Парна робота: обидві каретки готові.");
    else if(p==PairPhase::SoloCenter)notifyClient("Парна робота: одиночний цикл K1.");
    else if(p==PairPhase::Pass)notifyClient("Парна робота: синхронний прохід.");
    else if(p==PairPhase::Done)notifyClient("Парна робота завершена. K1 ліворуч, K2 праворуч.");
    else if(p==PairPhase::Idle)notifyClient("Каретки у своїх зонах. Повторно оберіть звичайний режим.");
  }
  bool beginPair(uint32_t now,bool restore=false,bool alignment=false) {
    if(!pairStartAllowed(now,alignment))return false;
    runtimeFault_=false;
    linked_=false; // The sequence owns both carriages independently of the link button.
    const PairGeometry g{local_.trackLength(),WheelbaseMm/1000.f};
    alignLeftOut_=std::min(local_.status(now).position,-g.alignPosition());
    setPairPhase(alignment?PairPhase::AlignArm:restore?PairPhase::RestoreArm:PairPhase::Arm,now);
    if(startSharedTrace(now))captureSharedTrace(now,alignment?"ALIGN_START":"PAIR_START",true);
    notifyClient(alignment?"Вирівнювання K1 / K2 біля центральної резервної зони.":restore?"Повернення кареток у власні зони.":"Парна робота: підготовка стартових позицій.");
    return true;
  }
  Command pairCommand(PairAction action,float target) const {
    Command c;
    switch(action) {
      case PairAction::Arm:c.op=Op::PairArm;c.value=(pairAligning(pairPhase_)||pairPhase_==PairPhase::Arm)?1:0;break;
      case PairAction::Disarm:c.op=Op::PairDisarm;break;
      case PairAction::Move:c.op=Op::PairMove;c.metres=target;break;
      case PairAction::Open:c.op=Op::PairServo;c.value=1;break;
      case PairAction::Close:c.op=Op::PairServo;c.value=0;break;
      default:break;
    }
    return c;
  }
  void pairFail(uint32_t now,const char* why) {
    captureSharedFailure(now,why);
    runtimeFault_=true;pairPhase_=PairPhase::Fault;
    stopBoth(now,why);
    notifyClient("Парна робота: зупинено обидві каретки. Перевірте журнал, позиції та відстань. Автоповтор вимкнено.");
  }
  void servicePair(uint32_t now) {
    if constexpr (Role==1 && !MixedGan && !SharedCable && UseIna226) {
      if (!pairActive(pairPhase_))return;
      if (!runtimePairHealthy(now) || now-pairAt_>PairPhaseTimeoutMs) {
        const char* block=runtimePairBlock(now);
        const char* reason=block?block:"PAIR_PHASE_TIMEOUT";
        log("PAIR","phase=%u block=%s",unsigned(pairPhase_),reason);
        pairFail(now,reason);return;
      }
      const PairGeometry g{local_.trackLength(),WheelbaseMm/1000.f};
      if (!g.valid()) {pairFail(now,"pair geometry invalid");return;}
      const auto step=pairStep(pairPhase_,g,alignLeftOut_);
      if(!pairIssued_) {
        if(pending_.op!=Op::Idle)return;
        if(!local_.pairQuiet(now)||!remotePairQuiet_)return;
        const auto c1=pairCommand(step.action[0],step.target[0]);
        const auto c2=pairCommand(step.action[1],step.target[1]);
        pairIssued_=true;
        if(c1.op!=Op::Idle&&!local_.execute(c1,now)) {pairFail(now,"pair local command rejected");return;}
        if(pairPhase_==PairPhase::Pass) {
          pairLeadOrigin_=local_.status(now).position;
        } else if(c2.op!=Op::Idle) {
          pending_=c2;pendingAt_=now;++sequence_;sendCommand(now);
        }
        return;
      }
      if(pairPhase_==PairPhase::Pass && !pairFollowerIssued_) {
        if(pending_.op!=Op::Idle)return;
        const auto own=local_.status(now);
        if(!remotePairQuiet_) {pairFail(now,"follower moved before release");return;}
        if(pairFollowerStart(pairLeadOrigin_,own.position,remoteState_.position-own.position)) {
          pending_=pairCommand(PairAction::Move,step.target[1]);pendingAt_=now;++sequence_;
          pairFollowerIssued_=true;sendCommand(now);
          log("PAIR","K2 release: K1 travelled %.3f m",double(pairLeadOrigin_-own.position));
        } else if(now-pairAt_>1500 && local_.pairQuiet(now)) {
          pairFail(now,"leader stopped before follower release");
        }
        return;
      }
      if(pending_.op!=Op::Idle)return;
      if(!pairAcked_) {pairAcked_=true;pairAckAt_=now;}
      const auto own=local_.status(now);
      const Status status[2]={own,remoteState_};
      const bool movingServo[2]={local_.pairServoMoving(now),remotePairServoMoving_};
      PairObservation o[2]{};
      uint32_t wait=PairQuietMs;
      for(unsigned i=0;i<2;++i) {
        const auto& s=status[i];
        o[i].x=s.position;
        o[i].quiet=i?remotePairQuiet_:local_.pairQuiet(now);
        o[i].corridor=i?remotePairCorridor_:local_.pairCorridor();
        o[i].servoOpen=!movingServo[i]&&s.servo&&s.servoTarget==s.servoSelected;
        o[i].servoClosed=!movingServo[i]&&!s.servo&&s.servoTarget==s.servoClosed;
        if(step.action[i]==PairAction::Open)wait=std::max(wait,uint32_t(s.servoOpenTicks)*100+ServoTravel90Ms);
        if(step.action[i]==PairAction::Close)wait=std::max(wait,uint32_t(s.servoClosedTicks)*100+ServoTravel90Ms);
        if(step.action[i]==PairAction::Move && now-pairAckAt_>1000U && o[i].quiet &&
            fabsf(o[i].x-step.target[i])>PairSettleM) {
          pairFail(now,"pair stopped before waypoint");return;
        }
        if(step.action[i]==PairAction::None && !o[i].quiet) {
          pairFail(now,"pair stationary carriage moved");return;
        }
      }
      if(now-pairAckAt_>=wait && pairStepComplete(step,o)) {
        const bool aligned=pairPhase_==PairPhase::AlignDisarm;
        setPairPhase(step.next,now);
        if(aligned)notifyClient("Вирівнювання завершено. Каретки у власних зонах.");
      }
    }
  }
  bool configureRuntimePair(bool enabled,float length,uint32_t now,bool online,bool align=false) {
    if constexpr (Role!=1 || MixedGan || SharedCable || !UseIna226) return false;
    if (!online || pending_.op!=Op::Idle || motionActive(now) || pairCorridorActive()) return false;
    const RuntimeSharedGeometry g{length,WheelbaseMm/1000.f};
    if (enabled && !g.valid()) return false;
    Command config;config.op=Op::SharedSetup;config.value=enabled?1:0;
    config.metres=length;config.direction=-1;
    if (!local_.execute(config,now)) return false;
    voltageRecoveryPending_=pairStopRecoveryPending_=false;
    alignAfterSetup_=enabled&&align;
    runtimeShared_=enabled;
    runtimeFault_=true; // Cleared only by matching remote acknowledgement.
    linked_=false;
    config.direction=1;
    pending_=config;pendingAt_=now;++sequence_;sendCommand(now);
    return true;
  }
  void armParking(bool armed) {
    parkArmed_ = armed;
    parkCounting_ = false;
  }
  void serviceParking(uint32_t now, bool online) {
    if (!parkArmed_ && !parking_) return;
    const auto own = local_.status(now);
    if (!online || !own.ready || !remoteState_.ready || !own.surveyed || !remoteState_.surveyed) {
      if (parking_) stopBoth(now, "parking interlock");
      armParking(false);
      return;
    }
    if (parking_) {
      if (pending_.op == Op::Park) return;
      if ((own.mode != Mode::Park && !own.parked) || (remoteState_.mode != Mode::Park && !remoteState_.parked)) {
        stopBoth(now, "parking incomplete");
        notifyClient("Каретки не підтвердили зупинку на мітках. Перевірте позицію.");
      } else if (own.parked && remoteState_.parked) {
        parking_ = false;
        log("PARK", "both carriages at their outer marks");
      }
      return;
    }
    if (pending_.op != Op::Idle || own.mode != Mode::Idle || remoteState_.mode != Mode::Idle) {
      parkCounting_ = false;
      return;
    }
    if (own.parked && remoteState_.parked) { armParking(false); return; }
    if (!parkCounting_) {
      parkCounting_ = true;
      parkIdleAt_ = now;
    }
    if (now - parkIdleAt_ < ParkIdleDelayMs) return;
    armParking(false);
    Command command;
    command.op = Op::Park;
    if (!local_.execute(command, now)) {
      notifyClient("Повернення до міток заблоковано.");
      return;
    }
    parking_ = true;
    pending_ = command;
    pendingAt_ = now;
    sequence_++;
    sendCommand(now);
    log("PARK", "returning both carriages to outer marks");
  }
  void serviceLinkedProgram(uint32_t now,bool online) {
    if constexpr(Role==1&&!MixedGan&&!SharedCable) {
      if(!linkedProgramActive_)return;
      const auto own=local_.status(now);
      if(!online||!remoteHandshake_||!linked_||(sharedInterlockActive()&&(!splitCable_||!runtimePairHealthy(now)))||
          !own.powered||own.fault!=MotorFault::None||own.mode!=Mode::Program) {
        stopBoth(now,"independent sync: K1/link interlock");lease_.release();
        notifyClient("Синхронну програму зупинено: K1 або зв’язок. Перевірте журнал.");
        return;
      }
      if(pending_.op==Op::Program)return; // Wait for START acknowledgement.
      if(remoteState_.fault!=MotorFault::None||!remoteState_.powered||
          remoteState_.mode!=Mode::Program||remoteState_.program!=own.program) {
        stopBoth(now,"independent sync: K2 program interrupted");lease_.release();
        notifyClient("Синхронну програму зупинено: K2. Перевірте журнал.");
        return;
      }
      if(pending_.op!=Op::Idle)return;
      const uint32_t a=own.remainingMs,b=remoteState_.remainingMs;
      if(a>linkedProgramGrant_&&a==b) {
        linkedProgramGrant_=a;
        linkedBarrierSince_=0;
        log("SYNC","independent pass release=%lu",(unsigned long)a);
        sendCommand(now);
        local_.releaseLinkedPass(a,now);
      } else if(a>linkedProgramGrant_||b>linkedProgramGrant_) {
        if(!linkedBarrierSince_)linkedBarrierSince_=now;
        if(now-linkedBarrierSince_>=120000U) {
          stopBoth(now,"independent sync: pass barrier timeout");lease_.release();
          notifyClient("Синхронну програму зупинено: час очікування проходу вичерпано.");
        }
      } else linkedBarrierSince_=0;
    }
  }
  void stopBoth(uint32_t now, const char *reason, Op op = Op::Abort) {
    linkedProgramActive_=false;linkedProgramGrant_=linkedBarrierSince_=0;
    log("STOP", "%s", reason);
    alignAfterSetup_=false;
    lastSystemStop_ = reason; lastSystemStopAt_ = now;
    if(sharedTrace_&&sharedTrace_->collecting) {
      if(pairActive(pairPhase_) && strcmp(reason,"pair stopped by operator"))traceFaultPending_=true;
      sharedTrace_->stopReason(reason);captureSharedTrace(now,reason,true);
    }
    if(calJogNode_) {calJogNode_=0;calJogDir_=0;calJogSettling_=true;op=Op::Abort;}
    if (pairActive(pairPhase_)) {
      pairStopRecoveryPending_=!strcmp(reason,"pair stopped by operator");
      runtimeFault_=true;pairPhase_=PairPhase::Fault;op=Op::Abort;
    }
    surveying_ = false;
    parking_ = false;
    armParking(false);
    if (op == Op::Stop) {
      Command stop;
      stop.op = op;
      local_.execute(stop, now);
    } else {
      local_.stop(now, reason);
    }
    if constexpr (Role == 1) {
      pending_ = Command{};
      pending_.op = !remoteBoot_ ? Op::Idle : (remoteHandshake_ && now - radioAt_ < LinkTimeout ? op : Op::Abort);
      pendingAt_ = now;
      sequence_++;
      sendCommand(now);
    }
  }
  bool motionActive(uint32_t now) const {
    if(pairActive(pairPhase_)||calJogNode_||calJogSettling_)return true;
    const auto own = local_.status(now);
    if (own.mode != Mode::Idle || own.servo || own.pwm[0] || own.pwm[1]) return true;
    if constexpr (Role == 1) {
      const bool online = remoteHandshake_ && remoteBoot_ && now - radioAt_ < LinkTimeout;
      if (online && (remoteState_.mode != Mode::Idle || remoteState_.servo || remoteState_.pwm[0] || remoteState_.pwm[1])) return true;
      if (pending_.op == Op::Start || pending_.op == Op::Program || pending_.op == Op::Target ||
          pending_.op == Op::Jog || pending_.op == Op::Survey ||
          pending_.op == Op::Park || (pending_.op == Op::Servo && pending_.direction)) return true;
    }
    return surveying_ || parking_ || parkCounting_ || parkArmed_;
  }
  bool uiCommand(const char *type, const JsonDocument &d, int selected) {
    if (!strcmp(type, "ui_select")) { ui_.selected = selected; return true; }
    if (!strcmp(type, "ui_panel")) {
      const char *panel = d["panel"] | "";
      if (!d["open"].is<bool>()) return true;
      if (!strcmp(panel, "calibration")) ui_.calibrationOpen = d["open"].as<bool>();
      if (!strcmp(panel, "telemetryDetails")) ui_.telemetryOpen = d["open"].as<bool>();
      return true;
    }
    if (!strcmp(type, "ui_draft")) {
      const int field = SharedUiState::field(d["key"] | "");
      if (d["value"].is<float>() || d["value"].is<int>())
        ui_.set(selected, field, d["value"].as<float>());
      return true;
    }
    return false;
  }
  void reconcileUi(unsigned index, const Status &s, float track) {
    if (speedPreset(s.speed)) ui_.metricPreset[index - 1] = s.speed;
    ui_.reconcile(index, SharedUiState::Start, s.startSpeedDkmh / 10.0f);
    ui_.reconcile(index, SharedUiState::Finish, s.finishSpeedDkmh / 10.0f);
    ui_.reconcile(index, SharedUiState::RampCm, s.decelDm / 10.0f);
    ui_.reconcile(index, SharedUiState::HoldM, s.tuning.holdDm/10.0f);
    ui_.reconcile(index, SharedUiState::AccelM, s.tuning.accelDm/10.0f);
    ui_.reconcile(index, SharedUiState::FinalM, s.tuning.finalCm/100.0f);
    ui_.reconcile(index, SharedUiState::StartTime, s.tuning.startDs/10.0f);
    ui_.reconcile(index, SharedUiState::AccelRate, s.tuning.accelDkmh/10.0f);
    ui_.reconcile(index, SharedUiState::DecelRate, s.tuning.decelDkmh/10.0f);
    ui_.reconcile(index, SharedUiState::StopMm, s.tuning.stopMm/1000.f);
    ui_.reconcile(index, SharedUiState::AccelShare, s.tuning.accelShare);
    ui_.reconcile(index, SharedUiState::BrakeShare, s.tuning.brakeShare);
    ui_.reconcile(index,SharedUiState::BrakeEstimate,s.tuning.brakeEstimate());
    ui_.reconcile(index,SharedUiState::ReactionMs,s.tuning.reactionMs());
    ui_.reconcile(index,SharedUiState::BoundaryFactor,s.tuning.boundaryFactor());
    ui_.reconcile(index,SharedUiState::ApproachGain,s.tuning.approachGain());
    ui_.reconcile(index, SharedUiState::OpenMs, uint16_t(s.servoOpenTicks) * 100);
    ui_.reconcile(index, SharedUiState::ClosedMs, uint16_t(s.servoClosedTicks) * 100);
    ui_.reconcile(index, SharedUiState::TrackM, track);
    ui_.reconcile(index, SharedUiState::CurrentA, s.currentLimitA);
#if !defined(BLDC_MIXED_GAN) || BLDC_ROLE != 2
    if constexpr(!MixedGan) ui_.reconcile(index,SharedUiState::CurrentConfirmMs,index==1?local_.currentConfirmMs():remoteConfirmMs_);
#endif
  }
  void receiveUi(uint8_t client, uint8_t *data, size_t length) {
    if (length > 384) return;
    JsonDocument d;
    if (deserializeJson(d, data, length)) return;
    const char *type = d["type"] | "";
    const uint32_t now = millis();
    if (criticalStandby_) return;
    if constexpr(!BLDC_ENABLE_RADIO && !MixedGan && Role!=2) {
      // Local light buttons do not participate in the motion lease or pairing.
      if(!strcmp(type,"light_toggle")||!strcmp(type,"servo_auto_strobe")) {
        if((d["carriage"]|1)==1)handleLight(d,type,1,false,now);
        return;
      }
    }
    if (!identityOk_ && strcmp(type,"ping") && strcmp(type,"emergency_stop")) {
      notifyClient("MAC BLDC не збігається. Керування заблоковане.");
      return;
    }
    if (!strcmp(type, "emergency_stop")) {
      stopBoth(now,"emergency stop: operator command"); lease_.release();
      notifyClient("СТОП: обидві каретки."); return;
    }
    if (expireOperator(now)) return;
    if (!strcmp(type, "heartbeat")) {
      if (lease_.heartbeat(client, now)) log("NET", "Control page presence restored; autonomous run retained");
      return;
    }
    if (!strcmp(type, "ping")) {
      JsonDocument reply; reply["type"]="pong"; reply["id"]=d["id"] | 0U;
      String body; serializeJson(reply,body); publishSocket(body,client); return;
    }
    const int selected = d["carriage"] | 1;
    if (selected < 1 || selected > (Role == 0 ? 1 : 2)) return;
    // A viewer may not change the active operator's selected carriage or motion settings.
    if (!lease_.allowed(client) && (!strcmp(type,"ui_select") || !strcmp(type,"ui_draft"))) return;
    if (uiCommand(type, d, selected)) return;
    // An idle system is available to every connected browser.
    if (!motionActive(now)) lease_.release();
    if(sharedInterlockActive()||!strcmp(type,"shared_mode")) {
      if(strcmp(type,"jog") || !calJogNode_)
        log("UI","K%d %.24s",selected,type);
    }
    if (!lease_.allowed(client) && strcmp(type, "stop") && strcmp(type, "brake")) {
      notifyClient("Рухом керує інший браузер. СТОП доступний усім.");
      return;
    }
    const bool online = networkReady() && remoteHandshake_ && remoteBoot_ && now - radioAt_ < LinkTimeout;
    if constexpr(Role==1&&!MixedGan&&!SharedCable&&UseIna226) {
      const bool movingCommand=!strcmp(type,"target")||!strcmp(type,"start")||!strcmp(type,"program")||!strcmp(type,"shared_pair")||(!strcmp(type,"jog")&&strcmp(d["direction"]|"","stop"));
      if((movingCommand||!strcmp(type,"zero"))&&!trackConfirmed_){
        notifyClient("Спочатку підтвердьте довжину троса.");return;
      }
      if(movingCommand&&(!runtimeShared_||!remoteRuntimeShared_)&&!(selected==1&&soloReady())){
        notifyClient("Очікуємо підтвердження спільного троса від обох кареток.");return;
      }
    }
    if(!strcmp(type,"light_toggle")||!strcmp(type,"servo_auto_strobe")||!strcmp(type,"servo_auto_cycle")) {
      if(pairActive(pairPhase_)) {notifyClient("Парний сценарій активний.");return;}
      if constexpr(!MixedGan) handleLight(d,type,selected,online,now);
      return;
    }
    if(linkedProgramActive_ && strcmp(type,"servo") && strcmp(type,"speed")) {
      if(!strcmp(type,"stop")||!strcmp(type,"brake")) {
        stopBoth(now,"independent synchronized stop");lease_.release();
      } else notifyClient("Триває синхронна програма двох тросів. Для зміни параметрів натисніть СТОП.");
      return;
    }
    if(pairActive(pairPhase_)) {
      if(!strcmp(type,"stop")||!strcmp(type,"brake")) {
        stopBoth(now,"pair stopped by operator");lease_.release();
      } else notifyClient("Триває парний сценарій. Для переривання натисніть СТОП.");
      return;
    }
    if(!strcmp(type,"bldc_encoder_reverse")){
      if constexpr(!MixedGan && Role==0 && !BLDC_ENABLE_RADIO){
        if(selected==1&&pending_.op==Op::Idle&&!calJogNode_&&!calJogSettling_&&
           !motionActive(now)&&d["reverse"].is<bool>()&&local_.setEncoderReverse(d["reverse"].as<bool>(),now)){
          notifyClient("Напрямок енкодера збережено. Позначте поточне місце заново.");return;
        }
      }
      notifyClient("Енкодер: зміна недоступна; зупиніть каретку та перевірте налаштування.");return;
    }
    if(!strcmp(type,"bldc_working_span")){
      if constexpr(!MixedGan && Role==0 && !BLDC_ENABLE_RADIO) {
        if(selected==1&&pending_.op==Op::Idle&&!motionActive(now)&&
           local_.setWorkingSpan(d["metres"]|-1.f,now)){
          notifyClient("Робочі координати задано без додаткового відступу від цілі.");return;
        }
      }
      notifyClient("Робоча дистанція відхилена: перевірте фізичну довжину та зупиніть каретку.");return;
    }
    if(!strcmp(type,"bldc_dshot_limit")){
      if(selected!=1||pending_.op!=Op::Idle||calJogNode_||calJogSettling_||
         pairCorridorActive()||motionActive(now)||!d["percent"].is<int>()){
        notifyClient("DShot: спочатку зупиніть каретку.");return;
      }
      const int percent=d["percent"].as<int>();
      const int cap=d["rawCeiling"].is<int>()?d["rawCeiling"].as<int>():local_.rawCeiling();
      if(percent<0||percent>local_.hardDshotPercent()||cap<1000||cap>2047||!local_.setDshotLimit(uint8_t(percent),now,uint16_t(cap))){
        notifyClient("DShot: обмеження не змінено; перевірте діапазон та нерухомість.");return;
      }
      notifyClient("Обмеження DShot застосовано.");
      return;
    }
    if(!strcmp(type,"fault_reset")&&selected==1) {
#if !defined(BLDC_MIXED_GAN) || BLDC_ROLE != 2
      const bool shared=linked_||sharedInterlockActive()||runtimeShared_||remoteRuntimeShared_;
      const bool healthyLink=(!shared||(online&&now-radioAt_<=SharedFreshMs&&remotePairQuiet_&&!remotePairServoMoving_))&&
          pending_.op==Op::Idle&&!calJogNode_&&!calJogSettling_;
      const char* result=local_.faultReset(now,healthyLink);
      notifyClient(result);
#endif
      return;
    }
    if(!strcmp(type,"recovery_reset")) {
      if constexpr(!MixedGan&&!SharedCable){
        const auto own=local_.status(now);
        const auto& current=selected==1?own:remoteState_;
        const bool shared=runtimeShared_||remoteRuntimeShared_;
        if(pending_.op!=Op::Idle||calJogNode_||calJogSettling_||pairCorridorActive()||
            current.mode!=Mode::Idle||!(current.remainingMs&RecoveryReset)||!(current.remainingMs&RecoveryReady)||
            (selected==2&&(!online||now-radioAt_>SharedFreshMs))||
            ((linked_||shared)&&(!online||!statusStill(own)||!statusStill(remoteState_)||
              !local_.pairQuiet(now)||!remotePairQuiet_||local_.pairServoMoving(now)||remotePairServoMoving_))) {
          notifyClient("Скидання недоступне: перевірте причину, живлення, зв’язок і нерухомість.");return;
        }
        Command reset;reset.op=Op::Reset;
        if(selected==1){
          if(!local_.execute(reset,now)){notifyClient("K1: скидання відхилено; захист залишається активним.");return;}
          if(runtimeShared_&&runtimeFault_)pairStopRecoveryPending_=true;
          notifyClient("K1: захист перевірено. Координати не обнулено; нова команда потрібна.");
        }else{pending_=reset;pendingAt_=now;++sequence_;sendCommand(now);}
        return;
      }
    }
    if(!strcmp(type,"calibration_prepare")) {
      if constexpr(!MixedGan&&!SharedCable) {
        if(!(d["verified"]|false)||pending_.op!=Op::Idle||calJogNode_||calJogSettling_) {
          notifyClient("Калібрування: дочекайтеся зупинки та підтвердьте візуальний контроль.");return;
        }
        const auto own=local_.status(now);
        const auto& current=selected==1?own:remoteState_;
        const bool shared=runtimeShared_||remoteRuntimeShared_;
        if(!current.canZero||current.locked||current.overCurrent||
           (selected==2&&(!online||now-radioAt_>SharedFreshMs))||
           (shared&&(!runtimeShared_||!remoteRuntimeShared_||!online||
             now-radioAt_>SharedFreshMs||!local_.pairQuiet(now)||!remotePairQuiet_||
             own.servo||remoteState_.servo))) {
          notifyClient("Калібрування недоступне: перевірте живлення, зв’язок і нерухомість.");return;
        }
        if(pairCorridorActive()) {
          if(recoverSharedPair(now))notifyClient("Закриваємо парний коридор. Після ACK повторіть підготовку калібрування.");
          else notifyClient("Дочекайтеся закриття парного коридору.");
          return;
        }
        Command c;c.op=Op::Reset;c.value=2;c.direction=(d["invalidate"]|false)?1:0;
        linked_=false;
        if(selected==1) {
          if(!local_.execute(c,now)){notifyClient("K1: підготовку калібрування відхилено.");return;}
          if(shared&&runtimeFault_)pairStopRecoveryPending_=true;
          notifyClient("K1: ручне калібрування доступне. Рух лише при утриманні кнопки.");
        } else {
          pending_=c;pendingAt_=now;++sequence_;sendCommand(now);
        }
        return;
      }
    }
    if(!strcmp(type,"feedback_reset")) {
      // Acknowledge only a confirmed stationary feedback fault.
      if constexpr(!MixedGan) {
        if(!(d["verified"]|false)||pending_.op!=Op::Idle||calJogNode_||calJogSettling_) {
          notifyClient("Відновлення: підтвердьте фізичну позицію та дочекайтеся зупинки/ACK.");return;
        }
        const auto own=local_.status(now);
        const bool shared=runtimeShared_||remoteRuntimeShared_;
        const bool resetLocal=shared||selected==1;
        const bool resetRemote=shared||selected==2;
        const auto allowed=[](const Status& s) {
          return (s.fault==MotorFault::None||s.fault==MotorFault::TargetNotReached)&&
            s.mode==Mode::Idle&&!s.pwm[0]&&!s.pwm[1]&&!s.servo&&!s.locked&&!s.overCurrent;
        };
        if((shared&&(!runtimeShared_||!remoteRuntimeShared_))||
           (resetLocal&&(!allowed(own)||!local_.pairQuiet(now)||local_.pairServoMoving(now)))||
           (resetRemote&&(!online||now-radioAt_>SharedFreshMs||!allowed(remoteState_)||
              !remotePairQuiet_||remotePairServoMoving_))) {
          notifyClient("Відновлення недоступне: потрібні справне живлення, зупинка, зв’язок і відсутність інших помилок.");return;
        }
        const auto recoverable=[](const Status& s){return s.fault==MotorFault::TargetNotReached;};
        if((!resetLocal||!recoverable(own))&&
           (!resetRemote||!recoverable(remoteState_))) {
          notifyClient("Активної помилки недосягнення точки немає.");return;
        }
        Command c;c.op=Op::Reset;c.value=1;
        if(shared){runtimeFault_=true;voltageRecoveryPending_=pairStopRecoveryPending_=false;}
        if(resetLocal&&!local_.execute(c,now)) {
          notifyClient("K1: відновлення відхилено. Перевірте межі, енкодери та нерухомість.");return;
        }
        if(resetRemote) {
          pending_=c;pendingAt_=now;++sequence_;sendCommand(now);
          notifyClient("Очікуємо підтвердження відновлення K2. Рух не запускається.");
        } else notifyClient("Помилку енкодера скинуто. Центр збережено. Подайте нову команду.");
        return;
      }
    }
    if(!strcmp(type,"shared_recover")) {
      if(!recoverSharedPair(now))notifyClient("Скидання парного захисту недоступне: потрібні зв’язок, нерухомість обох кареток і підтвердження команд.");
      return;
    }
    if(pairCorridorActive() && (!strcmp(type,"start")||!strcmp(type,"program")||
        !strcmp(type,"shared_mode")||!strcmp(type,"track_length"))) {
      if(!beginPair(now,true))notifyClient("Повернення в зони заблоковано. Перевірте зв’язок, позиції й захисти.");
      else lease_.acquire(client,now,false);
      return;
    }
    if(!strcmp(type,"mirror_cable")) {
      if(runtimeShared_&&splitCable_&&online&&!motionActive(now)&&pending_.op==Op::Idle)
        mirrorCable_=d["enabled"]|false;
      return;
    }
    if constexpr(Role==1&&!MixedGan&&!SharedCable&&UseIna226) {
      // Length is a stationary setting. The remote must ACK before paired travel.
      if(!strcmp(type,"track_length")&&!online) {
        const float length=d["metres"]|-1.f;
        if(!remoteBoot_&&!trackConfirmed_&&!(d["soloVerified"]|false)) {
          notifyClient("Підтвердьте, що на тросі фізично лише K1.");return;
        }
        const auto own=local_.status(now);
        if(!isfinite(length)||length<MinTrackLengthM||length>MaxTrackLengthM||
            pending_.op!=Op::Idle||motionActive(now)||pairCorridorActive()||
            !local_.pairQuiet(now)||local_.pairServoMoving(now)||own.servo) {
          notifyClient("Довжина K1: зупиніть каретку та перевірте значення.");return;
        }
        Command config;config.metres=length;
        if(runtimeShared_) {config.op=Op::SharedSetup;config.value=1;config.direction=-1;}
        else config.op=Op::TrackLength;
        if(!local_.execute(config,now)) {
          notifyClient("Довжина K1 відхилена: перевірте поточну мітку та нові межі.");return;
        }
        if(!trackSyncNeeded_)trackSyncHadFault_=runtimeFault_;
        trackSyncNeeded_=true;trackSyncAttempted_=false;linked_=false;mirrorCable_=false;
        trackConfirmed_=true;
        if(!remoteBoot_&&!runtimeShared_&&!remoteRuntimeShared_&&(d["soloVerified"]|false))soloConfirmed_=true;
        notifyClient(soloReady()?"":"Довжина збережена на K1. K2 отримає її після підключення та зупинки.");
        return;
      }
      if(trackSyncNeeded_&&!strcmp(type,"shared_mode")) {
        notifyClient("Спочатку підтвердьте довжину троса на K2.");return;
      }
    }
    if (!strcmp(type,"shared_mode") || ((runtimeShared_||trackSyncNeeded_||requireTrackConfirmation) && !strcmp(type,"track_length"))) {
      const bool enabled=true; // Runtime dual-BLDC remains on the shared cable.
      const float length=d["metres"] | local_.trackLength();
      const bool split=!strcmp(type,"track_length")?splitCable_:(d["split"]|false);
      if (!configureRuntimePair(enabled,length,now,online,!strcmp(type,"shared_mode")&&split&&!splitCable_))
        notifyClient("Спільний трос: зупиніть обидві каретки, перевірте довжину та зв’язок.");
      else {
        if(trackSyncNeeded_)trackSyncAttempted_=true;
        if(!strcmp(type,"track_length")){trackConfirmed_=false;soloConfirmed_=false;}
        splitCable_=enabled&&split;mirrorCable_=false;
        notifyClient(enabled ? "Спільний трос: координати збережено. Обидві мітки мають відповідати одному фізичному центру." :
          "Окремий режим: координати збережено.");
      }
      return;
    }
    if (!strcmp(type,"shared_pair")) {
      if(splitCable_) {notifyClient("Парний сценарій недоступний у режимі розподілу.");return;}
      if(!beginPair(now))rejectShared("Парна робота",selected,diagReason(pairStartBlock(now)));
      else lease_.acquire(client,now,false);
      return;
    }
    if(pairCorridorActive() && strcmp(type,"stop") && strcmp(type,"brake") &&
        strcmp(type,"battery_reset") && strcmp(type,"link")) {
      if(!strcmp(type,"jog") && !strcmp(d["direction"]|"","stop"))return;
      rejectShared("Команда",selected,"PAIR_CORRIDOR");
      return;
    }
    if ((runtimeShared_!=remoteRuntimeShared_ || pending_.op==Op::SharedSetup) &&
        strcmp(type,"stop") && strcmp(type,"brake")) {
      notifyClient("Очікуємо підтвердження режиму від обох кареток.");return;
    }
    const bool requestingLink = !strcmp(type, "link");
    if (requestingLink) {
      if constexpr (Role == 1) linked_ = online && (d["enabled"] | false);
      notice_ = "";
      return;
    }
    Command c;
    const auto current = selected == 1 ? local_.status(now) : remoteState_;
    const uint8_t currentPreset = speedPreset(current.speed) ? current.speed : DefaultSpeedPreset;
    int speed = presetCode(d["speed"] | presetKmh(currentPreset));
    if (sharedInterlockActive() && speed==20) {
      if (!strcmp(type,"speed")) {notifyClient("Спільний трос: максимум 15 км/год.");return;}
      speed=SharedMaxPreset;
    }
    if (speedPreset(speed)) c.speed = speed;
    else return;
    const char *direction = d["direction"] | "";
    c.direction = !strcmp(direction, "right") ? 1 : !strcmp(direction, "left") ? -1 : 0;
    if (!strcmp(type, "stop")) c.op = Op::Stop;
    else if (!strcmp(type, "speed")) c.op = Op::Speed;
    else if (!strcmp(type, "speed_profile")) {
      if (MixedGan && selected == 2) return;
      const float start = d["start"] | -1.0f, finish = d["finish"] | -1.0f, ramp = d["decelM"] | -1.0f;
      if (!SharedUiState::valid(SharedUiState::Start, start) || !SharedUiState::valid(SharedUiState::Finish, finish) ||
          !SharedUiState::valid(SharedUiState::RampCm, ramp)) return;
      c.op = Op::SpeedProfile;
      c.value = uint8_t(lroundf(start * 10.0f));
      c.duration = uint32_t(lroundf(finish * 10.0f));
      c.metres = ramp;
      const float holdM = d["holdM"] | -1.f;
      if (!SharedUiState::valid(SharedUiState::HoldM, holdM)) return;
      c.tuning.holdDm=uint8_t(lroundf(holdM*10));
      const float accelM = d["accelM"] | -1.f;
      if (!SharedUiState::valid(SharedUiState::AccelM, accelM)) return;
      c.tuning.accelDm=uint8_t(lroundf(accelM*10));
      const float finalM = d["finalM"] | -1.f;
      if (!SharedUiState::valid(SharedUiState::FinalM, finalM)) return;
      c.tuning.finalCm=uint8_t(lroundf(finalM*100));
      const float startTime = d["startTime"] | -1.f;
      if (!SharedUiState::valid(SharedUiState::StartTime, startTime)) return;
      c.tuning.startDs=uint8_t(lroundf(startTime*10));
      const float accelRate = d["accelRate"] | -1.f;
      if (!SharedUiState::valid(SharedUiState::AccelRate, accelRate)) return;
      c.tuning.accelDkmh=uint8_t(lroundf(accelRate*10));
      const float decelRate = d["decelRate"] | -1.f;
      if (!SharedUiState::valid(SharedUiState::DecelRate, decelRate)) return;
      c.tuning.decelDkmh=uint8_t(lroundf(decelRate*10));
      // Preserve the reserved radio field. BLDC drives both ESCs from one PI.
      const float stopM=d["stopM"] | -1.f;
      if (!SharedUiState::valid(SharedUiState::StopMm,stopM)) return;
      c.tuning.stopMm=uint8_t(lroundf(stopM*1000.f));
      // Preserve legacy packet layout; ordinary travel uses fixed nominal zones.
      const int accelShare=d["accelShare"]|15,brakeShare=d["brakeShare"]|20;
      if(accelShare<10||accelShare>70||brakeShare<5||brakeShare>70||accelShare+brakeShare>90) {
        log("CMD_REJECT","speed_profile invalid shares %d/%d",accelShare,brakeShare);
        notifyClient("Профіль: сума зон не більше 90%.");return;
      }
      c.tuning.accelShare=uint8_t(accelShare);c.tuning.brakeShare=uint8_t(brakeShare);
      const float b=d["brakeEstimate"]|.8f, reaction=d["reactionMs"]|160.f,
          factor=d["boundaryFactor"]|.8f,gain=d["approachGain"]|.9f;
      if(!SharedUiState::valid(SharedUiState::BrakeEstimate,b)||!SharedUiState::valid(SharedUiState::ReactionMs,reaction)||
         !SharedUiState::valid(SharedUiState::BoundaryFactor,factor)||!SharedUiState::valid(SharedUiState::ApproachGain,gain)||
         !c.tuning.setBrakeModel(b,unsigned(reaction),factor,gain)) {notifyClient("Некоректна модель гальмування.");return;}
      if(c.tuning.calibratedModelRequired()&&!(d["brakeVerified"]|false)) {
        log("CMD_REJECT","brake model requires measured verification");
        notifyClient("Підтвердіть виміряний гальмівний шлях.");return;
      }
      if (!c.tuning.valid() || c.tuning.finalCm/100.f>=ramp) return;
    }
    else if (!strcmp(type, "current_limit")) {
      if (!current.hasIna226 || (!d["amps"].is<float>() && !d["amps"].is<int>())) return;
      c.metres = d["amps"].as<float>();
      if (!isfinite(c.metres) || c.metres < MinMotorOverCurrentTripA || c.metres > MaxMotorOverCurrentTripA) return;
      if(!d["confirmMs"].isNull()) {
        if(MixedGan||!d["confirmMs"].is<int>())return;
        const int confirm=d["confirmMs"].as<int>();
        if(confirm<int(MinOverCurrentConfirmMs)||confirm>int(MaxOverCurrentConfirmMs))return;
        c.value=1;c.duration=uint32_t(confirm);
      }
      c.op = Op::CurrentLimit;
    }
    else if (!strcmp(type, "target")) {
      c.op = Op::Target;
      if (!d["position"].is<float>() && !d["position"].is<int>()) {
        rejectShared("Ціль",selected,"INVALID_TARGET");return;
      }
      c.metres = d["position"].as<float>();
      const float railLimit=trackCentreLimit(selected==1?local_.trackLength():trackLengthM_[1],
          MixedGan&&selected==2?0.f:HalfWheelbaseM);
      const bool outsideLocal=selected==1&&!sharedInterlockActive()&&
          (c.metres<local_.commandLowM()||c.metres>local_.commandHighM());
      if(!isfinite(c.metres)||fabsf(c.metres)>railLimit||outsideLocal) {
        log("CMD_REJECT","reason=target_outside_centre_range carriage=%d target=%+.4f limit=%.4f",selected,c.metres,railLimit);
        notifyClient("Вибрана точка виходить за межі руху.");
        return;
      }
    } else if (!strcmp(type, "start")) c.op = Op::Start;
    else if (!strcmp(type, "program")) {
      c.op = Op::Program;
      c.value = constrain(d["id"] | 1, 1, 4);
    } else if (!strcmp(type, "servo")) {
      c.op = Op::Servo;
      c.direction = (d["enabled"] | true) ? 1 : 0;
    } else if (!strcmp(type,"servo_angles")) {
      if constexpr(MixedGan)return;
      if(current.mode!=Mode::Idle||current.pwm[0]||current.pwm[1]||pending_.op!=Op::Idle){notifyClient("Зупиніть каретку та дочекайтеся підтвердження команди");return;}
      c.op=Op::ServoAngles;
    } else if (!strcmp(type, "servo_timing")) {
      if (!d["openMs"].is<int>() || !d["closedMs"].is<int>()) return;
      const int openMs = d["openMs"].as<int>(), closedMs = d["closedMs"].as<int>();
      if (openMs < MinServoDwellMs || openMs > MaxServoDwellMs || openMs % 100 ||
          closedMs < MinServoDwellMs || closedMs > MaxServoDwellMs || closedMs % 100) return;
      c.op = Op::ServoTiming;
      c.servoOpenTicks = uint8_t(openMs / 100);
      c.servoClosedTicks = uint8_t(closedMs / 100);
    } else if (!strcmp(type, "track_length")) {
      if (SharedCable || !d["metres"].is<float>()) return;
      c.metres = d["metres"].as<float>();
      if (!isfinite(c.metres) || c.metres < MinTrackLengthM || c.metres > MaxTrackLengthM) return;
      c.op = Op::TrackLength;
    } else if (!strcmp(type, "jog")) c.op = c.direction ? Op::Jog : Op::MotorStop;
    else if (!strcmp(type, "brake")) c.op = Op::MotorStop;
    else if (!strcmp(type,"zero")) {
      if(!(d["verified"]|false)) {
        notifyClient("Підтвердьте фізичне положення каретки перед калібруванням.");
        return;
      }
      const int mark=d["mark"]|0;
      if(mark<-1||mark>1)return;
      c.op=Op::Zero;c.direction=int8_t(mark);c.value=runtimeShared_&&splitCable_?1:0;
    }
    else if (!strcmp(type, "clear_reference") && sharedInterlockActive() && Role == 1) c.op = Op::ClearReference;
    else if (!strcmp(type, "survey") && SharedCable && Role == 1) c.op = Op::Survey;
    else if (!strcmp(type, "battery_reset")) c.op = Op::Reset;
    else return;

    if (c.op == Op::Servo || c.op == Op::ServoAngles) {
      const int closeAngle = d["servoClosed"] | int(current.servoClosed);
      const int openAngle = d["servoOpen"] | int(current.servoSelected);
      if (!validServoAngles(closeAngle,openAngle)) {
        notifyClient("Кути серво: 0 ≤ закриття < відкриття ≤ 180°.");
        return;
      }
      c.servoClosed = uint8_t(closeAngle);
      c.servoOpen = uint8_t(openAngle);
    }

    if(c.op==Op::Stop && !SharedCable && !MixedGan) {
      // Linked STOP addresses both nodes.
      if(linked_||sharedInterlockActive()) {
        stopBoth(now,"synchronized stop");
        lease_.release();
        notifyClient("СТОП: обидві каретки.");
        return;
      }
      if(calJogNode_==selected) {
        calJogNode_=0;calJogDir_=0;calJogSettling_=true;
      }
      c.value=1; // Immediate addressed stop; keep servo closing and fault protection.
      log("STOP","selected K%d",selected);
      if(sharedTrace_&&sharedTrace_->collecting)captureSharedTrace(now,selected==1?"STOP_K1":"STOP_K2",true);
      if(selected==1) {
        if(!local_.execute(c,now))notifyClient("K1: команда СТОП відхилена.");
      } else {
        pending_=c;pendingAt_=now;++sequence_;sendCommand(now);
        if(!online)notifyClient("K2: очікування зв’язку для підтвердження СТОП.");
      }
      return;
    }
    if ((c.op == Op::Stop || c.op == Op::MotorStop) && !lease_.allowed(client)) {
      stopBoth(now, "stop from another client");
      lease_.release();
      notifyClient("Рух зупинено іншим користувачем.");
      return;
    }
    if (c.op == Op::Stop && SharedCable) {
      const bool schedulePark = !parking_ && !parkCounting_;
      stopBoth(now, "shared stop", Op::Stop);
      armParking(schedulePark);
      if (schedulePark) lease_.acquire(client, now);
      return;
    }
    if (c.op == Op::Stop) {
      stopBoth(now, "global stop", Op::Stop);
      if (motionActive(now)) lease_.acquire(client, now);
      else lease_.release();
      return;
    }
    if(runtimeShared_ && (c.op==Op::Jog || (c.op==Op::MotorStop && calJogNode_))) {
      if(c.op==Op::MotorStop) {stopBoth(now,"calibration jog released");lease_.release();return;}
      if(const char* reason=sharedJogBlock(now,selected,c.direction)) {
        log("SHARED","JOG REJECT K%d dir=%d %s",selected,int(c.direction),reason);
        if(calJogNode_)stopBoth(now,"calibration jog interlock");
        rejectShared("Ручний рух",selected,reason);return;
      }
      calJogNode_=selected;calJogDir_=c.direction;calJogAt_=now;
      c.value=1;c.speed=5;
      if(selected==1) {
        if(!local_.execute(c,now)){stopBoth(now,"calibration jog rejected");return;}
      } else {
        pending_=c;pendingAt_=now;++sequence_;sendCommand(now);
      }
      lease_.acquire(client,now,false);
      return;
    }
    if((calJogNode_||calJogSettling_) && c.op!=Op::Stop && c.op!=Op::MotorStop) {
      notifyClient("Відпустіть кнопку ручного руху.");return;
    }
    if (runtimeShared_) {
      const bool moves=c.op==Op::Start || c.op==Op::Program || c.op==Op::Target;
      if (c.op==Op::Survey) {
        rejectShared("Рух",selected,"SHARED_UNSUPPORTED");return;
      }
      if(moves) {
        const char* reason=c.op==Op::Target?sharedTargetBlock(now):runtimePairBlock(now);
        if(reason){rejectShared("Рух",selected,reason);return;}
        if(pending_.op!=Op::Idle){rejectShared("Рух",selected,"COMMAND_ACK");return;}
      }
      if (c.op==Op::Target) {
        const RuntimeSharedGeometry g{local_.trackLength(),WheelbaseMm/1000.f};
        if(!normalizeSharedTarget(g,selected==1?-1:1,c.metres)) {
          rejectShared("Ціль",selected,"ZONE_LIMIT");return;
        }
        log("SHARED","TARGET K%d %.3f m linked=%d",selected,double(c.metres),linked_);
      }
      // Linked START uses the selected program for both carriages.
      if (linked_ && c.op==Op::Start) {c.op=Op::Program;c.value=current.program;}
    }
    if constexpr (Role == 1 && SharedCable) {
      const auto own = local_.status(now);
      const bool run = c.op == Op::Start || c.op == Op::Program || c.op == Op::Target ||
                       (c.op == Op::Jog && current.surveyed);
      if ((run && (!online || !own.surveyed || !remoteState_.surveyed)) ||
          (c.op == Op::Survey && (!online || !own.atOuterMark || !remoteState_.atOuterMark ||
                                !own.ready || !remoteState_.ready || pending_.op != Op::Idle)) ||
          (c.op == Op::ClearReference && (!online || own.mode != Mode::Idle || remoteState_.mode != Mode::Idle)) ||
          (surveying_ && c.op != Op::MotorStop)) {
        notifyClient("Потрібні зв’язок з обома каретками та правильний етап калібрування.");
        return;
      }
      if (c.op == Op::MotorStop && surveying_) { stopBoth(now, "shared survey stopped"); return; }
      if (c.op == Op::Target) {
        const float side = selected == 1 ? -c.metres : c.metres;
        if (!isfinite(side) || side < SharedInnerM - RailCommandToleranceM ||
            side > SharedOuterM + RailCommandToleranceM) {
          notifyClient("Ціль за межами зони цієї каретки.");
          return;
        }
      }
    }
    const bool referenceCommand = c.op == Op::Zero || c.op == Op::ClearReference;
    if (referenceCommand) {
      if ((selected == 2 || linked_ || sharedInterlockActive()) && pending_.op != Op::Idle) {
        notifyClient("Дочекайтеся підтвердження попередньої команди.");
        return;
      }
      if ((linked_ || sharedInterlockActive()) && (!online || local_.status(now).mode != Mode::Idle || remoteState_.mode != Mode::Idle || surveying_ || parking_)) {
        notifyClient("Зупиніть обидві каретки перед зміною мітки.");
        return;
      }
      if (c.op == Op::Zero && !SharedCable && !MixedGan && sharedInterlockActive() &&
          (runtimeShared_!=remoteRuntimeShared_ || pairCorridorActive())) {
        notifyClient("Центрування: спочатку узгодьте режим спільного троса або закрийте парний коридор.");
        return;
      }
      if (c.op == Op::Zero && !(MixedGan && selected == 2) && !current.canZero) {
        notifyClient(current.servo ?
          "Центрування недоступне: вимкніть сервопривід і дочекайтеся зупинки." :
          "Центрування недоступне: потрібні справні енкодери, вимкнені приводи й 350 мс спокою. Перевірте журнал ENCODER.");
        log("ENCODER","zero denied K%d fault=%u ready=%d centered=%d servo=%d",selected,
            unsigned(current.fault),current.ready,current.centered,current.servo);
        return;
      }
    }
    const bool manualJog=!MixedGan && !SharedCable && !strcmp(type,"jog");
    if(manualJog && c.op==Op::Jog)c.value=1;
    const bool synchronized = c.op == Op::Survey || (Role==1&&(c.op==Op::ServoTiming||(!MixedGan&&c.op==Op::TrackLength))) || (linked_ && !manualJog && !referenceCommand && c.op != Op::SpeedProfile &&
        c.op != Op::Speed &&
        c.op != Op::ServoTiming && c.op != Op::ServoAngles && c.op != Op::TrackLength && c.op != Op::CurrentLimit &&
        (!sharedInterlockActive() || (c.op != Op::Jog && c.op != Op::Zero && c.op != Op::MotorStop && c.op != Op::ClearReference)));
    if constexpr(Role==1&&!MixedGan) if(c.op==Op::TrackLength) {
      const auto own=local_.status(now);
      if(!online||pending_.op!=Op::Idle||motionActive(now)||!local_.pairQuiet(now)||!remotePairQuiet_) {
        log("CMD_REJECT","track length: both nodes must be online and stopped");
        notifyClient("Довжина K1/K2: зупиніть обидві каретки та перевірте зв’язок.");return;
      }
      const float half=c.metres*.5f;
      for(const auto& s:{own,remoteState_}) if(s.centered&&
          (!std::isfinite(s.position)||s.position-HalfWheelbaseM < -half||s.position+HalfWheelbaseM>half)) {
        notifyClient("Довжина: каретка поза новими межами.");return;
      }
    }
    const bool local = selected == 1 || synchronized;
    const bool remote = selected == 2 || synchronized;
    const bool independentProgram=Role==1&&!MixedGan&&!SharedCable&&synchronized&&
        (!sharedInterlockActive()||(runtimeShared_&&splitCable_&&!pairCorridorActive()))&&(c.op==Op::Start||c.op==Op::Program);
    if(independentProgram) {
      const auto own=local_.status(now);
      if(!online||pending_.op!=Op::Idle||own.mode!=Mode::Idle||remoteState_.mode!=Mode::Idle||
          !own.centered||!remoteState_.centered||!own.ready||!remoteState_.ready||
          own.servo||remoteState_.servo||!local_.pairQuiet(now)||!remotePairQuiet_) {
        notifyClient("Синхронний START: обидві каретки мають бути відкалібровані, готові та повністю зупинені.");
        return;
      }
      if(c.op==Op::Start){c.op=Op::Program;c.value=current.program;}
      c.duration=((now^boot_^sequence_)&0x7fffffffU)|1U;
      if(runtimeShared_&&splitCable_&&mirrorCable_)c.duration|=0x80000000U;
      const float longest=std::max(local_.trackLength(),trackLengthM_[1]);
      c.metres=trackLengthM_[1]/longest;
    }
    if ((remote || sharedInterlockActive()) && (pending_.op == Op::Zero || pending_.op == Op::ClearReference) &&
        c.op != Op::Stop && c.op != Op::MotorStop) {
      notifyClient("Дочекайтеся підтвердження зміни мітки другої каретки.");
      return;
    }
    const bool settingCommand = c.op == Op::Speed ||
        c.op == Op::SpeedProfile || c.op == Op::ServoTiming || c.op == Op::ServoAngles || c.op == Op::TrackLength || c.op == Op::CurrentLimit;
    if (remote && (pending_.op == Op::Speed ||
        pending_.op == Op::SpeedProfile || pending_.op == Op::ServoTiming || pending_.op == Op::ServoAngles || pending_.op == Op::TrackLength ||
        pending_.op == Op::CurrentLimit) &&
        c.op != Op::Stop && c.op != Op::MotorStop) {
      notifyClient("Дочекайтеся підтвердження налаштування від другої каретки.");
      return;
    }
    if(remote && (c.op==Op::Servo||c.op==Op::Speed) && pending_.op!=Op::Idle) {
      notifyClient("Дочекайтеся підтвердження попередньої команди.");
      return;
    }
    if (remote && !online && c.op != Op::Stop) {
      notifyClient("Друга каретка офлайн");
      return;
    }
    const bool stopsMotors = c.op == Op::Stop || c.op == Op::MotorStop;
    if (synchronized && !stopsMotors && !settingCommand && c.op != Op::Reset && c.op != Op::Zero && c.op != Op::Servo &&
        (!local_.status(now).ready || !remoteState_.ready)) {
      notifyClient("Рух заблоковано на одній із кареток");
      return;
    }
    auto localCommand = c;
    if(c.op==Op::Servo && synchronized) {
      const auto own=local_.status(now);
      if(!validServoAngles(own.servoClosed,own.servoSelected) ||
         !validServoAngles(remoteState_.servoClosed,remoteState_.servoSelected)) {
        notifyClient("Перевірте індивідуальні кути серво.");return;
      }
      localCommand.servoClosed=own.servoClosed;
      localCommand.servoOpen=own.servoSelected;
      c.servoClosed=remoteState_.servoClosed;
      c.servoOpen=remoteState_.servoSelected;
    }
    if(independentProgram) {
      localCommand.metres=local_.trackLength()/std::max(local_.trackLength(),trackLengthM_[1]);
      if(runtimeShared_&&splitCable_) {
        localCommand.speed=allowedSharedPreset(local_.status(now).speed)?local_.status(now).speed:SharedMaxPreset;
        c.speed=allowedSharedPreset(remoteState_.speed)?remoteState_.speed:SharedMaxPreset;
      }
    }
    if (sharedInterlockActive() && synchronized && c.op == Op::Target) localCommand.metres = -fabsf(c.metres);
    const bool programCommand = c.op == Op::Start || c.op == Op::Program;
    const bool manualCommand = c.op == Op::Target || c.op == Op::Jog || c.op == Op::MotorStop ||
        c.op == Op::Servo || settingCommand;
    if (SharedCable && parking_ && (programCommand || manualCommand))
      stopBoth(now, "parking interrupted by operator");
    if (local && !local_.execute(localCommand, now)) {
      notifyClient(referenceCommand ?
          "Каретка 1: мітку не змінено. Зупиніть каретку та перевірте енкодер й етап калібрування." :
          local_.lastReject());
      if (synchronized) stopBoth(now, "local rejected command");
      return;
    }
    if(independentProgram) {
      linkedProgramActive_=true;
      linkedProgramGrant_=linkedBarrierSince_=0;
      log("SYNC","independent START program=%u K1=%.3f K2=%.3f",unsigned(c.value),
          double(localCommand.metres),double(c.metres));
    }
    notice_ = "";
    if (local && c.op == Op::Speed && speedPreset(c.speed)) ui_.metricPreset[0] = c.speed;
    if (referenceCommand) {
      linked_ = false;
      if (SharedCable) armParking(false);
      if (local) {
        if (c.op == Op::Zero) {
          if(runtimeShared_&&runtimeFault_)pairStopRecoveryPending_=true;
          notifyClient(SharedCable ? "Каретка 1: край позначено." : "Каретка 1: мітку встановлено, відліки оновлено.");
        }
        else notifyClient("Каретка 1: мітку скинуто. Встановіть каретку на зовнішню мітку.");
      }
    }
    const bool startsMotion = programCommand || c.op == Op::Target || c.op == Op::Jog ||
        c.op == Op::Survey || (c.op == Op::Servo && c.direction);
    if (startsMotion) lease_.acquire(client, now, programCommand || c.op == Op::Target ||
        (c.op == Op::Servo && lease_.active && lease_.autonomous));
    if (SharedCable && (programCommand || manualCommand) && lease_.owner != MotionLease::None)
      armParking(true);
    if (remote) {
      if (c.op == Op::Survey) surveying_ = true;
      if (sharedInterlockActive() && synchronized && c.op == Op::Target) c.metres = fabsf(c.metres);
      pending_ = c;
      pendingAt_ = now;
      sequence_++;
      sendCommand(now);
    }
  }
  void handleLight(const JsonDocument &d,const char* type,int selected,bool online,uint32_t now) {
    const bool autoStrobe=!strcmp(type,"servo_auto_strobe");
    const bool autoCycle=!strcmp(type,"servo_auto_cycle");
    if((autoStrobe||autoCycle)&&!d["enabled"].is<bool>())return;
    const char* mode=d["mode"]|"";
    const uint8_t value=!strcmp(mode,"red")?LightRed:!strcmp(mode,"green")?LightGreen:!strcmp(mode,"strobe")?LightStrobe:0;
    if(!autoStrobe&&!autoCycle&&!value)return;
    // Auto-strobe preference applies to both nodes, independent of motion sync.
    const bool both=BLDC_ENABLE_RADIO&&Role==1&&(autoStrobe||autoCycle||linked_);
    const bool own=selected==1||both, remote=BLDC_ENABLE_RADIO&&Role==1&&(selected==2||both);
    if(remote&&(!online||lightPending_)){notifyClient("K2: очікуйте зв’язку або підтвердження LED");return;}
    auto desired=[&](uint8_t old) {
      if(!validLight(old))old=DefaultLight;
      if(autoStrobe||autoCycle){const uint8_t bit=autoCycle?LightServoCycle:LightServoAuto;return uint8_t(d["enabled"].as<bool>()?old|bit:old&~bit);}
      return toggleLight(old,value);
    };
#if !defined(BLDC_MIXED_GAN) || BLDC_ROLE != 2
    if(own)local_.setLights(desired(lightPreference(local_.lightState())),now);
#endif
    if(remote) {
      lightDesired_=desired(lightPreference(uint8_t(remoteState_.lightState)));
      if(++lightRevision_==0)++lightRevision_;
      lightPending_=true;lightRequestedAt_=now;
    }
  }
  void serializeStatus(JsonObject obj, const Status &s, bool online, int8_t rssi, bool carriage2 = false) {
    obj["online"] = online;
    const bool estimated=MixedGan&&carriage2;
    if(!estimated) {
      obj["centralEncoder"]=true;
      obj["requestedKmh"]=presetKmh(s.speed);
      obj["dshotOutput"]=carriage2?bldcDshotValue(unsigned(abs(s.pwm[0]))):local_.dshotOutput();
      if(online&&(carriage2||local_.centreEncoderValid())) {
        obj["actualKmh"]=s.centreMps*3.6f;
        if(!carriage2) {
          char ticks[24];
          snprintf(ticks,sizeof(ticks),"%lld",(long long)local_.centreRawTicks());
          obj["centreRawTicks"]=ticks;
        }
      }
    }
    if(!carriage2){
      if constexpr(!MixedGan && Role==0 && !BLDC_ENABLE_RADIO) {
        obj["encoderReverse"]=local_.encoderReverse();
        obj["encoderReverseAvailable"]=true;
        obj["workingSpanM"]=local_.workingSpanM();
        obj["maxWorkingSpanM"]=local_.maxWorkingSpanM();
      }
      const float physicalLimit=(!BLDC_ENABLE_RADIO&&Role==0&&!MixedGan)?local_.workingSpanM()*.5f+.5f:trackCentreLimit(local_.trackLength(),HalfWheelbaseM);
      obj["trackMinM"]=-physicalLimit;obj["trackMaxM"]=physicalLimit;
      obj["requestedKmh"]=local_.planRequestedKmh();
      obj["profileStatus"]=local_.profileStatus();
      obj["outputCause"]=local_.outputCause();
      const auto& segment=local_.travelSegment();
      if(segment.active()) {
        auto plan=obj["segment"].to<JsonObject>();
        plan["a"]=segment.a;plan["b"]=segment.b();plan["c"]=segment.c();plan["d"]=segment.d;
        plan["phase"]=unsigned(segment.phase());
        plan["peakKmh"]=segment.model.peak*3.6f;
        plan["ceilingKmh"]=local_.segmentSpeedCeilingKmh();
      }
      obj["targetMinM"]=ceilf(local_.commandLowM()*1000.f)/1000.f;
      obj["targetMaxM"]=floorf(local_.commandHighM()*1000.f)/1000.f;
      obj["trackOverrun"]=s.fault==MotorFault::TrackOverrun;
      obj["localFaultReset"]=true;
      obj["localResetReady"]=local_.localResetReady(millis());
      obj["resetBlocked"]=local_.criticalDriveFault();
      obj["limitOpen"]=local_.limitOpen();
      if(local_.shutdownLatched())obj["dshotFault"]="Виходи ESC заблоковано. Перевірте живлення та перезапустіть контролер.";
      if(local_.lastFaultReset()){
        obj["faultResetResult"]=local_.lastFaultReset();
      }
      else if(local_.dshotFault()!=DshotFault::None)obj["dshotFault"]=dshotFaultText(local_.dshotFault());
      obj["limitsEnabled"]=bool(BLDC_ENABLE_LIMIT_SWITCHES);
      obj["limitMask"]=local_.limitMask();
      obj["motionLocked"]=!BLDC_ENABLE_MOTION||!identityOk_;
      obj["dshotHardPercent"]=local_.hardDshotPercent();
      obj["rawCeiling"]=local_.rawCeiling();
      obj["dshotFixed"]=BLDC_BATTERY_CELLS==3;
      obj["dshotLimit"]=local_.dshotLimit();
    }
    if constexpr(!MixedGan)obj["physicalCarriage"]=physicalNumber(carriage2);
    serializeRun(obj["run"].to<JsonObject>(),carriage2?1:0);
    if (rssi > -127 && rssi < 0) obj["rssi"] = rssi;
    if(s.centered&&s.calibrated&&isfinite(s.position))obj["position"]=s.position;
    obj["target"] = s.target;
#ifdef BLDC_MIXED_GAN
    if (estimated) obj["estimatedTravelLimit"] = s.estimatedTravelLimit;
#endif
    obj["estimatedPosition"] = estimated;
    obj["outputPwm"] = s.pwm[0] ? s.pwm[0] : s.pwm[1];
    obj["speed"] = presetKmh(s.speed);
    if (!estimated) {
      obj["maxPwm"] = s.maxPwm;
      obj["decelM"] = s.decelDm / 10.0f;
      obj["startKmh"] = s.startSpeedDkmh / 10.0f;
      obj["finishKmh"] = s.finishSpeedDkmh / 10.0f;
      obj["holdM"] = s.tuning.holdDm/10.0f;
      obj["accelM"] = s.tuning.accelDm/10.0f;
      obj["finalM"] = s.tuning.finalCm/100.0f;
      obj["startTime"] = s.tuning.startDs/10.0f;
      obj["accelRate"] = s.tuning.accelDkmh/10.0f;
      obj["decelRate"] = s.tuning.decelDkmh/10.0f;
      obj["stopM"] = s.tuning.stopMm/1000.f;
      obj["accelShare"] = s.tuning.accelShare;
      obj["brakeShare"] = s.tuning.brakeShare;
      obj["brakeEstimate"]=roundf(s.tuning.brakeEstimate()*10)/10;
      obj["reactionMs"]=s.tuning.reactionMs();
      obj["boundaryFactor"]=roundf(s.tuning.boundaryFactor()*20)/20;
      obj["approachGain"]=roundf(s.tuning.approachGain()*10)/10;
      obj["targetKmh"] = s.targetCentiKmh/100.f;
    }
    obj["program"] = s.program;
    obj["servoAngle"] = s.servoSelected;
    obj["servoClosed"] = s.servoClosed;
    obj["servoOpenMs"] = uint16_t(s.servoOpenTicks) * 100;
    obj["servoClosedMs"] = uint16_t(s.servoClosedTicks) * 100;
    obj["servoPosition"] = s.servoTarget;
    obj["servoEnabled"] = s.servo;
    obj["servoTravel90Ms"] = ServoTravel90Ms;
    const uint8_t lighting=uint8_t(s.lightState);
    obj["ledMask"]=lightMask(lighting);
    obj["ledAutoStrobeActive"]=bool(lighting&LightAuto);
    obj["ledMuted"]=bool(lighting&LightMuted);
    obj["servoAutoStrobe"]=bool(lighting&LightServoAuto);
    obj["servoAutoCycle"]=bool(lighting&LightServoCycle);
    obj["ledSuppressed"]=bool(lighting&LightSuppressed);
    obj["ledPending"]=carriage2&&lightPending_;
    obj["localLedControl"]=!carriage2&&!BLDC_ENABLE_RADIO&&!MixedGan;
    obj["mode"] = s.mode == Mode::Idle ? "стоп" : "рух";
    const uint32_t recovery=!MixedGan&&s.mode==Mode::Idle?s.remainingMs:0;
    obj["endpointWarning"]=bool(recovery&RecoveryWarning);
    obj["recoveryResetAllowed"]=bool(recovery&RecoveryReset);
    obj["recoveryCenterAllowed"]=bool(recovery&RecoveryCentre);
    obj["recoveryReady"]=bool(recovery&RecoveryReady);
    obj["recoveryPrepare"]=bool(recovery&RecoveryPrepare);
    obj["surveyed"] = s.surveyed;
    obj["atOuterMark"] = s.atOuterMark;
    obj["parked"] = s.parked;
    obj["moving"] = s.mode != Mode::Idle;
    obj["centered"] = s.centered;
    obj["calibrated"] = s.calibrated;
    obj["ready"] = s.ready && identityOk_;
    obj["canZero"] = s.canZero;
    obj["recenterRequired"]=!estimated&&needsReference(s.fault);
    obj["calibrationFault"]=needsReference(s.fault);
    obj["targetNotReached"] = s.fault==MotorFault::TargetNotReached;
    obj["feedbackFault"] = s.fault==MotorFault::TargetNotReached;
    obj["powered"] = s.powered;
    obj["hasIna226"] = s.hasIna226;
    obj["locked"] = s.locked;
    obj["overCurrent"] = s.overCurrent;
    if (s.hasIna226) {
      obj["currentLimitA"] = s.currentLimitA;
#if !defined(BLDC_MIXED_GAN) || BLDC_ROLE != 2
      if constexpr(!MixedGan) obj["currentConfirmMs"]=carriage2?remoteConfirmMs_:local_.currentConfirmMs();
#endif
    }
    if (s.tripAmps > 0) obj["tripAmps"] = s.tripAmps;
    if (s.inaPeaks.flags & InaBatteryLow) obj["batteryLow"] = true;
    if (s.inaPeaks.flags & InaBatteryCritical) obj["batteryCritical"] = true;
    if constexpr(!MixedGan) {
      const auto p=carriage2?remoteSharedPower_:local_.sharedPower(millis());
      obj["powerReason"]=inaFailureName(static_cast<InaFailure>(p.reason));
      obj["voltageMinMv"]=p.minimumMv;obj["voltageTripMv"]=p.tripMv;
      obj["powerAgeMs"]=p.age;
    }
    if (s.fault != MotorFault::None) {
      obj["fault"] = motorFaultMessage(s.fault);
    }
    if (!online) return;
    if (carriage2 && s.maxMps > 0) obj["maxSpeed"] = s.maxMps;
    if (estimated) return;
    if (s.currentValid) {
      obj["amps"] = s.amps;
      obj["watts"] = s.amps * s.mv / 1000.0f;
    }
    if (s.inaPeaks.flags & InaInterval) {
      obj["peakA"] = s.inaPeaks.interval;
      if (s.inaPeaks.flags & InaClipped) obj["peakClipped"] = true;
    }
    if (s.mv) {
      obj["volts"] = s.mv / 1000.0f;
      if (s.inaPeaks.flags & InaBatteryFeed) obj["charge"] = batteryChargePercent(s.mv);
    }
  }
  void broadcast(uint32_t now) {
    broadcastAt_ = now;
    if (!socketClients()) { networkDiag_.lastBroadcast=0; return; }
    JsonDocument d;
    d["type"] = "state";
    d["linked"] = linked_;
    d["sharedAvailable"] = Role==1 && !MixedGan && !SharedCable && UseIna226;
    d["sharedMode"] = runtimeShared_;
    d["splitCable"]=runtimeShared_&&splitCable_;
    d["mirrorCable"]=runtimeShared_&&splitCable_&&mirrorCable_;
    d["sharedModeMismatch"] = runtimeShared_!=remoteRuntimeShared_ || pending_.op==Op::SharedSetup;
    d["sharedMismatch"] = runtimeShared_!=remoteRuntimeShared_ || pending_.op==Op::SharedSetup || runtimeFault_;
    d["sharedReady"] = runtimePairHealthy(now);
    d["sharedRecoveryAvailable"]=runtimeShared_ && (runtimeFault_||pairCorridorActive()) && !pairActive(pairPhase_);
    d["sharedTargetBlock"]=diagReason(sharedTargetBlock(now));
    d["sharedPairBlock"]=diagReason(pairStartBlock(now));
    d["sharedUnderlyingBlock"]=diagReason(runtimePairBlock(now,true));
    d["sharedMotionPending"]=runtimeShared_&&(pending_.op==Op::Target||pending_.op==Op::Start||pending_.op==Op::Program||pending_.op==Op::Jog);
    d["lastSharedFault"]=lastSharedFault_;
    d["sharedBlock"]=diagReason(runtimePairBlock(now));
    d["sharedLeftBlock1"]=diagReason(sharedJogBlock(now,1,-1,calJogNode_==1));
    d["sharedRightBlock1"]=diagReason(sharedJogBlock(now,1,1,calJogNode_==1));
    d["sharedLeftBlock2"]=diagReason(sharedJogBlock(now,2,-1,calJogNode_==2));
    d["sharedRightBlock2"]=diagReason(sharedJogBlock(now,2,1,calJogNode_==2));
    d["sharedJogLeft1"]=sharedJogPermit(now,1,-1,calJogNode_==1);
    d["sharedJogRight1"]=sharedJogPermit(now,1,1,calJogNode_==1);
    d["sharedJogLeft2"]=sharedJogPermit(now,2,-1,calJogNode_==2);
    d["sharedJogRight2"]=sharedJogPermit(now,2,1,calJogNode_==2);
    d["calJogSettling"]=calJogSettling_;
    d["calJogNode"]=calJogNode_;
    d["calJogKmh"]=CalibrationJogMps*3.6f;
    d["sharedPairAvailable"] = pairStartAllowed(now);
    d["pairRunning"]=pairActive(pairPhase_);
    d["pairAligning"]=pairAligning(pairPhase_);
    d["pairCorridor"]=pairCorridorActive();
    d["pairPhase"]=unsigned(pairPhase_);
    d["pairTestMaxKmh"]=PairTestMaxMps*3.6f;
    d["sharedMaxKmh"] = SharedMaxKmh;
    d["trackSyncNeeded"]=trackSyncNeeded_;
    d["trackConfirmed"]=!requireTrackConfirmation||trackConfirmed_;
    d["soloReady"]=soloReady();
    d["soloVerifyRequired"]=requireTrackConfirmation&&!remoteBoot_&&!soloConfirmed_;
    d["notice"] = notice_;
    d["motionOwned"] = lease_.active;
    d["autonomous"] = lease_.active && lease_.autonomous;
    d["operatorAgeMs"] = lease_.age(now);
    d["operatorGraceMs"] = lease_.remaining(now);
    d["boot"] = boot_; d["uptimeMs"] = now; d["resetReason"] = int(esp_reset_reason());
#if !defined(BLDC_MIXED_GAN) || BLDC_ROLE != 2
    const bool systemStopNewer = lastSystemStop_[0] && (!local_.lastStopReason()[0] || int32_t(lastSystemStopAt_-local_.lastStopAt())>=0);
    d["lastStop"] = systemStopNewer ? lastSystemStop_ : local_.lastStopReason();
    d["lastStopAt"] = systemStopNewer ? lastSystemStopAt_ : local_.lastStopAt();
#endif
    auto ui = d["ui"].to<JsonObject>();
    ui["selected"] = ui_.selected;
    ui["calibration"] = ui_.calibrationOpen;
    ui["telemetryDetails"] = ui_.telemetryOpen;
    if (pending_.op == Op::SpeedProfile) ui["pendingSetting"] = "ramp";
    else if (pending_.op == Op::ServoTiming) ui["pendingSetting"] = "timing";
    else if (pending_.op == Op::ServoAngles) ui["pendingSetting"] = "servo_angles";
    else if (pending_.op == Op::TrackLength || ((trackSyncNeeded_||!trackConfirmed_)&&pending_.op==Op::SharedSetup)) ui["pendingSetting"] = "track";
    else if (pending_.op == Op::CurrentLimit) ui["pendingSetting"] = "current";
    reconcileUi(1, local_.status(now), local_.trackLength());
    if constexpr (Role == 1) {
      if (remoteHandshake_ && remoteBoot_ && now - radioAt_ < LinkTimeout)
        reconcileUi(2, remoteState_, trackLengthM_[1]);
    }
    auto drafts = ui["drafts"].to<JsonArray>();
    auto presets = ui["metricPresets"].to<JsonArray>();
    for (unsigned i = 0; i < (Role == 0 ? 1U : 2U); ++i) {
      presets.add(presetKmh(ui_.metricPreset[i]));
      auto draft = drafts.add<JsonObject>();
      for (unsigned k = 0; k < SharedUiState::FieldCount; ++k)
        if (ui_.drafts[i].has(k)) draft[SharedUiState::keys[k]] = ui_.drafts[i].values[k];
    }
    d["surveying"] = surveying_;
    d["parking"] = parking_;
    if (parkCounting_) {
      const uint32_t elapsed = now - parkIdleAt_;
      if (elapsed < ParkIdleDelayMs) d["parkWaitMs"] = ParkIdleDelayMs - elapsed;
    }
    d["limitM"] = LimitM;
    d["railM"] = TrackHalfLengthM;
    auto trackLengths = d["trackLengths"].to<JsonArray>();
    trackLengths.add(local_.trackLength());
    trackLengths.add(trackLengthM_[1]);
    d["wheelbaseM"] = WheelbaseMm / 1000.0f;
    if (SharedCable) {
      d["outerM"] = SharedOuterM;
      d["innerM"] = SharedInnerM;
    } else if (runtimeShared_) {
      const RuntimeSharedGeometry g{local_.trackLength(),WheelbaseMm/1000.f};
      d["railM"]=g.length*.5f;d["outerM"]=g.outer();d["innerM"]=g.inner();
    }
    const bool online = networkReady() && remoteBoot_ && now - radioAt_ < LinkTimeout;
    d["nodeOnline"] = online && remoteHandshake_;
    auto a = d["carriages"].to<JsonArray>();
    serializeStatus(a.add<JsonObject>(), local_.status(now), networkReady(), HomeWifi && networkReady() ? int8_t(splitEnabled()?control_.rssi.load():WiFi.RSSI()) : -127);
    if constexpr (Role == 1) serializeStatus(a.add<JsonObject>(), remoteState_, online && remoteHandshake_, remoteRssi_, true);
    String msg;
    const uint32_t jsonAt=micros();
    serializeJson(d, msg);
    maxJsonUs_=std::max(maxJsonUs_,uint32_t(micros()-jsonAt));
    networkDiag_.broadcast(now);
    const uint32_t sendAt=millis();
    publishSocket(msg,-1,true);
    if(!splitEnabled())networkDiag_.maxSendMs=std::max(networkDiag_.maxSendMs,uint32_t(millis()-sendAt));
  }
#if defined(BLDC_MIXED_GAN) && BLDC_ROLE == 2
  GanCarriage local_;
#else
  Carriage<UseIna226> local_;
#endif

  bool splitEnabled() const {return SplitTasks&&control_.start.load()==1;}
  bool onNetworkTask() const {return splitEnabled()&&xPortGetCoreID()==0;}
  unsigned socketClients(){return splitEnabled()?control_.clients.load():socket_.connectedClients();}
  void publishSocket(const String& body,int client=-1,bool state=false){
    if(splitEnabled()){control_.reply(body,client,state);return;}
    String payload=body;
    if(client<0)socket_.broadcastTXT(payload);
    else socket_.sendTXT(uint8_t(client),payload);
  }
  void httpHeader(const String& name,const String& value){
    if(!onNetworkTask()&&httpActive_){
      if(name=="Cache-Control")httpActive_->cacheControl=value;
      else if(name=="Location")httpActive_->location=value;
      return;
    }
    server_.sendHeader(name,value);
  }
  String httpArg(const String& name){return !onNetworkTask()&&httpActive_?httpActive_->arg(name):server_.arg(name);}
  void httpSend(int code,const char* type,const String& body){
    if(!onNetworkTask()&&httpActive_){httpActive_->code=code;httpActive_->contentType=type;httpActive_->body=body;return;}
    server_.send(code,type,body);
  }
  void registerHttp(const char* path,std::function<void()> fn){registerHttp(path,HTTP_ANY,fn);}
  void registerHttp(const char* path,HTTPMethod method,std::function<void()> fn){
    server_.on(path,method,[this,fn]{
      if(!splitEnabled()){fn();return;}
      const String uri=server_.uri();
      if(!criticalStandby_&&(uri=="/"||uri=="/logs"||uri=="/network"||uri=="/logs/shared")){
        // Static markup does not read control state.
        // Use native send helpers here; never inspect the motion request pointer.
        fn();return;
      }
      dispatchHttp(fn);
    });
  }
  void dispatchHttp(const std::function<void()>& fn){
    const String uri=server_.uri();
    const bool allowed=(server_.method()==HTTP_GET&&(uri=="/battery/status"||uri=="/logs2"||
      uri=="/logs2/meta"||uri=="/logs2/data"||uri=="/logs"||uri=="/logs/events"))||
      (server_.method()==HTTP_POST&&uri=="/battery/restart");
    auto* p=new(std::nothrow) HttpCall;
    if(!p||!p->done){if(p)p->release();server_.send(503,"text/plain","HTTP queue unavailable");return;}
    p->handler=fn;p->at=millis();p->criticalAllowed=allowed;
    for(unsigned i=0;i<7;++i)p->args[i]=server_.arg(HttpCall::argName(i));
    p->kind=server_.arg("kind");
    p->refs.fetch_add(1);
    if(xQueueSend(control_.http,&p,0)!=pdPASS){
      p->release();p->release();server_.send(503,"text/plain","HTTP queue busy");return;
    }
    if(xSemaphoreTake(p->done,pdMS_TO_TICKS(350))==pdPASS){
      if(p->cacheControl.length())server_.sendHeader("Cache-Control",p->cacheControl);
      if(p->location.length())server_.sendHeader("Location",p->location);
      server_.send(p->code,p->contentType.length()?p->contentType.c_str():"text/plain",p->body);
    }else server_.send(503,"text/plain","Controller response timeout");
    p->release();
  }
  void serviceHttpRequest(){
    HttpCall* p=nullptr;
    if(xQueueReceive(control_.http,&p,0)!=pdPASS)return;
    if(millis()-p->at<300U){
      httpActive_=p;
#ifndef BLDC_MIXED_GAN
      if(criticalStandby_&&!p->criticalAllowed)serveBatteryPage();
      else
#endif
      p->handler();
      httpActive_=nullptr;
    }
    xSemaphoreGive(p->done);p->release();
  }
  static unsigned stopPriority(UiEventKind kind){
    switch(kind){
      case UiEventKind::Ota:return 4;
      case UiEventKind::Abort:case UiEventKind::Overflow:return 3;
      case UiEventKind::Stop:return 2;
      case UiEventKind::MotorStop:return 1;
      default:return 0;
    }
  }
  void enqueueUrgent(UiEventKind kind){
    UiEvent item;item.kind=kind;item.at=millis();
    item.epoch=DshotPair::requestOperatorStop();
    control_.epoch.store(item.epoch);
    // Keep the stronger stop if the previous one is still queued.
    UiEvent previous;
    if(xQueuePeek(control_.urgent,&previous,0)==pdPASS&&stopPriority(previous.kind)>stopPriority(item.kind))
      item.kind=previous.kind;
    xQueueOverwrite(control_.urgent,&item);
  }
  void enqueueUi(uint8_t client,WStype_t type,uint8_t* data,size_t length){
    UiEvent item;item.client=client;item.at=millis();item.epoch=control_.epoch.load();
    if(type==WStype_TEXT){
      if(length>sizeof(item.data))return;
      JsonDocument doc;
      if(deserializeJson(doc,static_cast<const uint8_t*>(data),length))return;
      const char* kind=doc["type"]|"";
      if(!strcmp(kind,"emergency_stop")){enqueueUrgent(UiEventKind::Abort);return;}
      if((doc["carriage"]|1)==1){
        if(!strcmp(kind,"stop")){enqueueUrgent(UiEventKind::Stop);return;}
        if(!strcmp(kind,"brake")||(!strcmp(kind,"jog")&&!strcmp(doc["direction"]|"","stop"))){
          enqueueUrgent(UiEventKind::MotorStop);return;
        }
      }
      if(control_.otaActive)return;
      item.kind=UiEventKind::Text;item.length=uint16_t(length);memcpy(item.data,data,length);
    }else if(type==WStype_CONNECTED)item.kind=UiEventKind::Connected;
    else if(type==WStype_DISCONNECTED)item.kind=UiEventKind::Disconnected;
    else return;
    if(xQueueSend(control_.ui,&item,0)!=pdPASS){++control_.dropped;enqueueUrgent(UiEventKind::Overflow);}
  }
  void serviceUiQueue(){
    UiEvent item;
    if(xQueueReceive(control_.urgent,&item,0)==pdPASS){
      const uint32_t now=millis();
      if(!control_.otaActive&&!criticalStandby_&&(item.kind==UiEventKind::Stop||item.kind==UiEventKind::MotorStop)){
        Command c;c.op=item.kind==UiEventKind::Stop?Op::Stop:Op::MotorStop;
        if(!local_.execute(c,now))local_.stop(now,"priority stop");
      }else stopBoth(now,item.kind==UiEventKind::Ota?"OTA update":
        item.kind==UiEventKind::Overflow?"command queue overflow":"emergency stop: operator command");
      lease_.release();
      DshotPair::acknowledgeOperatorStop(item.epoch);
      notifyClient("СТОП: рух зупинено.");
    }
    for(unsigned i=0;i<4&&xQueueReceive(control_.ui,&item,0)==pdPASS;++i){
      if(item.kind==UiEventKind::Connected){++networkDiag_.wsOpened;continue;}
      if(item.kind==UiEventKind::Disconnected){
        ++networkDiag_.wsClosed;
        if(lease_.disconnected(item.client)&&lease_.drop(item.client)){
          stopBoth(millis(),"operator disconnected");lease_.release();
          notifyClient("Ручне керування: оператор відключився. Рух зупинено.");
        }
        continue;
      }
      if(item.epoch!=control_.epoch.load()||millis()-item.at>250U||control_.otaActive){
        ++control_.stale;continue;
      }
      receiveUi(item.client,item.data,item.length);
      // A newer priority STOP invalidates remaining queued motion.
      if(item.epoch!=control_.epoch.load())break;
    }
  }
  void copyNetworkTiming(){
    networkDiag_.maxHttpServiceMs=control_.httpMs.load();
    networkDiag_.maxWsServiceMs=control_.wsMs.load();
    networkDiag_.maxSendMs=control_.sendMs.load();
    networkDiag_.maxWifiServiceMs=control_.wifiMs.load();
    networkDiag_.maxOtaServiceMs=control_.otaMs.load();
  }
  static void motionEntry(void* self){static_cast<Firmware*>(self)->motionLoop();}
  static void networkEntry(void* self){static_cast<Firmware*>(self)->networkLoop();}
  bool waitTaskStart(){
    while(control_.start.load()==0)vTaskDelay(1);
    return splitEnabled();
  }
  void motionLoop(){
    if(!waitTaskStart()){vTaskDelete(nullptr);return;}
    TickType_t wake=xTaskGetTickCount();
    uint32_t last=millis();
    for(;;){
      const uint32_t now=millis();
      ControlQueue::maximum(control_.motionGapMs,now-last);last=now;
      copyNetworkTiming();
      expireOperator(now);
      serviceUiQueue();
      tickCore();
      serviceHttpRequest();
      // Hardware sampling runs frequently; the PI retains its 20 ms gate.
      if(xTaskDelayUntil(&wake,1)==pdFALSE)wake=xTaskGetTickCount();
    }
  }
  void networkLoop(){
    if(!waitTaskStart()){vTaskDelete(nullptr);return;}
    bool batteryMode=false;
    for(;;){
      if(control_.networkShutdown){
        if(otaReady_){ArduinoOTA.end();otaReady_=false;}
        MDNS.end();WiFi.mode(WIFI_OFF);
        vTaskDelete(nullptr);return;
      }
      control_.wifiUp=WiFi.status()==WL_CONNECTED;
      control_.rssi=control_.wifiUp.load()?WiFi.RSSI():-127;
      control_.wifiChannel=WiFi.channel();control_.wifiIp=uint32_t(WiFi.localIP());
      if(criticalStandby_&&!batteryMode){
        batteryMode=true;
        if(otaReady_){ArduinoOTA.end();otaReady_=false;}
        WiFi.setSleep(true);
      }
      uint32_t at=millis();serviceHomeWifi();
      ControlQueue::maximum(control_.wifiMs,millis()-at);
      if(otaReady_&&!criticalStandby_){
        at=millis();ArduinoOTA.handle();ControlQueue::maximum(control_.otaMs,millis()-at);
      }
      at=millis();socket_.loop();control_.clients=socket_.connectedClients();
      ControlQueue::maximum(control_.wsMs,millis()-at);
      for(unsigned i=0;i<4;++i){
        SocketReply* p=nullptr;if(xQueueReceive(control_.replies,&p,0)!=pdPASS)break;
        if(millis()-p->at<=(p->state?500U:2000U)){
          at=millis();
          if(p->client<0)socket_.broadcastTXT(p->body);
          else socket_.sendTXT(uint8_t(p->client),p->body);
          ControlQueue::maximum(control_.sendMs,millis()-at);
        }else ++control_.replyDrops;
        delete p;
      }
      at=millis();server_.handleClient();
      ControlQueue::maximum(control_.httpMs,millis()-at);
      vTaskDelay(1);
    }
  }
  void startSplitTasks(){
    if(!control_.begin()){
      control_.start=-1;DshotPair::shutdownActive();log("FAULT","control queues unavailable; motion locked");return;
    }
    if(xTaskCreatePinnedToCore(motionEntry,"motion_task",16384,this,3,nullptr,1)!=pdPASS||
       xTaskCreatePinnedToCore(networkEntry,"network_task",12288,this,1,nullptr,0)!=pdPASS){
      control_.start=-1;DshotPair::shutdownActive();log("FAULT","split task start failed; motion locked");return;
    }
    control_.start=1;
    log("BOOT","split tasks: network core 0; motion and DShot core 1");
  }
  ControlQueue control_;
  HttpCall* httpActive_=nullptr;

  NetworkDiagnostics networkDiag_;
  uint32_t maxJsonUs_=0;
  NetworkHistory<Role==2?(MixedGan?1:300):600> networkHistory_;
  uint32_t networkSampleAt_ = 0;
  WebServer server_{80};
  WebSocketsServer socket_{81};
  Command pending_{};
  Status remoteState_{};
  uint32_t boot_ = 0, remoteBoot_ = 0, radioAt_ = 0, appliedSeq_ = 0, sequence_ = 1;
  uint32_t pendingAt_ = 0, sentAt_ = 0, broadcastAt_ = 0;
  MotionLease lease_;
  const char* lastSystemStop_ = "";
  uint32_t lastSystemStopAt_ = 0;
  SharedUiState ui_;
  String notice_;
  int8_t remoteRssi_ = -127;
  uint32_t radioRxPackets_=0, radioDisconnects_=0, radioMaxGapMs_=0;
  bool diagnosticWasOnline_=false;
  IPAddress homeIp_;
  uint32_t wifiReportAt_=0;
  bool runtimeShared_=false, remoteRuntimeShared_=false, runtimeFault_=false;
  uint32_t sharedInitAt_=0;
  bool trackSyncNeeded_=false,trackSyncAttempted_=false,trackSyncHadFault_=false;
  bool trackConfirmed_=false,soloConfirmed_=false;
  bool splitCable_=false, mirrorCable_=false;
  bool voltageRecoveryPending_=false,pairStopRecoveryPending_=false;
  int calJogNode_=0,calJogDir_=0;bool calJogSettling_=false;uint32_t calJogAt_=0;
  PairPhase pairPhase_=PairPhase::Idle;
  bool alignAfterSetup_=false;
  float alignLeftOut_=0.f;
  bool pairIssued_=false,pairAcked_=false,remotePairCorridor_=false,remotePairQuiet_=false,remotePairServoMoving_=false;
  uint32_t pairAt_=0,pairAckAt_=0;
  float pairLeadOrigin_=0;
  bool pairFollowerIssued_=false;
  float remotePairCap_=0.f, remotePairTrackingCap_=0.f;
  SharedRunTrace* sharedTrace_=nullptr;
  SharedRunTrace* faultTrace_=nullptr;
  SharedRunTrace* spareTrace_=nullptr;
  uint32_t sharedTraceSerial_=0;
  bool traceFaultPending_=false;
  SharedPowerTrace remoteSharedPower_{};
  uint16_t remoteConfirmMs_=OverCurrentConfirmMs;
  const char* lastSharedFault_="";
  bool remoteHttpSafe_=false,diagWasShared_=false;
  uint32_t diagAt_=0;unsigned diagFlags_=0;
  const char* diagLast_[5]={"","","","",""};
  bool surveying_ = false, pairPermit_ = false, parking_ = false, parkCounting_ = false;
  bool parkArmed_ = false;
  uint32_t parkIdleAt_ = 0;
  uint32_t remoteLogSequence_ = 0, acknowledgedLogSequence_ = 0;
  float trackLengthM_[2] = {2 * TrackHalfLengthM, 2 * TrackHalfLengthM};
  PowerPoint powerHistory_[PowerCapacity]{};
  uint32_t powerEnd_ = 0;
  PwmHistory<Role==2?(MixedGan?1:800):1600> pwmHistory_;
  RunSummary runs_[2];
  uint32_t pwmAt_ = 0;
  uint16_t powerSeq_[2]{};
  uint8_t lightDesired_=DefaultLight;
  uint32_t lightRevision_=0,lightAppliedRevision_=0,lightRequestedAt_=0;
  bool lightPending_=false;
  uint32_t endpointSeen_[2]{};
  bool remoteHandshake_ = false;
  bool linkedProgramActive_=false;
  uint32_t linkedProgramGrant_=0,linkedBarrierSince_=0;
  bool linked_ = false, wasOnline_ = false, radioReady_ = false, remoteArmed_ = false, commandAccepted_ = false;
  bool identityOk_=true;
  String deviceName_;
  bool otaReady_ = false;
  bool apStandbyEnabled_ = false, apStandby_ = false;
  std::atomic<bool> criticalStandby_{false};
  bool shutdownFallback_ = false;
  bool batteryRestartRequested_=false;
  uint32_t batteryRestartAt_=0;
  uint32_t criticalAt_ = 0, criticalNoticeAt_ = 0;
  uint32_t activeCpuMHz_ = 0, lastApUseAt_ = 0, apStandbyCheckAt_ = 0;
};

template<int Role, bool UseIna226> inline Firmware<Role, UseIna226> instance;
template<int Role, bool UseIna226 = true> void begin() { instance<Role, UseIna226>.begin(); }
template<int Role, bool UseIna226 = true> void tick() { instance<Role, UseIna226>.tick(); }
}
