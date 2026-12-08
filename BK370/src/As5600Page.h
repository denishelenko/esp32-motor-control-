#pragma once
#include <Arduino.h>
namespace bk370 {
constexpr char As5600Page[] PROGMEM=R"HTML(
<!doctype html><html lang="uk"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>BK370 · AS5600</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#171d19;color:#f2ede3;font:16px system-ui}main{max-width:950px;margin:auto;padding:16px}h1{font-size:1.5rem;margin:0}p{color:#bac2b2}section{border:1px solid #536153;border-radius:12px;padding:14px;margin:12px 0;background:#29332b}.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}.metric{border:1px solid #536153;border-radius:9px;padding:10px}.metric span{display:block;color:#bac2b2;font-size:.85rem}.metric strong{display:block;font-size:1.65rem;overflow-wrap:anywhere}button,input{font:inherit;border:1px solid #536153;border-radius:9px;color:inherit;background:#171d19;min-height:48px;padding:8px}button{cursor:pointer;font-weight:700}button:disabled{opacity:.5}.warn{color:#ffb58e}.ok{color:#8cd28a}svg{display:block;width:min(100%,250px);margin:auto}label{display:flex;align-items:center;justify-content:space-between;gap:8px;margin:8px 0}input{width:120px}small,footer{color:#bac2b2}#zero{width:100%;margin-top:10px;border-color:#d99a50}canvas{width:100%;height:130px;background:#171d19;border-radius:8px;margin-top:8px}
</style></head><body><main><h1>AS5600 · калібрування колеса</h1><p>I²C1 · SDA 10 · SCL 11 · 0x36 · ручний тест</p><p id="status" role="status">Підключення…</p>
<section><svg viewBox="0 0 220 220"><circle cx="110" cy="110" r="95" fill="#171d19" stroke="#647365" stroke-width="2"/><circle cx="110" cy="110" r="75" fill="none" stroke="#536153"/><g fill="#bac2b2" text-anchor="middle" font-size="12"><text x="110" y="12">0°</text><text x="207" y="115">90°</text><text x="110" y="218">180°</text><text x="13" y="115">270°</text></g><path id="needle" d="M110 110V30" stroke="#d99a50" stroke-width="5" stroke-linecap="round"/><circle cx="110" cy="110" r="5" fill="#d99a50"/><text id="angle" x="110" y="145" text-anchor="middle" fill="#f2ede3" font-size="19">—</text></svg><div class="grid">
<div class="metric"><span>RAW ANGLE</span><strong id="raw">—</strong></div><div class="metric"><span>Тіки від нуля (зі знаком)</span><strong id="ticks">—</strong></div><div class="metric"><span>Обертів від нуля</span><strong id="turns">—</strong></div><div class="metric"><span>Остання зміна, тіків</span><strong id="delta">—</strong></div><div class="metric"><span>M1, тіків від нуля</span><strong id="m1">—</strong></div><div class="metric"><span>M2, тіків від нуля</span><strong id="m2">—</strong></div></div><button id="zero" disabled>Обнулити вимірювання</button><small>Нуль програмний. Після втрати даних обнуліть повторно.</small><canvas id="graph" width="800" height="130" aria-label="Графік накопичених тіків"></canvas><small id="range"></small></section>
<section><label>Діаметр колеса, мм <input id="diameter" type="number" min="1" max="1000" step=".1" value="70"></label><label>Фактичні ручні оберти <input id="manualTurns" type="number" min=".01" max="1000" step=".01" value="1"></label><div class="grid"><div class="metric"><span>Оцінка шляху, мм (1:1)</span><strong id="distance">—</strong></div><div class="metric"><span>Виміряно тіків / оберт</span><strong id="perTurn">—</strong></div></div><p id="diag"></p></section><footer>Приводи не керуються цією прошивкою. Від'єднайте силове живлення моторів та обертайте колесо вручну. Рахунок багатьох обертів потребує менше половини оберту між сусідніми вимірами.</footer></main>
<script>
const $=id=>document.getElementById(id);
let last=null,origin=null,points=[],lastReceived=0;
const fields=['raw','ticks','turns','delta','m1','m2','distance','perTurn','angle'];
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
 last=s;const valid=s.valid&&s.ageMs<=50;
 if(origin&&(origin.boot!==s.boot||origin.epoch!==s.epoch||!valid))clearOrigin();
 $('status').className=valid?'ok':'warn';
 $('status').textContent=!s.busReady?'Шина не запустилась':!s.ioOk?'AS5600 не відповідає':!s.magnet?'Магніт не виявлено':s.weak?'Магніт слабкий':s.strong?'Магніт надто сильний':!valid?'Дані застаріли':'Магніт і I²C — OK';
 $('zero').disabled=!valid;
 const angle=s.raw*360/4096;
 $('raw').textContent=valid?s.raw:'—';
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
 $('diag').textContent='Зразків: '+s.samples+' · Помилок I²C: '+s.errors+' · Розривів відліку: '+s.gaps+' · Вік: '+s.ageMs+' мс';
 if(append&&t!==null){points.push(t);if(points.length>200)points.shift();}
 draw();
}
$('zero').onclick=()=>{if(last&&last.valid&&last.ageMs<=50&&performance.now()-lastReceived<400){origin={...last};points=[0];display(last)}};
$('diameter').oninput=$('manualTurns').oninput=()=>{if(last)display(last)};
async function poll(){
 const ac=new AbortController(),timeout=setTimeout(()=>ac.abort(),1500);
 try{const r=await fetch('/encoder/status',{cache:'no-store',signal:ac.signal});if(!r.ok)throw Error('HTTP');const s=await r.json();lastReceived=performance.now();display(s,true)}
 catch(e){clearOrigin();last=null;$('status').textContent='Немає зв’язку з ESP32. Повторно обнуліть вимірювання.';$('status').className='warn';$('zero').disabled=true;fields.forEach(k=>$(k).textContent='—');$('needle').style.opacity='0';draw();}
 finally{clearTimeout(timeout);setTimeout(poll,100);}
}
poll();
</script></body></html>
)HTML";
}
