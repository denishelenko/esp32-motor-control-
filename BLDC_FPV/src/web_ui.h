#pragma once
#include <Arduino.h>
static const char WEB_UI[] PROGMEM=R"ESCUI(
<!doctype html><html lang="uk"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Motor FPV</title>
<style>
:root{color-scheme:dark;--bg:#141813;--panel:#20261e;--line:#394137;--muted:#a6afa0;--accent:#d9ad64;--green:#99c583}*{box-sizing:border-box}body{margin:0;background:var(--bg);color:#e8ede5;font:15px system-ui}main{max-width:1100px;margin:auto;padding:16px}.row{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}h1{font-size:23px;margin:0}h2{font-size:15px;margin:0 0 12px}small{color:var(--muted)}.grid{display:grid;grid-template-columns:repeat(4,1fr);gap:10px;margin:12px 0}.panel{background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:14px}.metric b{display:block;font-size:30px;font-variant-numeric:tabular-nums;margin:4px 0}.pair,.charts{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin:12px 0}button,input{font:inherit}button{border:1px solid var(--line);border-radius:8px;padding:12px;background:#30382c;color:#eee;cursor:pointer}button:disabled{opacity:.45;cursor:not-allowed}.arm{background:#a7bd79;color:#15200f;font-weight:700}.stop{background:#982f32;font-weight:800;min-width:110px}.jog{font-size:20px;min-height:60px;touch-action:none;user-select:none}.jog.held{background:#647b41}input[type=range]{width:100%;accent-color:var(--accent)}#pct{font-size:28px;color:var(--accent)}canvas{width:100%;height:185px;display:block}#status,#notice{color:var(--accent)}footer{font-size:12px;color:var(--muted);margin:14px 0}@media(max-width:700px){.grid{grid-template-columns:1fr 1fr}.charts{grid-template-columns:1fr}.metric b{font-size:25px}}

/* Desktop dashboard: fit the browser viewport. */
main{max-width:1920px;padding:clamp(12px,1.15vw,22px);display:grid;grid-template-rows:auto auto minmax(0,1fr) auto;gap:14px;min-height:100vh;min-height:100dvh}
main>.grid{margin:0;gap:14px}
main>.header{min-width:0}
.metric{padding:14px 18px}
.metric b{font-size:clamp(28px,2.1vw,40px)}
.workspace{display:grid;grid-template-columns:minmax(320px, .34fr) minmax(0, .66fr);gap:14px;min-height:0}
.controls-column{display:flex;flex-direction:column;gap:14px;min-width:0;min-height:0}
.controls-column>.panel{padding:18px}
.controls-column .pair{margin:12px 0}
.wheels{margin:0!important;gap:10px}
.wheels .panel{min-width:0}
.wheels h2{margin-bottom:8px}
.wheels b{display:block;font-size:32px;font-variant-numeric:tabular-nums}
.wheels small{display:block;min-height:1.3em}
#power{display:block;margin:20px 0 12px;height:24px}
#pct{font-size:36px;font-variant-numeric:tabular-nums}
.jog{min-height:72px}
.controls-column .tools{margin-top:auto;display:grid;gap:12px}
.tools .row{justify-content:flex-start;gap:8px}
.tools button{padding:10px 12px}
#wh{font-size:16px}
#diag{line-height:1.45;overflow-wrap:anywhere}
#notice{min-height:1.3em;margin:0;font-size:13px;overflow-wrap:anywhere}
.charts{margin:0;min-width:0;min-height:0;grid-template-rows:repeat(2,minmax(0,1fr));gap:14px}
.charts>.panel{display:flex;flex-direction:column;min-width:0;min-height:0;padding:14px}
.charts h2{margin-bottom:8px;flex-shrink:0}
.plot-area{position:relative;flex:1;min-width:0;min-height:0}
.plot-area canvas{position:absolute;inset:0;width:100%;height:100%;display:block}
footer{margin:0;line-height:1.4}
@media(min-width:1000px) and (min-height:650px){
  main{height:100vh;height:100dvh}
}
@media(min-width:1000px) and (max-height:850px){
  main{gap:10px;padding:12px}
  .workspace,.controls-column,.charts,main>.grid{gap:10px}
  .metric,.controls-column>.panel,.charts>.panel{padding:11px}
  .metric b{font-size:28px}
  #pct{font-size:28px}
  #power{margin:10px 0 7px}
  .jog{min-height:54px}
  .wheels b{font-size:25px}
  .controls-column .pair{margin:8px 0}
  .controls-column .tools{gap:8px}
}
@media(max-width:999px), (max-height:649px){
  main{height:auto;grid-template-rows:auto auto auto auto}
  .workspace{grid-template-columns:1fr}
  .charts{grid-template-rows:none;grid-auto-rows:250px}
  .controls-column .tools{margin-top:0}
}
@media(max-width:700px){
  main{padding:10px;gap:10px}
  .charts{grid-template-columns:1fr;grid-auto-rows:220px}
  .metric{padding:12px}
  .controls-column>.panel{padding:12px}
  .jog{min-height:60px}
}
</style><main><div class="row header"><div><h1>Motor FPV</h1><small>Стенд · M3 / M4 · INA226</small></div><div class="row"><b id="status">З'єднання…</b><button class="arm" id="arm" disabled>Активувати</button><button class="stop" id="stop">STOP</button></div></div>
<div class="grid"><div class="panel metric"><small>Напруга</small><b id="v">—</b><small>V</small></div><div class="panel metric"><small>Загальний струм</small><b id="a">—</b><small>A</small></div><div class="panel metric"><small>Потужність</small><b id="w">—</b><small>W</small></div><div class="panel metric"><small>Пік / середній</small><b id="peak">—</b><small>A</small></div></div>
<div class="workspace"><section class="controls-column" aria-label="Керування"><div class="panel"><div class="row"><h2>Команда обом колесам</h2><b id="pct">0%</b></div><input id="power" type="range" min="0" max="100" step="1" value="0"><div class="row"><small>0%</small><small>100% = ліміт DShot 800</small></div><div class="pair"><button class="jog" id="left" disabled>← Вліво</button><button class="jog" id="right" disabled>Вправо →</button></div><small>Утримуй кнопку для руху; відпусти для зупинки. Перед зміною напрямку переконайся, що колеса зупинилися.</small></div>
<div class="pair wheels"><div class="panel"><h2>M4 · Ліве колесо</h2><b id="m4">0</b> <small id="d4">—</small></div><div class="panel"><h2>M3 · Праве колесо</h2><b id="m3">0</b> <small id="d3">—</small></div></div>
<div class="panel tools"><small id="wh">Енергія: — Wh</small><div class="row"><button id="reset">Скинути графіки / статистику</button><button id="csv">CSV</button></div><small id="diag">INA226: —</small><p id="notice"></p></div></section>
<section class="charts" aria-label="Графіки"><div class="panel"><h2>Струм · A</h2><div class="plot-area"><canvas id="ca"></canvas></div></div><div class="panel"><h2>Напруга · V</h2><div class="plot-area"><canvas id="cv"></canvas></div></div><div class="panel"><h2>Потужність · W</h2><div class="plot-area"><canvas id="cw"></canvas></div></div><div class="panel"><h2>Команда DShot · M3 / M4</h2><div class="plot-area"><canvas id="ct"></canvas></div></div></section></div><footer>Без пропелерів; спочатку перевір напрямки без навантаження. Фізичне відключення ESC — резервний STOP. Відсутність RPM не дозволяє підтвердити фактичну зупинку.</footer></main>
<script>
'use strict';
const $=id=>document.getElementById(id);
const client=Array.from(crypto.getRandomValues(new Uint32Array(4)),x=>x.toString(16).padStart(8,'0')).join('');
let mine=false,active=false,arming=false,pollBusy=false,jogBusy=false,held=0,seq=0,epoch=0,history=[],lastMs=null;
const fmt=(v,d=2)=>v==null?'—':Number(v).toFixed(d);
function note(x){$('notice').textContent=x}
async function request(path,opts={}){
  const c=new AbortController(),t=setTimeout(()=>c.abort(),700);
  try{const r=await fetch('/api/'+path,{...opts,cache:'no-store',signal:c.signal});if(!r.ok)throw Error(await r.text());return path.split('?')[0]==='state'?await r.json():await r.text()}
  finally{clearTimeout(t)}
}
const post=(path,data={})=>request(path,{method:'POST',body:new URLSearchParams({id:client,...data})});
const percent=()=>Number($('power').value);
function controls(){
  for(const [id,d] of [['left',-1],['right',1]]){$(id).disabled=!active||!mine||!percent()||(held!==0&&held!==d);$(id).classList.toggle('held',held===d)}
}
function release(){
  if(!held)return;
  held=0;controls();
  post('jog',{d:0,p:0,seq:++seq}).catch(e=>note('STOP: '+e.message));
}
async function pulse(){
  if(!held||!mine||!active||jogBusy)return;
  jogBusy=true;const e=epoch,d=held;
  try{await post('jog',{d,p:percent(),seq:++seq})}
  catch(err){if(e===epoch&&held===d){release();note(err.message)}}
  finally{jogBusy=false}
}
function start(e,d){
  if(e.button!==0||!active||!mine||held||jogBusy||!percent())return;
  e.preventDefault();e.currentTarget.setPointerCapture(e.pointerId);held=d;controls();pulse()
}
for(const [id,d] of [['left',-1],['right',1]]){
  const el=$(id);el.onpointerdown=e=>start(e,d);
  el.onpointerup=el.onpointercancel=el.onlostpointercapture=release;
  el.oncontextmenu=e=>e.preventDefault();
}
$('power').oninput=()=>{$('pct').textContent=percent()+'%';if(!percent())release();controls()};
$('arm').onclick=async()=>{
  if(arming||mine||!confirm('ESC під живленням, пропелери зняті, напрямки перевіряються без навантаження?'))return;
  arming=true;const e=++epoch;$('arm').disabled=true;seq=0;
  try{await post('arm');if(e===epoch)mine=true}catch(err){note(err.message)}finally{arming=false;epoch++}
};
function stop(){release();epoch++;mine=false;active=false;controls();post('stop').catch(e=>note(e.message))}
$('stop').onclick=stop;
function leave(){if(mine||arming){release();epoch++;mine=false;active=false;controls();navigator.sendBeacon('/api/stop')}}
window.addEventListener('blur',release);window.addEventListener('pagehide',leave);document.addEventListener('visibilitychange',()=>{if(document.hidden)leave()});window.addEventListener('keydown',e=>{if(e.key==='Escape')stop()});
$('reset').onclick=async()=>{try{await post('reset');history=[];lastMs=null;drawAll()}catch(e){note(e.message)}};
$('csv').onclick=()=>{const csv=['ms,V,A,W,M3_RIGHT,M4_LEFT',...history.map(p=>[p.ms,p.v,p.a,p.w,p.actual[2],p.actual[3]].map(v=>v??'').join(','))].join('\n');const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([csv],{type:'text/csv'}));a.download='motor-fpv.csv';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000)};
function display(s){
  if(mine&&!s.mine){release();mine=false;note('Деактивовано: '+s.reason)}
  active=mine&&s.mine&&s.ready;
  if(!active)release();
  $('status').textContent=!s.hardware?'RMT ERROR':s.ready?'АКТИВНО':s.armed?'ПІДГОТОВКА…':s.reason;
  $('arm').disabled=arming||s.armed||!s.hardware||!s.inaReady||s.a==null||s.v==null;
  controls();for(const k of ['v','a','w'])$(k).textContent=fmt(s[k]);
  $('peak').textContent=fmt(s.peak,1)+' / '+fmt(s.avg,1);$('wh').textContent='Енергія: '+fmt(s.wh,4)+' Wh';
  for(const i of [3,4]){$('m'+i).textContent=s.actual[i-1];$('d'+i).textContent=s.reversePhase[i-1]?'Зміна напрямку':s.direction[i-1]===1?'Normal':s.direction[i-1]===2?'Reverse':'—'}
  $('diag').textContent='INA226: '+(s.inaReady?'OK':'НЕМАЄ ЗВ’ЯЗКУ')+(s.saturated?' · ДІАПАЗОН!':'')+' · RMT errors M3/M4: '+(s.txFailMotor||[]).slice(2,4).join(' / ')+' · Busy: '+s.txBusy;
  if(s.ms!==lastMs){if(lastMs!==null&&s.ms<lastMs)history=[];lastMs=s.ms;history.push(s);if(history.length>3000)history.shift();drawAll()}
}
function plot(id,series,minSpan){
  const c=$(id),r=c.getBoundingClientRect(),d=devicePixelRatio||1;c.width=Math.max(1,r.width*d);c.height=Math.max(1,r.height*d);
  const x=c.getContext('2d');x.scale(d,d);const L=45,R=r.width-10,T=10,B=r.height-23,data=history.slice(-300);
  const values=data.flatMap(p=>series.map(s=>s.get(p))).filter(Number.isFinite);
  let lo=Math.min(0,...values),hi=Math.max(minSpan,...values);
  if(id==='cv'&&values.length){lo=Math.max(0,Math.min(...values)-.3);hi=Math.max(lo+.6,Math.max(...values)+.3)}
  x.font='11px system-ui';x.strokeStyle='#394137';x.fillStyle='#a6afa0';
  for(let i=0;i<5;i++){let y=T+(B-T)*i/4;x.beginPath();x.moveTo(L,y);x.lineTo(R,y);x.stroke();x.fillText((hi-(hi-lo)*i/4).toFixed(id==='ct'?0:1),2,y+4)}
  if(!values.length){x.fillText('Немає даних',L+10,r.height/2);return}
  const t0=data[0].ms,t1=data[data.length-1].ms;
  for(const s of series){x.strokeStyle=s.color;x.lineWidth=1.6;x.beginPath();let started=false;for(const p of data){const v=s.get(p);if(!Number.isFinite(v)){started=false;continue}const xx=L+(R-L)*(p.ms-t0)/Math.max(1,t1-t0),yy=B-(B-T)*(v-lo)/(hi-lo);if(started)x.lineTo(xx,yy);else{x.moveTo(xx,yy);started=true}}x.stroke()}
  x.fillText('-'+((t1-t0)/1000).toFixed(1)+' с',L,B+16);x.fillText('зараз',R-32,B+16)
}
function drawAll(){plot('ca',[{get:p=>p.a,color:'#d9ad64'}],1);plot('cv',[{get:p=>p.v,color:'#99c583'}],1);plot('cw',[{get:p=>p.w,color:'#73b6dc'}],1);plot('ct',[{get:p=>p.actual[2],color:'#73b6dc'},{get:p=>p.actual[3],color:'#c394df'}],100)}
async function poll(){if(pollBusy)return;pollBusy=true;const e=epoch;try{const s=await request(mine?'state?id='+encodeURIComponent(client):'state');if(e===epoch&&!arming)display(s)}catch(err){if(e===epoch&&!arming){release();active=false;controls();$('arm').disabled=true;$('status').textContent='НЕМАЄ ЗВ’ЯЗКУ';note(err.message)}}finally{pollBusy=false}}
window.addEventListener('resize',drawAll);poll();setInterval(poll,200);setInterval(pulse,150);drawAll();
</script></html>
)ESCUI";
