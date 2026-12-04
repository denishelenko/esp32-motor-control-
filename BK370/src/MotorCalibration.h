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
#include "CalibrationSpeed.h"
#include "SpeedController.h"
#include "BatteryMonitor.h"
#include "BenchDrive.h"
#include "CalibrationReport.h"
#include "SyncMetrics.h"
#include <esp_system.h>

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
.driveFault[hidden]{display:none!important}
.driveFault{padding:9px 11px;margin-top:6px;border:1px solid #ce6860;border-radius:9px;color:#ffaaaa;background:#4c2826;font-weight:700;white-space:pre-line}
header{display:flex;align-items:center;justify-content:space-between;gap:8px}header h1{margin:0}#onlineStatus{font-size:.8rem;color:#BAC2B2}section{background:#171D19;border:1px solid #536153;border-radius:12px;padding:12px;margin:12px 0}h2{font-size:1.04rem;margin:0 0 12px}h3{font-size:.95rem;margin:0 0 10px;color:#D99A50}.hint{font-size:.86rem;color:#BAC2B2}.choices{display:grid;gap:6px;margin:6px 0 14px}.three{grid-template-columns:repeat(3,minmax(0,1fr))}.four{grid-template-columns:repeat(4,minmax(0,1fr))}.choices button[aria-pressed=true]{border:2px solid #D99A50;background:#465649}.motorGrid,.powerGrid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}.motor{border:1px solid #536153;border-radius:9px;padding:8px;min-width:0}.metrics{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:9px 5px}.metrics div:first-child{grid-column:1/-1}.metrics div:first-child strong{font-size:1.65rem}.metrics small,.powerGrid small{display:block;font-size:.73rem;overflow-wrap:anywhere}.metrics strong,.powerGrid strong{display:block;font-size:1rem;font-variant-numeric:tabular-nums;overflow-wrap:anywhere}.powerGrid strong{font-size:1.4rem}textarea{width:100%;box-sizing:border-box;resize:vertical;background:#101611;color:#F2EDE3;border:1px solid #536153;border-radius:8px;padding:8px;font:12px monospace;white-space:pre}#copyReport,#resetBenchPower{width:100%;margin-top:8px}input[type=checkbox]{accent-color:#D99A50;width:20px;height:20px;flex-shrink:0}.settings label{font-size:.9rem}.settings select{width:auto;max-width:48%}button{cursor:pointer}p:empty{display:none}@media(max-width:360px){main{margin:4px;padding:7px}.metrics{grid-template-columns:1fr}.choices button{font-size:.86rem}.motor{padding:6px}}

#replaceBattery[hidden],#lowBattery[hidden]{display:none}
#replaceBattery{position:fixed;inset:0;z-index:300;display:grid;place-items:center;background:#262322bf;backdrop-filter:blur(7px);color:#fff;text-align:center;padding:20px;font-size:clamp(1.6rem,6vw,2.4rem)}
#lowBattery{padding:10px 12px;border:1px solid #e3aa65;border-radius:10px;color:#ffe1ae;margin:8px 0}
.standReady{display:flex;align-items:center;gap:8px;min-height:44px;margin:10px 0;font-size:.9rem}
</style>
<main><header><h1>BK370 · Калібрування</h1><span id="onlineStatus">Підключення…</span></header><p id="lowBattery" role="status" hidden>Низький заряд. Калібрування з регулятором швидкості доступне понад 9 В.</p>
<p class="hint">Закріплена каретка, колеса підняті. Метричний хід тут розраховується за обертами коліс, а не за реальною позицією.</p>
<section><h2>1. Налаштування тесту</h2>
<label class="hint">Двигуни</label><select id="motors" hidden><option value="1">M1</option><option value="2">M2</option><option value="3">Обидва</option></select>
<div class="choices three" role="group" aria-label="Двигуни"><button data-motor="1">M1 · праве</button><button data-motor="2">M2 · ліве</button><button data-motor="3">Обидва</button></div>
<label class="hint">Максимальна швидкість, км/год</label><select id="speed" hidden><option value="1">1</option><option value="2">2</option><option value="5">5</option><option value="7.5">7,5</option><option value="10">10</option><option value="15">15</option><option value="20">20</option><option value="25">25</option></select>
<div class="choices four" role="group" aria-label="Швидкість"><button data-speed="1">1</button><button data-speed="2">2</button><button data-speed="5">5</button><button data-speed="7.5">7,5</button><button data-speed="10">10</button><button data-speed="15">15</button><button data-speed="20">20</button><button data-speed="25">25</button></div>
<div class="settings"><label><span>Стенд (колеса в повітрі)</span><input id="bench" type="checkbox"></label>
<div id="benchOptions" hidden><label><span>Балансування M1/M2</span><input id="benchBalance" type="checkbox" checked></label>
<label><span>Зупиняти при розбіжності понад 50 см</span><input id="benchMismatch" type="checkbox" checked></label>
<label><span>Однаковий автоматичний PWM без PI (тільки 5 с)</span><input id="benchOpenLoop" type="checkbox"></label></div>
<label id="unitsField">Одиниця ходу <select id="units"><option value="turns">Оберти</option><option value="metres">Метри</option><option value="timed">5 секунд</option></select></label>
<label id="turnsField">Кількість обертів <input id="turns" type="number" inputmode="decimal" min="0.01" max="1000000" step="0.001" value="1" required></label>
<label id="metresField" hidden>Відстань, м <input id="metres" type="number" min="1" max="100" step="0.01" value="1" required></label>
<button id="applyAmount" type="button">Застосувати значення</button><p id="editStatus" class="hint" role="status"></p><p id="modeHint" class="hint"></p></div>
<label class="standReady"><input id="standReady" type="checkbox" autocomplete="off"> <span>Стенд готовий: каретка закріплена, колеса вільні, аварійний вимикач і контроль струму каналів доступні.</span></label>
<div class="settings"><label>Напрямок швидкого тесту <select id="quickDirection"><option value="right">Вправо</option><option value="left">Вліво</option></select></label></div>
<div class="choices three" style="grid-template-columns:repeat(2,minmax(0,1fr))"><button data-quick-motor="1" disabled>1 оберт M1</button><button data-quick-motor="2" disabled>1 оберт M2</button></div><p class="hint">Один мотор, 1 оберт, до 1 км/год. Тільки на закріпленому стенді. Основні налаштування не змінюються.</p>
<div class="buttons"><button data-direction="left" disabled>← Вліво</button><button data-direction="right" disabled>Вправо →</button></div><button id="stop">СТОП</button>
<p id="status" role="status">Підключення до ESP32…</p><p id="accepted"></p><p id="warning" style="color:#ffd08a"></p><div id="driveFault" class="driveFault" role="alert" hidden></div></section>
<section><h2>2. Телеметрія</h2><p id="balanceStatus" class="hint"></p><div class="motorGrid"><article class="motor"><h3>M1 · праве</h3><div class="metrics"><div><small>Швидкість, км/год</small><strong id="kmh0">—</strong></div><div><small>RPM</small><strong id="rpm0">—</strong></div><div><small>PWM, %</small><strong id="pwm0">—</strong></div><div><small>Поточна ціль, км/год</small><strong id="target0">—</strong></div><div><small>Запит корекції, км/год</small><strong id="trim0">—</strong></div><div><small>Поточні відліки</small><strong id="count0">—</strong></div><div><small>Відліки за тест</small><strong id="offset0">—</strong></div><div><small>Ціль, відліків</small><strong id="goal0">—</strong></div><div><small>Оберти за тест</small><strong id="actualTurns0">—</strong></div><div><small>Метри за тест</small><strong id="actualMetres0">—</strong></div><div><small>Пік, км/год</small><strong id="peakKmh0">—</strong></div><div><small>Пік RPM</small><strong id="peakRpm0">—</strong></div><div><small>Пік PWM, %</small><strong id="peakPwm0">—</strong></div><div><small>Похибка, відл.</small><strong id="error0">—</strong></div><div><small>Початок зупинки, відл.</small><strong id="brakeCount0">—</strong></div><div><small>RPM перед зупинкою</small><strong id="brakeRpm0">—</strong></div><div><small>Після вимкнення, відл.</small><strong id="brakeTravel0">—</strong></div></div></article><article class="motor"><h3>M2 · ліве</h3><div class="metrics"><div><small>Швидкість, км/год</small><strong id="kmh1">—</strong></div><div><small>RPM</small><strong id="rpm1">—</strong></div><div><small>PWM, %</small><strong id="pwm1">—</strong></div><div><small>Поточна ціль, км/год</small><strong id="target1">—</strong></div><div><small>Запит корекції, км/год</small><strong id="trim1">—</strong></div><div><small>Поточні відліки</small><strong id="count1">—</strong></div><div><small>Відліки за тест</small><strong id="offset1">—</strong></div><div><small>Ціль, відліків</small><strong id="goal1">—</strong></div><div><small>Оберти за тест</small><strong id="actualTurns1">—</strong></div><div><small>Метри за тест</small><strong id="actualMetres1">—</strong></div><div><small>Пік, км/год</small><strong id="peakKmh1">—</strong></div><div><small>Пік RPM</small><strong id="peakRpm1">—</strong></div><div><small>Пік PWM, %</small><strong id="peakPwm1">—</strong></div><div><small>Похибка, відл.</small><strong id="error1">—</strong></div><div><small>Початок зупинки, відл.</small><strong id="brakeCount1">—</strong></div><div><small>RPM перед зупинкою</small><strong id="brakeRpm1">—</strong></div><div><small>Після вимкнення, відл.</small><strong id="brakeTravel1">—</strong></div></div></article></div><p class="hint" id="encoderConfig"></p></section>
<section><h2>3. Живлення</h2><div class="powerGrid"><div><small>Напруга, В</small><strong id="volts">—</strong></div><div><small>Струм, А</small><strong id="amps">—</strong></div><div><small>Потужність, Вт</small><strong id="watts">—</strong></div><div><small>Пік струму, А</small><strong id="peakAmps">—</strong></div><div><small>Заряд, оцінка %</small><strong id="chargeEstimate">—</strong></div></div><p id="benchStatus" role="status"></p><button id="resetBenchPower" hidden>Скинути помилку INA226</button></section>
<section><h2>4. Консоль останнього тесту</h2><p class="hint">Звіт і CSV-відліки з ESP32. Новий прийнятий тест замінює попередній.</p><textarea id="report" readonly rows="12" spellcheck="false" aria-label="Звіт тесту">Ще немає завершеного тесту.</textarea><button id="copyReport">Копіювати звіт</button></section>
</main><div id="replaceBattery" role="alert" hidden><strong>Низька напруга: досягнуто порога 9 В. Замініть батарею.</strong></div>
<script>
const el=id=>document.getElementById(id), buttons=[...document.querySelectorAll("[data-direction]")];
let token=0,busy=false,active=false,readyMotors=0,lastStateAt=0,connected=false;
let revision=0,uiSession=0,uiQueue=Promise.resolve(),pendingUi=0,benchReady=false,powerLocked=false,batteryLow=false,batteryCritical=false;
const uiFields=["motors","units","turns","metres","speed","bench","benchBalance","benchMismatch","benchOpenLoop"];
const numericFields=["turns","metres"], drafts=new Set();
const quickButtons=[...document.querySelectorAll("[data-quick-motor]")];
const amountField=()=>el("units").value==="timed"?null:el(el("units").value);
const fieldValue=id=>el(id).type==="checkbox"?Number(el(id).checked):id==="units"?["turns","metres","timed"].indexOf(el(id).value):Number(el(id).value);
let reportRun=0,reportSession=0,reportLoaded=0,reportBusy=false;
const choices=[...document.querySelectorAll("[data-motor]"),...document.querySelectorAll("[data-speed]")];
for(const button of choices)button.onclick=()=>{const id=button.dataset.motor!==undefined?"motors":"speed";el(id).value=button.dataset.motor??button.dataset.speed;updateButtons();shareField(id,Number(el(id).value));};
function applySharedUi(ui){
 if(!ui)return;
 if(Number(ui.session)!==uiSession){uiSession=Number(ui.session);revision=0}
 if(Number(ui.revision)<revision)return;
 revision=Number(ui.revision);
 for(const id of uiFields){
  const field=el(id),value=ui[id];
  if(!Number.isFinite(value)||drafts.has(id)||(numericFields.includes(id)&&document.activeElement===field)||
      (id==="units"&&drafts.size))continue;
  if(field.type==="checkbox")field.checked=!!value;
  else field.value=id==="units"?(["turns","metres","timed"][value]??"turns"):String(value);
 }
 updateUnits();updateSpeed();
}
function shareField(id,value){
 if(!connected||batteryCritical||!Number.isFinite(value))return;
 const session=uiSession;
 pendingUi++;updateButtons();
 uiQueue=uiQueue.then(async()=>{
  const controller=new AbortController(),timeout=setTimeout(()=>controller.abort(),1500);
  try{
   const res=await fetch("/ui?"+new URLSearchParams({field:id,value:String(value),session:String(session)}),{method:"POST",signal:controller.signal});
   const data=await res.json();
   if(res.ok&&data.ui?.[id]===value&&numericFields.includes(id)&&fieldValue(id)===value){drafts.delete(id);el("editStatus").textContent="Значення збережено на ESP32.";}
   if(pendingUi===1)applySharedUi(data.ui);
   if(!res.ok){el("status").textContent=data.message;if(numericFields.includes(id))el("editStatus").textContent="Значення не прийнято. Застосуйте повторно.";}
  }finally{clearTimeout(timeout)}
 }).catch(()=>{el("status").textContent="Не вдалося синхронізувати параметр";if(numericFields.includes(id))el("editStatus").textContent="Значення не збережено. Застосуйте повторно.";}).finally(()=>{pendingUi--;updateButtons()});
}
function setConnected(value){
 connected=value;
 el("onlineStatus").textContent=value?"Онлайн":"Немає зв’язку";
 updateButtons();
}
const format=(value,digits)=>Number.isFinite(value)?value.toFixed(digits):"—";
function updateButtons(){
 const selected=+el("motors").value, bench=el("bench").checked, timed=el("units").value==="timed";
 const locked=busy||active||!connected||batteryCritical;
 el("replaceBattery").hidden=!batteryCritical;
 document.querySelector("main").inert=batteryCritical;
 el("lowBattery").hidden=!batteryLow||batteryCritical;
 for(const id of uiFields)el(id).disabled=locked;
 for(const button of choices){const id=button.dataset.motor!==undefined?"motors":"speed";const value=button.dataset.motor??button.dataset.speed;button.setAttribute("aria-pressed",String(Number(el(id).value)===Number(value)));button.disabled=locked;}
 el("benchOptions").hidden=!bench;
 for(const id of ["benchBalance","benchMismatch","benchOpenLoop"])el(id).disabled=locked||!bench||(id==="benchBalance"&&el("benchOpenLoop").checked)||(id==="benchOpenLoop"&&!timed&&!el("benchOpenLoop").checked);
 el("turnsField").hidden=el("units").value!=="turns";el("metresField").hidden=el("units").value!=="metres";
 el("turns").disabled=locked||el("units").value!=="turns";el("metres").disabled=locked||el("units").value!=="metres";
 const amount=amountField(), invalidAmount=amount&&!amount.validity.valid;
 el("applyAmount").hidden=!amount;
 el("applyAmount").disabled=locked||pendingUi>0||!amount||invalidAmount;
 // Do not change units while a numeric draft is unconfirmed.
 el("units").disabled=locked||drafts.size>0;
 el("modeHint").textContent=timed?"Короткий тест до 5 с. Потрібен стенд.":"Хід за енкодером, до 120 с. При втраті зв’язку — STOP. "+(bench?"Швидкість до 25 км/год. ":"Без стенда — до 5 км/год. ")+"Потрібна INA226. Без PI — тільки 5 с.";
 el("quickDirection").disabled=locked;
 quickButtons.forEach(button=>button.disabled=locked||!bench||!el("standReady").checked||pendingUi>0||drafts.size>0||!revision||!benchReady||powerLocked||(readyMotors&Number(button.dataset.quickMotor))!==Number(button.dataset.quickMotor));
 buttons.forEach(button=>button.disabled=locked||!el("standReady").checked||pendingUi>0||drafts.size>0||invalidAmount||!revision||!benchReady||powerLocked||(batteryLow&&el("benchOpenLoop").checked)||(readyMotors&selected)!==selected||(!bench&&(+el("speed").value>5||timed))||(bench&&el("benchOpenLoop").checked&&!timed));
}
function updateUnits(){updateButtons()}
async function loadReport(state){
 if(reportSession!==uiSession){reportSession=uiSession;reportRun=reportLoaded=0;el("report").value="Ще немає завершеного тесту.";}
 if(!state.runId)return;
 if(reportRun!==state.runId){reportRun=state.runId;reportLoaded=0;el("report").value="Тест триває. Звіт буде після зупинки.";}
 if(state.active||!state.reportReady||reportLoaded===reportRun||reportBusy)return;
 const id=reportRun,session=reportSession;reportBusy=true;
 const controller=new AbortController(),timeout=setTimeout(()=>controller.abort(),10000);
 try{const response=await fetch("/report?run="+id,{cache:"no-store",signal:controller.signal});if(response.ok){const t=await response.text();if(reportRun===id&&reportSession===session){el("report").value=t;reportLoaded=id;}}}catch{}finally{clearTimeout(timeout);reportBusy=false;}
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
  benchReady=!!state.benchReady;powerLocked=!!state.powerLocked;
  batteryLow=!!state.batteryLow;batteryCritical=!!state.batteryCritical;
  el("resetBenchPower").hidden=!powerLocked||batteryCritical;
  const powerLabels={none:"вимірювання доступне",overcurrent:"аварія струму",low_voltage:"низька напруга батареї",bus_invalid:"немає достовірної напруги",current_invalid:"немає достовірного струму",stale:"застарілі дані",locked:"захист заблоковано"};
  el("benchStatus").textContent="INA226 · поріг 8 A · "+(powerLabels[state.powerReason]??(state.powerValid?"вимірювання доступне":"немає достовірних даних"));
  if(Number.isFinite(state.voltageCutoff))el("benchStatus").textContent+=" · відсічення "+state.voltageCutoff.toFixed(2)+" В · відновлення "+state.voltageRecovery.toFixed(2)+" В";
  if(state.voltageTrip>0)el("benchStatus").textContent+=" · напруга при аварії "+state.voltageTrip.toFixed(3)+" В";
  el("chargeEstimate").textContent=format(state.powerValid?state.chargeEstimate:NaN,0);
  el("volts").textContent=format(state.powerValid?state.volts:NaN,2);el("amps").textContent=format(state.powerValid?state.amps:NaN,2);el("watts").textContent=format(state.powerValid?state.volts*state.amps:NaN,2);el("peakAmps").textContent=format(state.peakAmps,2);
  const faults=(state.motorFaults||[]).flatMap((reason,i)=>reason?["M"+(i+1)+" · "+reason]:[]);
  if(state.failed&&state.message&&!faults.includes(state.message))faults.push(state.message);
  const message=faults.join("\n");
  if(el("driveFault").textContent!==message)el("driveFault").textContent=message;
  el("driveFault").hidden=!faults.length;
  const target=state.requestedMetres?state.requestedMetres+" м":state.requestedTurns?state.requestedTurns+" обертів":"";
  el("accepted").textContent=state.runId?(state.timedRun?"Тест 5 с":target)+" · "+state.requestedKmh+" км/год · "+format(state.elapsedSeconds,1)+" с · "+(state.direction>0?"вправо":"вліво"):"";
  el("warning").textContent=state.directionWarning||"";
  el("balanceStatus").textContent="Різниця позицій: "+format(state.benchDifferenceCm,2)+" см";
  if(state.balanceEnabled){
   const trim=state.balanceTrim||[0,0], difference=Math.abs(Math.abs(state.kmh?.[0]??0)-Math.abs(state.kmh?.[1]??0));
   el("balanceStatus").textContent+=" · Баланс швидкості · різниця "+difference.toFixed(2)+" км/год · запит корекції M1 "+trim[0].toFixed(2)+" км/год, M2 "+trim[1].toFixed(2)+" км/год";
  }
  if(token===requestedToken){
   active=state.active;
   readyMotors=state.readyMotors;
   if(!state.active)token=0;
   if(!busy)el("status").textContent=state.message;
  }
  if(!pendingUi)applySharedUi(state.ui);
  el("encoderConfig").textContent="Відліків/оберт (з прошивки): M1 "+format(state.configTicks?.[0],1)+" · M2 "+format(state.configTicks?.[1],1);
  loadReport(state);
  for(const key of ["count","goal","offset","error","brakeTravel","brakeCount"])
   for(let i=0;i<2;i++)el(key+i).textContent=state[key]?.[i]??"—";
  for(let i=0;i<2;i++){
   const ticks=state.ticksPerTurn?.[i], offset=state.offset?.[i], travel=state.travelCm?.[i];
   el("actualTurns"+i).textContent=format(ticks>0&&Number.isFinite(offset)?offset/ticks:NaN,3);
   el("actualMetres"+i).textContent=format(Number.isFinite(travel)?travel/100:NaN,3);
   el("kmh"+i).textContent=format(state.kmh?.[i],2);
   el("peakKmh"+i).textContent=format(state.peakKmh?.[i],2);
   el("peakPwm"+i).textContent=format(state.peakPwm?.[i],1);
   el("peakRpm"+i).textContent=format(state.peakRpm?.[i],1);
   el("rpm"+i).textContent=format(Math.abs(state.rpm?.[i]??NaN),1);
   el("pwm"+i).textContent=format(state.pwm?.[i],1);
   el("target"+i).textContent=format(state.liveTarget?.[i],2);el("trim"+i).textContent=format(state.balanceTrim?.[i],1);
   el("brakeRpm"+i).textContent=format(state.brakeRpm?.[i],1);

  }
 }catch{}
 finally{clearTimeout(timeout)}
 updateButtons();
 setTimeout(poll,250);
}
buttons.forEach(button=>button.onclick=async()=>{
 if(pendingUi||drafts.size||active||!revision||batteryCritical)return;
 const fields=["speed","motors"];
 if(el("units").value!=="timed")fields.push(el("units").value);
 const invalid=fields.map(el).find(field=>!field.validity.valid);
 if(invalid){invalid.reportValidity();return}
 if(!el("standReady").checked)return;
 const expected=Object.fromEntries(uiFields.map(id=>[id,fieldValue(id)]));
 // The server rejects stale or different settings instead of starting another test.
 const params=new URLSearchParams({direction:button.dataset.direction,revision:String(revision),session:String(uiSession),stand:"1",...expected});
 busy=true;updateButtons();
 try{
  const response=await fetch("/start?"+params,{method:"POST"});
  const result=await response.json();
  if(response.ok){token=result.run;active=true;reportRun=result.run;reportLoaded=0;el("report").value="Тест триває. Звіт буде після зупинки.";}
  else el("status").textContent=result.message;
 }catch{readyMotors=0;el("status").textContent="Не вдалося надіслати команду";}
 finally{busy=false;updateButtons()}
});
quickButtons.forEach(button=>button.onclick=async()=>{
 if(button.disabled||busy||active||!el("standReady").checked)return;
 const params=new URLSearchParams({quickMotor:button.dataset.quickMotor,direction:el("quickDirection").value,session:String(uiSession),revision:String(revision),stand:"1"});
 busy=true;updateButtons();
 try{
  const response=await fetch("/start?"+params,{method:"POST"});
  const result=await response.json();
  if(response.ok){token=result.run;active=true;reportRun=result.run;reportLoaded=0;el("report").value="Тест одного оберту. Звіт буде після зупинки.";}
  else el("status").textContent=result.message;
 }catch{readyMotors=0;el("status").textContent="Не вдалося надіслати команду";}
 finally{busy=false;updateButtons();}
});
for(const id of uiFields){
 const field=el(id);
 const commit=()=>{
  if(!field.validity.valid){el("editStatus").textContent="Введіть значення у дозволених межах.";updateButtons();return;}
  if(id==="units")updateUnits();
  if(numericFields.includes(id))drafts.add(id);
  updateButtons();shareField(id,fieldValue(id));
 };
 field.onchange=commit;
 if(numericFields.includes(id)){
  field.oninput=()=>{drafts.add(id);el("editStatus").textContent="Редагування — телеметрія не змінює введене число.";updateButtons();};
  field.onkeydown=e=>{if(e.key==="Enter"){e.preventDefault();commit();}};
 }
}
el("applyAmount").onclick=()=>{const field=amountField();if(field&&field.validity.valid){drafts.add(field.id);shareField(field.id,Number(field.value));}else if(field)field.reportValidity();};
el("standReady").onchange=updateButtons;
function updateSpeed(){updateButtons()}
el("resetBenchPower").onclick=()=>fetch("/resetPower",{method:"POST"}).catch(()=>{el("status").textContent="Немає зв’язку"});
el("stop").onclick=()=>fetch("/stop",{method:"POST"}).catch(()=>{el("status").textContent="Немає зв’язку з ESP32"});
el("copyReport").onclick=async()=>{const field=el("report");field.select();try{await navigator.clipboard.writeText(field.value)}catch{document.execCommand("copy")}};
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
    pinMode(RedPin, OUTPUT);
    digitalWrite(RedPin, LOW);
    pinMode(ServoPin, OUTPUT);
    digitalWrite(ServoPin, LOW);
    battery_.begin();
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
    calUi_.values[CalibrationUiState::TicksM1] = defaultCountsPerTurn(0);
    calUi_.values[CalibrationUiState::TicksM2] = defaultCountsPerTurn(1);
    server_.on("/", HTTP_GET, [this] {
      String html(MotorCalibrationHtml);
      server_.sendHeader("Cache-Control", "no-store");
      server_.send(200, "text/html; charset=utf-8", html);
    });
    server_.on("/report", HTTP_GET, [this] {
      if (active() || !token_ || server_.arg("run") != String(token_)) { server_.send(409); return; }
      sendReport();
    });
    server_.on("/start", HTTP_POST, [this] { startRequested(); });
    server_.on("/status", HTTP_GET, [this] {
      if (active() && server_.arg("run") == String(token_)) calibrationHeartbeatAt_ = millis();
      sendStatus();
    });
    server_.on("/ui", HTTP_POST, [this] { updateSharedUi(); });
    server_.on("/resetPower", HTTP_POST, [this] {
      const bool ok=!active() && battery_.reset(millis());
      server_.send(ok ? 204 : 409);
    });
    server_.on("/stop", HTTP_POST, [this] {
      if (active()) finish(Phase::Failed, "Тест зупинено");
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
    battery_.tick(now);
    digitalWrite(RedPin, battery_.batteryCritical());
    sampleTelemetry(now);
    if (active()) {
      if (battery_.currentValid) peakAmps_=max(peakAmps_,fabsf(battery_.amps));
      if (battery_.peaks.flags & InaInterval) peakAmps_=max(peakAmps_,fabsf(battery_.peaks.interval));
      if (battery_.overCurrent) peakAmps_=max(peakAmps_,fabsf(battery_.tripAmps));
      if (now - calibrationHeartbeatAt_ >= BenchHeartbeatMs) finish(Phase::Failed, "Втрачено зв’язок з оператором. Тест зупинено.");
      else if ((readyMotors() & selected_) != selected_) finish(Phase::Failed, selectedFault(selected_));
      else if (battery_.locked || battery_.overCurrent || !battery_.allowed(now))
        finish(Phase::Failed, powerFaultMessage(battery_.failure(now)));
      else if (openLoop_ && battery_.batteryLow())
        finish(Phase::Failed, "Низький заряд: тест без регулятора швидкості зупинено");
      else if (timedRun_) serviceBench(now);
      else serviceMove(now);
      if (active()) captureReport(now, false);
      battery_.motorPwm(now, applied_[0] || applied_[1]);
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
    } else log("OTA", "disabled: set MC_OTA_PASSWORD in secrets.local.h; flash via USB first");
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
    if (active() && balance_ && !braking_[0] && !braking_[1]) {
      wheelBalance_.updateLinear(direction_*rpm_[0] * countsPerTurn(0) / countsPerDistanceMetre(0, countsPerTurn(0)) / 60.f,
                                 direction_*rpm_[1] * countsPerTurn(1) / countsPerDistanceMetre(1, countsPerTurn(1)) / 60.f,
                                 elapsed / 1000.f, .5f, benchTravel(0)-benchTravel(1));
      wheelBalance_.updateSaturation(direction_*rpm_[0]*countsPerTurn(0)/countsPerDistanceMetre(0,countsPerTurn(0))/60.f,
          direction_*rpm_[1]*countsPerTurn(1)/countsPerDistanceMetre(1,countsPerTurn(1))/60.f,
          abs(applied_[0])/1023.f,abs(applied_[1])/1023.f,maxDuty_[0]/1023.f,maxDuty_[1]/1023.f,elapsed/1000.f);
    } else wheelBalance_.reset();
    if(active() && selected_==3)
      sync_.sample(uint32_t(elapsedMs()),direction_*rpm_[0]*countsPerTurn(0)/countsPerDistanceMetre(0,countsPerTurn(0))/60.f,
                   direction_*rpm_[1]*countsPerTurn(1)/countsPerDistanceMetre(1,countsPerTurn(1))/60.f,
                   benchTravel(0)-benchTravel(1),balanceTrimFor(0),balanceTrimFor(1));
    sampleAt_ = now;
  }
  float balanceTrimFor(unsigned i) const {
    return balance_ && !braking_[0] && !braking_[1] ? wheelBalance_.trim(i) : 0.0f;
  }
  float controlTrimFor(unsigned i) const {
    return balance_ && !braking_[0] && !braking_[1] ? wheelBalance_.controlTrim(i) : 0.0f;
  }
  float reachableTarget(unsigned i,float target) const {
    return balance_ && !braking_[0] && !braking_[1] ? wheelBalance_.reachableTarget(i,target) : target;
  }
  void setPinsLow(unsigned i) {
    for (uint8_t pin : {settings_[i].pwmA, settings_[i].pwmB}) {
      pinMode(pin, OUTPUT);
      digitalWrite(pin, LOW);
    }
  }
  void write(unsigned i, int pwm) {
    if (pwm && !battery_.allowed(millis())) pwm = 0;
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
    if (active()) peakPwm_[i] = max(peakPwm_[i], abs(applied_[i]) * 100.f / 1023.f);
    feedback_[i].update(applied_[i], count_[i], millis());
  }
  void brake() { write(0, 0); write(1, 0); }
  static const char *powerFaultMessage(InaFailure reason) {
    switch(reason) {
      case InaFailure::OverCurrent: return "INA226: досягнуто 8 А; тест зупинено, скиньте помилку";
      case InaFailure::LowVoltage: return "INA226: досягнуто порога 9 В; тест зупинено";
      case InaFailure::BusInvalid: return "INA226: немає достовірного вимірювання напруги";
      case InaFailure::CurrentInvalid: return "INA226: немає достовірного вимірювання струму";
      case InaFailure::Stale: return "INA226: застаріле вимірювання";
      case InaFailure::Locked: return "INA226: захист заблоковано";
      default: return "INA226: вимірювання недоступне";
    }
  }
  void finish(Phase result, const char *message) {
    reportPowerFailure_=battery_.failure(millis());
    reportPowerMv_=battery_.millivolts; reportVoltageTripMv_=battery_.voltageTripMv();
    reportLowSamples_=battery_.lowSamples(); reportBusValid_=battery_.valid;
    reportCurrentValid_=battery_.currentValid; reportPowerAge_=battery_.sampleAge(millis());
    captureReport(millis(), true); // Preserve outputs before STOP.
    reportElapsedMs_=elapsedMs(); reportTripA_=battery_.tripAmps;
    brake();
    digitalWrite(ServoPin, LOW);
    for (unsigned i=0;i<2;++i) if(selected(i)) stoppedProgress_[i]=direction_*(count_[i]-start_[i]);
    phase_ = result;
    message_ = message;
    log("ROTATION", "ended phase=%u", unsigned(result));
    log("ROTATION", "reason=%s", message);
    for (unsigned i = 0; i < 2; ++i) {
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
  void startMove(double turns, double metres, float speed, const int64_t (&goals)[2], uint32_t now) {
    requestedTurns_ = turns;
    requestedMetres_ = metres;
    phase_ = Phase::Running;
    runStartedUs_ = esp_timer_get_time();
    const uint64_t estimatedTurns = metres > 0 ? uint64_t(ceil(metres * 1000 / WheelCircumferenceMm)) : uint64_t(ceil(turns));
    runTimeoutMs_ = min(uint64_t(CalibrationMaxRunMs), max(uint64_t(MinRunTimeoutMs), estimatedTurns * TimeoutPerTurnMs));
    requestedKmh_ = speed;
    if (timedRun_) runTimeoutMs_ = BenchDurationMs;
    faultFeedbackMotor_=0; faultFeedbackProgress_=0;
    sync_.reset();
    report_.reset(); reportElapsedMs_=0; reportAt_=now; peakAmps_ = 0; reportPowerFailure_=InaFailure::None;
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
      peakRpm_[i] = secondsPerTurn_[i] = peakPwm_[i] = brakeRpm_[i] = 0;
      lastTarget_[i]=0;
      rpm_[i] = speedIntegral_[i] = 0;
      speedControlAt_[i] = now;
      goal_[i] = goals[i];
      maxDuty_[i] = lround(1023 * min(double(DriverPwmCeilingPercent) / 100.0, double(constrain(settings_[i].dutyMultiplier, 0.0f, 1.0f))));
    }
    message_ = direction_ > 0 ? "Рух вправо" : "Рух вліво";
    captureReport(now,true);
    log("ROTATION", "start motors=%u dir=%d target=%.1f km/h goal=%lld/%lld",
        selected_, direction_, double(requestedKmh_), (long long)goal_[0], (long long)goal_[1]);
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
  float referenceSpeedMps(unsigned i) const {
    const double ticks=countsPerTurn(i);
    const double countsPerSec=settings_[i].maxCountsPerSecond>0 ? settings_[i].maxCountsPerSecond : NominalWheelRpm*ticks/60.0;
    return countsPerSec/countsPerDistanceMetre(i,ticks);
  }
  void regulateSpeed(unsigned i, int64_t ticksToBrake) {
    const uint32_t elapsed = sampleAt_ - speedControlAt_[i];
    if (elapsed == 0) return;
    speedControlAt_[i] = sampleAt_;
    const float metresPerTurn = countsPerTurn(i) / countsPerDistanceMetre(i, countsPerTurn(i));
    const float remainingM = ticksToBrake / countsPerDistanceMetre(i, countsPerTurn(i));
    const float target = reachableTarget(i,calibrationTargetMps(requestedKmh_, elapsedMs() / 1000.f, remainingM, benchRun_));
    lastTarget_[i]=balancedTargetMps(target,controlTrimFor(i))*3.6f;
    const float measured = fabsf(rpm_[i]) * metresPerTurn / 60.f;
    const float nominal = referenceSpeedMps(i);
    const float ceiling = maxDuty_[i] / 1023.f;
    const float dt = min(elapsed, uint32_t(100)) / 1000.f;
    const float duty = wheelDuty(target, measured, metresPerTurn, target / max(.001f, nominal), ceiling,
                                 controlTrimFor(i), dt, abs(applied_[i]) / 1023.f, dt,
                                 speedIntegral_[i]);
    // wheelDuty applies the bounded speed correction.
    write(i, direction_ * lroundf(1023 * duty));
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
        feedback_[i].sample(count_[i], now, feedbackProgress) && feedbackProgress <= 0) {
      faultFeedbackMotor_=i+1; faultFeedbackProgress_=feedbackProgress;
      hardwareFault(i, feedbackProgress<0 ? MotorFault::Reversed : MotorFault::NoFeedback);
      finish(Phase::Failed, motorFaultMessage(motorFaults_[i]));
      return false;
    }
    regulateSpeed(i, remaining);
    if (!pwmReady_[i]) finish(Phase::Failed,motorFaultMessage(MotorFault::PwmOutput));
    return false;
  }
  float benchKmh(unsigned i) const {
    return selected(i) ? fabsf(rpm_[i]) * countsPerTurn(i) / countsPerDistanceMetre(i, countsPerTurn(i)) * .06f : 0.f;
  }
  float benchTravel(unsigned i) const {
    return float(count_[i]-start_[i])*direction_/countsPerDistanceMetre(i, countsPerTurn(i));
  }
  void serviceBench(uint32_t now) {
    if (elapsedMs() >= BenchDurationMs) { finish(Phase::Done,"Стендовий тест завершено (5 с)"); return; }
    if (benchSpeedStop(openLoop_,requestedKmh_,benchKmh(0),benchKmh(1))) {
      finish(Phase::Done,"Досягнуто контрольного порога швидкості; тест зупинено"); return;
    }
    if (benchMismatch(mismatchStop_,selected_==3,benchTravel(0),benchTravel(1))) {
      finish(Phase::Failed,"Стенд: розбіжність від старту понад 50 см"); return;
    }
    for (unsigned i=0;i<2;++i) {
      if (!selected(i)) continue;
      if (direction_*(count_[i]-start_[i]) < -6) {
        hardwareFault(i,MotorFault::Reversed); finish(Phase::Failed,motorFaultMessage(MotorFault::Reversed)); return;
      }
      int64_t progress;
      if (feedback_[i].sample(count_[i],now,progress) && progress<=0) {
        faultFeedbackMotor_=i+1; faultFeedbackProgress_=progress;
        hardwareFault(i,progress<0?MotorFault::Reversed:MotorFault::NoFeedback);
        finish(Phase::Failed,motorFaultMessage(motorFaults_[i])); return;
      }
      const uint32_t elapsed=sampleAt_-speedControlAt_[i];
      if (!elapsed) continue;
      speedControlAt_[i]=sampleAt_;
      const float dt=min(elapsed,uint32_t(100))/1000.f;
      const float ceiling=maxDuty_[i]/1023.f;
      const float metresPerTurn=countsPerTurn(i)/countsPerDistanceMetre(i,countsPerTurn(i));
      const float target=reachableTarget(i,benchTargetMps(requestedKmh_,elapsedMs()/1000.f));
      lastTarget_[i]=(openLoop_?target:balancedTargetMps(target,controlTrimFor(i)))*3.6f;
      const float nominal=referenceSpeedMps(i);
      const float duty=openLoop_ ? min(ceiling, min(benchOpenDuty(elapsedMs()/1000.f),abs(applied_[i])/1023.f+DriverDutyRisePerSecond*dt)) :
          wheelDuty(target,benchKmh(i)/3.6f,metresPerTurn,target/max(.001f,nominal),ceiling,
            controlTrimFor(i),dt,abs(applied_[i])/1023.f,dt,speedIntegral_[i]);
      write(i,direction_*lroundf(1023*duty));
      if (!pwmReady_[i]) { finish(Phase::Failed,motorFaultMessage(MotorFault::PwmOutput)); return; }
    }
  }
  void serviceMove(uint32_t now) {
    if (benchSpeedStop(false,requestedKmh_,benchKmh(0),benchKmh(1))) { finish(Phase::Failed,"Перевищення швидкості стенда"); return; }
    if (benchMismatch(mismatchStop_,selected_==3,benchTravel(0),benchTravel(1))) { finish(Phase::Failed,"Розбіжність коліс понад 50 см"); return; }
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
      // A sub-turn target can be shorter than the usual reverse-motion tolerance.
      const bool reversed = signedProgress[i] < -6 || signedProgress[i] <= -goal_[i];
      if (!braking_[i] && reversed && !directionWarning_[i]) {
        directionWarning_[i] = true;
        hardwareFault(i, MotorFault::Reversed); finish(Phase::Failed,motorFaultMessage(MotorFault::Reversed)); return;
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
    const int key=CalibrationUiState::field(field.c_str());
    const bool ok = server_.arg("session") == String(calibrationBoot_) && value.length() && end && !*end &&
        key!=CalibrationUiState::TicksM1 && key!=CalibrationUiState::TicksM2 && calUi_.set(key, v, active());
    serializeUi(d["ui"].to<JsonObject>());
    if (!ok) d["message"] = "Параметр недоступний або поза межами. Зупиніть тест.";
    sendJson(ok ? 200 : 409, d);
  }
  void startRequested() {
    const String direction = server_.arg("direction");
    const uint32_t now = millis();
    JsonDocument d;
    const auto &v = calUi_.values;
    const String quickMotor=server_.arg("quickMotor");
    const bool quick=quickMotor=="1" || quickMotor=="2";
    if(server_.hasArg("quickMotor") && !quick){d["message"]="Недопустимий мотор";sendJson(400,d);return;}
    const double turns = quick ? 1.0 : v[CalibrationUiState::Turns];
    const bool timed = !quick && v[CalibrationUiState::Units]==2;
    const double metres = !quick && v[CalibrationUiState::Units]==1 ? v[CalibrationUiState::Metres] : 0;
    const float speed = quick ? 1.f : float(v[CalibrationUiState::Speed]);
    const bool bench = v[CalibrationUiState::Bench] != 0;
    const uint8_t motors = quick ? (quickMotor=="1" ? 1 : 2) : uint8_t(v[CalibrationUiState::Motors]);
    const double ticksPerTurn[2] = {defaultCountsPerTurn(0), defaultCountsPerTurn(1)};
    bool matches=true;
    if (!quick) for (const auto key : {CalibrationUiState::Motors, CalibrationUiState::Units,
        CalibrationUiState::Speed, CalibrationUiState::Bench, CalibrationUiState::BenchBalance,
        CalibrationUiState::BenchMismatch, CalibrationUiState::BenchOpenLoop,
        timed ? CalibrationUiState::Units : (v[CalibrationUiState::Units]==1 ? CalibrationUiState::Metres : CalibrationUiState::Turns)}) {
      const String raw=server_.arg(CalibrationUiState::keys[key]);
      char *end=nullptr; const double entered=strtod(raw.c_str(),&end);
      if (!raw.length() || !end || *end || !CalibrationUiState::valid(key,entered) || fabs(entered-v[key])>0.000001) matches=false;
    }
    if (!matches || server_.arg("session") != String(calibrationBoot_) ||
        server_.arg("revision") != String(calUi_.revision) || !CalibrationUiState::valid(CalibrationUiState::Speed, speed) ||
        (quick && !bench) || (!bench && (speed>5.f || timed)) || (!quick && bench && v[CalibrationUiState::BenchOpenLoop] && !timed) || (direction != "right" && direction != "left")) {
      d["message"] = "Налаштування не збігаються з ESP32 або недопустимі. Застосуйте значення або оновіть сторінку.";
      sendJson(409, d);
      return;
    }
    if (active() || (readyMotors() & motors) != motors) {
      d["message"] = active() ? "Тест уже триває" : selectedFault(motors);
      sendJson(409, d);
      return;
    }
    if (!battery_.ready(now) || server_.arg("stand") != "1" ||
         now-changedAt_[0]<350U || now-changedAt_[1]<350U) {
      d["message"]="Стенд: підтвердьте підняті нерухомі колеса, справну INA226 та скиньте аварію.";
      sendJson(409,d); return;
    }
    if (!quick && battery_.batteryLow() && v[CalibrationUiState::BenchOpenLoop]) {
      d["message"] = "Низький заряд: для тесту потрібен регулятор швидкості (до 5 км/год).";
      sendJson(409, d);
      return;
    }
    const int directionSign = direction == "right" ? 1 : -1;
    int64_t goals[2]{};
    for (unsigned i = 0; i < 2; ++i) {
      if (!(motors & (1U << i)) || timed) continue;
      const double ticksPerMetre = countsPerDistanceMetre(i, ticksPerTurn[i]);
      goals[i] = roundTicks(metres > 0 ? metres * ticksPerMetre : turns * ticksPerTurn[i]);
      if (goals[i] <= 0) {
        d["message"] = "Цільова кількість відліків недопустима.";
        sendJson(400, d);
        return;
      }
    }
    selected_ = motors;
    for (unsigned i = 0; i < 2; ++i) {
      if (!selected(i)) continue;
      runCountsPerTurn_[i] = ticksPerTurn[i];
    }
    benchRun_=bench; timedRun_=timed; quickRun_=quick;
    openLoop_=!quick && bench && timed && v[CalibrationUiState::BenchOpenLoop]!=0;
    mismatchStop_=!quick && (!bench || v[CalibrationUiState::BenchMismatch]!=0);
    balance_ = motors == 3 && (!bench || (v[CalibrationUiState::BenchBalance]!=0 && !openLoop_));
    direction_ = directionSign;
    token_ = esp_random() | 1U;
    calibrationHeartbeatAt_ = now;
    startMove(timed || metres > 0 ? 0 : turns, timed ? 0 : metres, speed, goals, now);
    d["run"] = token_;
    sendJson(200, d);
  }
  void sendStatus() {
    JsonDocument d;
    serializeUi(d["ui"].to<JsonObject>());
    d["readyMotors"] = readyMotors();
    d["runId"]=token_; d["timedRun"]=timedRun_; d["reportReady"]=token_ && !active();
    d["elapsedSeconds"]=token_ ? (active()?elapsedMs():reportElapsedMs_)/1000.f : 0.f;
    auto cfg=d["configTicks"].to<JsonArray>();cfg.add(defaultCountsPerTurn(0));cfg.add(defaultCountsPerTurn(1));
    d["active"] = active();
    d["benchReady"]=battery_.ready(millis());
    d["powerLocked"]=battery_.locked || battery_.overCurrent;
    d["batteryLow"]=battery_.batteryLow();
    d["batteryCritical"]=battery_.batteryCritical();
    d["powerValid"]=battery_.valid && battery_.currentValid;
    d["powerReason"]=inaFailureName(battery_.failure(millis()));
    d["voltageCutoff"]=battery_.cutoffMv()/1000.f;d["voltageRecovery"]=battery_.recoveryMv()/1000.f;
    d["voltageTrip"]=battery_.voltageTripMv()/1000.f;
    d["chargeEstimate"]=batteryChargePercent(battery_.millivolts);
    d["amps"]=battery_.amps; d["volts"]=battery_.millivolts/1000.f;
    d["peakAmps"]=peakAmps_; d["benchRun"]=benchRun_; d["openLoop"]=openLoop_;
    d["requestedKmh"]=requestedKmh_;
    if (token_ && selected_==3) d["benchDifferenceCm"]=active()?fabsf(benchTravel(0)-benchTravel(1))*100.f:fabsf(float(stoppedProgress_[0])/countsPerDistanceMetre(0,countsPerTurn(0))-float(stoppedProgress_[1])/countsPerDistanceMetre(1,countsPerTurn(1)))*100.f;
    d["balanceEnabled"] = active() && balance_;
    auto balanceTrim = d["balanceTrim"].to<JsonArray>();
    for (unsigned i = 0; i < 2; ++i) balanceTrim.add(3.6f * balanceTrimFor(i));
    d["requestedTurns"] = requestedTurns_;
    d["requestedMetres"] = requestedMetres_;
    d["direction"] = direction_;
    d["directionWarning"] = directionWarning_[0] && directionWarning_[1] ? "M1 і M2: знак енкодера протилежний команді. Тест зупинено." :
      directionWarning_[0] ? "M1: знак енкодера протилежний команді. Тест зупинено." :
      directionWarning_[1] ? "M2: знак енкодера протилежний команді. Тест зупинено." : "";
    d["message"] = message_;
    d["failed"]=phase_==Phase::Failed;
    auto liveTarget=d["liveTarget"].to<JsonArray>(); auto integrals=d["integral"].to<JsonArray>();
    for(unsigned i=0;i<2;++i){liveTarget.add(active() && selected(i)?lastTarget_[i]:0.f);integrals.add(active() && selected(i)?speedIntegral_[i]:0.f);}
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
    auto peakPwm=d["peakPwm"].to<JsonArray>();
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
        const int64_t offset = !active() ? stoppedProgress_[i] : direction_*(count_[i] - start_[i]);
        pwm.add(abs(applied_[i]) * 100.0f / 1023.0f);
        peaks.add(peakRpm_[i]);
        peakPwm.add(peakPwm_[i]);
        peakKmh.add(peakRpm_[i] * rpmToKmh);
        goals.add(goal_[i]);
        ticksPerTurn.add(ticksPerTurnValue);
        offsets.add(offset);
        travelCm.add(offset * 100.0 / ticksPerMetre);
      } else {
        peaks.add(nullptr);
        peakPwm.add(nullptr);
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
      if (!timedRun_ && !active() && token_ && selected(i)) {
        const int64_t error = stoppedProgress_[i] - goal_[i];
        if(braking_[i]) brakeTravel.add(stoppedProgress_[i] - brakeProgress_[i]); else brakeTravel.add(nullptr);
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
  void captureReport(uint32_t now, bool final) {
    const uint32_t interval=elapsedMs()<5000 ? 100 : CalibrationReportIntervalMs;
    if (!active() || (!final && now-reportAt_<interval)) return;
    reportAt_=now;
    CalibrationSample v{};
    v.ms=uint32_t(elapsedMs()); v.valid=battery_.valid && battery_.currentValid;
    v.amps=battery_.amps; v.volts=battery_.millivolts/1000.f;
    v.minBatchV=battery_.minBatchMv()/1000.f;v.powerAgeMs=battery_.sampleAge(now);
    v.powerFlags=battery_.peaks.flags;v.saturationRef=balance_?wheelBalance_.saturationReference():-1;
    for (unsigned i=0;i<2;++i) {
      v.ticks[i]=direction_*(count_[i]-start_[i]); v.rpm[i]=rpm_[i];
      v.kmh[i]=fabsf(rpm_[i])*countsPerTurn(i)/countsPerDistanceMetre(i,countsPerTurn(i))*.06f;
      v.pwm[i]=abs(applied_[i])*100.f/1023.f; v.target[i]=lastTarget_[i];
      v.trim[i]=balanceTrimFor(i)*3.6f; v.integral[i]=speedIntegral_[i];
    }
    report_.add(v,final);
  }
  static long syncTime(uint32_t v){return v==SyncMetrics::Unseen?-1:long(v);}
  void sendReport() {
    String out; out.reserve(32000);
    char line[512];
    snprintf(line,sizeof(line),"BK370 calibration | run=%lu | boot=%lu | reset=%d\nmode=%s; selected=%u; dir=%d; requested=%.2f km/h; turns=%.3f; metres=%.3f; duration=%.3f s\nbalance=%d; mismatchStop=%d; openLoop=%d; INA limit=8A; peak=%.3f A\n",(unsigned long)token_,(unsigned long)calibrationBoot_,int(esp_reset_reason()),quickRun_?"quick-one-turn":timedRun_?"timed":benchRun_?"bench-distance":"distance",unsigned(selected_),direction_,double(requestedKmh_),requestedTurns_,requestedMetres_,reportElapsedMs_/1000.,int(balance_),int(mismatchStop_),int(openLoop_),double(peakAmps_)); out+=line;
    snprintf(line,sizeof(line),"unit=%s; powerReason=%s; stopVoltage=%.3f V; voltageTrip=%.3f V; cutoff=%.3f V; recovery=%.3f V; lowSamples=%u; busValid=%d; currentValid=%d; sampleAge=%lu ms\n",timedRun_?"timed":requestedMetres_>0?"metres":"turns",inaFailureName(reportPowerFailure_),reportPowerMv_/1000.,reportVoltageTripMv_/1000.,battery_.cutoffMv()/1000.,battery_.recoveryMv()/1000.,unsigned(reportLowSamples_),int(reportBusValid_),int(reportCurrentValid_),(unsigned long)reportPowerAge_);out+=line;
    out+="Result: ";out+=message_;out+='\n';
    snprintf(line,sizeof(line),"feedbackFaultMotor=%u; signedDelta=%lld; tripA=%.3f; INA valid=%d\n",unsigned(faultFeedbackMotor_),(long long)faultFeedbackProgress_,double(reportTripA_),int(report_.size() && report_.at(report_.size()-1).valid));out+=line;
    for(unsigned i=0;i<2;++i) if(selected(i)) {
      snprintf(line,sizeof(line),"M%u: ticks/turn=%.3f; goal=%lld; progress=%lld; turns=%.4f; metres=%.4f; peakRPM=%.1f; peakPWM=%.1f%%; fault=%s\n",i+1,countsPerTurn(i),(long long)goal_[i],(long long)stoppedProgress_[i],stoppedProgress_[i]/countsPerTurn(i),stoppedProgress_[i]/countsPerDistanceMetre(i,countsPerTurn(i)),double(peakRpm_[i]),double(peakPwm_[i]),motorFaultMessage(motorFaults_[i]));out+=line;
    }
    snprintf(line,sizeof(line),"Power sample mean=%.3f A; min voltage=%.3f V; valid samples=%u; trace=%u; dropped=%u\n",double(report_.meanAmps()),double(report_.minVolts()),unsigned(report_.validCount()),unsigned(report_.size()),unsigned(report_.dropped()));out+=line;
    for(unsigned i=0;i<2;++i)if(selected(i)){
      snprintf(line,sizeof(line),"M%u calibration: countsPerM=%.4f; referenceKmh=%.3f\n",i+1,countsPerDistanceMetre(i,countsPerTurn(i)),double(referenceSpeedMps(i)*3.6f));out+=line;
    }
    if(selected_==3 && sync_.samples){
      snprintf(line,sizeof(line),"SYNC first motion M1=%ld ms; M2=%ld ms; first stable=%ld ms; samples=%lu\n",syncTime(sync_.firstMotion[0]),syncTime(sync_.firstMotion[1]),syncTime(sync_.firstSync),(unsigned long)sync_.samples);out+=line;
      snprintf(line,sizeof(line),"SYNC startup first 2s: peak speed gap=%.3f km/h; peak signed travel gap=%+.3f cm; gap near 1s=%+.3f cm; 1s valid=%d\n",double(sync_.peakStartupDelta*3.6f),double(sync_.peakStartupSignedLead*100.f),double(sync_.leadAtOneSecond*100.f),int(sync_.oneSecondSeen));out+=line;
      snprintf(line,sizeof(line),"SYNC whole test: peak speed gap=%.3f km/h; peak abs travel gap=%.3f cm; signed peak=%+.3f cm; gap at finish=%+.3f cm; offset active=%lu ms\n",double(sync_.peakDelta*3.6f),double(sync_.peakLead*100.f),double(sync_.peakSignedLead*100.f),double((stoppedProgress_[0]/countsPerDistanceMetre(0,countsPerTurn(0))-stoppedProgress_[1]/countsPerDistanceMetre(1,countsPerTurn(1)))*100.f),(unsigned long)sync_.correctionMs);out+=line;
      out+="SYNC sign: positive=M1 leads; negative=M2 leads. -1 ms=not observed. Stable: both moving >=0.10 m/s; speed gap <= max(0.05 m/s, 2% mean) for >=200 ms. Offset time is sampled, not CPU time.\n";
    }
    out+="ms,valid,A,V,ticksM1,ticksM2,rpmM1,rpmM2,kmhM1,kmhM2,pwmM1,pwmM2,targetM1,targetM2,offsetKmhM1,offsetKmhM2,integralM1,integralM2,minBatchV,powerAgeMs,powerFlags,saturationRef\n";
    for(unsigned n=0;n<report_.size();++n){const auto &v=report_.at(n);snprintf(line,sizeof(line),"%lu,%d,%.3f,%.3f,%lld,%lld,%.1f,%.1f,%.2f,%.2f,%.1f,%.1f,%.2f,%.2f,%.1f,%.1f,%.4f,%.4f,%.3f,%lu,%u,%d\n",(unsigned long)v.ms,int(v.valid),double(v.amps),double(v.volts),(long long)v.ticks[0],(long long)v.ticks[1],double(v.rpm[0]),double(v.rpm[1]),double(v.kmh[0]),double(v.kmh[1]),double(v.pwm[0]),double(v.pwm[1]),double(v.target[0]),double(v.target[1]),double(v.trim[0]),double(v.trim[1]),double(v.integral[0]),double(v.integral[1]),double(v.minBatchV),(unsigned long)v.powerAgeMs,unsigned(v.powerFlags),int(v.saturationRef));out+=line;}
    server_.sendHeader("Cache-Control","no-store");server_.send(200,"text/plain; charset=utf-8",out);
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
  bool balance_ = false, benchRun_=false, timedRun_=false, openLoop_=false, mismatchStop_=true, quickRun_=false;
  CalibrationReport report_;
  SyncMetrics sync_;
  uint32_t reportAt_=0; uint64_t reportElapsedMs_=0; float lastTarget_[2]{}, reportTripA_=0;
  unsigned faultFeedbackMotor_=0; int64_t faultFeedbackProgress_=0;
  BatteryMonitor battery_;
  InaFailure reportPowerFailure_=InaFailure::None;
  uint16_t reportPowerMv_=0,reportVoltageTripMv_=0;
  uint8_t reportLowSamples_=0;
  bool reportBusValid_=false,reportCurrentValid_=false;
  uint32_t reportPowerAge_=0;
  float peakAmps_=0,peakPwm_[2]{};
  float requestedKmh_ = 2.f;
  double requestedMetres_ = 0;
  int8_t encoderDirection_[2]{};
  uint32_t brakeAt_[2]{};
  uint8_t selected_ = 0;
  int direction_ = 1;
  double requestedTurns_ = 0;
  int64_t runStartedUs_ = 0;
  uint64_t runTimeoutMs_ = 0;
  uint32_t changedAt_[2]{}, token_ = 0;
  int applied_[2]{}, maxDuty_[2]{};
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
