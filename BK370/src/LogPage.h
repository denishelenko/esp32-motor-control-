#pragma once

namespace bk370 {
constexpr char LOG_HTML[] = R"HTML(
<!doctype html><html lang="uk"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Журнал BK370</title>
<style>
body{background:#14191d;color:#e8eef1;font:1rem system-ui;margin:0;padding:clamp(12px,3vw,28px)}
main{max-width:1180px;margin:auto}
header{display:flex;flex-wrap:wrap;align-items:baseline;justify-content:space-between;gap:12px}
h1,h2{margin:0}a{color:#a8d8fe}p{color:#aebec7}
.terminal{border:1px solid #3c5059;border-radius:10px;overflow:hidden;background:#080e11}
.terminalBar{padding:8px 14px;background:#202b31;color:#d3e1e7;font:.84rem Consolas,monospace}
pre{height:clamp(220px,67vh,720px);overflow:auto;margin:0;padding:14px;white-space:pre-wrap;overflow-wrap:anywhere;color:#9de5bc;font:.84rem/1.45 Consolas,monospace}
body.withPower pre{height:clamp(210px,42vh,500px)}
.power{margin-bottom:18px;border:1px solid #3c5059;border-radius:10px;padding:14px;background:#1c252b}
.power header{align-items:center}
select{padding:6px 9px;color:inherit;background:#26363f;border:1px solid #59717e;border-radius:6px;font:inherit}
.charts{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px;margin-top:14px}
.chart{min-width:0;padding:10px;border:1px solid #3c5059;border-radius:8px}
.chart-current{grid-column:1/-1}
.chart h3{margin:0;font-size:.93rem}
.chart p{margin:.45rem 0;font-size:.84rem;font-variant-numeric:tabular-nums}
canvas{display:block;width:100%;height:clamp(145px,24vh,230px);touch-action:pan-y;cursor:crosshair}
#currentPlot{height:clamp(245px,39vh,390px)}
.plot{position:relative}
.plot.dragging canvas{cursor:grabbing}
.crosshair{position:absolute;top:12px;bottom:27px;border-left:1px dashed #aac3cf;pointer-events:none}
.plotValue{position:absolute;top:10px;max-width:calc(100% - 8px);border:1px solid #59717e;border-radius:6px;background:#14191d;color:#e8eef1;padding:5px 8px;font-size:.8rem;line-height:1.4;font-variant-numeric:tabular-nums;pointer-events:none}
.timelineControls{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin-top:12px}
.timelineControls button{color:inherit;background:#26363f;border:1px solid #59717e;border-radius:6px;padding:7px 10px;min-height:40px;font:inherit}
#viewPeriod{font-size:.84rem;color:#bdcad0;font-variant-numeric:tabular-nums}
#quality{color:#ffd490}
@media(max-width:660px){.charts{grid-template-columns:1fr}}
</style>
<main><header><h1>Журнал BK370</h1><a href="/">Керування</a></header>
<p id="state" role="status">Очікування даних ESP32…</p>
<section id="power" class="power" hidden>
 <header><h2>INA226 · живлення каретки</h2>
  <select id="carriage" aria-label="Каретка"><option value="0">BK1</option><option value="1">BK2</option></select>
 </header>
 <div class="timelineControls"><button id="live" type="button">Пауза</button><span id="viewPeriod"></span></div>
 <div class="charts">
  <section class="chart chart-current">
   <h3>Сумарний струм каретки</h3><p id="values">Очікування вимірів…</p>
   <p id="quality" hidden>Датчик досяг межі вимірювання. Справжній пік може бути вищим.</p>
   <div class="plot"><canvas id="currentPlot" tabindex="0" aria-label="Струм. Стрілки гортатимуть історію. End повертає до нових даних."></canvas><i class="crosshair" hidden></i><output class="plotValue" hidden></output></div>
   <p>Середній струм — бірюзова лінія. Пік інтервалу — помаранчева.</p>
  </section>
  <section class="chart">
   <h3 id="voltageTitle">Напруга</h3><p id="voltageValue">—</p>
   <div class="plot"><canvas id="voltagePlot" tabindex="0" aria-label="Напруга. Стрілки гортатимуть історію. End повертає до нових даних."></canvas><i class="crosshair" hidden></i><output class="plotValue" hidden></output></div>
  </section>
  <section class="chart">
   <h3>Заряд батареї</h3><p id="chargeValue">—</p>
   <div class="plot"><canvas id="chargePlot" tabindex="0" aria-label="Заряд батареї. Стрілки гортатимуть історію. End повертає до нових даних."></canvas><i class="crosshair" hidden></i><output class="plotValue" hidden></output></div>
  </section>
 </div>
</section>
<section class="terminal" aria-label="Консоль ESP32">
 <div class="terminalBar">Рух і серво · BK1 / BK2</div>
 <pre id="log" aria-label="Події кареток" tabindex="0"></pre>
</section></main>
<script>
const out=document.getElementById("log"),state=document.getElementById("state");
const byId=id=>document.getElementById(id);
const power=byId("power"),carriage=byId("carriage");
const history=[[],[]], charts=[
 {id:"currentPlot",unit:"А",series:[[2,"#6ee4cc"],[3,"#ffb260"]]},
 {id:"voltagePlot",unit:"В",series:[[4,"#83b8f4"]]},
 {id:"chargePlot",unit:"%",series:[[7,"#c4e79a"]]}
];
const windowMs=60000, isNumber=Number.isFinite;
const live=byId("live");
let cursor=0,session=0,powerCursor=0,viewEnd=null;
const amps=value=>isNumber(value)?value.toFixed(2)+" А":"—";
const pointsForSource=()=>history[Number(carriage.value)];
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
 const first=indexAt(points,start), after=indexAt(points,end+1);
 const visible=points.slice(first,after),last=visible.at(-1);
 const batteryFeed=Boolean(last&&last[6]&16);
 live.textContent=viewEnd===null?"Пауза":"До нових даних";
 live.disabled=!points.length;
 byId("viewPeriod").textContent=(viewEnd===null?"Наживо":"Історія")+" · "+time(start)+"–"+time(end)+" від запуску";
 byId("values").textContent=last?
   "Середній струм "+amps(last[2])+" · Пік інтервалу "+amps(last[3])+" · Пусковий пік (500 мс) "+amps(last[5]):
   "Очікування вимірів…";
 byId("quality").hidden=!last||!(last[6]&10);
 byId("voltageTitle").textContent=batteryFeed?"Напруга батареї":"Напруга шини живлення";
 byId("voltageValue").textContent=isNumber(last?.[4])?last[4].toFixed(2)+" В":"—";
 byId("chargeValue").textContent=isNumber(last?.[7])?"≈ "+last[7].toFixed(0)+"% за напругою":
   last&&!batteryFeed?"Недоступно без вимірювання напруги батареї":"—";
 for(const chart of charts)drawPlot(chart,visible,start,end);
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
  ctx.fillStyle="#b5c5ce";ctx.font="13px system-ui";ctx.fillText("Даних для графіка ще немає",left,35);
  inspect(chart);return;
 }
 const span=Math.max(1000,end-start);
 const isCurrent=unit==="А", low=Math.min(...samples),high=Math.max(...samples);
 const min=unit==="В"?Math.floor(low-.1):isCurrent?Math.min(0,Math.floor(low*2)/2):0;
 const max=unit==="%"?100:isCurrent?Math.max(min+1,Math.ceil(high*2)/2):Math.max(min+1,Math.ceil(high+.1));
 const divisions=isCurrent?Math.round((max-min)*2):4;
 const x=at=>left+(at-start)/span*(right-left);
 const y=value=>bottom-(value-min)/(max-min)*(bottom-top);
 ctx.font="11px system-ui";
 for(let i=0;i<=divisions;i++){
  const value=min+(max-min)*i/divisions,row=y(value);
  ctx.strokeStyle="#3e525f";ctx.beginPath();ctx.moveTo(left,row);ctx.lineTo(right,row);ctx.stroke();
  if(i%Math.max(1,Math.ceil(divisions*11/(bottom-top)))===0){
   ctx.fillStyle="#bdcad0";ctx.fillText(value.toFixed(unit==="%"?0:1)+" "+unit,2,row+4);
  }
 }
 ctx.fillStyle="#bdcad0";
 ctx.fillText(time(start),left,height-5);
 ctx.textAlign="right";ctx.fillText(time(end),right,height-5);
 ctx.save();ctx.beginPath();ctx.rect(left,top,right-left+1,bottom-top+1);ctx.clip();
 for(const [column,color] of series){
  ctx.strokeStyle=color;ctx.lineWidth=1.5;ctx.beginPath();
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
 ctx.restore();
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
 const value=chart.unit==="А"?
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
 const sources=Number(data.inaSources)||0;
 power.hidden=!sources;
 document.body.classList.toggle("withPower",Boolean(sources));
 if(!sources)return;
 carriage.hidden=sources===1||sources===2;
 const current=Number(carriage.value);
 for(let id=0;id<2;id++)carriage.options[id].disabled=!(sources&(1<<id));
 if(!(sources&(1<<current)))carriage.value=sources&1?"0":"1";
 for(const row of data.power||[]){
  const points=history[row[1]];
  if(points)points.push(row);
 }
 powerCursor=Number(data.powerCursor)||0;
 drawPower();
}
carriage.addEventListener("change",()=>{for(const chart of charts)chart.at=null;drawPower()});
addEventListener("resize",drawPower);
async function poll(){
 let delay=600;
 const controller=new AbortController();
 const deadline=setTimeout(()=>controller.abort(),3000);
 try{
  const reply=await fetch("/logs/events?after="+cursor+"&boot="+session+"&powerAfter="+powerCursor,{cache:"no-store",signal:controller.signal});
  if(!reply.ok)throw new Error();
  const data=await reply.json();
  if(session&&session!==data.boot){
   out.textContent="";
   history[0].length=history[1].length=0;
   powerCursor=0;
   showLive();
  }
  session=data.boot;cursor=data.cursor;
  if(data.lines.length){
   const atBottom=out.scrollTop+out.clientHeight>=out.scrollHeight-20;
   out.textContent=(out.textContent+data.lines.join("\n")+"\n").slice(-32000);
   if(atBottom)out.scrollTop=out.scrollHeight;
  }
  updatePower(data);
  if(data.powerPending)delay=40;
  state.textContent="На зв’язку · BK1 головна · BK2 додаткова";
 }catch{state.textContent="Немає зв’язку з ESP32. Повторне підключення…";}
 finally{clearTimeout(deadline);setTimeout(poll,delay);}
}
poll();
</script></html>
)HTML";
}
