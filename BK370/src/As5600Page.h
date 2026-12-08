#pragma once
#include <Arduino.h>
namespace bk370 {
constexpr char As5600Page[] PROGMEM=R"HTML(
<!doctype html><html lang="uk"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>BK370 · AS5600</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#171d19;color:#f2ede3;font:16px system-ui}main{max-width:950px;margin:auto;padding:16px}h1{font-size:1.5rem;margin:0}p{color:#bac2b2}section{border:1px solid #536153;border-radius:12px;padding:14px;margin:12px 0;background:#29332b}.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}.metric{border:1px solid #536153;border-radius:9px;padding:10px}.metric span{display:block;color:#bac2b2;font-size:.85rem}.metric strong{display:block;font-size:1.65rem;overflow-wrap:anywhere}button,input{font:inherit;border:1px solid #536153;border-radius:9px;color:inherit;background:#171d19;min-height:48px;padding:8px}button{cursor:pointer;font-weight:700}button:disabled{opacity:.5}.warn{color:#ffb58e}.ok{color:#8cd28a}svg{display:block;width:min(100%,250px);margin:auto}label{display:flex;align-items:center;justify-content:space-between;gap:8px;margin:8px 0}input{width:120px}small,footer{color:#bac2b2}#zero{width:100%;margin-top:10px;border-color:#d99a50}canvas{width:100%;height:130px;background:#171d19;border-radius:8px;margin-top:8px}
#benchStop{background:#78382e;width:100%;margin-top:8px}#benchAck{width:auto;min-height:auto}#benchResult{white-space:pre-line}#benchMessage{margin:8px 0}
#sensorStatus h2{margin:0;font-size:1.15rem}#status{font-weight:700;font-size:1.1rem;margin:10px 0}.statusGrid .metric strong{font-size:1.05rem;margin-top:5px}.bad{color:#ff9797}.neutral{color:#bac2b2}#diag,#config{font-size:.85rem;line-height:1.6;overflow-wrap:anywhere;margin:10px 0}#reinit{border-color:#d99a50}
</style></head><body><main><h1>AS5600 · калібрування колеса</h1><p>I²C1 · SDA 10 · SCL 11 · 0x36 · ручний / моторний тест</p><section id="sensorStatus"><h2>Стан AS5600</h2><p id="status" role="status" aria-live="polite">Підключення…</p><div class="grid statusGrid"><div class="metric"><span>Зв’язок з датчиком</span><strong id="linkState">—</strong></div><div class="metric"><span>Магніт (MD)</span><strong id="magnetState">—</strong></div><div class="metric"><span>Магнітне поле</span><strong id="fieldState">—</strong></div><div class="metric"><span>Вимірювання кута</span><strong id="measureState">—</strong></div></div><p id="diag"></p><p id="config"></p><button id="reinit" style="width:100%" disabled>Повторно ініціалізувати AS5600</button><small>Перезапуск I²C1 та перевірка CONF. Не вимикає живлення датчика, OTP не змінюється. Сирий кут без MD не придатний для позиціонування.</small></section>
<section><svg viewBox="0 0 220 220"><circle cx="110" cy="110" r="95" fill="#171d19" stroke="#647365" stroke-width="2"/><circle cx="110" cy="110" r="75" fill="none" stroke="#536153"/><g fill="#bac2b2" text-anchor="middle" font-size="12"><text x="110" y="12">0°</text><text x="207" y="115">90°</text><text x="110" y="218">180°</text><text x="13" y="115">270°</text></g><path id="needle" d="M110 110V30" stroke="#d99a50" stroke-width="5" stroke-linecap="round"/><circle cx="110" cy="110" r="5" fill="#d99a50"/><text id="angle" x="110" y="145" text-anchor="middle" fill="#f2ede3" font-size="19">—</text></svg><div class="grid">
<div class="metric"><span>RAW ANGLE (валідний)</span><strong id="raw">—</strong></div><div class="metric"><span>Сирий регістр (навіть без MD)</span><strong id="rawLive">—</strong></div><div class="metric"><span>Тіки від нуля (зі знаком)</span><strong id="ticks">—</strong></div><div class="metric"><span>Обертів від нуля</span><strong id="turns">—</strong></div><div class="metric"><span>Остання зміна, тіків</span><strong id="delta">—</strong></div><div class="metric"><span>M1, тіків від нуля</span><strong id="m1">—</strong></div><div class="metric"><span>M2, тіків від нуля</span><strong id="m2">—</strong></div></div><button id="zero" disabled>Обнулити вимірювання</button><small>Нуль програмний. Після втрати даних обнуліть повторно.</small><canvas id="graph" width="800" height="130" aria-label="Графік накопичених тіків"></canvas><small id="range"></small></section>
<section><h2 style="margin-top:0;font-size:1.1rem">Один оберт двигуном</h2><p>Лише на закріпленій каретці, з піднятими колесами. Підключіть INA226 та штатні енкодери. Виберіть колесо з магнітом.</p><label><span>Мотор</span><select id="motor" style="font:inherit;padding:10px;background:#171d19;color:inherit"><option value="1">M1</option><option value="2">M2</option></select></label><label><span>Каретка закріплена, колеса вільні</span><input id="benchAck" type="checkbox"></label><div class="grid"><button id="turnLeft" disabled>← 1 оберт</button><button id="turnRight" disabled>1 оберт →</button></div><button id="benchStop" disabled>STOP</button><p id="benchMessage">Очікуємо дані…</p><p id="benchResult"></p><small>Оберти за штатним енкодером; AS5600 вимірює фактичний результат. Ліміт 35% PWM, 3 А сумарно (500 мс), 8 с. Не повертається автоматично.</small></section><section><label>Діаметр колеса, мм <input id="diameter" type="number" min="1" max="1000" step=".1" value="70"></label><label>Фактичні ручні оберти <input id="manualTurns" type="number" min=".01" max="1000" step=".01" value="1"></label><div class="grid"><div class="metric"><span>Оцінка шляху, мм (1:1)</span><strong id="distance">—</strong></div><div class="metric"><span>Виміряно тіків / оберт</span><strong id="perTurn">—</strong></div></div></section><footer>Для ручного тесту від'єднайте силове живлення моторів. Для моторного — закріпіть каретку та підійміть колеса. Рахунок багатьох обертів потребує менше половини оберту між сусідніми вимірами.</footer></main>
<script>
const $=id=>document.getElementById(id);
let last=null,origin=null,points=[],lastReceived=0,ownedRun=0,commandBusy=false,commandSerial=0,reinitBusy=false;
const fields=['raw','rawLive','ticks','turns','delta','m1','m2','distance','perTurn','angle','diag','config'];
const stateFields=['linkState','magnetState','fieldState','measureState'];
function state(id,value,kind){const el=$(id);el.textContent=value;el.className=kind;}
function sensorStates(s){
 const fresh=!!s.polls&&s.pollAgeMs<=150&&!s.initializing;
 const linked=fresh&&s.busReady&&s.ioOk;
 const statusKnown=fresh&&s.busReady&&s.statusOk;
 const valid=linked&&statusKnown&&s.configVerified&&s.magnet&&!s.weak&&!s.strong&&s.valid&&s.ageMs<=50;
 return {
  valid,
  link:s.initializing?['Ініціалізація…','neutral']:!s.busReady?['Шина не запущена','bad']:!fresh?['Немає свіжих даних','bad']:linked?['Працює · I²C OK','ok']:['Помилка читання','bad'],
  magnet:!statusKnown?['Невідомо','neutral']:s.magnet?['Виявлено · MD 1','ok']:['Не виявлено · MD 0','bad'],
  field:!statusKnown?['Невідомо','neutral']:s.strong?['Надто сильне','warn']:s.weak?['Недостатнє','warn']:s.magnet?['Достатнє','ok']:['Не виявлено','warn'],
  measure:valid?['Готово · кут валідний','ok']:['Не готово','warn'],
  summary:s.initializing?'Ініціалізація AS5600…':!linked?'Немає підтвердженого зв’язку з AS5600':!statusKnown?'STATUS недоступний':!s.configVerified?'AS5600 відповідає · CONF не підтверджено':s.strong?'AS5600 відповідає · поле надто сильне':!s.magnet?'AS5600 відповідає · магніт не виявлено':s.weak?'AS5600 відповідає · поле слабке':!valid?'AS5600 відповідає · кут невалідний':'AS5600 працює · магніт виявлено · вимірювання готові'
 };
}
function renderSensor(s){
 const x=sensorStates(s);
 state('linkState',...x.link);state('magnetState',...x.magnet);state('fieldState',...x.field);state('measureState',...x.measure);
 state('status',x.summary,x.valid?'ok':'warn');
 return x.valid;
}
function clearOrigin(){origin=null;points=[];}
function draw(){
 const canvas=$('graph'),c=canvas.getContext('2d'),w=canvas.width,h=canvas.height;
 c.clearRect(0,0,w,h);
 if(!points.length){$('range').textContent='Натисніть «Обнулити»';return;}
 const lo=Math.min(0,...points),hi=Math.max(0,...points),span=Math.max(1,hi-lo);
 c.strokeStyle='#536153';c.beginPath();c.moveTo(0,h-8-(0-lo)/span*(h-16));c.lineTo(w,h-8-(0-lo)/span*(h-16));c.stroke();
 c.strokeStyle='#d99a50';c.lineWidth=2;c.beginPath();points.forEach((v,i)=>{const x=i*w/Math.max(1,points.length-1),y=h-8-(v-lo)/span*(h-16);if(i)c.lineTo(x,y);else c.moveTo(x,y)});c.stroke();
 $('range').textContent='Діапазон: '+lo+' … '+hi+' тіків';
}
function display(s,append=false){
 last=s;const valid=renderSensor(s);
 if(origin&&(origin.boot!==s.boot||origin.epoch!==s.epoch||!valid))clearOrigin();

 $('zero').disabled=!valid||!!s.bench?.active;
 const angle=s.raw*360/4096;
 $('raw').textContent=valid?s.raw:'—';
 $('rawLive').textContent=s.rawLive??'—';
 $('reinit').disabled=!!s.bench?.active||s.initializing||reinitBusy||commandBusy;
 const hex=v=>v==null?'—':'0x'+Number(v).toString(16).padStart(4,'0');
 $('config').textContent='CONF до: '+hex(s.configBefore)+' · після: '+hex(s.configAfter)+' · PM: '+(s.powerMode??'—')+' · WD: '+(s.watchdog==null?'—':Number(s.watchdog))+' · '+(s.configVerified?'перевірено':'не підтверджено')+' · Ініціалізацій: '+s.initCount+' · Помилок CONF: '+s.configErrors;
 $('angle').textContent=valid?angle.toFixed(2)+'°':'—';
 $('needle').style.opacity=valid?'1':'0';
 $('needle').setAttribute('transform','rotate('+angle+' 110 110)');
 const t=origin&&valid?s.ticks-origin.ticks:null;
 $('ticks').textContent=t===null?'—':t;
 $('turns').textContent=t===null?'—':(t/4096).toFixed(4);
 $('delta').textContent=valid?s.delta:'—';
 for(const key of ['m1','m2'])$(key).textContent=origin&&valid&&s[key]!==null&&origin[key]!==null?s[key]-origin[key]:'—';
 const d=$('diameter').valueAsNumber,n=$('manualTurns').valueAsNumber;
 $('distance').textContent=t!==null&&d>0?(t/4096*Math.PI*d).toFixed(2):'—';
 $('perTurn').textContent=t!==null&&n>0?(Math.abs(t)/n).toFixed(1):'—';
 $('diag').textContent='STATUS: '+(s.statusOk?'0x'+Number(s.statusByte).toString(16).padStart(2,'0'):'—')+' · MD: '+(s.statusOk?Number(s.magnet):'—')+' · ML: '+(s.statusOk?Number(s.weak):'—')+' · MH: '+(s.statusOk?Number(s.strong):'—')+' · AGC: '+(s.agc??'—')+' · MAGNITUDE: '+(s.magnitude??'—')+' · Зразків: '+s.samples+' · Помилок I²C: '+s.errors+' · Розривів відліку: '+s.gaps+' · Вік валідного: '+(s.samples?s.ageMs+' мс':'—')+' · Опитувань: '+s.polls+' · Вік опитування: '+(s.polls?s.pollAgeMs+' мс':'—')+' · Помилок AGC/MAG: '+s.diagnosticErrors;
 renderBench(s);
 if(append&&t!==null){points.push(t);if(points.length>200)points.shift();}
 draw();
}
$('zero').onclick=()=>{if(last&&last.valid&&last.ageMs<=50&&performance.now()-lastReceived<400){origin={...last};points=[0];display(last)}};
$('diameter').oninput=$('manualTurns').oninput=()=>{if(last)display(last)};
function renderBench(s){
 const b=s.bench;if(!b)return;
 const allowed=b.ready&&s.valid&&s.configVerified&&!s.initializing&&s.ageMs<=50&&$('benchAck').checked&&!commandBusy&&!reinitBusy&&!document.hidden;
 $('turnLeft').disabled=$('turnRight').disabled=!allowed;
 $('motor').disabled=$('benchAck').disabled=b.active||commandBusy;
 $('benchStop').disabled=!b.active&&!commandBusy;
 $('benchMessage').textContent=b.active?'Виконується оберт…':!b.powerReady?'Потрібні INA226 та стабільні ≥10 В':!b.encoderReady?'Перевірте штатні енкодери':!s.configVerified?'Очікуємо підтвердження CONF':!s.valid||s.ageMs>50?'Очікуємо валідний магнітний сигнал AS5600':b.ready&&!b.run?'Готово до тесту':b.message;
 $('benchResult').textContent='M'+(b.motor||'—')+' · '+b.volts.toFixed(2)+' В · '+b.amps.toFixed(2)+' А · PWM '+b.pwm.toFixed(1)+'%'+(b.run?'\nМотор: '+b.motorTicks+' тіків · AS5600: '+b.asTicks+' тіків'+(b.active?'':b.measurementValid?' · завершено':' · неповний тест'):'');
}
async function turn(direction){
 if(commandBusy||reinitBusy||!last?.bench?.ready||!last.valid||!last.configVerified||last.initializing||last.ageMs>50||!$('benchAck').checked||document.hidden)return;
 commandBusy=true;const serial=++commandSerial;renderBench(last);
 try{
  const response=await fetch('/encoder/turn',{method:'POST',body:new URLSearchParams({motor:$('motor').value,direction:String(direction),bench:'1'})});
  if(!response.ok)throw Error('rejected');
  const token=Number(await response.text());if(serial!==commandSerial||document.hidden){stopBench();return;}ownedRun=token;
 }catch(e){ownedRun=0;$('benchMessage').textContent='Старт не підтверджено';}
 finally{commandBusy=false;}
}
function stopBench(){++commandSerial;ownedRun=0;fetch('/encoder/stop',{method:'POST',keepalive:true}).catch(()=>{});}
$('reinit').onclick=async()=>{
 if(reinitBusy||commandBusy||!last||last.bench?.active||last.initializing)return;
 reinitBusy=true;clearOrigin();display(last);
 try{
  const r=await fetch('/encoder/reinit',{method:'POST'});
  if(!r.ok)throw Error('rejected');
  last=null;$('status').textContent='Повторна ініціалізація…';
 }catch(e){$('status').textContent='Ініціалізацію не підтверджено';}
 finally{reinitBusy=false;}
};
$('turnLeft').onclick=()=>turn(-1);$('turnRight').onclick=()=>turn(1);
$('benchStop').onclick=stopBench;$('benchAck').onchange=()=>{if(last)renderBench(last)};
document.addEventListener('visibilitychange',()=>{if(document.hidden&&(ownedRun||commandBusy))stopBench()});
window.addEventListener('pagehide',()=>{if(ownedRun||commandBusy)stopBench()});
async function poll(){
 const ac=new AbortController(),timeout=setTimeout(()=>ac.abort(),1500);
 try{const r=await fetch('/encoder/status',{cache:'no-store',signal:ac.signal});if(!r.ok)throw Error('HTTP');const s=await r.json();lastReceived=performance.now();display(s,true);if(ownedRun){if(s.bench?.active){await fetch('/encoder/heartbeat',{method:'POST',body:new URLSearchParams({run:String(ownedRun)}),signal:ac.signal})}else if(s.bench?.run===ownedRun)ownedRun=0;}}
 catch(e){ownedRun=0;$('reinit').disabled=$('turnLeft').disabled=$('turnRight').disabled=true;clearOrigin();last=null;$('status').textContent='Немає зв’язку з ESP32. Повторно обнуліть вимірювання.';$('status').className='warn';$('zero').disabled=true;fields.forEach(k=>$(k).textContent='—');stateFields.forEach(k=>state(k,'Невідомо','neutral'));$('needle').style.opacity='0';draw();}
 finally{clearTimeout(timeout);setTimeout(poll,100);}
}
poll();
</script></body></html>
)HTML";
}
