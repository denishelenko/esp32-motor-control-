#pragma once
namespace bk370 {
inline constexpr char SHARED_LOG_HTML[]=R"HTML(<!doctype html>
<html lang="uk"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>BK370 · Спільні логи</title>
<style>
:root{color-scheme:dark;--bg:#181f19;--card:#29332b;--line:#485449;--text:#f4f4ec;--muted:#a9b5a8;--accent:#d99a50}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--text);font:14px system-ui,sans-serif}
main{max-width:1120px;margin:auto;padding:16px}header{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}h1{font-size:23px;margin:6px 0}h2{font-size:16px;margin:0 0 12px}a{color:var(--accent)}p{line-height:1.5;color:var(--muted)}
nav,.tools{display:flex;align-items:center;gap:12px;flex-wrap:wrap}section{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:14px;margin:12px 0}
.grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}.kv{display:flex;justify-content:space-between;gap:12px;padding:5px 0;border-bottom:1px solid #ffffff0b;overflow-wrap:anywhere}.kv span{color:var(--muted)}.kv b{text-align:right;font-variant-numeric:tabular-nums}
.ok{color:#a7dca0}.bad{color:#ffbd79}button,select{background:var(--bg);color:var(--text);border:1px solid var(--line);border-radius:8px;padding:9px;font:inherit;cursor:pointer}
pre{white-space:pre-wrap;overflow-wrap:anywhere;max-height:58vh;overflow:auto;background:var(--bg);padding:12px;border-radius:8px;line-height:1.55;font-size:12px}#status{color:var(--accent)}@media(max-width:620px){.grid{grid-template-columns:1fr}}
</style></head><body><main><header><h1>BK370 · Спільні логи</h1><nav><a href="/">Керування</a><a href="/logs">Журнал</a><a href="/logs2">Запуск K1</a><a href="http://carriage-02.local/logs2">Запуск K2</a></nav></header>
<p>Діагностика K1 + K2 через головну ESP32. Перед переглядом зупиніть рух і сценарій. Дані K2 надходять по ESP-NOW. Час у рядках — від запуску відповідної ESP32, порядок рядків — отримання на K1.</p><p id="status">Завантаження…</p>
<section><h2>Чому заблоковано керування</h2><div id="blocks"></div><p id="notice"></p></section>
<div class="grid"><section><h2>K1 · Main</h2><div id="k1"></div></section><section><h2>K2 · Remote</h2><div id="k2"></div></section></div>
<section><h2>Стан спільного режиму</h2><div id="sys"></div></section>
<section><h2>Останній спільний запуск</h2><p id="traceInfo">Запис телеметрії у PSRAM · K1 20 мс номінально · K2 радіо 80 мс номінально.</p><button id="traceExport">Завантажити повний запис K1 + K2 (TXT + CSV)</button><button id="faultExport">Завантажити останній аварійний запис</button><p id="faultInfo"></p><p id="traceProgress" role="status"></p></section><section><h2>Журнал подій</h2><div class="tools"><select id="filter"><option value="all">Усі події</option><option value="BK1">Тільки K1</option><option value="BK2">Тільки K2</option><option value="errors">Захист і помилки</option></select><button id="refresh">Оновити</button><button id="pause">Пауза</button><button id="export">Завантажити TXT</button></div><pre id="events">—</pre></section></main>
<script>
const $=id=>document.getElementById(id);
const reasons={OK:"Дозволено",PROFILE:"Профіль не підтримує режим",MODE_MISMATCH:"Режим K1/K2 не підтверджено",LATCHED:"Зафіксовано блокування",RADIO_SESSION:"Немає радіосесії",RADIO_STALE:"Застаріла телеметрія (>200 мс)",SETUP_ACK:"Очікування підтвердження режиму",LENGTH_MISMATCH:"Різна довжина троса",JOG_SETTLING:"Очікування повної зупинки",PAIR_CORRIDOR:"Активний коридор парної роботи",OTHER_JOG:"Інша каретка в ручному русі",JOG_TIMEOUT:"Втрачено сигнал утримання кнопки",K1_MOTOR_FAULT:"K1: помилка приводів",K2_MOTOR_FAULT:"K2: помилка приводів",K1_POWER:"K1: захист живлення",K2_POWER:"K2: захист живлення",K1_NOT_READY:"K1: приводи не готові",K2_NOT_READY:"K2: приводи не готові",SERVO_ACTIVE:"Сервопривід активний",OTHER_MOVING:"Інша каретка ще рухається",SELECTED_BUSY:"Вибрана каретка зайнята",COMMAND_ACK:"Очікування підтвердження команди",MOTOR_CALIBRATION:"Немає калібрування моторів",ODOMETRY_INVALID:"Некоректна одометрія",CLOSING_WHILE_NEAR:"Небезпечне зближення",GAP_TOO_SMALL:"Недостатня відстань",MANUAL_JOG:"Ручне керування активне",K1_NO_CENTRE:"K1: центр не позначено",K2_NO_CENTRE:"K2: центр не позначено",K1_OUTSIDE_ZONE:"K1: зона не підтверджена",K2_OUTSIDE_ZONE:"K2: зона не підтверджена",CORRIDOR_MISMATCH:"Різний стан парного коридору",WHEEL_GEOMETRY:"Розбіжність коліс",PAIR_GAP:"Недостатня дистанція парного проходу",ZONE_GAP:"Недостатня дистанція між зонами"};
let boot=0,cursor=0,lines=[],snapshots=[],latest=null,busy=false,paused=false;
const fmt=(x,n=3)=>Number.isFinite(x)?x.toFixed(n):"—";
const yes=x=>x?"так":"ні";
function row(root,key,val,cls=""){const div=document.createElement("div");div.className="kv";const a=document.createElement("span"),b=document.createElement("b");a.textContent=key;b.textContent=String(val);b.className=cls;div.append(a,b);root.append(div)}
function block(root,key,code){row(root,key,(reasons[code]||code||"—")+" ["+(code||"—")+"]",code==="OK"?"ok":"bad")}
function draw(d){const blocks=$("blocks");blocks.replaceChildren();block(blocks,"Автоматичний рух",d.autoBlock);(d.jog||[]).forEach((j,i)=>{block(blocks,"K"+(i+1)+" ←",j.left);block(blocks,"K"+(i+1)+" →",j.right)});$("notice").textContent=[d.notice,d.lastStop,d.lastSharedFault].filter(Boolean).join(" · ");
$("traceInfo").textContent="Запуск "+(d.traceId||"—")+" · рядків "+(d.traceRows||0)+" · "+(d.traceComplete?"завершено":"очікування зупинки");
$("faultInfo").textContent=d.faultTraceId?"Аварійний запис "+d.faultTraceId+" · "+d.faultTraceRows+" рядків":"Аварійного запису немає";
(d.nodes||[]).forEach((n,i)=>{const el=$("k"+(i+1));el.replaceChildren();for(const [k,v] of Object.entries({"Зв’язок":yes(n.online),"Режим (0=Idle)":n.mode,"Готова / живлення":yes(n.ready)+" / "+yes(n.powered),"Центр / зона":yes(n.centered)+" / "+yes(n.surveyed),"Калібрування моторів":yes(n.calibrated),"Можна позначити центр":yes(n.canZero),"Помилка / мотор":n.fault+" / "+n.faultMotor,"INA причина / вік, мс":n.powerReason+" / "+n.powerAgeMs,"Пік / trip A":fmt(n.peakA,2)+" / "+fmt(n.tripA,2),"Розбіжність коліс, см":fmt(n.wheelErrorM*100,2),"Блок / струм":yes(n.locked)+" / "+yes(n.overCurrent),"Позиція / ціль, м":n.centered?fmt(n.position)+" / "+fmt(n.target):"центр невідомий","Довжина, м":fmt(n.trackM),"Ліве / праве колесо, м":n.centered?fmt(n.leftWheel)+" / "+fmt(n.rightWheel):"—","PWM M1 / M2 (raw)":n.pwm1+" / "+n.pwm2,"Швидкості M1 / M2, км/год":fmt(n.mps1*3.6,2)+" / "+fmt(n.mps2*3.6,2),"Енкодери":n.count1+" / "+n.count2,"Напруга / струм":fmt(n.volts,2)+" В / "+fmt(n.amps,2)+" А","Серво":yes(n.servo),"Нерухомість":yes(n.quiet),"Парний коридор":yes(n.corridor)}))row(el,k,v)});
const sys=$("sys");sys.replaceChildren();for(const [k,v] of Object.entries({"Boot K1 / K2":d.boot+" / "+d.remoteBoot,"Час K1, мс":d.uptimeMs,"Вік радіо, мс":d.radioAgeMs,"RSSI, dBm":d.rssi,"Спільний K1 / K2":yes(d.mainShared)+" / "+yes(d.remoteShared),"Синхронізація":yes(d.linked),"Зафіксований захист":yes(d.faultLatched),"Фаза парної роботи":d.pairPhase,"Ручний рух K":d.jogNode,"Очікування спокою":yes(d.settling),"Команда / вік, мс":d.pendingOp+" / "+d.pendingAgeMs,"Послідовність":d.sequence,"Оператор / вік, мс":d.leaseOwner+" / "+d.leaseAgeMs,"Проміжок між осями, м":fmt(d.gapM),"HTTP дозволено":yes(d.httpSafe)}))row(sys,k,v);
}
function events(){const f=$("filter").value;const shown=lines.filter(x=>f==="all"||(f==="errors"?/FAULT|STOP|WARN|REJECT|SHARED|PAIR|NOTICE|RADIO/.test(x):x.includes(" "+f+" ")));$("events").textContent=shown.join("\n")||"—";}
async function refresh(){if(busy)return;busy=true;try{for(let batch=0;batch<12;batch++){const r=await fetch("/logs/shared/data?boot="+boot+"&after="+cursor,{cache:"no-store",signal:AbortSignal.timeout(2500)});if(!r.ok)throw Error("HTTP "+r.status);const d=await r.json();if(boot&&boot!==d.boot)lines.push("--- Перезапуск K1 ---");if(d.eventGap)lines.push("--- Частина подій перезаписана ---");boot=d.boot;cursor=d.cursor;lines.push(...(d.lines||[]));if(lines.length>5000)lines=lines.slice(-5000);latest=d;draw(d);if(!d.pending)break;}snapshots.push({received:new Date().toISOString(),state:latest});if(snapshots.length>300)snapshots.shift();events();$("status").textContent="Оновлено "+new Date().toLocaleTimeString()+" · "+lines.length+" рядків";}catch(e){$("status").textContent="Немає свіжого звіту: "+e.message+". Зупиніть обидві каретки; попередні дані збережено.";}finally{busy=false}}
$("filter").onchange=events;$("refresh").onclick=refresh;$("pause").onclick=()=>{paused=!paused;$("pause").textContent=paused?"Продовжити":"Пауза";if(!paused)refresh()};
$("export").onclick=()=>{const body="BK370 shared diagnostics\n"+JSON.stringify(latest,null,2)+"\n\nEVENTS\n"+lines.join("\n")+"\n\nSNAPSHOTS\n"+snapshots.map(x=>JSON.stringify(x)).join("\n");const u=URL.createObjectURL(new Blob([body],{type:"text/plain;charset=utf-8"}));const a=document.createElement("a");a.href=u;a.download="BK370_shared_"+new Date().toISOString().replace(/[:.]/g,"-")+".txt";a.click();setTimeout(()=>URL.revokeObjectURL(u),1000)};
$("faultExport").onclick=()=>exportTrace("fault");
$("traceExport").onclick=()=>exportTrace("last");
async function exportTrace(kind){
 if(busy)return;
 busy=true;const button=$(kind==="fault"?"faultExport":"traceExport");button.disabled=true;
 try{
  const request=async path=>{const r=await fetch(path,{cache:"no-store",signal:AbortSignal.timeout(10000)});if(!r.ok)throw Error(await r.text());return r};
  const m=await (await request("/logs/shared/run/meta?kind="+kind)).json();
  const parts=[m.header];
  for(let i=0;i<m.rows;i+=64){
    parts.push(await (await request("/logs/shared/run/data?kind="+kind+"&boot="+m.boot+"&run="+m.run+"&after="+i)).text());
    $("traceProgress").textContent="Отримано "+Math.min(i+64,m.rows)+" / "+m.rows+" рядків";
  }
  parts.push("\nEVENTS (received by K1)\n",lines.join("\n"),"\n\nLATEST STATE\n",JSON.stringify(latest,null,2));
  const u=URL.createObjectURL(new Blob(parts,{type:"text/plain;charset=utf-8"}));
  const a=document.createElement("a");a.href=u;a.download="BK370_shared_"+kind+"_"+m.run+".txt";a.click();setTimeout(()=>URL.revokeObjectURL(u),1000);
  $("traceProgress").textContent="Запис завантажено: "+m.rows+" рядків";
 }catch(e){$("traceProgress").textContent="Звіт недоступний: "+e.message;}
 finally{busy=false;button.disabled=false;}
};
refresh();setInterval(()=>{if(!paused)refresh()},2000);
</script></body></html>)HTML";
}
