#pragma once
#include <ArduinoJson.h>
#include <ArduinoOTA.h>
#include "DeviceIdentity.h"
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include "WheelBalance.h"
#include <esp_timer.h>
#include "Hardware.h"
#include "SharedUiState.h"

namespace bk370 {
constexpr char MotorCalibrationHtml[] PROGMEM = R"HTML(
<!doctype html><html lang="uk"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>BK370 · Калібрування моторів</title>
<style>
body{margin:0;background:#171D19;color:#F2EDE3;font:16px system-ui,sans-serif}
main{max-width:680px;margin:20px auto;padding:18px;background:#29332B;border-radius:16px}
h1{margin-top:0;font-size:1.5rem}p{line-height:1.5}.buttons{display:grid;grid-template-columns:repeat(2,1fr);gap:8px}
button{min-height:48px;border:1px solid #536153;border-radius:11px;background:#171D19;color:inherit;font:inherit;font-weight:700}
button:disabled{opacity:.45}#stop{width:100%;margin-top:12px;background:#78382e}
.settings{display:grid;gap:10px;margin:16px 0}.settings label{display:flex;align-items:center;justify-content:space-between;gap:8px}
[hidden]{display:none!important}
.settings input[type=range]{flex:1;min-width:60px;accent-color:#D99A50}
.settings input[type=number],.settings select{width:100px;padding:8px;border:1px solid #536153;border-radius:8px;background:#171D19;color:inherit;font:inherit}
table{width:100%;border-collapse:collapse;text-align:right}th,td{padding:7px 3px;border-bottom:1px solid #465649}
th:first-child{text-align:left}small{color:#BAC2B2}
@media(max-width:450px){main{margin:8px;padding:12px}}
#noConnection[hidden],.driveFault[hidden]{display:none!important}
#noConnection{position:fixed;inset:0;z-index:200;display:grid;place-items:center;background:#3d4240a9;backdrop-filter:blur(5px) grayscale(.8);color:#fff;text-align:center}
#noConnection strong{font-size:clamp(1.35rem,5vw,2rem);text-shadow:0 1px 7px #0008}
.connectionPulse{position:absolute;top:22px;right:22px;width:13px;height:13px;border-radius:50%;background:#ff8989;animation:offlinePulse 1.8s ease-in-out infinite}
@keyframes offlinePulse{50%{opacity:.3;box-shadow:0 0 13px 4px #ff898977}}
@media(prefers-reduced-motion:reduce){.connectionPulse{animation:none}}
.driveFault{padding:9px 11px;margin-top:6px;border:1px solid #ce6860;border-radius:9px;color:#ffaaaa;background:#4c2826;font-weight:700;white-space:pre-line}
</style>
<main><h1>BK370 · Калібрування моторів</h1>
<p>Закріпи каретку, підніми колеса й познач початок оберту.</p>
<div class="settings">
 <label>Мотор <select id="motors"><option value="1">M1</option><option value="2">M2</option><option value="3">Обидва</option></select></label>
 <label>Задати хід у <select id="units"><option value="turns">Обертах</option><option value="metres">Метрах</option></select></label>
 <label id="turnsField">Кількість обертів <input id="turns" type="number" min="1" max="1000000" step="1" value="1" required></label>
 <label id="metresField" hidden>Відстань, м <input id="metres" type="number" min="0.01" max="100000" step="0.01" value="1" required disabled></label>
 <label>Ліміт ШІМ <input id="speed" type="range" min="0" max="100" value="__MAX_PWM__"><output id="speedValue" for="speed">__MAX_PWM__%</output></label>
 <label>Плавність <input id="smooth" type="checkbox" checked></label>
 <label>Балансувати оберти M1 і M2 <input id="balance" type="checkbox" checked disabled></label>
</div>
<div class="buttons"><button data-direction="left" disabled>← Вліво</button><button data-direction="right" disabled>Вправо →</button></div>
<button id="stop">СТОП</button>
<p id="status" role="status">Підключення до ESP32…</p>
<p id="accepted" role="status"></p>
<p id="balanceStatus" hidden></p>
<p id="warning" role="status" style="color:#ffd08a"></p>
<div id="driveFault" class="driveFault" role="alert" hidden></div>
<table><thead><tr><th scope="col">Параметр</th><th scope="col">M1</th><th scope="col">M2</th></tr></thead>
<tbody><tr><th scope="row">Фактично обертів за енкодером</th><td id="actualTurns0">—</td><td id="actualTurns1">—</td></tr>
<tr id="distanceResult" hidden><th scope="row">Пройдено за енкодером, м</th><td id="actualMetres0">—</td><td id="actualMetres1">—</td></tr>
<tr><th scope="row">Поточна швидкість, км/год</th><td id="kmh0">—</td><td id="kmh1">—</td></tr>
<tr><th scope="row">Макс. швидкість за хід, км/год</th><td id="peakKmh0">—</td><td id="peakKmh1">—</td></tr>
<tr><th scope="row">Кінцева похибка, тіків (+ переліт, − недохід)</th><td id="error0">—</td><td id="error1">—</td></tr>
</tbody></table>
<details id="settings"><summary>Калібрування M1 і M2</summary>
<div class="settings">
 <label>M1 · стартовий ШІМ, % <input id="startM1" type="number" min="5" max="100" step="1" value="__START_M1__" required></label>
 <label>M1 · ліміт ШІМ у кінці, % <input id="approachM1" type="number" min="5" max="100" step="1" value="__APPROACH_M1__" required></label>
 <label>M2 · стартовий ШІМ, % <input id="startM2" type="number" min="5" max="100" step="1" value="__START_M2__" required></label>
 <label>M2 · ліміт ШІМ у кінці, % <input id="approachM2" type="number" min="5" max="100" step="1" value="__APPROACH_M2__" required></label>
 <label>M1 · тіків за повний оберт <input id="ticksM1" type="number" min="1" max="1000000" step="any" value="__TICKS_M1__" required></label>
 <label>M2 · тіків за повний оберт <input id="ticksM2" type="number" min="1" max="1000000" step="any" value="__TICKS_M2__" required></label>
</div>
<p><small>Стартовий і кінцевий ШІМ діють із «Плавністю» та підпорядковуються загальному ліміту ШІМ.</small></p>
</details>
<details id="encoderDetails"><summary>Відліки енкодера</summary>
<table aria-label="Відліки енкодера"><thead><tr><th scope="col">Параметр</th><th scope="col">M1</th><th scope="col">M2</th></tr></thead>
<tbody><tr><th scope="row">Поточні відліки</th><td id="count0">—</td><td id="count1">—</td></tr>
<tr><th scope="row">Ціль на хід</th><td id="goal0">—</td><td id="goal1">—</td></tr>
<tr><th scope="row">Поточні об/хв</th><td id="rpm0">—</td><td id="rpm1">—</td></tr>
<tr><th scope="row">Команда ШІМ, %</th><td id="pwm0">—</td><td id="pwm1">—</td></tr>
<tr><th scope="row">Фактичний відлік гальма</th><td id="brakeCount0">—</td><td id="brakeCount1">—</td></tr>
<tr><th scope="row">Швидкість перед гальмом, об/хв</th><td id="brakeRpm0">—</td><td id="brakeRpm1">—</td></tr>
<tr><th scope="row">Пройдено від старту, відл.</th><td id="offset0">—</td><td id="offset1">—</td></tr>
<tr><th scope="row">Фактичний хід по колесу, см</th><td id="travelCm0">—</td><td id="travelCm1">—</td></tr>
<tr><th scope="row">Хід після команди гальма, тіків</th><td id="brakeTravel0">—</td><td id="brakeTravel1">—</td></tr></tbody></table>
</details>
</main><div id="noConnection" role="status"><i class="connectionPulse" aria-hidden="true"></i><strong>Немає зв’язку</strong></div>
<script>
const el=id=>document.getElementById(id), buttons=[...document.querySelectorAll("[data-direction]")];
let token=0,busy=false,active=false,readyMotors=0,lastStateAt=0,connected=false;
let revision=0,uiSession=0,uiQueue=Promise.resolve(),pendingUi=0,speedDragging=false;
const uiFields=["motors","units","turns","metres","speed","smooth","balance","startM1","startM2","approachM1","approachM2","ticksM1","ticksM2"];
const panelIds=["settings","encoderDetails"];
function applySharedUi(ui){
 if(!ui)return;
 if(Number(ui.session)!==uiSession){uiSession=Number(ui.session);revision=0}
 if(Number(ui.revision)<revision)return;
 revision=Number(ui.revision);
 for(const id of uiFields){
  const field=el(id),value=ui[id];
  if(!Number.isFinite(value)||(id==="speed"&&speedDragging)||(document.activeElement===field&&(pendingUi||!field.validity.valid)))continue;
  if(field.type==="checkbox")field.checked=!!value;
  else field.value=id==="units"?(value?"metres":"turns"):String(value);
 }
 for(const id of panelIds){
  if(el(id).open!==!!ui[id]){el(id).dataset.serverOpen=String(!!ui[id]);el(id).open=!!ui[id]}
 }
 updateUnits();updateSpeed();
}
function shareField(id,value){
 if(!connected||!Number.isFinite(value))return;
 const session=uiSession;
 pendingUi++;updateButtons();
 uiQueue=uiQueue.then(async()=>{
  const controller=new AbortController(),timeout=setTimeout(()=>controller.abort(),1500);
  try{
   const res=await fetch("/ui?"+new URLSearchParams({field:id,value:String(value),session:String(session)}),{method:"POST",signal:controller.signal});
   const data=await res.json();
   applySharedUi(data.ui);
   if(!res.ok)el("status").textContent=data.message;
  }finally{clearTimeout(timeout)}
 }).catch(()=>{el("status").textContent="Не вдалося синхронізувати параметр";}).finally(()=>{pendingUi--;updateButtons()});
}
function setConnected(value){
 connected=value;
 el("noConnection").hidden=value;
 document.querySelector("main").inert=!value;
}
const format=(value,digits)=>Number.isFinite(value)?value.toFixed(digits):"—";
function updateButtons(){
 const selected=+el("motors").value;
 for(const id of uiFields)el(id).disabled=busy||active||
  (id==="balance"&&selected!==3)||(id==="turns"&&el("units").value==="metres")||(id==="metres"&&el("units").value!=="metres");
 buttons.forEach(button=>button.disabled=!connected||busy||active||pendingUi>0||!revision||+el("speed").value===0||(readyMotors&selected)!==selected);
}
function updateUnits(){
 const distance=el("units").value==="metres";
 el("turnsField").hidden=el("turns").disabled=distance;
 el("metresField").hidden=el("metres").disabled=!distance;
}
async function poll(){
 const requestedToken=token,controller=new AbortController();
 const timeout=setTimeout(()=>controller.abort(),1500);
 try{
  const response=await fetch("/status?run="+requestedToken,{cache:"no-store",signal:controller.signal});
  if(!response.ok)throw Error();
  const state=await response.json();
  lastStateAt=performance.now();
  if(!connected)setConnected(true);
  const faults=(state.motorFaults||[]).flatMap((reason,i)=>reason?["M"+(i+1)+" · "+reason]:[]);
  const message=faults.join("\n");
  if(el("driveFault").textContent!==message)el("driveFault").textContent=message;
  el("driveFault").hidden=!faults.length;
  const target=state.requestedMetres?state.requestedMetres+" м":state.requestedTurns?state.requestedTurns+" обертів":"";
  el("accepted").textContent=target?"Задано "+target+" · "+(state.direction>0?"вправо":"вліво"):"";
  el("distanceResult").hidden=!state.requestedMetres;
  el("warning").textContent=state.directionWarning||"";
  el("balanceStatus").hidden=!state.balanceEnabled;
  if(state.balanceEnabled){
   const trim=state.balanceTrim||[0,0], difference=Math.abs(Math.abs(state.rpm?.[0]??0)-Math.abs(state.rpm?.[1]??0));
   el("balanceStatus").textContent="Баланс обертів · різниця "+difference.toFixed(1)+" об/хв · зниження ШІМ M1 "+trim[0].toFixed(1)+"%, M2 "+trim[1].toFixed(1)+"%";
  }
  if(token===requestedToken){
   active=state.active;
   readyMotors=state.readyMotors;
   if(!state.active)token=0;
   if(!busy)el("status").textContent=state.message;
  }
  if(!pendingUi)applySharedUi(state.ui);
  for(const key of ["count","goal","offset","error","brakeTravel","brakeCount"])
   for(let i=0;i<2;i++)el(key+i).textContent=state[key]?.[i]??"—";
  for(let i=0;i<2;i++){
   const ticks=state.ticksPerTurn?.[i], offset=state.offset?.[i], travel=state.travelCm?.[i];
   el("actualTurns"+i).textContent=format(ticks>0&&Number.isFinite(offset)?offset/ticks:NaN,3);
   el("actualMetres"+i).textContent=format(Number.isFinite(travel)?travel/100:NaN,3);
   el("kmh"+i).textContent=format(state.kmh?.[i],2);
   el("peakKmh"+i).textContent=format(state.peakKmh?.[i],2);
   el("rpm"+i).textContent=format(Math.abs(state.rpm?.[i]??NaN),1);
   el("pwm"+i).textContent=format(state.pwm?.[i],1);
   el("brakeRpm"+i).textContent=format(state.brakeRpm?.[i],1);
   el("travelCm"+i).textContent=format(state.travelCm?.[i],2);
  }
 }catch{}
 finally{clearTimeout(timeout)}
 updateButtons();
 setTimeout(poll,250);
}
buttons.forEach(button=>button.onclick=async()=>{
 if(pendingUi||active||!revision)return;
 const fields=[el("units").value,"speed","motors","startM1","startM2","ticksM1","ticksM2","approachM1","approachM2"];
 const invalid=fields.map(el).find(field=>!field.validity.valid);
 if(invalid){invalid.reportValidity();return}
 const params=new URLSearchParams({direction:button.dataset.direction,revision:String(revision),session:String(uiSession)});
 busy=true;updateButtons();
 try{
  const response=await fetch("/start?"+params,{method:"POST"});
  const result=await response.json();
  if(response.ok){token=result.run;active=true}
  else el("status").textContent=result.message;
 }catch{readyMotors=0;el("status").textContent="Не вдалося надіслати команду";}
 finally{busy=false;updateButtons()}
});
for(const id of uiFields){
 const field=el(id);
 const commit=()=>{
  if(!field.validity.valid)return;
  if(id==="units")updateUnits();
  updateButtons();
  const value=field.type==="checkbox"?Number(field.checked):id==="units"?Number(field.value==="metres"):Number(field.value);
  shareField(id,value);
 };
 field.onchange=commit;
 if(field.type==="number")field.oninput=commit;
}
for(const id of panelIds)el(id).ontoggle=()=>{
 const panel=el(id),expected=panel.dataset.serverOpen;
 delete panel.dataset.serverOpen;
 if(expected!==String(panel.open))shareField(id,Number(panel.open));
};
function updateSpeed(){
 const speed=+el("speed").value;
 const pwm=speed===0?0:5+95*(speed-1)/99;
 el("speedValue").textContent=speed+"% · ШІМ "+pwm.toFixed(1)+"%";
 updateButtons();
}
el("speed").onpointerdown=()=>speedDragging=true;
el("speed").onpointerup=()=>speedDragging=false;
el("speed").onpointercancel=()=>speedDragging=false;
el("speed").oninput=updateSpeed;
el("stop").onclick=()=>fetch("/stop",{method:"POST"}).catch(()=>{el("status").textContent="Немає зв’язку з ESP32"});
setConnected(false);
setInterval(()=>{
 if(connected&&performance.now()-lastStateAt>=2000){setConnected(false);updateButtons()}
},100);
updateSpeed();
updateUnits();
poll();
</script></html>
)HTML";

class MotorCalibration {
  enum class Phase { Idle, Running, Done, Failed };
  static constexpr int MaxSpeedPercent = 100, MaxTurns = 1000000;
  static constexpr uint32_t MinRunTimeoutMs = 20000, TimeoutPerTurnMs = 10000;
  static constexpr uint32_t QuietMs = 200;
  static constexpr uint32_t SampleMs = 20;
  // Calibration only: allow an additional 500 ms beyond the feedback check's initial 1 s.
  static constexpr uint32_t FeedbackGraceMs = 1500;
  static constexpr uint32_t WifiReportMs = 10000;

 public:
  explicit MotorCalibration(bool carriage2 = false) : settings_(motorSettingsFor(carriage2)) {}

  void begin(const char *homeSsid = nullptr, const char *homePassword = nullptr) {
    eventLog.begin(1);
    log("BOOT", "motor calibration, serial 115200");
    homeWifi_ = homeSsid != nullptr;
    homeSsidConfigured_ = homeWifi_ && *homeSsid;
    log("BOOT", "%s", homeWifi_ ? "motor_calibration_ota (STA)" : "motor_calibration (AP)");
    for (unsigned i = 0; i < 2; ++i) {
      const auto &cfg = settings_[i];
      // Start both driver inputs LOW and attach separate channels.
      for (uint8_t pin : {cfg.pwmA, cfg.pwmB}) {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
      }
      const bool a = ledcAttachChannel(cfg.pwmA, 1000, 10, i * 2);
      const bool b = ledcAttachChannel(cfg.pwmB, 1000, 10, i * 2 + 1);
      pwmReady_[i] = a && b;
      if (pwmReady_[i]) pwmReady_[i] = writeDirectionalPwm(cfg, 0, [](uint8_t pin, int duty) { return ledcWrite(pin, duty); });
      if (!pwmReady_[i]) {
        if (a) ledcDetach(cfg.pwmA);
        if (b) ledcDetach(cfg.pwmB);
        setPinsLow(i);
      }
      encoderReady_[i] = encoders_[i].begin(cfg);
      if (!pwmReady_[i]) hardwareFault(i, MotorFault::PwmOutput);
      else if (!encoderReady_[i]) hardwareFault(i, MotorFault::EncoderRead);
    }
    deviceName_ = loadDeviceName("motor-control");
    log("OTA", "device=%s.local", deviceName_.c_str());
    if (homeWifi_) {
      WiFi.setHostname(deviceName_.c_str());
      WiFi.mode(WIFI_STA);
      WiFi.setSleep(false);
      WiFi.setAutoReconnect(true);
      if (homeSsidConfigured_) {
        WiFi.begin(homeSsid, homePassword);
        log("WIFI", "Connecting to home Wi-Fi (2.4 GHz)");
      } else log("WIFI", "HOME_WIFI_SSID is empty");
    } else {
      WiFi.mode(WIFI_AP);
      WiFi.setSleep(false);
      apStarted_ = WiFi.softAP(SSID, Password, Channel);
      if (apStarted_) {
        announceSite(WiFi.softAPIP());
        startOta(WiFi.softAPIP());
      }
      else log("WIFI", "Failed to start Motor-Control AP");
    }
    calibrationBoot_ = esp_random() | 1U;
    calUi_.values[CalibrationUiState::Speed] = DefaultMaxPwmPercent;
    calUi_.values[CalibrationUiState::StartM1] = CalibratedStartPwmPercent[0];
    calUi_.values[CalibrationUiState::StartM2] = CalibratedStartPwmPercent[1];
    calUi_.values[CalibrationUiState::ApproachM1] = CalibratedApproachPwmPercent[0];
    calUi_.values[CalibrationUiState::ApproachM2] = CalibratedApproachPwmPercent[1];
    calUi_.values[CalibrationUiState::TicksM1] = defaultCountsPerTurn(0);
    calUi_.values[CalibrationUiState::TicksM2] = defaultCountsPerTurn(1);
    server_.on("/", HTTP_GET, [this] {
      String html(MotorCalibrationHtml);
      html.replace("__MAX_PWM__", String(DefaultMaxPwmPercent));
      html.replace("__START_M1__", String(CalibratedStartPwmPercent[0]));
      html.replace("__START_M2__", String(CalibratedStartPwmPercent[1]));
      html.replace("__TICKS_M1__", String(defaultCountsPerTurn(0), 12));
      html.replace("__TICKS_M2__", String(defaultCountsPerTurn(1), 12));
      html.replace("__APPROACH_M1__", String(CalibratedApproachPwmPercent[0]));
      html.replace("__APPROACH_M2__", String(CalibratedApproachPwmPercent[1]));
      server_.sendHeader("Cache-Control", "no-store");
      server_.send(200, "text/html; charset=utf-8", html);
    });
    server_.on("/start", HTTP_POST, [this] { startRequested(); });
    server_.on("/status", HTTP_GET, [this] {
      if (active() && server_.arg("run") == String(token_)) calibrationHeartbeatAt_ = millis();
      sendStatus();
    });
    server_.on("/ui", HTTP_POST, [this] { updateSharedUi(); });
    server_.on("/stop", HTTP_POST, [this] {
      if (active()) finish(Phase::Failed, "Тест зупинено");
      for (auto &hasTarget : hasDistanceTarget_) hasTarget = false;
      server_.send(204);
    });
    server_.begin();
  }

  void tick() {
    const uint32_t now = millis();
    if (homeWifi_) serviceHomeWifi();
    if (otaReady_) ArduinoOTA.handle();
    for (unsigned i = 0; i < 2; ++i) {
      if (!encoderReady_[i]) continue;
      int64_t value;
      if (!encoders_[i].read(value)) {
        encoderReady_[i] = false;
        hardwareFault(i, MotorFault::EncoderRead);
      } else if (value != count_[i]) {
        count_[i] = value;
        changedAt_[i] = now;
      }
    }
    sampleTelemetry(now);
    if (active()) {
      if (now - calibrationHeartbeatAt_ >= 2500) finish(Phase::Failed, "Втрачено зв’язок з оператором. Тест зупинено.");
      else if ((readyMotors() & selected_) != selected_) finish(Phase::Failed, selectedFault(selected_));
      else serviceMove(now);
    }
    if (!active() && now - wifiReportAt_ >= WifiReportMs) {
      wifiReportAt_ = now;
      reportWifi();
    }
    server_.handleClient();
  }

 private:
  void announceSite(IPAddress ip) {
    mdnsReady_ = MDNS.begin(deviceName_.c_str());
    if (mdnsReady_) {
      MDNS.addService("http", "tcp", 80);
      if (OtaPassword[0]) MDNS.enableArduino(3232, true);
    }
    log("WEB", "http://%s/ | %s.local %s", ip.toString().c_str(), deviceName_.c_str(),
        mdnsReady_ ? "OK" : "failed");
    wifiReportAt_ = millis();
  }
  void startOta(IPAddress ip) {
    if (OtaPassword[0]) {
      ArduinoOTA.setHostname(deviceName_.c_str());
      ArduinoOTA.setPort(3232);
      ArduinoOTA.setPassword(OtaPassword);
      ArduinoOTA.setMdnsEnabled(false);
      ArduinoOTA.onStart([this] {
        if (active()) finish(Phase::Failed, "OTA update");
        else brake();
        log("OTA", "update started; motors stopped");
      });
      ArduinoOTA.onEnd([] { log("OTA", "update complete; restarting"); });
      ArduinoOTA.onError([](ota_error_t error) { log("OTA", "update failed, error=%u", unsigned(error)); });
      ArduinoOTA.begin();
      otaReady_ = true;
      log("OTA", "ready on %s:3232", ip.toString().c_str());
    } else log("OTA", "disabled: set BK370_OTA_PASSWORD in MainOtaSettings.h; flash via USB first");
  }
  void serviceHomeWifi() {
    const IPAddress ip = WiFi.status() == WL_CONNECTED ? WiFi.localIP() : IPAddress();
    if (ip == homeIp_) return;
    if (otaReady_) {
      ArduinoOTA.end();
      otaReady_ = false;
    }
    if (mdnsReady_) {
      MDNS.end();
      mdnsReady_ = false;
    }
    homeIp_ = ip;
    if (uint32_t(ip)) {
      announceSite(ip);
      startOta(ip);
    }
    else log("WIFI", "Home Wi-Fi disconnected");
  }
  void reportWifi() {
    if (homeWifi_ && !homeSsidConfigured_) {
      log("WIFI", "Home STA: HOME_WIFI_SSID is empty");
      return;
    }
    const IPAddress ip = homeWifi_ ? homeIp_ : apStarted_ ? WiFi.softAPIP() : IPAddress();
    if (uint32_t(ip)) {
      if (!mdnsReady_) announceSite(ip);
      else log("WEB", "%s http://%s/ | %s.local OK", homeWifi_ ? "STA" : "AP", ip.toString().c_str(), deviceName_.c_str());
      return;
    }
    if (!homeWifi_) {
      log("WIFI", "Motor-Control AP unavailable");
      return;
    }
    const wl_status_t status = WiFi.status();
    const char *detail = "waiting for connection";
    switch (status) {
      case WL_NO_SSID_AVAIL: detail = "SSID not found"; break;
      case WL_CONNECT_FAILED: detail = "connection failed"; break;
      case WL_CONNECTION_LOST: detail = "connection lost"; break;
      case WL_DISCONNECTED: detail = "disconnected"; break;
      case WL_CONNECTED: detail = "waiting for DHCP IP"; break;
      default: break;
    }
    log("WIFI", "Home STA: %s (%d)", detail, int(status));
  }
  void hardwareFault(unsigned i, MotorFault reason) {
    motorFaults_[i] = reason;
    log("FAULT", "M%u %s", i + 1, motorFaultMessage(reason));
  }
  const char *selectedFault(uint8_t mask) const {
    for (unsigned i = 0; i < 2; ++i)
      if (mask & (1U << i)) {
        if (!encoderReady_[i]) return motorFaultMessage(MotorFault::EncoderRead);
        if (!pwmReady_[i]) return motorFaultMessage(MotorFault::PwmOutput);
      }
    return "";
  }
  bool active() const { return phase_ == Phase::Running; }
  uint8_t readyMotors() const {
    uint8_t mask = 0;
    for (unsigned i = 0; i < 2; ++i)
      if (encoderReady_[i] && pwmReady_[i]) mask |= 1U << i;
    return mask;
  }
  bool selected(unsigned i) const { return selected_ & (1U << i); }
  double defaultCountsPerTurn(unsigned i) const {
    return settings_[i].countsPerWheelTurn > 0 ? settings_[i].countsPerWheelTurn : NominalCountsPerWheel;
  }
  double countsPerTurn(unsigned i) const {
    return runCountsPerTurn_[i] > 0 ? runCountsPerTurn_[i] : defaultCountsPerTurn(i);
  }
  void sampleTelemetry(uint32_t now) {
    const uint32_t elapsed = now - sampleAt_;
    if (elapsed < SampleMs) return;
    for (unsigned i = 0; i < 2; ++i) {
      if (!encoderReady_[i]) continue;
      rpm_[i] = float(count_[i] - sampleCount_[i]) * 60000.0f / (elapsed * countsPerTurn(i));
      sampleCount_[i] = count_[i];
      if (active() && selected(i) && !braking_[i]) peakRpm_[i] = max(peakRpm_[i], fabsf(rpm_[i]));
    }
    if (active() && balance_ && !braking_[0] && !braking_[1])
      wheelBalance_.update(fabsf(rpm_[0]), fabsf(rpm_[1]), elapsed / 1000.0f);
    else wheelBalance_.reset();
    sampleAt_ = now;
  }
  float balanceTrimFor(unsigned i) const {
    return balance_ && !braking_[0] && !braking_[1] ? wheelBalance_.trim(i) : 0.0f;
  }
  void driveWheel(unsigned i, int duty) {
    const int balancedDuty = lroundf(duty * (1.0f - balanceTrimFor(i)));
    write(i, direction_ * balancedDuty);
  }
  void setPinsLow(unsigned i) {
    for (uint8_t pin : {settings_[i].pwmA, settings_[i].pwmB}) {
      pinMode(pin, OUTPUT);
      digitalWrite(pin, LOW);
    }
  }
  void write(unsigned i, int pwm) {
    if (!pwmReady_[i] || pwm == applied_[i]) return;
    const auto &cfg = settings_[i];
    const int physical = cfg.reverseMotor ? -pwm : pwm;
    const bool ok = writeDirectionalPwm(cfg, pwm, [](uint8_t pin, int duty) { return ledcWrite(pin, duty); });
    if ((pwm > 0) != (applied_[i] > 0) || (pwm < 0) != (applied_[i] < 0))
      log("PWM", "M%u command GPIO%u=%d GPIO%u=%d", i + 1, cfg.pwmA, max(0, physical), cfg.pwmB, max(0, -physical));
    if (!ok) {
      ledcDetach(cfg.pwmA);
      ledcDetach(cfg.pwmB);
      setPinsLow(i);
      pwmReady_[i] = false;
      hardwareFault(i, MotorFault::PwmOutput);
    }
    applied_[i] = ok ? pwm : 0;
    feedback_[i].update(applied_[i], count_[i], millis());
  }
  void brake() { write(0, 0); write(1, 0); }
  void finish(Phase result, const char *message) {
    brake();
    phase_ = result;
    message_ = message;
    log("ROTATION", "ended phase=%u", unsigned(result));
    log("ROTATION", "reason=%s", message);
    for (unsigned i = 0; i < 2; ++i) {
      if (result == Phase::Failed && selected(i)) hasDistanceTarget_[i] = false;
      if (selected(i)) log("ROTATION", "M%u final=%lld target=%lld elapsed=%llu ms", i + 1,
          (long long)llabs(count_[i] - start_[i]), (long long)goal_[i], (unsigned long long)elapsedMs());
    }
    log("CALIBRATION", "max output rpm M1=%.1f M2=%.1f", peakRpm_[0], peakRpm_[1]);
  }
  static int64_t roundTicks(double value) {
    const double lower = floor(value);
    return int64_t(lower + (value - lower > 0.5 ? 1 : 0));
  }
  double countsPerDistanceMetre(unsigned i, double ticksPerTurn) const {
    if (settings_[i].countsPerMeter > 0) return settings_[i].countsPerMeter;
    return ticksPerTurn * 1000.0 / settings_[i].wheelCircumferenceMm;
  }
  void startMove(int turns, double metres, int speed, const int64_t (&goals)[2], uint32_t now) {
    requestedTurns_ = turns;
    requestedMetres_ = metres;
    phase_ = Phase::Running;
    runStartedUs_ = esp_timer_get_time();
    const uint64_t estimatedTurns = metres > 0 ? uint64_t(ceil(metres * 1000 / WheelCircumferenceMm)) : uint64_t(turns);
    runTimeoutMs_ = max(uint64_t(MinRunTimeoutMs), estimatedTurns * TimeoutPerTurnMs);
    const double pwm = drivePwmFraction(speed);
    sampleAt_ = now;
    wheelBalance_.reset();
    for (unsigned i = 0; i < 2; ++i) {
      start_[i] = sampleCount_[i] = count_[i];
      changedAt_[i] = now;
      if (encoderReady_[i] && pwmReady_[i]) motorFaults_[i] = MotorFault::None;
      braking_[i] = false;
      stopRecorded_[i] = false;
      brakeProgress_[i] = 0;
      directionWarning_[i] = false;
      peakRpm_[i] = secondsPerTurn_[i] = 0;
      rpm_[i] = speedIntegral_[i] = 0;
      speedControlAt_[i] = now;
      goal_[i] = goals[i];
      maxDuty_[i] = lround(1023 * min(pwm, double(constrain(settings_[i].dutyMultiplier, 0.0f, 1.0f))));
      if (selected(i) && !metres) hasDistanceTarget_[i] = false;
    }
    message_ = direction_ > 0 ? "Рух вправо" : "Рух вліво";
    log("ROTATION", "start motors=%u dir=%d PWM<=%.1f%% goal=%lld/%lld",
        selected_, direction_, pwm * 100, (long long)goal_[0], (long long)goal_[1]);
  }
  uint64_t elapsedMs() const { return uint64_t(esp_timer_get_time() - runStartedUs_) / 1000; }

  bool settleWheel(unsigned i, int64_t progress, uint32_t now) {
    if (now - brakeAt_[i] < QuietMs || now - changedAt_[i] < QuietMs) return false;
    if (!stopRecorded_[i]) {
      stopRecorded_[i] = true;
      const double turns = progress / countsPerTurn(i);
      const uint64_t elapsed = elapsedMs();
      const uint32_t quiet = now - changedAt_[i];
      if (turns > 0 && elapsed >= quiet) secondsPerTurn_[i] = (elapsed - quiet) / (1000.0 * turns);
    }
    return true;
  }
  void regulateSpeed(unsigned i, int64_t ticksToBrake) {
    const uint32_t elapsed = sampleAt_ - speedControlAt_[i];
    if (elapsed == 0) return;
    speedControlAt_[i] = sampleAt_;
    const float turnsToBrake = ticksToBrake / countsPerTurn(i);
    const float decelTurns = max(0.0f, turnsToBrake - ApproachTurns);
    const float nominalSpeed = NominalWheelRpm / 60.0f;
    const float pwmLimit = maxDuty_[i] / 1023.0f;
    const float approachLimit = min(pwmLimit, runApproachDuty_[i] / 1023.0f);
    const float dutyLimit = approachLimit + (pwmLimit - approachLimit) * min(1.0f, decelTurns);
    const float decelSpeed = sqrtf(ApproachTurnsPerSecond * ApproachTurnsPerSecond +
                                  2 * DecelTurnsPerSecondSquared * decelTurns);
    const uint64_t runMs = elapsedMs();
    const float rampSpeed = ApproachTurnsPerSecond +
                           AccelTurnsPerSecondSquared * runMs / 1000.0f;
    const float target = min(min(rampSpeed, decelSpeed), nominalSpeed * pwmLimit);
    const float error = target - fabsf(rpm_[i]) / 60.0f;
    const float feedForward = target / nominalSpeed;
    const float base = feedForward + SpeedKp * error;
    const float integralLimit = max(0.0f, dutyLimit - feedForward);
    speedIntegral_[i] = constrain(speedIntegral_[i], 0.0f, integralLimit);
    const float command = base + speedIntegral_[i];
    if ((error > 0 && command < dutyLimit && balanceTrimFor(i) == 0) || (error < 0 && command > 0)) {
      speedIntegral_[i] = constrain(speedIntegral_[i] + SpeedKi * error * min(elapsed, uint32_t(100)) / 1000.0f,
                                    0.0f, integralLimit);
    }
    const uint64_t boostElapsed = runMs - min(runMs, uint64_t(SampleMs));
    const float boostFade = 1.0f - min(boostElapsed, uint64_t(StartBoostMs)) / float(StartBoostMs);
    const float startingDuty = runStartDuty_[i] / 1023.0f * boostFade *
                               constrain(error / ApproachTurnsPerSecond, 0.0f, 1.0f);
    const float duty = constrain(max(base + speedIntegral_[i], startingDuty), 0.0f, dutyLimit);
    driveWheel(i, lroundf(1023 * duty));
  }
  bool serviceWheel(unsigned i, int64_t progress, uint32_t now) {
    const int64_t remaining = goal_[i] - progress;
    if (braking_[i])
      return settleWheel(i, progress, now);
    if (remaining <= 0) {
      braking_[i] = true;
      brakeAt_[i] = now;
      brakeProgress_[i] = progress;
      brakeRpm_[i] = fabsf(rpm_[i]);
      encoderDirection_[i] = count_[i] < start_[i] ? -1 : 1;
      write(i, 0);
      log("BRAKE", "M%u LOW/LOW counts=%lld/%lld", i + 1, (long long)progress, (long long)goal_[i]);
      return false;
    }
    int64_t feedbackProgress;
    if (elapsedMs() >= FeedbackGraceMs &&
        feedback_[i].sample(count_[i], now, feedbackProgress) && feedbackProgress == 0) {
      hardwareFault(i, MotorFault::NoFeedback);
      finish(Phase::Failed, motorFaultMessage(MotorFault::NoFeedback));
      return false;
    }
    const int ceiling = maxDuty_[i];
    if (!smooth_) {
      driveWheel(i, ceiling);
      return false;
    }
    regulateSpeed(i, remaining);
    return false;
  }
  void serviceMove(uint32_t now) {
    if (elapsedMs() >= runTimeoutMs_) {
      finish(Phase::Failed, "Вичерпано час руху");
      return;
    }
    const int64_t signedProgress[2] = {direction_ * (count_[0] - start_[0]), direction_ * (count_[1] - start_[1])};
    int64_t progress[2]{};
    bool settled = true;
    for (unsigned i = 0; i < 2; ++i) {
      if (!selected(i)) continue;
      progress[i] = braking_[i] ? encoderDirection_[i] * (count_[i] - start_[i]) : llabs(signedProgress[i]);
      if (!braking_[i] && signedProgress[i] < -6 && !directionWarning_[i]) {
        directionWarning_[i] = true;
        log("WARNING", "M%u encoder sign reversed; calibration continues using absolute displacement", i + 1);
      }
      settled &= serviceWheel(i, progress[i], now);
      if (!active()) return;
    }
    if ((readyMotors() & selected_) != selected_) {
      finish(Phase::Failed, selectedFault(selected_));
      return;
    }
    if (!settled) return;
    bool exact = true;
    for (unsigned i = 0; i < 2; ++i) {
      if (!selected(i)) continue;
      exact &= progress[i] == goal_[i];
      stoppedProgress_[i] = progress[i];
      if (requestedMetres_ > 0) {
        if (!hasDistanceTarget_[i]) {
          distanceEncoderSign_[i] = encoderDirection_[i] * direction_;
          idealDistanceTicks_[i] = start_[i];
        }
        idealDistanceTicks_[i] += encoderDirection_[i] * (requestedMetres_ * countsPerDistanceMetre(i, countsPerTurn(i)));
        hasDistanceTarget_[i] = true;
      }
      log("ROTATION", "M%u counts=%lld/%lld secondsPerTurn=%.2f", i + 1,
          (long long)progress[i], (long long)goal_[i], secondsPerTurn_[i]);
      log("BRAKE", "M%u travel after brake=%lld ticks", i + 1, (long long)(progress[i] - brakeProgress_[i]));
    }
    finish(Phase::Done, exact ? "Ціль досягнуто за енкодером · звір мітки" : "Зупинка з похибкою · перевір відліки й мітки");
  }
  void serializeUi(JsonObject ui) const {
    ui["revision"] = calUi_.revision;
    ui["session"] = calibrationBoot_;
    for (unsigned i = 0; i < CalibrationUiState::Count; ++i)
      ui[CalibrationUiState::keys[i]] = calUi_.values[i];
  }
  void updateSharedUi() {
    const String field = server_.arg("field"), value = server_.arg("value");
    char *end = nullptr;
    const double v = strtod(value.c_str(), &end);
    JsonDocument d;
    const bool ok = server_.arg("session") == String(calibrationBoot_) && value.length() && end && !*end &&
        calUi_.set(CalibrationUiState::field(field.c_str()), v, active());
    serializeUi(d["ui"].to<JsonObject>());
    if (!ok) d["message"] = "Параметр недоступний або поза межами. Зупиніть тест.";
    sendJson(ok ? 200 : 409, d);
  }
  void startRequested() {
    const String direction = server_.arg("direction");
    const uint32_t now = millis();
    JsonDocument d;
    const auto &v = calUi_.values;
    const int turns = int(v[CalibrationUiState::Turns]);
    const double metres = v[CalibrationUiState::Units] ? v[CalibrationUiState::Metres] : 0;
    const int speed = int(v[CalibrationUiState::Speed]);
    const uint8_t motors = uint8_t(v[CalibrationUiState::Motors]);
    const double ticksPerTurn[2] = {v[CalibrationUiState::TicksM1], v[CalibrationUiState::TicksM2]};
    const int startPercent[2] = {int(v[CalibrationUiState::StartM1]), int(v[CalibrationUiState::StartM2])};
    const int approachPercent[2] = {int(v[CalibrationUiState::ApproachM1]), int(v[CalibrationUiState::ApproachM2])};
    if (server_.arg("session") != String(calibrationBoot_) ||
        server_.arg("revision") != String(calUi_.revision) || !speed ||
        (direction != "right" && direction != "left")) {
      d["message"] = "Налаштування змінилися або ШІМ дорівнює нулю. Перевірте актуальні значення.";
      sendJson(409, d);
      return;
    }
    if (active() || (readyMotors() & motors) != motors) {
      d["message"] = active() ? "Тест уже триває" : selectedFault(motors);
      sendJson(409, d);
      return;
    }
    const int directionSign = direction == "right" ? 1 : -1;
    int64_t goals[2]{};
    for (unsigned i = 0; i < 2; ++i) {
      if (!(motors & (1U << i))) continue;
      const double ticksPerMetre = countsPerDistanceMetre(i, ticksPerTurn[i]);
      if (metres > 0 && hasDistanceTarget_[i] && ticksPerTurn[i] == countsPerTurn(i)) {
        const int encoderSign = distanceEncoderSign_[i];
        const double ideal = encoderSign * idealDistanceTicks_[i] + directionSign * metres * ticksPerMetre;
        goals[i] = directionSign * (roundTicks(ideal) - encoderSign * count_[i]);
      } else {
        goals[i] = roundTicks(metres > 0 ? metres * ticksPerMetre : turns * ticksPerTurn[i]);
      }
      if (goals[i] <= 0) {
        d["message"] = "Попередня похибка перекриває цей хід. Задай більшу відстань або скинь серію кнопкою СТОП.";
        sendJson(400, d);
        return;
      }
    }
    selected_ = motors;
    for (unsigned i = 0; i < 2; ++i) {
      if (!selected(i)) continue;
      if (countsPerTurn(i) != ticksPerTurn[i]) hasDistanceTarget_[i] = false;
      runCountsPerTurn_[i] = ticksPerTurn[i];
      runStartDuty_[i] = (1023 * startPercent[i] + 50) / 100;
      runApproachDuty_[i] = (1023 * approachPercent[i] + 50) / 100;
    }
    smooth_ = v[CalibrationUiState::Smooth] != 0;
    balance_ = motors == 3 && v[CalibrationUiState::Balance] != 0;
    direction_ = directionSign;
    token_ = esp_random() | 1U;
    calibrationHeartbeatAt_ = now;
    startMove(metres > 0 ? 0 : turns, metres, speed, goals, now);
    d["run"] = token_;
    sendJson(200, d);
  }
  void sendStatus() {
    JsonDocument d;
    serializeUi(d["ui"].to<JsonObject>());
    d["readyMotors"] = readyMotors();
    d["active"] = active();
    d["balanceEnabled"] = active() && balance_;
    auto balanceTrim = d["balanceTrim"].to<JsonArray>();
    for (unsigned i = 0; i < 2; ++i) balanceTrim.add(100 * balanceTrimFor(i));
    d["requestedTurns"] = requestedTurns_;
    d["requestedMetres"] = requestedMetres_;
    d["direction"] = direction_;
    d["directionWarning"] = directionWarning_[0] && directionWarning_[1] ? "M1 і M2: знак енкодера протилежний команді. Тест продовжується." :
      directionWarning_[0] ? "M1: знак енкодера протилежний команді. Тест продовжується." :
      directionWarning_[1] ? "M2: знак енкодера протилежний команді. Тест продовжується." : "";
    d["message"] = message_;
    auto faults = d["motorFaults"].to<JsonArray>();
    for (MotorFault reason : motorFaults_) faults.add(motorFaultMessage(reason));
    auto counts = d["count"].to<JsonArray>();
    auto goals = d["goal"].to<JsonArray>();
    auto ticksPerTurn = d["ticksPerTurn"].to<JsonArray>();
    auto brakeCounts = d["brakeCount"].to<JsonArray>();
    auto offsets = d["offset"].to<JsonArray>();
    auto errors = d["error"].to<JsonArray>();
    auto errorsMm = d["errorMm"].to<JsonArray>();
    auto travelCm = d["travelCm"].to<JsonArray>();
    auto brakeTravel = d["brakeTravel"].to<JsonArray>();
    auto brakeRpm = d["brakeRpm"].to<JsonArray>();
    auto rpm = d["rpm"].to<JsonArray>();
    auto pwm = d["pwm"].to<JsonArray>();
    auto kmh = d["kmh"].to<JsonArray>();
    auto peaks = d["peakRpm"].to<JsonArray>();
    auto peakKmh = d["peakKmh"].to<JsonArray>();
    auto seconds = d["secondsPerTurn"].to<JsonArray>();
    for (unsigned i = 0; i < 2; ++i) {
      const double ticksPerTurnValue = countsPerTurn(i);
      const double ticksPerMetre = countsPerDistanceMetre(i, ticksPerTurnValue);
      const double rpmToKmh = ticksPerTurnValue / ticksPerMetre * 0.06;
      counts.add(count_[i]);
      if (encoderReady_[i]) rpm.add(rpm_[i]);
      else rpm.add(nullptr);
      if (encoderReady_[i]) kmh.add(fabsf(rpm_[i]) * rpmToKmh);
      else kmh.add(nullptr);
      if (token_ && selected(i)) {
        const int64_t offset = phase_ == Phase::Done ? stoppedProgress_[i] : llabs(count_[i] - start_[i]);
        pwm.add(abs(applied_[i]) * 100.0f / 1023.0f);
        peaks.add(peakRpm_[i]);
        peakKmh.add(peakRpm_[i] * rpmToKmh);
        goals.add(goal_[i]);
        ticksPerTurn.add(ticksPerTurnValue);
        offsets.add(offset);
        travelCm.add(offset * 100.0 / ticksPerMetre);
      } else {
        peaks.add(nullptr);
        peakKmh.add(nullptr);
        goals.add(nullptr);
        ticksPerTurn.add(nullptr);
        pwm.add(nullptr);
        offsets.add(nullptr);
        travelCm.add(nullptr);
      }
      if (phase_ == Phase::Done && selected(i)) seconds.add(secondsPerTurn_[i]);
      else seconds.add(nullptr);
      if (selected(i) && braking_[i]) {
        brakeRpm.add(brakeRpm_[i]);
        brakeCounts.add(brakeProgress_[i]);
      } else {
        brakeRpm.add(nullptr);
        brakeCounts.add(nullptr);
      }
      if (phase_ == Phase::Done && selected(i)) {
        const int64_t error = stoppedProgress_[i] - goal_[i];
        brakeTravel.add(stoppedProgress_[i] - brakeProgress_[i]);
        errors.add(error);
        errorsMm.add(error * 1000.0 / ticksPerMetre);
      } else {
        brakeTravel.add(nullptr);
        errors.add(nullptr);
        errorsMm.add(nullptr);
      }
    }
    sendJson(200, d);
  }
  void sendJson(int code, const JsonDocument &d) {
    String data;
    serializeJson(d, data);
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(code, "application/json; charset=utf-8", data);
  }

  WebServer server_{80};
  CalibrationUiState calUi_;
  uint32_t calibrationHeartbeatAt_ = 0, calibrationBoot_ = 0;
  IPAddress homeIp_{};
  String deviceName_;
  bool homeWifi_ = false, homeSsidConfigured_ = false, apStarted_ = false, mdnsReady_ = false, otaReady_ = false;
  uint32_t wifiReportAt_ = 0;
  const MotorSettings (&settings_)[2];
  Encoder encoders_[2];
  MotorFeedbackCheck feedback_[2];
  MotorFault motorFaults_[2]{};
  Phase phase_ = Phase::Idle;
  const char *message_ = "Оберіть кількість обертів";
  bool encoderReady_[2]{}, pwmReady_[2]{}, braking_[2]{};
  bool directionWarning_[2]{}, stopRecorded_[2]{};
  bool smooth_ = true, balance_ = false;
  bool hasDistanceTarget_[2]{};
  int8_t distanceEncoderSign_[2]{};
  double idealDistanceTicks_[2]{}, requestedMetres_ = 0;
  int8_t encoderDirection_[2]{};
  uint32_t brakeAt_[2]{};
  uint8_t selected_ = 0;
  int direction_ = 1;
  int requestedTurns_ = 0;
  int64_t runStartedUs_ = 0;
  uint64_t runTimeoutMs_ = 0;
  uint32_t changedAt_[2]{}, token_ = 0;
  int applied_[2]{}, maxDuty_[2]{};
  int runStartDuty_[2]{}, runApproachDuty_[2]{};
  double runCountsPerTurn_[2]{};
  int64_t goal_[2]{}, count_[2]{}, start_[2]{}, stoppedProgress_[2]{}, brakeProgress_[2]{};
  uint32_t sampleAt_ = 0;
  uint32_t speedControlAt_[2]{};
  int64_t sampleCount_[2]{};
  float speedIntegral_[2]{};
  WheelBalance wheelBalance_;
  float rpm_[2]{}, peakRpm_[2]{}, brakeRpm_[2]{}, secondsPerTurn_[2]{};
};
}
