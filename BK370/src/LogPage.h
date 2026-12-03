#pragma once

namespace bk370 {
constexpr char LOG_HTML[] = R"HTML(
<!doctype html><html lang="uk"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Журнал BK370</title>
<style>
body{background:#171D19;color:#F2EDE3;font:1rem system-ui;margin:0;padding:clamp(12px,3vw,28px)}
main{max-width:1180px;margin:auto}
header{display:flex;flex-wrap:wrap;align-items:baseline;justify-content:space-between;gap:12px}
h1,h2{margin:0}a{color:#D99A50}p{color:#BAC2B2}
.terminal{border:1px solid #536153;border-radius:10px;overflow:hidden;background:#171D19}
.terminalBar{padding:8px 14px;background:#465649;color:#F2EDE3;font:.84rem Consolas,monospace}
pre{height:clamp(220px,67vh,720px);overflow:auto;margin:0;padding:14px;white-space:pre-wrap;overflow-wrap:anywhere;color:#F2EDE3;font:.84rem/1.45 Consolas,monospace}
body.withPower pre{height:clamp(210px,42vh,500px)}
.power{margin-bottom:18px;border:1px solid #536153;border-radius:10px;padding:14px;background:#29332B}
.power header{align-items:center}
select{padding:6px 9px;color:inherit;background:#465649;border:1px solid #536153;border-radius:6px;font:inherit}
.charts{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px;margin-top:14px}
.chart{min-width:0;padding:10px;border:1px solid #536153;border-radius:8px}
.chart-current{grid-column:1/-1}
.chart h3{margin:0;font-size:.93rem}
.chart p{margin:.45rem 0;font-size:.84rem;font-variant-numeric:tabular-nums}
canvas{display:block;width:100%;height:clamp(145px,24vh,230px);touch-action:pan-y;cursor:crosshair}
#currentPlot{height:clamp(245px,39vh,390px)}
.plot{position:relative}
.plot.dragging canvas{cursor:grabbing}
.crosshair{position:absolute;top:12px;bottom:27px;border-left:1px dashed #BAC2B2;pointer-events:none}
.plotValue{position:absolute;top:10px;max-width:calc(100% - 8px);border:1px solid #536153;border-radius:6px;background:#171D19;color:#F2EDE3;padding:5px 8px;font-size:.8rem;line-height:1.4;font-variant-numeric:tabular-nums;pointer-events:none}
.timelineControls{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin-top:12px}
.timelineControls button{color:inherit;background:#465649;border:1px solid #536153;border-radius:6px;padding:7px 10px;min-height:40px;font:inherit}
#viewPeriod{font-size:.84rem;color:#BAC2B2;font-variant-numeric:tabular-nums}
#quality{color:#ffd490}
@media(max-width:660px){.charts{grid-template-columns:1fr}}

.net{margin:0 0 18px;padding:14px;border:1px solid #536153;border-radius:10px;background:#29332B}.net summary{cursor:pointer;font-size:1.05rem;font-weight:750;padding:8px 0;min-height:44px}.netGrid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px;margin:12px 0}.netMetric{border:1px solid #536153;border-radius:8px;padding:10px;min-width:0}.netMetric small{display:block;color:#BAC2B2}.netMetric strong{font-size:1.2rem;font-variant-numeric:tabular-nums;overflow-wrap:anywhere}.net canvas{height:180px;cursor:default}.netEvents{max-height:230px;overflow:auto;font-size:.85rem;line-height:1.6;overflow-wrap:anywhere}.netEvents div{border-top:1px solid #536153;padding:5px 0}.net button{min-height:44px;padding:8px 12px;border:1px solid #536153;border-radius:8px;color:inherit;background:#465649;font:inherit}.net p{font-size:.85rem}.netControls{display:flex;gap:12px;align-items:center;flex-wrap:wrap}
</style>
<main><header><h1>Журнал BK370</h1><a href="/">Керування</a></header>
<p id="state" role="status">Очікування даних ESP32…</p>
<section id="power" class="power" hidden>
 <header><h2>Телеметрія каретки</h2>
  <select id="carriage" aria-label="Каретка"><option value="0">BK1</option><option value="1">BK2</option></select>
 </header>
 <div class="timelineControls"><button id="live" type="button">Пауза</button><span id="viewPeriod"></span></div>
 <p id="runSummary" style="white-space:pre-line;font-weight:650;line-height:1.55" hidden></p>
 <div class="charts">
  <section class="chart chart-current" id="pwmSection">
   <h3>Командний ШІМ M1 / M2</h3><p id="pwmValues">Очікування даних…</p>
   <div class="plot"><canvas id="pwmPlot" tabindex="0" aria-label="Командний ШІМ моторів. Стрілки гортатимуть історію."></canvas><i class="crosshair" hidden></i><output class="plotValue" hidden></output></div>
   <p>M1 — блакитна лінія, M2 — жовта пунктирна. + вправо, − вліво, 0 — команда зупинки. Це командний PWM, не фізичний вимір GPIO.</p>
  </section>
  <section class="chart chart-current" id="speedSection">
   <h3>Задана та фактична швидкість коліс</h3><p id="speedValues">Очікування даних…</p>
   <div class="plot"><canvas id="speedPlot" tabindex="0" aria-label="Швидкість коліс, км/год"></canvas><i class="crosshair" hidden></i><output class="plotValue" hidden></output></div>
   <p>M1 — блакитна, M2 — жовта, ціль — зелена. Швидкість за енкодерами, не незалежний вимір переміщення.</p>
  </section>
  <section class="chart chart-current" id="currentSection">
   <h3>Сумарний струм каретки</h3><p id="values">Очікування вимірів…</p>
   <p id="quality" hidden>Датчик досяг межі вимірювання. Справжній пік може бути вищим.</p>
   <p id="axisOverflow" hidden>Є виміри понад 10 А: графік обмежено шкалою, числові дані збережено.</p>
   <div class="plot"><canvas id="currentPlot" tabindex="0" aria-label="Струм. Стрілки гортатимуть історію. End повертає до нових даних."></canvas><i class="crosshair" hidden></i><output class="plotValue" hidden></output></div>
   <p>Середній струм — бірюзова лінія. Пік інтервалу — помаранчева. Автомасштаб до 10 А; значення понад шкалу залишаються у вимірах.</p>
  </section>
  <section class="chart" id="voltageSection">
   <h3 id="voltageTitle">Напруга</h3><p id="voltageValue">—</p>
   <div class="plot"><canvas id="voltagePlot" tabindex="0" aria-label="Напруга. Стрілки гортатимуть історію. End повертає до нових даних."></canvas><i class="crosshair" hidden></i><output class="plotValue" hidden></output></div>
  </section>
  <section class="chart" id="chargeSection">
   <h3>Заряд батареї</h3><p id="chargeValue">—</p>
   <div class="plot"><canvas id="chargePlot" tabindex="0" aria-label="Заряд батареї. Стрілки гортатимуть історію. End повертає до нових даних."></canvas><i class="crosshair" hidden></i><output class="plotValue" hidden></output></div>
  </section>
 </div>
</section>
<details id="networkLog" class="net"><summary>Зв’язок · Wi-Fi / ESP-NOW / WebSocket</summary>
<p id="netState" role="status">Відкрийте для перегляду історії.</p><div class="netGrid" id="netMetrics"></div>
<h3>Рівень сигналу, dBm</h3><canvas id="netRssi" aria-label="Історія RSSI"></canvas><p>Бурштиновий — Wi-Fi BK1 → роутер (STA); піщаний — прийняті ESP-NOW пакети BK2 → BK1. Пропуски не домальовуються.</p>
<h3>Максимальні паузи ESP32, мс</h3><canvas id="netGaps" aria-label="Максимальні паузи циклу та broadcast"></canvas><p>Накопичені максимуми від запуску: цикл — бурштиновий, broadcast — піщаний. Це не затримка браузера.</p>
<div class="netControls"><button id="netCsv" type="button">Експорт CSV</button><a href="/network">Живий тест HTTP / WebSocket</a></div>
<h3>Зміни зв’язку</h3><div id="netEvents" class="netEvents"></div><p>1 вимір/с, до 10 хвилин у RAM. Лічильники від запуску; кілька подій за секунду можуть бути об’єднані. У режимі AP RSSI роутера відсутній. HTTP RTT цієї вкладки вимірюється лише під час перегляду; інтервали кадрів WebSocket доступні у живому тесті.</p></details>
<section class="terminal" aria-label="Консоль ESP32">
 <div class="terminalBar">Рух і серво · BK1 / BK2</div>
 <pre id="log" aria-label="Події кареток" tabindex="0"></pre>
</section></main>
<script>
const out=document.getElementById("log"),state=document.getElementById("state");
const byId=id=>document.getElementById(id);
const power=byId("power"),carriage=byId("carriage");
const history=[[],[]], pwmHistory=[[],[]], charts=[
 {id:"pwmPlot",unit:"%",pwm:true,series:[[2,"#E3AE70"],[3,"#D9D3BA"]]},
 {id:"currentPlot",unit:"А",series:[[2,"#A6C96D"],[3,"#D99A50"]]},
 {id:"voltagePlot",unit:"В",series:[[4,"#E3AE70"]]},
 {id:"chargePlot",unit:"%",series:[[7,"#A3E635"]]},
 {id:"speedPlot",unit:"км/год",wheelSpeed:true,series:[[6,"#E3AE70"],[7,"#D9D3BA"],[8,"#A6C96D"]]}
];
const windowMs=60000, isNumber=Number.isFinite, currentAxisMax=10;
const live=byId("live");
let cursor=0,session=0,powerCursor=0,pwmCursor=0,inaMask=0,pwmMask=0,viewEnd=null,runs=[];
function formatRun(r){
 if(!r?.seen)return "";
 const num=(v,d=1)=>Number.isFinite(v)?v.toFixed(d):"—";
 const lines=[r.active?"ПОТОЧНИЙ ЗАПУСК":"ОСТАННІЙ ЗАПУСК"+(r.incomplete?" · дані неповні":""),
  "Макс. середня швидкість коліс: "+num(r.peakKmh,2)+" км/год · ціль у цей момент: "+num(Math.abs(r.goalAtPeak),2)+" км/год",
  "Макс. ціль профілю: "+num(r.peakGoal,2)+" км/год · тривалість: "+num(r.elapsed/1000,1)+" с · виміри: "+(r.samples??0)];
 for(const [i,w] of (r.wheels||[]).entries()){
  const reserve=Number.isFinite(w.capAtPeak)&&Number.isFinite(w.pwmAtPeak)?Math.max(0,w.capAtPeak-Math.abs(w.pwmAtPeak)):NaN;
  lines.push("M"+(i+1)+" · "+num(Math.abs(w.speedAtPeak),2)+" км/год · "+num(Math.abs(w.rpmAtPeak),0)+" об/хв · PWM "+num(Math.abs(w.pwmAtPeak))+"% / "+num(w.capAtPeak)+"% · запас "+num(reserve)+" п.п.");
  lines.push("    Піки M"+(i+1)+": "+num(w.peakKmh,2)+" км/год · "+num(w.peakRpm,0)+" об/хв · PWM "+num(w.peakPwm)+"% · до "+num(w.peakUse)+"% доступного діапазону");
 }
 if(Number.isFinite(r.peakA))lines.push("Пік струму: "+num(r.peakA,2)+" А"+(r.clipped?" (насичення; фактичний пік може бути більшим)":""));
 if(r.fault)lines.push("Завершення з помилкою"+(r.faultMotor?" M"+r.faultMotor:""));
 if(Number.isFinite(r.peakAt))lines.push("Час максимуму: "+num(r.peakAt/1000,1)+" с від запуску ESP32");
 lines.push("PWM і швидкість у момент спільного максимуму; піки окремих коліс можуть бути в інший час.");
 return lines.join("\n");
}

const amps=value=>isNumber(value)?value.toFixed(2)+" А":"—";
const pwmText=v=>isNumber(v)?(v>0?"+":"")+v.toFixed(1)+"%":"—";
const faultNames=["", "Енкодер", "Запис PWM", "Немає відліків", "Зворотний знак", "Розбіжність коліс", "Межа троса"];
const pwmSummary=row=>row?"M1 "+pwmText(row[2])+" · M2 "+pwmText(row[3])+(row[4]?" · "+(faultNames[row[4]]||"Помилка")+(row[5]?" M"+row[5]:""):""):"Очікування даних…";
const kmh=v=>isNumber(v)?v.toFixed(2)+" км/год":"—";
const speedSummary=row=>row?"M1 "+kmh(row[6])+" · M2 "+kmh(row[7])+" · ціль "+kmh(row[8]):"Очікування даних…";
// Both histories share the main ESP32 timeline.
function pointsForSource(){
 const id=Number(carriage.value),a=history[id],b=pwmHistory[id];
 const edges=[a[0],b[0],a.at(-1),b.at(-1)].filter(Boolean).sort((x,y)=>x[0]-y[0]);
 return edges;
}
function time(ms,precise=false){
 const sec=Math.floor(Math.max(0,ms)/1000), minutes=Math.floor(sec/60);
 const seconds=String(sec%60).padStart(2,"0");
 const clock=minutes>=60?Math.floor(minutes/60)+":"+String(minutes%60).padStart(2,"0")+":"+seconds:minutes+":"+seconds;
 return precise?clock+","+Math.floor(ms%1000/100):clock;
}
function clampEnd(at,points){
 const first=points[0]?.[0]??0,last=points.at(-1)?.[0]??0;
 return Math.max(Math.min(last,first+windowMs),Math.min(last,at));
}
function indexAt(points,at){
 let low=0,high=points.length;
 while(low<high){const middle=Math.floor((low+high)/2);if(points[middle][0]<at)low=middle+1;else high=middle}
 return low;
}
function drawPower(){
 if(power.hidden)return;
 const points=pointsForSource();
 const end=viewEnd??points.at(-1)?.[0]??0;
 const start=Math.max(0,end-windowMs);
 const id=Number(carriage.value),powerPoints=history[id],pwmPoints=pwmHistory[id];
 const runText=formatRun(runs[id]);
 byId("runSummary").hidden=!runText;
 byId("runSummary").textContent=runText+(runText?"\nПідсумок поточного/останнього запуску незалежно від вікна графіка.":"");
 byId("pwmSection").hidden=!(pwmMask&(1<<id));
 byId("speedSection").hidden=!(pwmMask&(1<<id));
 for(const name of ["currentSection","voltageSection","chargeSection"])byId(name).hidden=!(inaMask&(1<<id));
 const inView=rows=>rows.slice(indexAt(rows,start),indexAt(rows,end+1));
 const visible=inView(powerPoints),pwmVisible=inView(pwmPoints),last=visible.at(-1);
 byId("pwmValues").textContent=pwmSummary(pwmVisible.at(-1));
 byId("speedValues").textContent=speedSummary(pwmVisible.at(-1));
 const batteryFeed=Boolean(last&&last[6]&16);
 live.textContent=viewEnd===null?"Пауза":"До нових даних";
 live.disabled=!points.length;
 byId("viewPeriod").textContent=(viewEnd===null?"Наживо":"Історія")+" · "+time(start)+"–"+time(end)+" від запуску";
 byId("values").textContent=last?
   "Середній струм "+amps(last[2])+" · Пік інтервалу "+amps(last[3])+" · Пусковий пік (500 мс) "+amps(last[5]):
   "Очікування вимірів…";
 byId("quality").hidden=!last||!(last[6]&10);
 byId("axisOverflow").hidden=!visible.some(row=>[row[2],row[3]].some(v=>isNumber(v)&&v>currentAxisMax));
 byId("voltageTitle").textContent=batteryFeed?"Напруга батареї":"Напруга шини живлення";
 byId("voltageValue").textContent=isNumber(last?.[4])?last[4].toFixed(2)+" В":"—";
 byId("chargeValue").textContent=isNumber(last?.[7])?"≈ "+last[7].toFixed(0)+"% за напругою":
   last&&!batteryFeed?"Недоступно без вимірювання напруги батареї":"—";
 for(const chart of charts)drawPlot(chart,(chart.pwm||chart.wheelSpeed)?pwmVisible:visible,start,end);
}
function drawPlot(chart,points,start,end){
 const {canvas,series,unit}=chart;
 const width=canvas.clientWidth,height=canvas.clientHeight,dpr=devicePixelRatio||1;
 if(width<80||height<60)return;
 const w=Math.round(width*dpr),h=Math.round(height*dpr);
 if(canvas.width!==w)canvas.width=w;
 if(canvas.height!==h)canvas.height=h;
 const ctx=canvas.getContext("2d");
 ctx.setTransform(dpr,0,0,dpr,0,0);
 ctx.clearRect(0,0,width,height);
 ctx.textAlign="left";
 const left=51,right=width-12,top=12,bottom=height-27;
 const samples=points.flatMap(row=>series.map(([column])=>row[column])).filter(isNumber);
 chart.axis=null;
 if(!samples.length){
  ctx.fillStyle="#BAC2B2";ctx.font="13px system-ui";ctx.fillText("Даних для графіка ще немає",left,35);
  inspect(chart);return;
 }
 const span=Math.max(1000,end-start);
 const isCurrent=unit==="А", low=Math.min(...samples),high=Math.max(...samples);
 const min=chart.pwm?-100:chart.wheelSpeed?Math.min(0,Math.floor(low)):unit==="В"?Math.floor(low-.1):isCurrent?Math.min(0,Math.floor(low*2)/2):0;
 const max=unit==="%"?100:isCurrent?Math.min(currentAxisMax,Math.max(min+1,Math.ceil(high*2)/2)):Math.max(min+1,Math.ceil(high+.1));
 const divisions=chart.pwm?8:isCurrent?Math.round((max-min)*2):4;
 const x=at=>left+(at-start)/span*(right-left);
 const y=value=>bottom-(value-min)/(max-min)*(bottom-top);
 ctx.font="11px system-ui";
 for(let i=0;i<=divisions;i++){
  const value=min+(max-min)*i/divisions,row=y(value);
  ctx.strokeStyle="#536153";ctx.beginPath();ctx.moveTo(left,row);ctx.lineTo(right,row);ctx.stroke();
  if(i%Math.max(1,Math.ceil(divisions*11/(bottom-top)))===0){
   ctx.fillStyle="#BAC2B2";ctx.fillText(value.toFixed(unit==="%"?0:1)+" "+unit,2,row+4);
  }
 }
 ctx.fillStyle="#BAC2B2";
 ctx.fillText(time(start),left,height-5);
 ctx.textAlign="right";ctx.fillText(time(end),right,height-5);
 ctx.save();ctx.beginPath();ctx.rect(left,top,right-left+1,bottom-top+1);ctx.clip();
 for(const [column,color] of series){
  ctx.strokeStyle=color;ctx.lineWidth=1.5;ctx.setLineDash((chart.pwm&&column===3)||(chart.wheelSpeed&&column===7)?[5,4]:chart.wheelSpeed&&column===8?[2,3]:[]);ctx.beginPath();
  let prev=null;
  for(const row of points){
   if(!isNumber(row[column])){prev=null;continue;}
   if(prev===null||row[0]-prev>500){
    ctx.moveTo(x(row[0]),y(row[column]));ctx.lineTo(x(row[0])+1,y(row[column]));
   }else ctx.lineTo(x(row[0]),y(row[column]));
   prev=row[0];
  }
  ctx.stroke();
 }
 ctx.setLineDash([]);ctx.restore();
 chart.axis={left,right,start,end,span,x,points:points.filter(row=>series.some(([column])=>isNumber(row[column])))};
 inspect(chart);
}
function inspect(chart){
 const {at,axis,tip,line}=chart;
 const rows=axis?.points;
 if(at===null||!rows?.length||at<axis.start||at>axis.end){tip.hidden=line.hidden=true;return;}
 const index=indexAt(rows,at);
 const before=rows[index-1],after=rows[index];
 const row=before&&(!after||at-before[0]<after[0]-at)?before:after;
 const value=chart.pwm?pwmSummary(row):chart.wheelSpeed?speedSummary(row):chart.unit==="А"?
   "Середній "+amps(row[2])+" · Пік "+amps(row[3])+(isNumber(row[5])?" · Пуск "+amps(row[5]):""):
   row[chart.series[0][0]].toFixed(chart.unit==="%"?1:2)+" "+chart.unit;
 tip.textContent=time(row[0],true)+" · "+value;
 line.hidden=tip.hidden=false;
 const px=axis.x(row[0]);
 line.style.left=px+"px";
 tip.style.left=Math.max(4,Math.min(px+7,chart.canvas.clientWidth-tip.offsetWidth-4))+"px";
}
function holdAt(end){
 viewEnd=clampEnd(end,pointsForSource());
 drawPower();
}
function showLive(){
 viewEnd=null;
 for(const chart of charts)chart.at=null;
 drawPower();
}
live.addEventListener("click",()=>{
 if(viewEnd===null)holdAt(pointsForSource().at(-1)?.[0]??0);
 else showLive();
});
for(const chart of charts){
 const canvas=chart.canvas=byId(chart.id),plot=canvas.parentElement;
 chart.tip=plot.querySelector(".plotValue");
 chart.line=plot.querySelector(".crosshair");
 chart.at=null;
 let drag=null;
 function pick(event){
  if(!chart.axis)return;
  const {left,right,span,start,end}=chart.axis;
  const x=event.clientX-canvas.getBoundingClientRect().left;
  chart.at=Math.min(end,start+Math.max(0,Math.min(1,(x-left)/(right-left)))*span);
  inspect(chart);
 }
 canvas.addEventListener("pointerdown",event=>{
  if(event.button!==0||!chart.axis)return;
  const {right,left,end,span}=chart.axis;
  drag={x:event.clientX,end,msPerPixel:span/(right-left),moved:false};
  canvas.setPointerCapture(event.pointerId);
  pick(event);
 });
 canvas.addEventListener("pointermove",event=>{
  if(!drag){pick(event);return;}
  const delta=event.clientX-drag.x;
  if(!drag.moved&&Math.abs(delta)<4)return;
  drag.moved=true;chart.at=null;
  plot.classList.add("dragging");
  holdAt(drag.end+delta*drag.msPerPixel);
 });
 function release(){drag=null;plot.classList.remove("dragging");}
 canvas.addEventListener("pointerup",release);
 canvas.addEventListener("lostpointercapture",release);
 canvas.addEventListener("pointercancel",release);
 canvas.addEventListener("pointerleave",event=>{if(!drag&&event.pointerType!=="touch"){chart.at=null;inspect(chart)}});
 canvas.addEventListener("wheel",event=>{
  const delta=event.deltaX||(event.shiftKey?event.deltaY:0);
  if(!chart.axis||!delta)return;
  event.preventDefault();
  chart.at=null;
  holdAt(chart.axis.end+delta*chart.axis.span/(chart.axis.right-chart.axis.left));
 },{passive:false});
 canvas.addEventListener("keydown",event=>{
  if(!chart.axis||!["ArrowLeft","ArrowRight","Home","End"].includes(event.key))return;
  event.preventDefault();chart.at=null;
  if(event.key==="End")showLive();
  else holdAt(event.key==="Home"?0:chart.axis.end+(event.key==="ArrowLeft"?-5000:5000));
 });
}
function updatePower(data){
 if(data.powerGap)history.forEach(points=>points.length=0);
 if(data.pwmGap)pwmHistory.forEach(points=>points.length=0);
 const inaSources=Number(data.inaSources)||0,pwmSources=Number(data.pwmSources)||0,sources=inaSources|pwmSources;
 power.hidden=!sources;
 document.body.classList.toggle("withPower",Boolean(sources));
 if(!sources)return;
 carriage.hidden=sources===1||sources===2;
 const current=Number(carriage.value);
 for(let id=0;id<2;id++)carriage.options[id].disabled=!(sources&(1<<id));
 if(!(sources&(1<<current)))carriage.value=sources&1?"0":"1";
 inaMask=inaSources;pwmMask=pwmSources;
 runs=data.runs||[];
 for(const row of data.power||[]){
  const points=history[row[1]];
  if(points)points.push(row);
 }
 for(const row of data.pwm||[]){
  const points=pwmHistory[row[1]];
  if(points)points.push(row);
 }
 for(const points of history)if(points.length>1280)points.splice(0,points.length-1280);
 for(const points of pwmHistory)if(points.length>1600)points.splice(0,points.length-1600);
 powerCursor=Number(data.powerCursor)||0;
 pwmCursor=Number(data.pwmCursor)||0;
 drawPower();
}
carriage.addEventListener("change",()=>{for(const chart of charts)chart.at=null;drawPower()});
addEventListener("resize",drawPower);
async function poll(){
 let delay=1500;
 if(document.hidden){setTimeout(poll,3000);return;}
 const controller=new AbortController();
 const deadline=setTimeout(()=>controller.abort(),5000);
 const started=performance.now();
 const net=window.bkNetworkHistory;
 const extra=net?.query(session)||"";
 try{
  const reply=await fetch("/logs/events?after="+cursor+"&boot="+session+"&powerAfter="+powerCursor+"&pwmAfter="+pwmCursor+extra,{cache:"no-store",signal:controller.signal});
  if(!reply.ok)throw new Error();
  const data=await reply.json();
  if(session&&session!==data.boot){
   out.textContent="";
   history[0].length=history[1].length=pwmHistory[0].length=pwmHistory[1].length=0;
   powerCursor=pwmCursor=0;
   showLive();
  }
  session=data.boot;cursor=data.cursor;
  if(data.eventGap)out.textContent="[Журнал] Старі події вийшли за межі кільцевого буфера.\n";
  if(data.lines.length){
   const atBottom=out.scrollTop+out.clientHeight>=out.scrollHeight-20;
   out.textContent=(out.textContent+data.lines.join("\n")+"\n").slice(-32000);
   if(atBottom)out.scrollTop=out.scrollHeight;
  }
  updatePower(data);
  if(data.network)net?.accept(data.network,Math.round(performance.now()-started));
  const pending=data.powerPending||data.pwmPending||data.eventPending||data.network?.pending;
  if(pending)delay=750;
  state.textContent=pending?"На зв’язку · довантаження історії…":"На зв’язку · лише нові записи";
 }catch{delay=3000;if(extra)net?.error();state.textContent="Немає зв’язку з ESP32. Повторне підключення…";}
 finally{clearTimeout(deadline);setTimeout(poll,delay);}
}
poll();
</script><script>
(()=>{
const $=id=>document.getElementById(id), panel=$('networkLog');
let boot=0,cursor=0,rows=[],mode='',radio=false,requests=0,failures=0,rtt=null,maxRtt=0;
const names=['uptime_ms','wifi_rssi_dbm','espnow_rssi_dbm','wifi_up','radio_up','wifi_disconnects','got_ip','ws_opened','ws_closed','operator_timeouts','last_wifi_reason','max_loop_gap_ms','max_broadcast_gap_ms','free_heap','ws_clients','radio_age_ms'];
const fmt=v=>v==null?'—':String(v), time=t=>`${Math.floor(t/60000)}:${String(Math.floor(t/1000)%60).padStart(2,'0')}`;
function chart(id,indices,lo,hi){const c=$(id),w=c.clientWidth,h=c.clientHeight;if(!w||!h)return;const d=devicePixelRatio||1;c.width=w*d;c.height=h*d;const x=c.getContext('2d');x.scale(d,d);const L=43,R=w-10,T=10,B=h-24;x.font='11px system-ui';x.strokeStyle='#536153';x.fillStyle='#BAC2B2';for(let j=0;j<=4;j++){let y=T+(B-T)*j/4;x.beginPath();x.moveTo(L,y);x.lineTo(R,y);x.stroke();x.fillText(Math.round(hi-(hi-lo)*j/4),2,y+4)}if(!rows.length)return;const first=rows[0][0],last=rows.at(-1)[0],span=Math.max(1000,last-first);x.fillText(time(first),L,h-5);x.fillText(time(last),Math.max(L,R-40),h-5);indices.forEach((k,i)=>{x.strokeStyle=['#D99A50','#d9d3ba'][i];x.lineWidth=2;x.beginPath();let prev=null;for(const r of rows){const v=r[k];if(v==null||!Number.isFinite(v)){prev=null;continue}const px=L+(R-L)*(r[0]-first)/span,py=B-(B-T)*(Math.max(lo,Math.min(hi,v))-lo)/(hi-lo);if(prev==null||r[0]-prev>2200)x.moveTo(px,py);else x.lineTo(px,py);prev=r[0]}x.stroke()})}
function draw(){const r=rows.at(-1);if(!r)return;const fields=[['Wi-Fi BK1',r[3]?'Доступний':'Немає зв’язку'],['RSSI Wi-Fi',r[1]==null?'—':r[1]+' dBm'],['ESP-NOW BK2',radio?(r[4]?'Доступний':'Немає зв’язку'):'Не використовується'],['RSSI BK2',r[2]==null?'—':r[2]+' dBm'],['Розриви Wi-Fi',r[5]],['Отримання IP',r[6]],['WS відкрито / закрито',r[7]+' / '+r[8]],['WS клієнти',r[14]],['Таймаути оператора',r[9]],['Причина Wi-Fi (код)',r[10]],['Макс. цикл, мс',r[11]],['Макс. broadcast, мс',r[12]],['Вік пакета BK2, мс',r[15]],['Вільна RAM, байт',r[13]],['HTTP RTT цієї вкладки, мс',rtt],['Макс. HTTP RTT, мс',maxRtt],['HTTP успішно / помилок',requests+' / '+failures]];$('netMetrics').replaceChildren();for(const [k,v] of fields){const a=document.createElement('div'),b=document.createElement('small'),c=document.createElement('strong');a.className='netMetric';b.textContent=k;c.textContent=fmt(v);a.append(b,c);$('netMetrics').append(a)}const ev=[];for(let i=1;i<rows.length;i++){const a=rows[i-1],b=rows[i],messages=[];for(const [k,label] of [[3,'Wi-Fi'],[4,'ESP-NOW']])if(a[k]!==b[k]&&(k!==4||radio))messages.push(label+': '+(b[k]?'відновлено':'втрачено'));for(const [k,label] of [[5,'розриви Wi-Fi'],[6,'IP'],[7,'WS відкрито'],[8,'WS закрито'],[9,'таймаути оператора']])if(b[k]>a[k])messages.push(label+' +'+(b[k]-a[k])+(k===5?' (код '+b[10]+')':''));if(messages.length)ev.push(time(b[0])+' · '+messages.join(' · '))}$('netEvents').replaceChildren();for(const msg of ev.slice(-100).reverse()){const e=document.createElement('div');e.textContent=msg;$('netEvents').append(e)}if(!ev.length)$('netEvents').textContent='Змін у збереженому інтервалі немає.';chart('netRssi',[1,2],-100,-20);chart('netGaps',[11,12],0,Math.max(500,...rows.map(r=>Math.max(r[11],r[12]))));}
// The main log poll carries network history too; no second HTTP loop.
window.bkNetworkHistory={
 query(session){return panel.open?'&network=1&networkAfter='+(boot===session?cursor:0):''},
 accept(d,ms){rtt=ms;maxRtt=Math.max(maxRtt,rtt);requests++;if(boot!==d.boot||d.truncated)rows=[];boot=d.boot;cursor=d.cursor;mode=d.mode;radio=d.radio;rows.push(...d.rows);rows=rows.slice(-600);if(panel.open)draw();$('netState').textContent=`${mode} · ${rows.length} вимірів · запуск ${boot}`+(d.pending?' · отримання історії…':'')},
 error(){failures++;rtt=null;if(panel.open)draw();$('netState').textContent='Немає доступу до ESP32. Збережені показники можуть бути застарілими.'}
};
if(location.hash==='#networkLog')panel.open=true;
panel.addEventListener('toggle',()=>{if(panel.open)draw()});addEventListener('resize',()=>{if(panel.open)draw()});$('netCsv').addEventListener('click',()=>{const csv=[names.join(','),...rows.map(r=>r.map(v=>v??'').join(','))].join('\n');const u=URL.createObjectURL(new Blob([csv],{type:'text/csv;charset=utf-8'}));const a=document.createElement('a');a.href=u;a.download='bk370-network-'+boot+'.csv';a.click();setTimeout(()=>URL.revokeObjectURL(u),1000)});
})();
</script></html>
)HTML";
}
