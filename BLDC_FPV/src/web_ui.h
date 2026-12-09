#pragma once
#include <Arduino.h>
static const char WEB_UI[] PROGMEM=R"ESCUI(
<!doctype html><html lang="uk"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>BLDC FPV · ESC Bench</title>
<style>
:root{color-scheme:dark;--bg:#141813;--panel:#20261e;--line:#394137;--muted:#a6afa0;--accent:#d9ad64;--green:#99c583}*{box-sizing:border-box}body{margin:0;background:var(--bg);color:#e8ede5;font:15px system-ui,sans-serif}main{max-width:1250px;margin:auto;padding:20px}header,.row{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}h1{font-size:24px;margin:0}h2{font-size:15px;margin:0 0 12px}small,.muted{color:var(--muted)}button,input,select{font:inherit}button{border:1px solid var(--line);border-radius:8px;padding:10px 15px;background:#30382c;color:#eee;cursor:pointer}button:disabled,input:disabled{opacity:.45;cursor:not-allowed}.arm{background:#a7bd79;color:#15200f;font-weight:700}.stop{background:#982f32;border-color:#c64e4e;font-weight:800;min-width:120px}.grid,.motors{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin:14px 0}.panel{background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:14px}.metric b{display:block;font-size:30px;font-weight:650;font-variant-numeric:tabular-nums;margin:5px 0}.metric small{display:block}.motor strong{font-size:25px}input[type=range]{width:100%;accent-color:var(--accent)}input[type=number],select{background:#151a14;border:1px solid var(--line);border-radius:6px;color:#eee;padding:8px;width:100%}.motor input[type=number]{width:95px}.charts{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:12px}canvas{width:100%;height:160px;display:block}.config{display:grid;grid-template-columns:repeat(5,1fr);gap:10px;margin:10px 0}label{display:block;font-size:12px;color:var(--muted);margin-bottom:5px}#status{font-weight:650;color:var(--accent)}#notice{min-height:1.5em;color:var(--accent)}details{margin-top:12px}summary{cursor:pointer}footer{margin-top:12px;color:var(--muted);font-size:12px}.pill{border:1px solid var(--line);border-radius:99px;padding:5px 10px}@media(max-width:800px){.grid,.motors,.config{grid-template-columns:repeat(2,1fr)}.charts{grid-template-columns:1fr}main{padding:10px}.metric b{font-size:25px}}
</style><main><header><div><h1>BLDC FPV <small>/ ESC BENCH · DShot300</small></h1><small>Стендове тестування · 4 канали</small></div><div class="row"><span id="status" class="pill">З'єднання…</span><button class="arm" id="arm" disabled>Активувати</button><button class="stop" id="stop">STOP</button></div></header>
<div class="grid"><div class="panel metric"><small>Напруга</small><b id="v">—</b><small>V · акумулятор</small></div><div class="panel metric"><small>Струм ESC</small><b id="a">—</b><small>A · загальний</small></div><div class="panel metric"><small>Потужність</small><b id="w">—</b><small>W · електрична</small></div><div class="panel metric"><small>Пік / середній</small><b id="peak">—</b><small>A · з моменту скидання</small></div></div>
<div class="row"><h2>Керування двигунами</h2><small>0 = стоп · 48–800 · не RPM · реверс: лише вибраний канал, після команди залишається 0</small></div><div class="motors" id="motors"></div>
<div class="panel row"><div><label>Однакова команда всім 4 каналам</label><div class="row"><input type="number" id="all" min="0" max="800" value="70" style="width:90px"><button id="applyAll" disabled>Застосувати до всіх</button></div></div><div><small>Фактичні RPM / температура: недоступні</small><br><small id="diagnostics">—</small></div></div>
<div class="charts"><div class="panel"><h2>Струм · A</h2><canvas id="ca"></canvas></div><div class="panel"><h2>Напруга · V</h2><canvas id="cv"></canvas></div><div class="panel"><h2>Потужність · W</h2><canvas id="cw"></canvas></div><div class="panel"><h2>Команди DShot · M1–M4</h2><canvas id="ct"></canvas><small style="color:#d9ad64">M1</small> · <small style="color:#99c583">M2</small> · <small style="color:#73b6dc">M3</small> · <small style="color:#c394df">M4</small></div></div>
<div class="row" style="margin-top:12px"><small id="wh">Енергія: — Wh</small><div class="row"><button id="reset">Скинути графіки / статистику</button><button id="csv">CSV</button></div></div>
<details class="panel"><summary>Датчики / калібрування</summary><div class="config"><div><label>Джерело</label><select id="mode"><option value="0">Вимкнено</option><option value="1">CR + VB (ADC)</option><option value="2">INA226 (I²C)</option></select></div><div><label>CR, мВ / 10 A</label><input id="scale" type="number" min="0" value="0" step="0.1"></div><div><label>CR offset, мВ</label><input id="offset" type="number" value="0" step="0.1"></div><div><label>VB коеф. дільника</label><input id="ratio" type="number" value="0" step="0.01"></div><div><label>INA226 шунт, Ω</label><input id="shunt" type="number" value="0.01" step="0.001"></div></div><button id="save">Застосувати</button> <small>Тільки після перевірки підключення. 0 для CR або VB = вимкнено. Налаштування до перезапуску.</small></details>
<p id="notice" role="status"></p><footer>Без пропелерів. Фіксуй двигуни. Перед реверсом переконайся у безпечній зупинці вибраного двигуна. Втрата керування → STOP приблизно через 1,2 с. Фізичне відключення живлення ESC — обов'язковий резервний захист.</footer></main>
<script>
'use strict';
const $=id=>document.getElementById(id);
const client=Array.from(crypto.getRandomValues(new Uint32Array(4)),x=>x.toString(16).padStart(8,'0')).join('');
let mine=false,busy=false,active=false,arming=false,epoch=0,history=[],lastMs=null,latest=null;
const colors=['#d9ad64','#99c583','#73b6dc','#c394df'];
for(let i=1;i<=4;i++){
  $('motors').insertAdjacentHTML('beforeend','<div class="panel motor"><h2>M'+i+'</h2><small>Команда DShot</small><div><strong id="sent'+i+'">0</strong> <small id="target'+i+'">/ 0</small></div><input id="r'+i+'" type="range" min="48" max="800" value="70" disabled><div class="row"><input id="n'+i+'" type="number" min="0" max="800" value="70" disabled><button id="go'+i+'" disabled>Задати</button><button id="zero'+i+'" disabled>0</button></div><div class="row" style="margin-top:10px"><button id="normal'+i+'" disabled>Normal</button><button id="reverse'+i+'" disabled>Reverse</button></div><small id="dir'+i+'">Напрямок: невідомий</small></div>');
  $('r'+i).oninput=e=>$('n'+i).value=e.target.value;
  $('go'+i).onclick=()=>throttle(i,$('n'+i).value);
  $('zero'+i).onclick=()=>throttle(i,0);
  $('normal'+i).onclick=()=>direction(i,1);
  $('reverse'+i).onclick=()=>direction(i,2);
}
function notice(x){$('notice').textContent=x}
async function request(path,opts={}){
  const c=new AbortController(),timer=setTimeout(()=>c.abort(),700);
  try{
    const r=await fetch('/api/'+path,{...opts,cache:'no-store',signal:c.signal});
    if(!r.ok)throw Error(await r.text());
    return path.split('?')[0]==='state'?await r.json():await r.text();
  }finally{clearTimeout(timer)}
}
function post(path,data={}){return request(path,{method:'POST',body:new URLSearchParams({id:client,...data})})}
async function action(fn){try{await fn();notice('')}catch(e){notice(e.message)}}
function controls(ok){
  active=ok;
  for(let i=1;i<=4;i++){
    const pending=!!latest?.reversePhase?.[i-1];
    for(const p of ['r','n','go','normal','reverse'])$(p+i).disabled=!ok||pending;
    $('zero'+i).disabled=!ok;
  }
  $('applyAll').disabled=!ok||!!latest?.reversePhase?.some(Boolean);
}
async function direction(m,d){
  if(!mine||!active)return;
  await action(()=>post('direction',{m,d}));
}
async function throttle(m,v){
  if(!mine||!active)return;v=Number(v);
  if(!Number.isInteger(v)||v<0||v>800||(v>0&&v<48)){notice('Дозволено 0 або 48–800');return}
  await action(()=>post('throttle',{m,v}));
}
$('arm').onclick=()=>action(async()=>{
  if(!confirm('ESC під живленням, пропелери зняті, двигуни зафіксовані?'))return;
  arming=true;epoch++;$('arm').disabled=true;
  const e=epoch;
  try{await post('arm');if(e===epoch)mine=true}
  finally{arming=false;epoch++}
});
$('stop').onclick=()=>{epoch++;mine=false;controls(false);action(()=>post('stop'))};
$('applyAll').onclick=()=>throttle(0,$('all').value);
$('save').onclick=()=>action(()=>post('config',Object.fromEntries(['mode','scale','offset','ratio','shunt'].map(k=>[k,$(k).value]))));
$('reset').onclick=()=>action(async()=>{await post('reset');history=[];lastMs=null;drawAll()});
$('csv').onclick=()=>{
  const csv=['ms,V,A,W,M1,M2,M3,M4',...history.map(p=>[p.ms,p.v,p.a,p.w,...p.actual].map(v=>v??'').join(','))].join('\n');
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([csv],{type:'text/csv'}));a.download='esc-bench.csv';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000);
};
function fmt(v,d=2){return v==null?'—':Number(v).toFixed(d)}
function display(s){
  latest=s;$('status').textContent=!s.hardware?'RMT ERROR':s.ready?'АКТИВНО':s.armed?'ПІДГОТОВКА…':s.reason;
  $('arm').disabled=arming||s.armed||!s.hardware;$('save').disabled=s.armed;
  if(mine&&!s.mine){mine=false;notice('Керування деактивовано: '+s.reason)}
  controls(mine&&s.mine&&s.ready);
  for(let i=1;i<=4;i++){$('sent'+i).textContent=s.actual[i-1];$('target'+i).textContent='/ '+s.target[i-1];
    const p=s.reversePhase[i-1],d=s.direction[i-1];
    $('dir'+i).textContent=p?['','STOP / пауза 500 мс','DShot 20/21','Стабілізація'][p]:'Команда напрямку: '+(d===1?'Normal':d===2?'Reverse':'невідома');
  }
  for(const k of ['v','a','w'])$(k).textContent=fmt(s[k]);
  $('peak').textContent=fmt(s.peak,1)+' / '+fmt(s.avg,1);
  $('wh').textContent='Енергія: '+fmt(s.wh,4)+' Wh';
  $('diagnostics').textContent='RMT TX errors: '+s.txFail+' (M1–M4: '+(s.txFailMotor||[]).join(' / ')+') · Busy: '+(s.txBusy||0)+' · Датчик: '+['OFF','ADC','INA226'][s.mode]+(s.saturated?' · ДІАПАЗОН ДАТЧИКА!':'');
  if(s.ms!==lastMs){if(lastMs!==null&&s.ms<lastMs)history=[];lastMs=s.ms;history.push(s);if(history.length>3000)history.shift();drawAll()}
}
function plot(id,series,minSpan){
  const c=$(id),r=c.getBoundingClientRect(),d=devicePixelRatio||1;
  c.width=Math.max(1,r.width*d);c.height=Math.max(1,r.height*d);
  const x=c.getContext('2d');x.scale(d,d);
  const w=r.width,h=r.height,L=45,R=w-10,T=10,B=h-23,data=history.slice(-300);
  let values=data.flatMap(p=>series.map(s=>s.get(p))).filter(Number.isFinite);
  let lo=Math.min(0,...values),hi=Math.max(minSpan,...values);
  if(id==='cv'&&values.length){lo=Math.max(0,Math.min(...values)-.3);hi=Math.max(lo+.6,Math.max(...values)+.3)}
  x.font='11px system-ui';x.strokeStyle='#394137';x.fillStyle='#a6afa0';
  for(let i=0;i<5;i++){let y=T+(B-T)*i/4;x.beginPath();x.moveTo(L,y);x.lineTo(R,y);x.stroke();x.fillText((hi-(hi-lo)*i/4).toFixed(id==='ct'?0:1),2,y+4)}
  if(!values.length){x.fillText('Немає даних',L+10,h/2);return}
  let t0=data[0].ms,t1=data[data.length-1].ms;
  for(const s of series){
    x.strokeStyle=s.color;x.lineWidth=1.6;x.beginPath();let started=false;
    for(const p of data){
      let v=s.get(p);if(!Number.isFinite(v)){started=false;continue}
      let xx=L+(R-L)*(p.ms-t0)/Math.max(1,t1-t0),yy=B-(B-T)*(v-lo)/(hi-lo);
      if(started)x.lineTo(xx,yy);else{x.moveTo(xx,yy);started=true}
    }x.stroke();
  }
  x.fillText('-'+((t1-t0)/1000).toFixed(1)+' с',L,B+16);x.fillText('зараз',R-32,B+16);
}
function drawAll(){
  plot('ca',[{get:p=>p.a,color:colors[0]}],1);plot('cv',[{get:p=>p.v,color:colors[1]}],1);
  plot('cw',[{get:p=>p.w,color:colors[2]}],1);plot('ct',colors.map((color,i)=>({color,get:p=>p.actual[i]})),100);
}
async function poll(){
  if(busy)return;busy=true;
  const e=epoch;
  try{
    const s=await request(mine?'state?id='+encodeURIComponent(client):'state');
    if(e===epoch&&!arming)display(s);
  }catch(err){
    if(e===epoch&&!arming){
      controls(false);$('arm').disabled=true;
      $('status').textContent='НЕМАЄ ЗВ’ЯЗКУ';
      notice('Перевірка зв’язку. При втраті heartbeat ESP32 зупинить двигуни.');
    }
  }finally{busy=false}
}
function leave(){if(mine||arming){epoch++;mine=false;controls(false);navigator.sendBeacon('/api/stop')}}
window.addEventListener('resize',drawAll);
document.addEventListener('visibilitychange',()=>{if(document.hidden)leave()});
window.addEventListener('pagehide',leave);
window.addEventListener('keydown',e=>{if(e.key==='Escape')$('stop').click()});
poll();setInterval(poll,200);drawAll();
</script></html>
)ESCUI";
