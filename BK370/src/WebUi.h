#pragma once
#include <Arduino.h>
namespace bk370 {
inline const char WEB_HTML[] PROGMEM = R"HTML(
<!doctype html><html lang="uk"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<title>Керування каретками</title><style>
:root{color-scheme:dark;font-family:system-ui,-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;--ink:#1A1F1B;--panel:#2F3A33;--mid:#5E6A61;--accent:#9FA38B;--paper:#E7E6DD;--line:#5E6A61;--muted:#bfc1ac}*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}body{margin:0;background:var(--ink);color:var(--paper);min-height:100svh;padding:16px;display:grid;place-items:center}main{width:min(720px,100%);background:var(--panel);border:1px solid var(--line);border-radius:24px;padding:20px;box-shadow:0 22px 60px #0008}header{display:grid;grid-template-columns:1fr auto 1fr;align-items:center;gap:12px}h1{font-size:1.25rem;margin:0}.status{font-size:.78rem;color:var(--muted);display:flex;gap:7px;align-items:center;justify-self:end}.dot{width:9px;height:9px;border-radius:50%;background:var(--mid)}.dot.ok{background:var(--accent);box-shadow:0 0 8px var(--accent)}
.carriages{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;margin:18px 0 12px}.carriage{min-width:0;border:1px solid var(--mid);border-radius:17px;background:var(--ink);min-height:117px;padding:10px;cursor:pointer;color:var(--paper);position:relative;text-align:left}.carriage.active{border:2px solid var(--accent);background:#39433c}.carriage .state{position:absolute;right:10px;top:11px;font-size:.67rem;color:var(--muted);display:flex;align-items:center;gap:5px}.carriage .state.online{color:#9FA38B}.carriage .state.off{color:#B75E50}.signal{display:flex;align-items:flex-end;gap:2px;height:14px}.signal b{display:block;width:3px;background:var(--mid);border-radius:1px;opacity:.3}.signal b:nth-child(1){height:5px}.signal b:nth-child(2){height:8px}.signal b:nth-child(3){height:11px}.signal b:nth-child(4){height:14px}.state.level-1 .signal b:nth-child(1){background:#e15f57;opacity:1}.state.level-2 .signal b:nth-child(-n+2){background:#e1a14e;opacity:1}.state.level-3 .signal b:nth-child(-n+3),.state.level-4 .signal b{background:#fff;opacity:1}.state.off .signal b{background:#B75E50;opacity:.25}.cart{display:block;width:min(158px,100%);height:76px;margin:5px auto 0}.cart .cable{stroke:#aeb5aa;stroke-width:3;stroke-linecap:round}.cart .carriage-stem{fill:#090b0a;stroke:#667168;stroke-width:2}.cart .carriage-bar{fill:#0b0d0c;stroke:#828d84;stroke-width:2.4}.cart .carriage-panel{fill:#252b27;stroke:#7e897f;stroke-width:1.6}.cart .wheel-shell{fill:#c7ccc2;stroke:#252d28;stroke-width:3}.cart .wheel-face{fill:#414a43}.cart .wheel-hub{fill:#dce0d6}.cart .led-halo{fill:#f04a3b;opacity:0}.cart .led-core{fill:#6d2824}.carriage.moving .cart .led-core{animation:cartLed .65s steps(1,end) infinite}.carriage.moving .cart .led-halo{animation:cartHalo .65s steps(1,end) infinite}@keyframes cartLed{0%,49%{fill:#ff4d3d}50%,100%{fill:#6d2824}}@keyframes cartHalo{0%,49%{opacity:.5}50%,100%{opacity:0}}@media(prefers-reduced-motion:reduce){.carriage.moving .cart .led-core,.carriage.moving .cart .led-halo{animation:none}.carriage.moving .cart .led-core{fill:#ff4d3d}.carriage.moving .cart .led-halo{opacity:.25}}.chain{width:52px;height:26px;display:grid;place-items:center;padding:0;border:1px solid var(--mid);background:var(--mid);color:#fff;border-radius:999px;cursor:pointer}.chain svg{display:block;width:45px;height:16px;fill:currentColor}.chain .linkedIcon{display:none}.chain.active .linkedIcon{display:inline}.chain.active .brokenIcon{display:none}.chain.active{color:#fff;border-color:var(--ink);background:var(--ink);box-shadow:0 0 11px #9FA38B44}
.readout{text-align:center;margin:8px 0}.readout strong{font-size:2.55rem;letter-spacing:-.06em}.readout span{font-size:.8rem;color:var(--muted)}.railWrap{position:relative;padding:34px 3px 30px}.rail{height:14px;border-radius:20px;background:#5E6A61;box-shadow:inset 0 2px 5px #0009}.centre{position:absolute;left:50%;top:28px;width:2px;height:28px;background:var(--paper)}.ipsc{position:absolute;z-index:2;top:0;width:44px;height:58px;transform:translateX(-50%);filter:drop-shadow(0 2px 4px #000);pointer-events:none}.ipsc .target-outline{fill:var(--paper);stroke:var(--ink);stroke-width:5}.ipsc .target-zone{fill:none;stroke:var(--mid);stroke-width:4}.ipsc text{fill:var(--mid);font:700 21px system-ui;text-anchor:middle}.targetDot{position:absolute;z-index:1;top:30px;width:10px;height:10px;margin-left:-5px;border-radius:50%;background:var(--accent);border:2px solid var(--paper);box-shadow:0 0 8px #9FA38B99;pointer-events:none}input[type=range].target{position:absolute;left:0;top:4px;width:100%;height:55px;margin:0;opacity:.01;cursor:pointer;touch-action:pan-x;z-index:3}.ticks{display:flex;justify-content:space-between;margin-top:10px;color:var(--muted);font-size:.74rem}.speed{display:grid;grid-template-columns:auto 1fr 48px;align-items:center;gap:10px;margin:10px 0 16px;color:var(--muted)}input[type=range]{accent-color:var(--accent)}output{color:var(--paper);font-weight:800;text-align:right}.stop{width:100%;min-height:55px;border:1px solid var(--accent);border-radius:15px;background:#5E6A61;color:var(--paper);font-weight:900;font-size:1rem;cursor:pointer}.programs{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin-top:13px}.programs button,.manual button{background:var(--ink);border:1px solid var(--mid);color:var(--paper);border-radius:12px;min-height:49px;font-weight:750;cursor:pointer}.programs button.active{background:var(--mid);border-color:var(--accent)}details{margin-top:14px;border-top:1px solid var(--line);padding-top:11px}summary{cursor:pointer;color:var(--muted)}.manual{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px;margin-top:10px}.manual .zero{grid-column:1/-1}button:disabled{opacity:.45}.sectionTitle{font-size:.8rem;color:var(--muted);margin:15px 0 7px;font-weight:700}.servo{display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin-top:12px}.servo span{font-size:.8rem;color:var(--muted);margin-right:auto}.servo button{min-width:58px;min-height:38px;border:1px solid var(--mid);border-radius:11px;background:var(--ink);color:var(--paper);font-weight:750;cursor:pointer}.servo button.active{background:var(--mid);border-color:var(--accent)}.servo small{flex-basis:100%;color:var(--muted);font-size:.72rem}.automation{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;align-items:start}.automation .programs{grid-template-columns:1fr;gap:8px;margin-top:0}.programs small{display:block;color:var(--accent);font-weight:500;margin-top:3px}.servoPanel{border:1px solid var(--line);border-radius:14px;padding:9px;min-height:100%}.servoTitle{text-align:center;color:var(--muted);font-size:.76rem;margin:1px 0 9px}.servoButtons{display:grid;grid-template-columns:1fr 1fr;gap:8px}.servoButtons button{background:var(--ink);border:1px solid var(--mid);color:var(--paper);border-radius:12px;min-height:49px;font-weight:750;cursor:pointer}.servoButtons button.active{background:var(--mid);border-color:var(--paper)}.servoButtons button.selected{border-color:var(--paper)}.servoVisual{height:80px;display:grid;place-items:center;margin:7px 0 3px}.servoDial{position:relative;width:64px;height:64px;border:1px solid var(--mid);border-radius:50%;background:var(--ink)}.servoDial:after{content:"";position:absolute;left:50%;top:50%;width:9px;height:9px;transform:translate(-50%,-50%);border-radius:50%;background:var(--paper)}.servoArm{position:absolute;left:50%;top:50%;width:25px;height:4px;border-radius:4px;background:var(--paper);transform-origin:2px 50%;transform:translateY(-50%) rotate(-90deg)}.servoState{text-align:center;color:var(--muted);font-size:.75rem;min-height:18px}.manual{grid-template-columns:1fr 1.5fr 1fr}.manual .zero{grid-column:auto;font-size:.72rem;line-height:1.2;padding:5px}button{-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
@media(max-width:520px){body{padding:0;display:block}main{min-height:100svh;border:0;border-radius:0;padding:max(19px,env(safe-area-inset-top)) 16px max(24px,env(safe-area-inset-bottom));box-shadow:none}.carriages{margin-top:15px}.cart{transform:scale(.88);margin:-1px auto -3px}.programs{grid-template-columns:1fr 1fr}.programs button{min-height:55px}.readout strong{font-size:2.3rem}.manual button{min-height:55px}}
.readout strong{font-size:1rem;letter-spacing:normal}.chain{width:62.4px;height:27.3px}.chain svg{width:54px;height:16.8px}.railWrap{padding:44px 3px 38px}.centre{top:38px}.ipsc{top:51px;width:82.368px;height:108.576px;transform:translate(-50%,-50%)}.ipsc .target-outline{fill:#FF4D00;stroke:#000}.ipsc .target-rim{fill:none;stroke:#000;stroke-width:3}.ipsc .target-zone{stroke:#000}.ipsc text{fill:#000;font-size:28px}.targetDot{top:46px}.ticks{position:relative;height:45px;margin-top:5px;font-size:.7rem}.tick{position:absolute;top:0;width:1px;height:8px;transform:translateX(-50%);background:var(--mid);font-style:normal}.tick.major{width:2px;height:15px;background:var(--accent)}.tick span{position:absolute;top:31px;left:50%;transform:translateX(-50%);white-space:nowrap}.tick:first-child span{left:0;transform:none}.tick:last-child span{left:0;transform:translateX(-100%)}input[type=range].target{top:16px;height:70px}
.chain.offline{position:relative;border-color:#B75E50;background:#383c38;box-shadow:none}.chain.offline .linkedIcon{display:none}.chain.offline .brokenIcon{display:inline}.chain.offline::before,.chain.offline::after{content:"";position:absolute;left:50%;top:50%;width:21px;height:2px;border-radius:2px;background:#e15f57;transform:translate(-50%,-50%) rotate(45deg)}.chain.offline::after{transform:translate(-50%,-50%) rotate(-45deg)}
.carriages{grid-template-columns:none;grid-auto-flow:column;grid-auto-columns:calc((100% - 10px)/2);overflow-x:auto;overscroll-behavior-inline:contain;scroll-snap-type:x mandatory;scrollbar-width:none;-ms-overflow-style:none;-webkit-overflow-scrolling:touch}
@media(min-width:700px){.carriages:has(.carriage:nth-child(3)){grid-auto-columns:calc((100% - 20px)/3)}}
.carriages::-webkit-scrollbar{display:none}
.carriage{width:100%;scroll-snap-align:start}
.railWrap{padding-left:0;padding-right:0}
.centre{transform:translateX(-50%)}
.controlHeadings{display:grid;grid-template-columns:minmax(0,.9fr) minmax(0,1.1fr);gap:10px}.controlHeadings .sectionTitle{margin:15px 0 7px}.controlHeadings .sectionTitle:last-child{text-align:center}
.automation{align-items:stretch;grid-template-columns:minmax(0,.9fr) minmax(0,1.1fr)}
.servoPanel{display:flex;flex-direction:column;align-items:stretch;padding:8px 6px}
.servoButtons{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}
.servoButtons button{width:100%;min-height:68px;font-size:1.05rem;padding:8px 3px}
.servoArc{display:block;width:100%;margin-top:4px;color:var(--muted);font-size:.75rem}.servoArc svg{display:block;width:100%;height:auto;touch-action:none;cursor:crosshair;border-radius:10px}.servoArc svg:focus-visible{outline:2px solid var(--paper);outline-offset:2px}.servoArcTrack{fill:none;stroke:var(--mid);stroke-width:5;stroke-linecap:round}.servoArcRange{fill:none;stroke:#F28C28;stroke-width:7;stroke-linecap:round}.servoArc circle{stroke:var(--ink);stroke-width:2}.servoArc #servoCloseMarker{fill:#fff}.servoArc #servoOpenMarker{fill:#F28C28}.servoArc text{fill:var(--muted);font-size:10px;font-weight:700;pointer-events:none}.servoArc .servoValue{fill:var(--paper);font-size:10px}.servoArc .servoValue.secondary{fill:var(--muted)}
.servoVisual,.servoState{display:none}
.calibrationPanel{margin-top:14px;padding:11px;border:1px solid var(--line);border-radius:12px}.calibrationPanel p{margin:0 0 9px;color:var(--muted);font-size:.76rem;line-height:1.4}.calibrationPanel .testRow{display:flex;gap:8px;margin:8px 0}.calibrationPanel button{flex:1;min-height:42px;border:1px solid var(--mid);border-radius:10px;background:var(--ink);color:var(--paper);font-weight:750}
.telemetry{font-size:.8rem;color:var(--muted);padding:.6rem 0;line-height:1.45}.telemetry button{margin:.4rem 0}[hidden]{display:none!important}
#telemetryDetails{margin:0;padding:0;border:0}#telemetryDetails summary{padding:5px 0;color:var(--paper)}#telemetryDetails[open] summary{margin-bottom:6px}
 .servoPanel{display:flex;flex-direction:column;align-items:stretch}
 .servoVisual,.servoState{display:none}

[hidden]{display:none!important}
.speed{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
.speed button,#survey,#clearReference{border:1px solid var(--mid);border-radius:10px;background:var(--ink);color:var(--paper);min-height:40px;padding:0 12px}
.speed button[aria-pressed="true"]{background:var(--mid);border-color:var(--paper)}
.rail.shared{position:relative}
.rail.shared>span{position:absolute;inset-block:0;background:var(--accent);border-radius:4px}
.nodeMarker{position:absolute;top:35px;z-index:2;transform:translateX(-50%);border-radius:6px;border:1px solid #151c19;background:#ff934f;color:#161a17;font-weight:800;padding:2px 6px;pointer-events:none}
.nodeMarker.selected{outline:2px solid var(--paper)}
#sharedSetup p{color:var(--muted);font-size:.82rem;line-height:1.5}

#noConnection[hidden],.driveFault[hidden]{display:none!important}
#noConnection{position:fixed;inset:0;z-index:200;display:grid;place-items:center;background:#3d4240a9;backdrop-filter:blur(5px) grayscale(.8);color:#fff;text-align:center}
#noConnection strong{font-size:clamp(1.35rem,5vw,2rem);text-shadow:0 1px 7px #0008}
.connectionPulse{position:absolute;top:22px;right:22px;width:13px;height:13px;border-radius:50%;background:#ff8989;animation:offlinePulse 1.8s ease-in-out infinite}
@keyframes offlinePulse{50%{opacity:.3;box-shadow:0 0 13px 4px #ff898977}}
@media(prefers-reduced-motion:reduce){.connectionPulse{animation:none}}
.driveFault{padding:9px 11px;margin-top:6px;border:1px solid #ce6860;border-radius:9px;color:#ffaaaa;background:#4c2826;font-weight:700;white-space:pre-line}
.pwmLimitRow{display:flex;gap:8px;align-items:center;flex-wrap:wrap;margin:.5rem 0;color:var(--muted)}
.pwmLimitRow input{flex:1;min-width:7rem;min-height:44px}
#speedControls[hidden],#speedPresets[hidden],#pwmLimitRow[hidden]{display:none}
.tick.metre{height:11px}
#rampSettings,#servoTimingSettings,#trackSettings,#currentLimitSettings{display:flex;align-items:end;gap:8px;flex-wrap:wrap}
#rampSettings label,#servoTimingSettings label,#trackSettings label,#currentLimitSettings label{display:grid;gap:4px;flex:1 1 9rem;color:var(--muted);font-size:.8rem}
#rampSettings input,#servoTimingSettings input,#trackSettings input,#currentLimitSettings input{min-width:0;width:100%;padding:8px;background:var(--ink);color:var(--paper);border:1px solid var(--line);border-radius:8px;font:inherit}
#rampStatus,#servoTimingStatus,#trackStatus,#currentLimitStatus{margin:.5rem 0 0}
@media(max-width:520px){.ticks .wideTickLabel{display:none}}
@media(min-width:521px){.ticks .narrowTickLabel{display:none}}
.logLink{color:var(--paper);font-size:.85rem}
</style></head><body><main>
<header><h1>Дві каретки</h1><button id="link" class="chain" aria-pressed="false" title="Окремі команди для кожної каретки"><svg viewBox="0 0 100 34" aria-hidden="true"><g class="linkedIcon" fill="none" stroke="currentColor" stroke-width="6"><path d="M16 4H28a13 13 0 0 1 0 26H16a13 13 0 0 1 0-26Z"/><path d="M44 4H56a13 13 0 0 1 0 26H44a13 13 0 0 1 0-26Z"/><path d="M72 4H84a13 13 0 0 1 0 26H72a13 13 0 0 1 0-26Z"/></g><path class="brokenIcon" d="M44.0,10.7L44.0,16.7L55.8,16.7L55.6,10.4ZM58.1,9.8L58.1,17.6L59.8,21.2L62.8,24.5L66.2,26.4L82.4,31.8L86.8,32.1L91.8,30.9L94.5,29.2L96.6,27.0L99.0,22.5L99.0,14.5L97.3,10.9L94.3,7.6L91.3,5.9L75.3,0.6L68.7,0.2L65.3,1.3L70.2,3.0L73.7,6.5L88.5,11.2L91.6,13.2L93.3,16.2L93.6,20.0L91.9,23.4L89.0,25.7L84.1,26.1L67.9,20.7L65.7,19.2L63.9,16.6L63.8,11.5ZM54.9,0.2L53.0,5.8L66.5,10.3L67.0,12.2L65.6,13.7L65.9,15.6L67.9,18.3L69.1,18.4L70.2,17.8L71.9,15.9L73.0,13.3L73.0,10.3L71.0,6.4L67.5,4.2ZM45.0,0.2L32.2,4.2L29.0,6.2L27.0,9.5L26.9,13.3L29.2,17.5L31.4,18.4L33.2,17.0L34.2,13.8L32.7,12.2L33.5,10.2L46.8,5.8ZM41.7,9.8L36.1,11.5L35.9,16.6L34.2,19.2L31.9,20.7L15.6,26.1L10.8,25.7L7.5,22.9L6.2,20.0L6.2,17.1L8.1,13.2L11.3,11.2L26.1,6.5L29.2,3.3L34.4,1.3L31.0,0.2L24.5,0.6L8.5,5.9L5.5,7.6L2.7,10.7L1.0,13.9L0.4,16.5L0.4,20.6L1.0,23.2L2.7,26.4L5.3,29.2L10.4,31.8L17.3,31.8L35.8,25.3L39.4,22.1L41.3,18.7L42.2,15.6Z"/></svg></button><div class="status"><i id="dot" class="dot"></i><span id="status">підключення…</span></div><a class="logLink" href="/logs" target="_blank" rel="noopener">Журнал</a></header>
<section class="carriages"><button class="carriage active" data-carriage="1"><span id="state1" class="state online level-4"><i class="signal"><b></b><b></b><b></b><b></b></i><span class="stateLabel">онлайн</span></span><svg class="cart" viewBox="0 0 210 100" aria-label="каретка з тросом знизу"><path class="cable" d="M4 78H206"/><path class="carriage-stem" d="M79 46H131L124 77Q123 86 113 86H97Q87 86 86 77Z"/><path class="carriage-bar" d="M30 23H180Q190 23 190 33V47Q190 55 180 55H30Q20 55 20 47V33Q20 23 30 23Z"/><path class="carriage-panel" d="M54 31H156L151 47H59Z"/><circle class="wheel-shell" cx="30" cy="39" r="14"/><circle class="wheel-face" cx="30" cy="39" r="7"/><circle class="wheel-hub" cx="30" cy="39" r="2"/><circle class="wheel-shell" cx="180" cy="39" r="14"/><circle class="wheel-face" cx="180" cy="39" r="7"/><circle class="wheel-hub" cx="180" cy="39" r="2"/><circle class="led-halo" cx="105" cy="39" r="12"/><circle class="led-core" cx="105" cy="39" r="5"/></svg></button><button class="carriage" data-carriage="2"><span id="state2" class="state off level-0"><i class="signal"><b></b><b></b><b></b><b></b></i><span class="stateLabel">офлайн</span></span><svg class="cart" viewBox="0 0 210 100" aria-label="каретка з тросом знизу"><path class="cable" d="M4 78H206"/><path class="carriage-stem" d="M79 46H131L124 77Q123 86 113 86H97Q87 86 86 77Z"/><path class="carriage-bar" d="M30 23H180Q190 23 190 33V47Q190 55 180 55H30Q20 55 20 47V33Q20 23 30 23Z"/><path class="carriage-panel" d="M54 31H156L151 47H59Z"/><circle class="wheel-shell" cx="30" cy="39" r="14"/><circle class="wheel-face" cx="30" cy="39" r="7"/><circle class="wheel-hub" cx="30" cy="39" r="2"/><circle class="wheel-shell" cx="180" cy="39" r="14"/><circle class="wheel-face" cx="180" cy="39" r="7"/><circle class="wheel-hub" cx="180" cy="39" r="2"/><circle class="led-halo" cx="105" cy="39" r="12"/><circle class="led-core" cx="105" cy="39" r="5"/></svg></button></section>
<section class="telemetry" aria-label="Стан каретки"><details id="telemetryDetails"><summary>Живлення, енкодери та швидкість</summary><div id="battery">Живлення каретки —</div><div id="encoder">Енкодери —</div><div id="measuredSpeed">Швидкість коліс —</div><div id="measuredPwm">ШІМ коліс —</div><div id="odometry" hidden></div></details><div id="parkingStatus" role="status" hidden></div><div id="interlock" role="status"></div><div id="notice" role="status"></div><div id="driveFault" class="driveFault" role="alert" hidden></div><button type="button" id="batteryReset" hidden>Скинути блокування після заряджання</button></section><div class="readout"><strong id="pos">0.00</strong><strong> м</strong> <span>від центру · <b id="which">каретка 1</b></span></div>
<div class="railWrap"><div id="rail" class="rail"></div><span id="node1" class="nodeMarker" hidden>1</span><span id="node2" class="nodeMarker" hidden>2</span><div class="centre"></div><svg id="targetIcon" class="ipsc" viewBox="0 0 400 520" style="left:50%" aria-label="IPSC мішень"><path class="target-outline" d="M154 90H246L335 204V292L246 430H154L65 292V204Z"/><path class="target-rim" d="M156 94H244L331 206V290L244 426H156L69 290V206Z"/><path class="target-zone" d="M154 94H246L292 204V289L226 361H174L108 289V204Z"/><path class="target-zone" d="M186 106H214L244 204V257L214 304H186L156 257V204Z"/><text x="200" y="218">A</text><text x="138" y="218">C</text><text x="262" y="218">C</text><text x="92" y="218">D</text><text x="308" y="218">D</text></svg><i id="targetDot" class="targetDot" style="left:50%" aria-label="вибрана точка"></i><input id="target" class="target" type="range" step="any" value="0"><div class="ticks"></div></div>
<div id="speedControls">
<div class="speed" role="group" aria-label="Спосіб задання швидкості"><button type="button" id="percentSpeed" aria-pressed="true">Швидкість, %</button><button type="button" id="metricSpeed" aria-pressed="false">Макс. швидкість, км/год</button></div>
<div id="speedPresets" class="speed" role="group" aria-label="Максимальна швидкість у кілометрах за годину" hidden><button type="button" data-speed="5">5</button><button type="button" data-speed="10">10</button><button type="button" data-speed="15">15</button><button type="button" data-speed="20">20</button></div>
<label id="pwmLimitRow" class="pwmLimitRow">ШІМ <input id="pwmLimit" type="range" min="1" max="100" step="1" value="35"><output id="pwmValue" for="pwmLimit">35%</output></label>
</div><button id="stop" class="stop">СТАРТ</button><div class="controlHeadings"><p class="sectionTitle">Режими роботи</p><p class="sectionTitle">Керування сервоприводом</p></div>
<div class="automation"><div class="programs"><button data-program="1" class="active">Маятник<small>від краю до краю</small></button><button data-program="2">Драбинка<small>від центра, розмах 2–4–6 м і назад</small></button><button data-program="3">Маневр<small>переходи 6–14 м у межах троса</small></button><button data-program="4">Рандом<small>довгі переходи від 4 м</small></button></div><section class="servoPanel"><div class="servoButtons"><button id="servoOff" class="active" aria-pressed="true">Закрити</button><button id="servoOn" aria-pressed="false">Відкрити</button></div><div class="servoArc"><svg id="servoArc" viewBox="0 0 200 170" role="slider" tabindex="0" aria-label="Нуль серво від 0 до 90 градусів" aria-valuemin="0" aria-valuemax="90" aria-valuenow="0"><path class="servoArcTrack" d="M 16 116 A 84 84 0 0 1 184 116"/><path class="servoArcRange" id="servoArcRange" d="M 16 116 A 84 84 0 0 1 100 32"/><circle id="servoCloseMarker" r="8" cx="16" cy="116"/><circle id="servoOpenMarker" r="7" cx="100" cy="32"/><text x="7" y="132">0°</text><text x="7" y="52">45°</text><text x="89" y="24">90°</text><text x="168" y="52">135°</text><text x="165" y="132">180°</text><text class="servoValue" x="100" y="88" text-anchor="middle">Нуль / закрито: <tspan id="servoClosedValue">0°</tspan></text><text class="servoValue secondary" x="100" y="103" text-anchor="middle">Відкрито: <tspan id="servoOpen">90°</tspan></text></svg></div><div class="servoVisual" aria-hidden="true"><div class="servoDial"><i id="servoArm" class="servoArm"></i></div></div><div id="servoState" class="servoState">закрито · 0°</div></section></div>
<details id="calibration"><summary>Ручне калібрування</summary><section id="sharedSetup" hidden><p id="sharedInstructions"></p><button type="button" id="survey">Відкалібрувати обидві до центра</button> <button type="button" id="clearReference">Скинути мітку вибраної</button><p id="surveyState" role="status"></p></section><div class="manual"><button id="left">Вліво</button><button id="zero" class="zero">Позначити поточне місце як центр</button><button id="right">Вправо</button></div><section id="rampPanel" class="calibrationPanel"><p>ШІМ на початку й наприкінці руху</p><form id="rampSettings">
<label>Початок руху, %<input id="startPwm" type="number" min="1" max="100" step="1" inputmode="numeric" placeholder="M1 / M2" required></label>
<label>Кінець руху, %<input id="finishPwm" type="number" min="1" max="100" step="1" inputmode="numeric" placeholder="M1 / M2" required></label>
<label>Початок зниження ШІМ, см до цілі<input id="finalPwmRampCm" type="number" min="2" max="100" step="1" inputmode="numeric" required></label>
<button id="applyRamp" type="submit">Застосувати</button></form><p id="rampStatus" role="status"></p></section>
<section id="servoTimingPanel" class="calibrationPanel"><p>Час серво в автоматичних режимах · вибрана каретка</p><form id="servoTimingSettings">
<label>Відкрито, с<input id="servoOpenSeconds" type="number" min="0.1" max="10" step="0.1" inputmode="decimal" required></label>
<label>Закрито, с<input id="servoClosedSeconds" type="number" min="0.1" max="10" step="0.1" inputmode="decimal" required></label>
<button id="applyServoTiming" type="submit">Застосувати</button></form><p id="servoTimingStatus" role="status"></p></section>
<section id="trackSettingsPanel" class="calibrationPanel"><p>Загальна довжина троса · вибрана каретка</p><form id="trackSettings">
<label>Довжина, м<input id="trackLength" type="number" min="1" max="100" step="0.1" inputmode="decimal" value="19.0" required></label>
<button id="applyTrackLength" type="submit">Застосувати</button></form><p id="trackStatus" role="status">Стандартна довжина: 19,0 м. Після зміни повторно позначте центр.</p></section>
<section id="currentLimitPanel" class="calibrationPanel" hidden><p>Захист за струмом INA226 · вибрана каретка</p><form id="currentLimitSettings">
<label>Поріг, А<input id="currentLimit" type="number" min="0.5" max="8" step="0.1" inputmode="decimal" value="5.4" required></label>
<button id="applyCurrentLimit" type="submit">Застосувати</button></form><p id="currentLimitStatus" role="status">Стандартний поріг: 5,4 А. Діє до перезавантаження.</p></section>
<section class="calibrationPanel"><p>Перевірка підсвітки</p><div class="testRow"><button data-light="red">Червоний</button><button data-light="green">Зелений</button><button data-light="mosfet">Строб 12 В</button></div><p id="lightStatus" role="status">Кожен тест блимає 3 секунди.</p></section></details>
</main><div id="noConnection" role="status"><i class="connectionPulse" aria-hidden="true"></i><strong>Немає зв’язку</strong></div><script>
(()=>{
const single=__SINGLE__,shared=__SHARED__,mixedGan=__MIXED_GAN__;
document.title="Керування каретками";
document.querySelector("h1").textContent=single?"Каретка":"Каретки";
if(single){document.getElementById("link").hidden=true;document.querySelector('[data-carriage="2"]').hidden=true;}
const $=id=>document.getElementById(id),all=q=>[...document.querySelectorAll(q)];
const carriageScroller=document.querySelector(".carriages");
carriageScroller.tabIndex=0;carriageScroller.setAttribute("aria-label","Каретки. Прокручуйте горизонтально");
carriageScroller.addEventListener("wheel",e=>{if(carriageScroller.scrollWidth<=carriageScroller.clientWidth)return;const delta=Math.abs(e.deltaX)>Math.abs(e.deltaY)?e.deltaX:e.deltaY;carriageScroller.scrollLeft+=delta;e.preventDefault()},{passive:false});
let lastStateAt=0,connected=false;
let ws,selected=1,linked=false,drag=false,jogTimer,jogPointer=null,state=[];
const lastSpeedPreset=[5,5], rampDraft=[null,null], servoDraft=[null,null], servoTimingDraft=[null,null], trackDraft=[null,null], currentLimitDraft=[null,null], trackLengths=[19,19];
const rampFields=["startPwm","finishPwm","finalPwmRampCm"];
let outer=8.8584195,inner=0.6415805,rail=9.5,limit=8.8584195,compiledLimit=8.8584195,wheelbase=0.283161,surveying=false,parking=false,parkWaitMs=0,geometry="";
$("sharedSetup").hidden=!shared;
if(shared)$("calibration").open=true;
const servoVisual=[{angle:0,last:performance.now()},{angle:0,last:performance.now()}];
const send=x=>{if(connected&&ws&&ws.readyState===1)ws.send(JSON.stringify({...x,carriage:selected}))};
const active=()=>state[selected-1]||{position:0,target:0,speed:0,maxPwm:30,program:1,mode:"стоп",servoAngle:90,servoClosed:0,servoPosition:0,servoEnabled:false,servoTravel90Ms:350};
function arcPoint(degrees){const radians=Math.PI*(1-degrees/180);return {x:100+84*Math.cos(radians),y:116-84*Math.sin(radians)}}
function showServoAngles(){
 const close=Number(servoDraft[selected-1]??active().servoClosed)||0,open=close+90;
 $("servoClosedValue").textContent=close+"°";$("servoOpen").textContent=open+"°";
 const a=arcPoint(close),b=arcPoint(open);
 $("servoCloseMarker").setAttribute("cx",a.x);$("servoCloseMarker").setAttribute("cy",a.y);
 $("servoOpenMarker").setAttribute("cx",b.x);$("servoOpenMarker").setAttribute("cy",b.y);
 $("servoArcRange").setAttribute("d",`M ${a.x} ${a.y} A 84 84 0 0 1 ${b.x} ${b.y}`);
 $("servoArc").setAttribute("aria-valuenow",close);
 $("servoArc").setAttribute("aria-valuetext",`Нуль серво ${close} градусів`);
}
function selectTrackGeometry(){
 if(shared)return;
 const total=Number(trackDraft[selected-1]?.metres??trackLengths[selected-1]);
 if(!Number.isFinite(total))return;
 rail=total/2;limit=Math.max(0,rail-wheelbase/2);geometry="";
 const scale=Math.max(.05,limit/Math.max(.001,compiledLimit));
 const metres=value=>(value*scale).toFixed(value*scale<1?1:0);
 document.querySelector('[data-program="2"] small').textContent=`від центра, розмах ${metres(2)}–${metres(4)}–${metres(6)} м і назад`;
 document.querySelector('[data-program="3"] small').textContent=`переходи ${metres(6)}–${metres(14)} м у межах троса`;
 document.querySelector('[data-program="4"] small').textContent=`довгі переходи від ${metres(4)} м`;
}
function readServoAngles(){
 const close=Number(servoDraft[selected-1]??active().servoClosed)||0;
 return {servoClosed:close,servoOpen:close+90};
}
function sendServo(enabled){const angles=readServoAngles();if(angles)send({type:"servo",enabled,...angles})}
let lastServoZeroSentAt=0;
function previewServoZero(force=false){
 const now=performance.now();
 if(!force&&now-lastServoZeroSentAt<60)return;
 lastServoZeroSentAt=now;
 sendServo(false);
}
const lightNames=["","Червоний LED","Зелений LED","Строб 12 В"];
const pct=v=>Math.max(0,Math.min(100,(v+rail)/(2*rail)*100))+"%";
const targetPct=v=>pct(v);
const targetOnRail=v=>Math.abs(v)<=1-wheelbase/2?v/(1-wheelbase/2):v+Math.sign(v)*wheelbase/2;
function drawRail(){
 const key=[outer,inner,rail,limit,wheelbase].join("/");
 if(key===geometry)return;
 geometry=key;
 $("rail").classList.toggle("shared",shared);
 $("rail").replaceChildren();
 for(const [lo,hi] of shared?[[-outer,-inner],[inner,outer]]:[]){
  const zone=document.createElement("span");
  zone.style.left=pct(lo);zone.style.right=pct(-hi);
  $("rail").append(zone);
 }
 const ticks=document.querySelector(".ticks");
 ticks.replaceChildren();
 const stop=Number(((shared?outer:limit)+wheelbase/2).toFixed(2));
 const marks=new Set([-stop,0,stop]);
 for(let n=Math.ceil(-2*stop);n<=Math.floor(2*stop);n++)marks.add(n/2);
 for(const v of [...marks].sort((a,b)=>a-b)){
  const edge=Math.abs(v)===stop,metre=Number.isInteger(v),major=edge||v%2===0;
  const tick=document.createElement("i");
  tick.className="tick"+(major?" major":metre?" metre":"");tick.style.left=pct(v);
  if(major||v%3===0){
   const label=document.createElement("span");
   if(!edge&&v!==0)label.className=v%2!==0?"narrowTickLabel":v%3!==0?"wideTickLabel":"";
   label.textContent=v===0?"центр":(v<0?"−":"+")+Math.abs(v);
   tick.append(label);
  }
  ticks.append(tick);
 }
 if(shared)$("sharedInstructions").textContent="Поставте каретку 1 ліворуч, каретку 2 праворуч. Відміряйте від кожного краю "+(rail-outer-wheelbase/2).toFixed(3)+" м до центра зовнішнього колеса. Утримуйте кнопку в напрямку свого краю, відпустіть на мітці, виберіть «Позначити край». Коли обидва краї позначено, запустіть калібрування.";
}
function setConnected(value){
 connected=value;
 $("noConnection").hidden=value;
 document.querySelector("main").inert=!value;
 $("dot").classList.toggle("ok",value);
 $("status").textContent=value?"Сайт онлайн":"Немає зв’язку із сайтом";
 if(!value)stopJog();
}
function redraw(){
 const c=active(),p=Number(c.position)||0,centreTarget=Number(c.target)||0;
 const t=!shared&&!(mixedGan&&selected===2)?targetOnRail(centreTarget):centreTarget;
 const visual=servoVisual[selected-1],now=performance.now(),targetAngle=Number(c.servoPosition)||0;
 const maxStep=Math.max(0,now-visual.last)*90/Math.max(1,Number(c.servoTravel90Ms)||350);
 const delta=targetAngle-visual.angle;
 visual.angle+=Math.sign(delta)*Math.min(Math.abs(delta),maxStep);visual.last=now;
 const gan=mixedGan&&selected===2;
 const byPercent=c.speed===0;
 $("speedControls").hidden=gan;
 $("percentSpeed").disabled=$("metricSpeed").disabled=$("pwmLimit").disabled=!c.online||gan;
 $("percentSpeed").setAttribute("aria-pressed",String(byPercent));
 $("metricSpeed").setAttribute("aria-pressed",String(!byPercent));
 $("pwmLimitRow").hidden=!byPercent;
 $("speedPresets").hidden=byPercent;
 if(!gan&&c.online&&!byPercent)lastSpeedPreset[selected-1]=c.speed;
 if(document.activeElement!==$("pwmLimit")){
  $("pwmLimit").value=c.maxPwm??20;
  $("pwmValue").value=$("pwmLimit").value+"%";
 }
 const draft=rampDraft[selected-1];
 if(draft&&rampFields.every(key=>draft[key]===c[key]))rampDraft[selected-1]=null;
 const ramp=rampDraft[selected-1];
 $("rampPanel").hidden=gan;
 $("applyRamp").disabled=!c.online||gan;
 for(const key of rampFields){
  const input=$(key),value=(ramp??c)[key];
  input.disabled=$("applyRamp").disabled;
  if(document.activeElement!==input)input.value=Number.isFinite(value)?value:"";
 }
 $("rampStatus").textContent=!c.online?"Каретка офлайн.":ramp?(ramp.sent?"Очікуємо підтвердження каретки.":"Натисни «Застосувати»."):
   "Діє на вибраній каретці до перезавантаження.";
 const timing=servoTimingDraft[selected-1];
 if(timing&&timing.openMs===c.servoOpenMs&&timing.closedMs===c.servoClosedMs)servoTimingDraft[selected-1]=null;
 const pendingTiming=servoTimingDraft[selected-1];
 $("servoTimingPanel").hidden=gan;
 $("applyServoTiming").disabled=!c.online||gan;
 for(const [id,key] of [["servoOpenSeconds","openMs"],["servoClosedSeconds","closedMs"]]){
  const input=$(id),value=(pendingTiming??{openMs:c.servoOpenMs,closedMs:c.servoClosedMs})[key];
  input.disabled=$("applyServoTiming").disabled;
  if(document.activeElement!==input)input.value=Number.isFinite(value)?(value/1000).toFixed(1):"";
 }
 $("servoTimingStatus").textContent=!c.online?"Каретка офлайн.":pendingTiming?
   (pendingTiming.sent?"Очікуємо підтвердження каретки.":"Натисни «Застосувати»."):
   "Діє на вибраній каретці до перезавантаження.";
 const pendingTrack=trackDraft[selected-1];
 if(pendingTrack&&Math.abs(pendingTrack.metres-trackLengths[selected-1])<.001)trackDraft[selected-1]=null;
 const currentTrack=trackDraft[selected-1];
 $("trackSettingsPanel").hidden=gan||shared;
 $("applyTrackLength").disabled=!c.online||gan||shared||c.moving;
 $("trackLength").disabled=$("applyTrackLength").disabled;
 if(document.activeElement!==$("trackLength"))$("trackLength").value=Number(currentTrack?.metres??trackLengths[selected-1]).toFixed(1);
 $("trackStatus").textContent=!c.online?"Каретка офлайн.":c.moving?"Спочатку зупиніть каретку.":currentTrack?
   (currentTrack.sent?"Очікуємо підтвердження каретки.":"Натисни «Застосувати»."):
   `Стандартна довжина: ${trackLengths[selected-1].toFixed(1)} м. Межі та режими масштабуються автоматично.`;
 const draftLimit=currentLimitDraft[selected-1];
 if(draftLimit&&Math.abs(draftLimit.amps-Number(c.currentLimitA))<.001)currentLimitDraft[selected-1]=null;
 const pendingLimit=currentLimitDraft[selected-1];
 $("currentLimitPanel").hidden=!c.hasIna226||gan;
 $("applyCurrentLimit").disabled=!c.online||!c.hasIna226||c.moving||c.servoEnabled||c.locked;
 $("currentLimit").disabled=$("applyCurrentLimit").disabled;
 if(document.activeElement!==$("currentLimit"))$("currentLimit").value=Number(pendingLimit?.amps??c.currentLimitA??5.4).toFixed(1);
 $("currentLimitStatus").textContent=!c.online?"Каретка офлайн.":c.moving||c.servoEnabled?"Спочатку зупиніть мотори й серво.":c.locked?"Дочекайтеся зняття блокування.":pendingLimit?
   (pendingLimit.sent?"Очікуємо підтвердження каретки.":"Натисни «Застосувати»."):
   "Поріг для вибраної каретки діє до перезавантаження.";
 selectTrackGeometry();
 const ganLimit=Number(c.estimatedTravelLimit)||0;
 drawRail();
 if(!shared){
  const edge=gan?ganLimit:limit+wheelbase/2;
  $("target").min=-edge;
  $("target").max=edge;
  $("target").style.left=pct(-edge);
  $("target").style.width="calc("+pct(edge)+" - "+pct(-edge)+")";
 }
 if(mixedGan){
  $("zero").disabled=gan&&(!c.online||!c.calibrated||c.moving);
  $("left").disabled=$("right").disabled=gan&&(!c.online||!c.centered||ganLimit<=0.01);
 }
 if(!shared&&!gan){
  $("zero").disabled=!c.online||!c.ready||c.moving;
  $("left").disabled=$("right").disabled=!c.online||!c.ready||!c.centered;
 }
 const positionKnown=c.online&&c.centered&&c.calibrated;
 $("odometry").hidden=!positionKnown||!Number.isFinite(c.fromReference);
 if(!$("odometry").hidden){
  const reference=shared?"Від зовнішньої мітки":"Від точки відліку";
  const edge=selected===1?c.leftWheelM+rail:rail-c.rightWheelM;
  if(gan) $("odometry").textContent="Оцінка за часом від центра "+c.fromReference.toFixed(2)+" м · межа ±"+ganLimit.toFixed(2)+" м";
  else $("odometry").textContent=reference+" "+c.fromReference.toFixed(3)+" м · ліве колесо "+c.leftWheelM.toFixed(3)+" м · праве "+c.rightWheelM.toFixed(3)+" м"+
    (shared?" · від краю до зовнішнього колеса "+edge.toFixed(3)+" м":"");
 }
 const parkSeconds=Math.ceil(parkWaitMs/1000);
 const parkTime=Math.floor(parkSeconds/60)+":"+String(parkSeconds%60).padStart(2,"0");
 const parkingText=parking?"Повернення кареток до зовнішніх міток":parkWaitMs?
   "Повернення до міток через "+parkTime:"";
 $("parkingStatus").hidden=!parkingText;
 if($("parkingStatus").textContent!==parkingText)$("parkingStatus").textContent=parkingText;
 const bothReady=state.length===2&&state.every(x=>x.online&&x.ready);
 const sharedReady=bothReady&&state.every(x=>x.surveyed);
 if(shared){
  state.forEach((x,i)=>{
   const marker=$("node"+(i+1));
   marker.hidden=!x.online||!x.centered;marker.style.left=pct(x.position);
   marker.classList.toggle("selected",i===selected-1);
  });
  for(let i=state.length;i<2;i++)$("node"+(i+1)).hidden=true;
  const [lo,hi]=selected===1?[-outer,-inner]:[inner,outer];
  $("target").min=lo;
  $("target").max=hi;
  const left=pct(lo),right=pct(hi);
  $("target").style.left=left;$("target").style.width="calc("+right+" - "+left+")";
  $("zero").textContent="Позначити край";
  $("zero").disabled=!bothReady||c.moving||c.centered||surveying;
  $("left").disabled=!bothReady||surveying||(!sharedReady&&(selected!==1||c.centered));
  $("right").disabled=!bothReady||surveying||(!sharedReady&&(selected!==2||c.centered));
  $("clearReference").disabled=!bothReady||surveying||!c.centered||state.some(x=>x.moving);
  $("survey").disabled=!bothReady||surveying||!state.every(x=>x.atOuterMark);
  $("surveyState").textContent=surveying?"Каретки їдуть до меж своїх зон…":sharedReady?"Трос відкалібровано":state.map((x,i)=>"Каретка "+(i+1)+(x.centered?" · край позначено":" · позначте край")).join(" | ");
 }
 $("battery").hidden=c.hasIna226===false;
 $("battery").textContent=c.online&&Number.isFinite(c.volts)?"Живлення каретки · "+c.volts.toFixed(2)+" В"+
   (Number.isFinite(c.amps)?" · сумарний струм "+c.amps.toFixed(2)+" А · "+c.watts.toFixed(1)+" Вт":" · струм недоступний")+
   (Number.isFinite(c.charge)?" · заряд ≈ "+c.charge.toFixed(0)+"%":""):"Живлення каретки —";
 $("encoder").textContent=gan?"GAN · позиція за часом":c.online&&Number.isFinite(c.enc1)?"Імпульси A/B · M1 "+c.enc1+" · M2 "+c.enc2:"Енкодери —";
 $("measuredPwm").hidden=gan;
 $("measuredPwm").textContent=c.online&&Number.isFinite(c.wheelPwm1)&&Number.isFinite(c.wheelPwm2)?
   "ШІМ коліс · M1 "+c.wheelPwm1.toFixed(1)+"% · M2 "+c.wheelPwm2.toFixed(1)+"%":"ШІМ коліс —";
 const measured=Number.isFinite(c.wheelSpeed1)&&Number.isFinite(c.wheelSpeed2);
 $("measuredSpeed").textContent=gan?"ШІМ калібрування · "+(c.speed??"—")+"%":!c.online||!Number.isFinite(c.countsPerSec1)?"Швидкість коліс —":
   measured?"Швидкість коліс · M1 "+(c.wheelSpeed1*3.6).toFixed(2)+" км/год ("+c.wheelRpm1.toFixed(0)+" об/хв) · M2 "+(c.wheelSpeed2*3.6).toFixed(2)+" км/год ("+c.wheelRpm2.toFixed(0)+" об/хв)":
   "Частота енкодерів · M1 "+Math.round(c.countsPerSec1)+" · M2 "+Math.round(c.countsPerSec2)+" відл./с";
 const lightBlock=!c.online?"Каретка офлайн.":!c.powered?"Перевір живлення каретки та повідомлення про помилки.":
   c.moving||c.servoEnabled?"Зупини рух і вимкни серво, щоб перевірити підсвітку.":"";
 $("lightStatus").textContent=lightBlock||(lightNames[c.lightTest]?lightNames[c.lightTest]+" блимає…":"Кожен тест блимає 3 секунди.");
 all("[data-light]").forEach(button=>button.disabled=Boolean(lightBlock));
 const faults=state.flatMap((item,i)=>{
  if(!item.online)return [];
  const prefix=single?"":"Каретка "+(i+1)+" · ";
  const alerts=[];
  if(item.fault)alerts.push(prefix+(item.faultMotor?"M"+item.faultMotor+" · ":"")+item.fault);
  if(Number(item.tripAmps)>0)alerts.push(prefix+"Струм "+Number(item.tripAmps).toFixed(2)+" А перевищував встановлений поріг. Рух зупинено."+
    (item.overCurrent?" Дочекайтеся нормального струму.":" Нова команда доступна; перевірте навантаження."));
  if(item.locked&&!item.overCurrent)alerts.push(prefix+"Низька напруга батареї. Зарядіть її та скиньте блокування.");
  return alerts;
 });
 const message=faults.join("\n");
 if($("driveFault").textContent!==message)$("driveFault").textContent=message;
 $("driveFault").hidden=!faults.length;
 $("interlock").textContent=!c.online?"Офлайн":c.overCurrent?"Зупинка · перевищено поріг струму "+Number(c.currentLimitA||5.4).toFixed(1)+" А. Автоматичне відновлення після 1 с за нормального струму.":c.locked?"Зупинка · низька напруга":c.fault?"":!c.ready?"Приводи заблоковані":gan&&!c.calibrated?"Внесіть заміри в обидва боки та довжину троса в PairSettings.h":gan&&ganLimit<=0.01?"Запас вичерпано. Встановіть каретку в центр та підтвердьте мітку":!Number.isFinite(c.maxSpeed)?"Швидкість ще не відкалібрована":!positionKnown?"Для руху в метрах позначте точку відліку":shared&&!sharedReady?"Для руху в метрах відкалібруйте обидві каретки":"";
 $("batteryReset").hidden=!c.fault&&(!c.locked||c.overCurrent);
 $("batteryReset").textContent=c.fault?"Скинути помилку приводів":"Скинути блокування після заряджання";
 $("target").disabled=!c.ready||!positionKnown||!Number.isFinite(c.maxSpeed)||(gan&&ganLimit<=0.01)||(shared&&!sharedReady);
 $("targetIcon").hidden=shared||!positionKnown;
 $("targetDot").hidden=!positionKnown;
 $("pos").textContent=positionKnown?p.toFixed(3):"—";$("which").textContent=mixedGan?(gan?"GAN · оцінка":"BK370"):"каретка "+selected;
 $("targetIcon").style.left=pct(p);$("targetDot").style.left=targetPct(t);
 if(!drag)$("target").value=t;
 all("[data-speed]").forEach(b=>{
  b.disabled=gan||!c.online;
  b.setAttribute("aria-pressed",!gan&&Number(b.dataset.speed)===c.speed);
 });
 const operating=(shared||linked?state:[c]).some(x=>x.moving||x.servoEnabled||x.lightTest)||surveying||parking||parkWaitMs>0;
 $("stop").textContent=operating?"СТОП":"СТАРТ";
 const canStart=c.ready&&positionKnown&&(!gan||ganLimit>0.01)&&(!shared||sharedReady);
 $("stop").disabled=!operating&&!canStart;
 all("[data-program]").forEach(b=>b.disabled=!canStart);
 const phase=visual.angle<targetAngle-1?"відкривається":visual.angle>targetAngle+1?"закривається":targetAngle?"відкрито":"закрито";
 $("servoState").textContent=c.servoEnabled?phase+" · "+Math.round(visual.angle)+"°":"вимкнено · 0°";
 $("servoArm").style.transform="translateY(-50%) rotate("+(visual.angle-90)+"deg)";
 all(".carriage").forEach(b=>{const carriage=state[Number(b.dataset.carriage)-1];b.classList.toggle("active",Number(b.dataset.carriage)===selected);b.classList.toggle("moving",Boolean(carriage&&carriage.online&&Math.abs(Number(carriage.outputPwm)||0)>0))});
 all("[data-program]").forEach(b=>b.classList.toggle("active",Number(b.dataset.program)===Number(c.program)));
 for(const [id,pressed] of [["servoOff",!c.servoEnabled],["servoOn",!!c.servoEnabled]]){
  $(id).classList.toggle("active",pressed);
  $(id).setAttribute("aria-pressed",pressed);
 }
}
function setState(s){
 state=s.carriages||state;linked=!!s.linked;surveying=!!s.surveying;parking=!!s.parking;parkWaitMs=Number(s.parkWaitMs)||0;
 if(Array.isArray(s.trackLengths))for(let i=0;i<2;i++)if(Number.isFinite(Number(s.trackLengths[i])))trackLengths[i]=Number(s.trackLengths[i]);
 state.forEach((c,i)=>{if(servoDraft[i]===null&&c.online)servoDraft[i]=Math.max(0,Math.min(90,Number(c.servoClosed)||0))});
 showServoAngles();
 if(Number.isFinite(s.railM))rail=s.railM;
 if(Number.isFinite(s.limitM)){limit=s.limitM;compiledLimit=s.limitM;}
 if(Number.isFinite(s.wheelbaseM))wheelbase=s.wheelbaseM;
 if(shared&&Number.isFinite(s.outerM)&&Number.isFinite(s.innerM)){outer=s.outerM;inner=s.innerM;}
 const nodeConnected=!!s.nodeOnline;
 $("link").classList.toggle("active",linked);$("link").setAttribute("aria-pressed",linked);
 $("link").classList.toggle("offline",!nodeConnected);
 $("link").title=!nodeConnected?"Немає сигналу другої каретки":linked?"Синхронні команди для обох кареток":"Окремі команди для кожної каретки";
 $("link").setAttribute("aria-label",$("link").title);
 lastStateAt=performance.now();if(!connected)setConnected(true);
 state.forEach((c,i)=>{const e=$("state"+(i+1)),r=Number(c.rssi||-127),level=!c.online?0:r>=-55?4:r>=-67?3:r>=-75?2:1;e.className="state "+(c.online?"online":"off")+" level-"+level;e.querySelector(".stateLabel").textContent=c.online?"онлайн":"офлайн"});
 redraw()
}
function disconnect(socket){
 if(ws!==socket)return;
 ws=null;
 setConnected(false);
 socket.close();
 setTimeout(connect,250);
}
function connect(){
 const socket=new WebSocket("ws://"+location.hostname+":81/");
 ws=socket;
 let receivedState=false;
 socket.onmessage=e=>{
  if(socket!==ws)return;
  try{const s=JSON.parse(e.data);if(s.type==="state"){receivedState=true;setState(s)}if(s.type==="notice")$("notice").textContent=s.message}catch(_){}
 };
 socket.onclose=()=>disconnect(socket);
 setTimeout(()=>{if(ws===socket&&!receivedState)disconnect(socket)},2000);
}
all(".carriage").forEach(b=>b.onclick=()=>{stopJog();selected=Number(b.dataset.carriage);showServoAngles();redraw()});
$("link").onclick=()=>send({type:"link",enabled:!linked});
all("[data-speed]").forEach(b=>b.onclick=()=>send({type:"speed",speed:Number(b.dataset.speed)}));
$("percentSpeed").onclick=()=>send({type:"speed",speed:0});
$("metricSpeed").onclick=()=>send({type:"speed",speed:lastSpeedPreset[selected-1]});
$("pwmLimit").oninput=()=>{$("pwmValue").value=$("pwmLimit").value+"%"};
$("pwmLimit").onchange=()=>send({type:"pwm_limit",percent:$("pwmLimit").valueAsNumber});
function readRampFields(){return Object.fromEntries(rampFields.map(key=>[key,$(key).valueAsNumber]))}
for(const key of rampFields)$(key).oninput=()=>{
 rampDraft[selected-1]=readRampFields();
};
$("rampSettings").onsubmit=event=>{
 event.preventDefault();
 if(!event.currentTarget.checkValidity())return;
 const ramp=readRampFields();
 rampDraft[selected-1]={...ramp,sent:true};
 send({type:"ramp_pwm",start:ramp.startPwm,finish:ramp.finishPwm,finalPwmRampCm:ramp.finalPwmRampCm});
};
function readServoTiming(){return {openMs:Math.round($("servoOpenSeconds").valueAsNumber*1000),closedMs:Math.round($("servoClosedSeconds").valueAsNumber*1000)}}
for(const id of ["servoOpenSeconds","servoClosedSeconds"])$(id).oninput=()=>{servoTimingDraft[selected-1]=readServoTiming()};
$("servoTimingSettings").onsubmit=event=>{
 event.preventDefault();
 if(!event.currentTarget.checkValidity())return;
 const timing=readServoTiming();
 servoTimingDraft[selected-1]={...timing,sent:true};
 send({type:"servo_timing",...timing});
};
$("trackLength").oninput=()=>{trackDraft[selected-1]={metres:$("trackLength").valueAsNumber};selectTrackGeometry();drawRail()};
$("trackSettings").onsubmit=event=>{
 event.preventDefault();
 if(!event.currentTarget.checkValidity())return;
 const metres=$("trackLength").valueAsNumber;
 trackDraft[selected-1]={metres,sent:true};
 send({type:"track_length",metres});
};
$("currentLimit").oninput=()=>{currentLimitDraft[selected-1]={amps:$("currentLimit").valueAsNumber}};
$("currentLimitSettings").onsubmit=event=>{
 event.preventDefault();
 if(!event.currentTarget.checkValidity())return;
 const amps=$("currentLimit").valueAsNumber;
 currentLimitDraft[selected-1]={amps,sent:true};
 send({type:"current_limit",amps});
};
$("target").onpointerdown=()=>drag=true;
$("target").onpointercancel=()=>{drag=false;redraw()};
$("target").oninput=()=>$("targetDot").style.left=targetPct(+$("target").value);
$("target").onchange=()=>{drag=false;send({type:"target",position:+$("target").value})};
$("survey").onclick=()=>send({type:"survey"});
$("clearReference").onclick=()=>send({type:"clear_reference"});
$("stop").onclick=()=>{const starting=$("stop").textContent==="СТАРТ";const angles=starting?readServoAngles():{};if(angles!==null)send({type:starting?"start":"stop",...angles})};
all("[data-light]").forEach(b=>b.onclick=()=>send({type:"light_test",output:b.dataset.light}));
$("batteryReset").onclick=()=>send({type:"battery_reset"});
$("zero").onclick=()=>send({type:"zero"});
all("[data-program]").forEach(b=>b.onclick=()=>{const angles=readServoAngles();if(angles)send({type:"program",id:+b.dataset.program,...angles})});
function setServoZero(value,force=false){
 servoDraft[selected-1]=Math.max(0,Math.min(90,Math.round(Number(value)||0)));
 showServoAngles();previewServoZero(force);
}
function setServoZeroFromArc(event){
 const bounds=$("servoArc").getBoundingClientRect();
 const x=Math.max(0,Math.min(200,(event.clientX-bounds.left)*200/bounds.width));
 const rawY=Math.max(0,Math.min(170,(event.clientY-bounds.top)*170/bounds.height));
 // Project below the arc onto its baseline so dragging under 0° stays at 0°.
 const y=Math.min(rawY,116);
 const angle=180-Math.atan2(116-y,x-100)*180/Math.PI;
 setServoZero(angle);
}
function finishServoArc(event){
 const arc=$("servoArc");
 if(arc.hasPointerCapture(event.pointerId))arc.releasePointerCapture(event.pointerId);
 previewServoZero(true);
}
$("servoArc").onpointerdown=event=>{
 if(event.button!==undefined&&event.button!==0)return;
 const bounds=$("servoArc").getBoundingClientRect();
 const x=(event.clientX-bounds.left)*200/bounds.width;
 const y=(event.clientY-bounds.top)*170/bounds.height;
 const close=Number(servoDraft[selected-1]??active().servoClosed)||0;
 const point=arcPoint(close);
 const nearWhite=Math.hypot(x-point.x,y-point.y)<=30;
 const belowZero=x<=55&&y>=95;
 if(!nearWhite&&!belowZero)return;
 event.preventDefault();
 $("servoArc").setPointerCapture(event.pointerId);
 setServoZeroFromArc(event);
};
$("servoArc").onpointermove=event=>{if($("servoArc").hasPointerCapture(event.pointerId))setServoZeroFromArc(event)};
$("servoArc").onpointerup=finishServoArc;
$("servoArc").onpointercancel=finishServoArc;
$("servoArc").onkeydown=event=>{
 const current=Number(servoDraft[selected-1]??active().servoClosed)||0;
 let next=current;
 if(event.key==="ArrowLeft"||event.key==="ArrowDown")next--;
 else if(event.key==="ArrowRight"||event.key==="ArrowUp")next++;
 else if(event.key==="Home")next=0;
 else if(event.key==="End")next=90;
 else return;
 event.preventDefault();setServoZero(next,true);
};
$("servoOff").onclick=()=>sendServo(false);
$("servoOn").onclick=()=>sendServo(true);
function stopJog(event){
 if(jogPointer===null||(event&&event.pointerId!==undefined&&event.pointerId!==jogPointer))return;
 jogPointer=null;
 clearInterval(jogTimer);
 send({type:"jog",direction:"stop"});
}
for(const [id,dir] of [["left","left"],["right","right"]]){
 const b=$(id);
 b.onpointerdown=e=>{
  if(e.button!==0||jogPointer!==null||!ws||ws.readyState!==WebSocket.OPEN)return;
  e.preventDefault();
  b.setPointerCapture(e.pointerId);
  jogPointer=e.pointerId;
  const refresh=()=>send({type:"jog",direction:dir});
  refresh();
  jogTimer=setInterval(refresh,160);
 };
 b.onpointerup=stopJog;
 b.onpointercancel=stopJog;
 b.onlostpointercapture=stopJog;
}
window.addEventListener("blur",stopJog);
document.addEventListener("visibilitychange",()=>{if(document.hidden)stopJog()});
setInterval(()=>{
 if(connected&&performance.now()-lastStateAt>=500)disconnect(ws);
},100);
setInterval(()=>send({type:"heartbeat"}),200);
setConnected(false);
connect()
})();
</script></body></html>
)HTML";
}
