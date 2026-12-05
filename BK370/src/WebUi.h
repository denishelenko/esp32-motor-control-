#pragma once
#include <Arduino.h>
namespace bk370 {
inline const char WEB_HTML[] PROGMEM = R"HTML(
<!doctype html><html lang="uk"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<title>Керування каретками</title><style>
:root{color-scheme:dark;font-family:system-ui,-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;--ink:#171D19;--panel:#29332B;--mid:#465649;--accent:#D99A50;--paper:#F2EDE3;--line:#536153;--muted:#BAC2B2}*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}body{margin:0;background:var(--ink);color:var(--paper);min-height:100svh;padding:16px;display:grid;place-items:center}main{width:min(720px,100%);background:var(--panel);border:1px solid var(--line);border-radius:24px;padding:20px;box-shadow:0 22px 60px #0008}header{display:grid;grid-template-columns:1fr auto 1fr;align-items:center;gap:12px}h1{font-size:1.25rem;margin:0}.status{font-size:.78rem;color:var(--muted);display:flex;gap:7px;align-items:center;justify-self:end}.dot{width:9px;height:9px;border-radius:50%;background:var(--mid)}.dot.ok{background:var(--accent);box-shadow:0 0 8px var(--accent)}
.carriages{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;margin:18px 0 12px}.carriage{min-width:0;border:1px solid var(--mid);border-radius:17px;background:var(--ink);min-height:117px;padding:10px;cursor:pointer;color:var(--paper);position:relative;text-align:left}.carriage.active{border:2px solid var(--accent);background:#354339}.carriage .state{position:absolute;right:10px;top:11px;font-size:.67rem;color:var(--muted);display:flex;align-items:center;gap:5px}.carriage .state.online{color:#D99A50}.carriage .state.off{color:#B75E50}.signal{display:flex;align-items:flex-end;gap:2px;height:14px}.signal b{display:block;width:3px;background:var(--mid);border-radius:1px;opacity:.3}.signal b:nth-child(1){height:5px}.signal b:nth-child(2){height:8px}.signal b:nth-child(3){height:11px}.signal b:nth-child(4){height:14px}.state.level-1 .signal b:nth-child(1){background:#e15f57;opacity:1}.state.level-2 .signal b:nth-child(-n+2){background:#e1a14e;opacity:1}.state.level-3 .signal b:nth-child(-n+3),.state.level-4 .signal b{background:#fff;opacity:1}.state.off .signal b{background:#B75E50;opacity:.25}.cart{display:block;width:min(158px,100%);height:76px;margin:5px auto 0}.cart .cable{stroke:#aeb5aa;stroke-width:3;stroke-linecap:round}.cart .carriage-stem{fill:#090b0a;stroke:#667168;stroke-width:2}.cart .carriage-bar{fill:#0b0d0c;stroke:#828d84;stroke-width:2.4}.cart .carriage-panel{fill:#252b27;stroke:#7e897f;stroke-width:1.6}.cart .wheel-shell{fill:#c7ccc2;stroke:#252d28;stroke-width:3}.cart .wheel-face{fill:#414a43}.cart .wheel-hub{fill:#dce0d6}.cart .led-halo{fill:#f04a3b;opacity:0}.cart .led-core{fill:#6d2824}.carriage.moving .cart .led-core{animation:cartLed .65s steps(1,end) infinite}.carriage.moving .cart .led-halo{animation:cartHalo .65s steps(1,end) infinite}@keyframes cartLed{0%,49%{fill:#ff4d3d}50%,100%{fill:#6d2824}}@keyframes cartHalo{0%,49%{opacity:.5}50%,100%{opacity:0}}@media(prefers-reduced-motion:reduce){.carriage.moving .cart .led-core,.carriage.moving .cart .led-halo{animation:none}.carriage.moving .cart .led-core{fill:#ff4d3d}.carriage.moving .cart .led-halo{opacity:.25}}.chain{width:52px;height:26px;display:grid;place-items:center;padding:0;border:1px solid var(--mid);background:var(--mid);color:#fff;border-radius:999px;cursor:pointer}.chain svg{display:block;width:45px;height:16px;fill:currentColor}.chain .linkedIcon{display:none}.chain.active .linkedIcon{display:inline}.chain.active .brokenIcon{display:none}.chain.active{color:#fff;border-color:var(--ink);background:var(--ink);box-shadow:0 0 11px #D99A5044}
.readout{text-align:center;margin:8px 0}.readout strong{font-size:2.55rem;letter-spacing:-.06em}.readout span{font-size:.8rem;color:var(--muted)}.railWrap{position:relative;padding:34px 3px 30px}.rail{height:14px;border-radius:20px;background:#465649;box-shadow:inset 0 2px 5px #0009}.centre{position:absolute;left:50%;top:28px;width:2px;height:28px;background:var(--paper)}.ipsc{position:absolute;z-index:2;top:0;width:44px;height:58px;transform:translateX(-50%);filter:drop-shadow(0 2px 4px #000);pointer-events:none}.ipsc .target-outline{fill:var(--paper);stroke:var(--ink);stroke-width:5}.ipsc .target-zone{fill:none;stroke:var(--mid);stroke-width:4}.ipsc text{fill:var(--mid);font:700 21px system-ui;text-anchor:middle}.targetDot{position:absolute;z-index:1;top:30px;width:10px;height:10px;margin-left:-5px;border-radius:50%;background:var(--accent);border:2px solid var(--paper);box-shadow:0 0 8px #D99A5099;pointer-events:none}input[type=range].target{position:absolute;left:0;top:4px;width:100%;height:55px;margin:0;opacity:.01;cursor:pointer;touch-action:pan-x;z-index:3}.ticks{display:flex;justify-content:space-between;margin-top:10px;color:var(--muted);font-size:.74rem}.speed{display:grid;grid-template-columns:auto 1fr 48px;align-items:center;gap:10px;margin:10px 0 16px;color:var(--muted)}input[type=range]{accent-color:var(--accent)}output{color:var(--paper);font-weight:800;text-align:right}.stop{width:100%;min-height:55px;border:1px solid var(--accent);border-radius:15px;background:#465649;color:var(--paper);font-weight:900;font-size:1rem;cursor:pointer}.programs{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin-top:13px}.programs button,.manual button{background:var(--ink);border:1px solid var(--mid);color:var(--paper);border-radius:12px;min-height:49px;font-weight:750;cursor:pointer}.programs button.active{background:var(--mid);border-color:var(--accent)}details{margin-top:14px;border-top:1px solid var(--line);padding-top:11px}summary{cursor:pointer;color:var(--muted)}.manual{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px;margin-top:10px}.manual .zero{grid-column:1/-1}button:disabled{opacity:.45}.sectionTitle{font-size:.8rem;color:var(--muted);margin:15px 0 7px;font-weight:700}.servo{display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin-top:12px}.servo span{font-size:.8rem;color:var(--muted);margin-right:auto}.servo button{min-width:58px;min-height:38px;border:1px solid var(--mid);border-radius:11px;background:var(--ink);color:var(--paper);font-weight:750;cursor:pointer}.servo button.active{background:var(--mid);border-color:var(--accent)}.servo small{flex-basis:100%;color:var(--muted);font-size:.72rem}.automation{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;align-items:start}.automation .programs{grid-template-columns:1fr;gap:8px;margin-top:0}.programs small{display:block;color:var(--accent);font-weight:500;margin-top:3px}.servoPanel{border:1px solid var(--line);border-radius:14px;padding:9px;min-height:100%}.servoTitle{text-align:center;color:var(--muted);font-size:.76rem;margin:1px 0 9px}.servoButtons{display:grid;grid-template-columns:1fr 1fr;gap:8px}.servoButtons button{background:var(--ink);border:1px solid var(--mid);color:var(--paper);border-radius:12px;min-height:49px;font-weight:750;cursor:pointer}.servoButtons button.active{background:var(--mid);border-color:var(--paper)}.servoButtons button.selected{border-color:var(--paper)}.servoVisual{height:80px;display:grid;place-items:center;margin:7px 0 3px}.servoDial{position:relative;width:64px;height:64px;border:1px solid var(--mid);border-radius:50%;background:var(--ink)}.servoDial:after{content:"";position:absolute;left:50%;top:50%;width:9px;height:9px;transform:translate(-50%,-50%);border-radius:50%;background:var(--paper)}.servoArm{position:absolute;left:50%;top:50%;width:25px;height:4px;border-radius:4px;background:var(--paper);transform-origin:2px 50%;transform:translateY(-50%) rotate(-90deg)}.servoState{text-align:center;color:var(--muted);font-size:.75rem;min-height:18px}.manual{grid-template-columns:1fr 1.5fr 1fr}.manual .zero{grid-column:auto;font-size:.72rem;line-height:1.2;padding:5px}button{-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
@media(max-width:520px){body{padding:0;display:block}main{min-height:100svh;border:0;border-radius:0;padding:max(19px,env(safe-area-inset-top)) 16px max(24px,env(safe-area-inset-bottom));box-shadow:none}.carriages{margin-top:15px}.cart{transform:scale(.88);margin:-1px auto -3px}.programs{grid-template-columns:1fr 1fr}.programs button{min-height:55px}.readout strong{font-size:2.3rem}.manual button{min-height:55px}}
.readout strong{font-size:1rem;letter-spacing:normal}.chain{width:62.4px;height:27.3px}.chain svg{width:54px;height:16.8px}.railWrap{padding:44px 3px 38px}.centre{top:38px}.ipsc{top:51px;width:82.368px;height:108.576px;transform:translate(-50%,-50%)}.ipsc .target-outline{fill:#D99A50;stroke:#000}.ipsc .target-rim{fill:none;stroke:#000;stroke-width:3}.ipsc .target-zone{stroke:#000}.ipsc text{fill:#000;font-size:28px}.targetDot{top:46px}.ticks{position:relative;height:45px;margin-top:5px;font-size:.7rem}.tick{position:absolute;top:0;width:1px;height:8px;transform:translateX(-50%);background:var(--mid);font-style:normal}.tick.major{width:2px;height:15px;background:var(--accent)}.tick span{position:absolute;top:31px;left:50%;transform:translateX(-50%);white-space:nowrap}.tick:first-child span{left:0;transform:none}.tick:last-child span{left:0;transform:translateX(-100%)}input[type=range].target{top:16px;height:70px}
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
.servoArc{display:block;width:100%;margin-top:4px;color:var(--muted);font-size:.75rem}.servoArc svg{display:block;width:100%;height:auto;touch-action:none;cursor:crosshair;border-radius:10px}.servoArc svg:focus-visible{outline:2px solid var(--paper);outline-offset:2px}.servoArcTrack{fill:none;stroke:var(--mid);stroke-width:5;stroke-linecap:round}.servoArcRange{fill:none;stroke:#D99A50;stroke-width:7;stroke-linecap:round}.servoArc circle{stroke:var(--ink);stroke-width:2}.servoArc #servoCloseMarker{fill:#fff}.servoArc #servoOpenMarker{fill:#D99A50}.servoArc text{fill:var(--muted);font-size:10px;font-weight:700;pointer-events:none}.servoArc .servoValue{fill:var(--paper);font-size:10px}.servoArc .servoValue.secondary{fill:var(--muted)}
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
.rail.shared{position:relative;background:#b94a48}
.rail.shared>span{position:absolute;inset-block:0;background:#499b59;border-radius:4px}
.sharedRail input[type=range].target{touch-action:none}
.nodeMarker{position:absolute;top:35px;z-index:2;transform:translateX(-50%);border-radius:6px;border:1px solid #171D19;background:#D99A50;color:#171D19;font-weight:800;padding:2px 6px;pointer-events:none}
.nodeMarker.selected{outline:2px solid var(--paper)}
#sharedSetup p{color:var(--muted);font-size:.82rem;line-height:1.5}

#noConnection[hidden],.driveFault[hidden]{display:none!important}
#noConnection{position:fixed;inset:0;z-index:200;display:grid;place-items:center;background:#3d4240a9;backdrop-filter:blur(5px) grayscale(.8);color:#fff;text-align:center}
#noConnection strong{font-size:clamp(1.35rem,5vw,2rem);text-shadow:0 1px 7px #0008}
.connectionPulse{position:absolute;top:22px;right:22px;width:13px;height:13px;border-radius:50%;background:#ff8989;animation:offlinePulse 1.8s ease-in-out infinite}
@keyframes offlinePulse{50%{opacity:.3;box-shadow:0 0 13px 4px #ff898977}}
@media(prefers-reduced-motion:reduce){.connectionPulse{animation:none}}
.driveFault{padding:9px 11px;margin-top:6px;border:1px solid #ce6860;border-radius:9px;color:#ffaaaa;background:#4c2826;font-weight:700;white-space:pre-line}
#speedControls[hidden]{display:none}
#speedControls .sectionTitle{margin:0 0 8px;color:var(--paper)}
#speedPresets{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:7px;margin:0 0 16px}
#speedPresets button{min-width:0;min-height:44px;padding:0 4px;font-size:1rem;font-weight:800;cursor:pointer}
#speedPresets button[aria-pressed="true"]{background:var(--mid);border:2px solid var(--accent);color:var(--paper)}
@media(max-width:520px){#speedPresets{grid-template-columns:repeat(5,minmax(0,1fr))}}
.tick.metre{height:11px}
#rampSettings,#servoTimingSettings,#trackSettings,#currentLimitSettings{display:flex;align-items:end;gap:8px;flex-wrap:wrap}
#rampSettings label,#servoTimingSettings label,#trackSettings label,#currentLimitSettings label{display:grid;gap:4px;flex:1 1 9rem;color:var(--muted);font-size:.8rem}
#rampSettings input,#servoTimingSettings input,#trackSettings input,#currentLimitSettings input{min-width:0;width:100%;padding:8px;background:var(--ink);color:var(--paper);border:1px solid var(--line);border-radius:8px;font:inherit}
#rampStatus,#servoTimingStatus,#trackStatus,#currentLimitStatus{margin:.5rem 0 0}
@media(max-width:520px){.ticks .wideTickLabel{display:none}}
@media(min-width:521px){.ticks .narrowTickLabel{display:none}}
.logLink{color:var(--paper);font-size:.85rem}
#batteryReset,#feedbackReset{min-height:48px;min-width:48px;width:100%;padding:12px 16px;font-size:1rem;font-weight:800;border-radius:12px;margin-top:8px}
#zero{min-height:52px;padding:10px;font-weight:800}
#telemetryDetails summary{font-size:1.04rem;font-weight:800;padding:10px 0}
#telemetryDetails #measuredSpeed,#telemetryDetails #measuredPwm{font-size:1rem;font-weight:750;line-height:1.55;padding:7px 0;color:var(--paper)}
#runSummary{display:block;white-space:pre-line;font-size:.95rem;line-height:1.55;font-weight:700;background:var(--ink);border:1px solid var(--line);border-radius:12px;padding:12px;margin:8px 0;color:var(--paper)}
#runSummary[hidden]{display:none}

/* Compact telemetry */
#noConnection{inset:auto 12px 12px;max-width:680px;margin:auto;background:#29332B;backdrop-filter:none;border:1px solid #b75e50;border-radius:12px;padding:14px 28px 14px 14px;gap:6px;box-shadow:0 6px 24px #0009}#noConnection strong{font-size:1.05rem;text-shadow:none}#noConnection .connectionPulse{top:12px;right:12px;width:9px;height:9px}
.carriage .state{gap:5px;left:8px;right:9px;justify-content:flex-end;white-space:nowrap}.cart{margin-top:17px}.batteryIcon{position:relative;display:inline-grid;place-items:center;min-width:34px;height:17px;border:1px solid currentColor;border-radius:3px;isolation:isolate;margin-right:3px;font-size:10px;font-weight:800;color:var(--paper);overflow:visible}.batteryIcon:after{content:"";position:absolute;right:-4px;top:5px;width:3px;height:6px;border-radius:0 2px 2px 0;background:currentColor}.batteryIcon i{position:absolute;inset:2px;right:auto;width:0;background:#4D7C0F;border-radius:1px;z-index:-1}.batteryIcon.low i{background:#B75E50}.batteryIcon span{padding:0 3px}.batteryIcon.unknown{opacity:.55}.telemetryPanel{display:grid;gap:10px}.telemetryBlock{background:var(--ink);border:1px solid var(--line);border-radius:12px;padding:12px;min-width:0}.telemetryBlock h3{margin:0 0 9px;color:var(--paper);font-size:.87rem;font-weight:800}.powerGrid,.motorGrid{display:grid;gap:8px;grid-template-columns:repeat(2,minmax(0,1fr))}.powerGrid{grid-template-columns:repeat(4,minmax(0,1fr))}.metric{min-width:0;display:grid;gap:2px}.metric small{font-size:.72rem;color:var(--muted);line-height:1.25}.metric strong{font-size:clamp(.85rem,3vw,1.18rem);line-height:1.25;color:var(--paper);font-variant-numeric:tabular-nums;overflow-wrap:anywhere}.motorCard{padding:10px;border:1px solid var(--line);border-radius:9px;min-width:0;display:grid;gap:8px}.motorCard h4{margin:0;font-size:.85rem;color:var(--paper)}.motorCard .hero strong{font-size:clamp(1.05rem,4vw,1.5rem)}.metricRow{display:grid;grid-template-columns:1fr 1fr;gap:8px}.pwmBar{height:5px;background:#4656494D;border-radius:9px;overflow:hidden}.pwmBar i{display:block;width:0;height:100%;background:#D99A50}.targetRow{display:flex;align-items:center;justify-content:space-between;gap:8px;margin-bottom:10px;color:var(--muted)}.targetRow strong{color:var(--paper);font-size:1.12rem}.runMeta{margin:8px 0;font-size:.73rem;color:var(--muted)}#runSummary{white-space:normal;font-weight:400;padding:12px;margin:0;font-size:.8rem}#runSummary[hidden]{display:none}.networkLink{color:var(--paper);text-decoration:underline;font-size:.78rem}#connectionReason{font-size:.82rem;padding:0 18px;text-align:center}#noConnection a{color:white} @media(max-width:480px){.powerGrid{grid-template-columns:repeat(2,minmax(0,1fr))}.motorCard{padding:8px}.metricRow{gap:5px}.carriage .state{font-size:.62rem;gap:4px}.batteryIcon{min-width:29px;font-size:9px}}

/* Olive / Amber · battery is a status badge, not a fill gauge. */
.carriage .state.online{color:var(--paper)}.batteryIcon{min-width:40px;height:20px;color:#fff;border-color:#A3E635;background:#4D7C0F;font-size:11px;font-weight:900}.batteryIcon:after{background:#A3E635;top:6px}.batteryIcon i{display:none}.batteryIcon span{position:relative;color:#fff}.batteryIcon.low{background:#4D7C0F;border-color:#F0A299}.batteryIcon.low:after{background:#F0A299}.batteryIcon.unknown{background:var(--mid);border-color:var(--muted);opacity:.7}.batteryIcon.unknown:after{background:var(--muted)}
#calibration .manual{grid-template-columns:minmax(0,1fr) minmax(0,1.7fr) minmax(0,1fr);margin:12px 0 16px}#calibration .manual button{min-height:56px}#calibration .manual .zero{grid-column:auto;border-color:var(--accent);font-size:.76rem;overflow-wrap:anywhere} .pwmBar i{background:var(--accent)}

#replaceBattery[hidden],#lowBattery[hidden]{display:none}
#replaceBattery{position:fixed;inset:0;z-index:300;display:grid;place-items:center;background:#262322bf;backdrop-filter:blur(7px);color:#fff;text-align:center;padding:20px;font-size:clamp(1.6rem,6vw,2.4rem)}
#lowBattery{padding:10px 12px;border:1px solid #e3aa65;border-radius:10px;color:#ffe1ae;margin:8px 0}

/* Compact run indicators */
.dot.ok{background:#A3E635;box-shadow:0 0 8px #A3E635}
.status{flex-wrap:wrap;justify-content:flex-end;column-gap:5px;row-gap:2px}.status strong{white-space:nowrap;color:var(--paper);font-variant-numeric:tabular-nums}
.chain.syncButton{width:auto;min-width:110px;height:34px;padding:4px 9px;display:flex;align-items:center;justify-content:center;gap:6px;white-space:nowrap;font-size:.67rem;font-weight:800}
.chain.syncButton svg{width:24px;height:24px;flex-shrink:0;fill:none}.chain.syncButton.active{border-color:#A3E635}.chain.syncButton.offline{border-color:#B75E50;color:#e15f57}.chain.syncButton.offline::before,.chain.syncButton.offline::after{display:none}
.speedIndicators{position:absolute;top:10px;left:8px;display:flex;gap:4px;align-items:center;white-space:nowrap}
.speedBadge{display:inline-flex;align-items:center;gap:3px;padding:2px 4px;height:20px;border-radius:4px;border:1px solid var(--accent);background:#60482d;color:var(--paper);font-size:11px;font-variant-numeric:tabular-nums}
.speedBadge svg{width:13px;height:13px}.speedBadge.maxBadge{background:var(--ink);border-color:var(--line)}.maxBadge b{font-size:9px;color:var(--accent)}
.carriage .state{left:auto;top:10px}
@media(max-width:620px){.carriage .stateLabel{display:none}.speedBadge{padding:2px 3px;font-size:10px}.speedIndicators{gap:3px}.batteryIcon{min-width:34px}.status{font-size:.68rem}.chain.syncButton{min-width:92px;padding:3px 6px;font-size:.61rem}}
@media(max-width:440px){header{gap:6px}header h1{font-size:1rem}.chain.syncButton svg{width:22px;height:22px}.carriage .state{top:34px}.cart{margin-top:31px}}
#link.chain.syncButton{width:auto;height:34px;min-width:108px;padding:3px 12px;display:inline-flex;align-items:center;justify-content:center;gap:7px;border:1px solid var(--line);background:var(--ink);color:#fff;border-radius:999px;font:800 11px system-ui;cursor:pointer;box-shadow:none}
#link.chain.syncButton svg{width:24px;height:24px;flex-shrink:0;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round}
#link.chain.syncButton.active{border-color:#A3E635}
#link.chain.syncButton.offline{border-color:#B75E50;color:#e15f57;cursor:default}
#link.chain.syncButton.offline::before,#link.chain.syncButton.offline::after{display:none}
 
.sharedModeToggle{display:flex;align-items:center;gap:10px;margin:12px 0 7px;font-size:.86rem;font-weight:700;color:var(--paper);cursor:pointer;min-height:36px}
.sharedModeToggle[hidden],#pairProgram[hidden]{display:none}
.sharedModeToggle input{appearance:none;display:grid;place-items:center;flex:0 0 21px;width:21px;height:21px;border:2px solid #879283;border-radius:50%;background:var(--ink);margin:0;cursor:pointer}
.sharedModeToggle input:checked{border-color:var(--accent);background:var(--accent)}
.sharedModeToggle input:checked::after{content:"";width:9px;height:9px;background:var(--ink);border-radius:50%}
#pairProgram{width:100%;margin:7px 0 0;min-height:56px;background:var(--ink);border:1px solid var(--mid);border-radius:12px;color:var(--paper);font:inherit;font-weight:800;cursor:pointer}
#pairProgram small{display:block;color:var(--accent);font-weight:500;margin-top:3px}
#pairProgram.active{background:var(--mid);border-color:var(--accent)}
.sharedRail .nodeMarker{background:transparent;border:0;border-radius:0;color:#fff;padding:0;top:3px;display:grid;justify-items:center;gap:0;pointer-events:none}
.sharedRail .nodeMarker[hidden]{display:none}
.sharedRail .nodeMarker.selected{outline:none}
.sharedRail .nodeMarker strong{font:800 1rem system-ui;color:#fff}
.sharedRail .nodeMarker svg{width:41px;height:53px;fill:var(--accent);stroke:#111;stroke-width:6}
.sharedRail .nodeMarker.selected svg{stroke:#fff;stroke-width:4}
#sharedTelemetry{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px;margin-bottom:8px}
#sharedTelemetry[hidden]{display:none}
#sharedTelemetry article{border:1px solid var(--line);border-radius:12px;background:var(--ink);padding:10px;min-width:0}
#sharedTelemetry h3{margin:0 0 6px;font-size:1rem;color:#fff}
#sharedTelemetry p{margin:4px 0;font-size:.78rem;color:var(--muted)}
#sharedTelemetry strong{color:var(--paper);font-weight:800}
</style></head><body><main>
<header><h1>Дві каретки</h1><button id="link" class="chain syncButton" aria-pressed="false" title="Окремі команди для кожної каретки"><svg viewBox="0 0 24 24" aria-hidden="true"><g class="linkedIcon"><path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"/><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"/></g><g class="brokenIcon"><path d="m18.84 12.25 1.72-1.71h-.02a5.004 5.004 0 0 0-.12-7.07 5.006 5.006 0 0 0-6.95 0l-1.72 1.71"/><path d="m5.17 11.75-1.71 1.71a5.004 5.004 0 0 0 .12 7.07 5.006 5.006 0 0 0 6.95 0l1.71-1.71"/><path d="M8 2v3M2 8h3m11 11v3m3-6h3"/></g></svg><span id="syncLabel">ОКРЕМО</span></button><div class="status"><i id="dot" class="dot"></i><span id="status">підключення…</span><strong id="mainUptime" title="Час роботи головної ESP32">— с</strong></div><a class="logLink" href="/logs" target="_blank" rel="noopener">Журнал</a></header>
<section class="carriages"><button class="carriage active" data-carriage="1"><span class="speedIndicators"><span class="speedBadge" title="Поточна швидкість, км/год"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><path d="M3 19a10 10 0 1 1 18 0M12 12l5-5"/><circle cx="12" cy="12" r="1"/></svg><strong id="cardSpeed1">—</strong></span><span class="speedBadge maxBadge" title="Максимальна середня швидкість за запуск, км/год"><b>MAX</b><strong id="cardMax1">—</strong></span></span><span id="state1" class="state online level-4"><span id="batteryIcon1" class="batteryIcon unknown" title="Заряд невідомий"><i id="batteryFill1"></i><span id="batteryPct1">—</span></span><i class="signal"><b></b><b></b><b></b><b></b></i><span class="stateLabel">онлайн</span></span><svg class="cart" viewBox="0 0 210 100" aria-label="каретка з тросом знизу"><path class="cable" d="M4 78H206"/><path class="carriage-stem" d="M79 46H131L124 77Q123 86 113 86H97Q87 86 86 77Z"/><path class="carriage-bar" d="M30 23H180Q190 23 190 33V47Q190 55 180 55H30Q20 55 20 47V33Q20 23 30 23Z"/><path class="carriage-panel" d="M54 31H156L151 47H59Z"/><circle class="wheel-shell" cx="30" cy="39" r="14"/><circle class="wheel-face" cx="30" cy="39" r="7"/><circle class="wheel-hub" cx="30" cy="39" r="2"/><circle class="wheel-shell" cx="180" cy="39" r="14"/><circle class="wheel-face" cx="180" cy="39" r="7"/><circle class="wheel-hub" cx="180" cy="39" r="2"/><circle class="led-halo" cx="105" cy="39" r="12"/><circle class="led-core" cx="105" cy="39" r="5"/></svg></button><button class="carriage" data-carriage="2"><span class="speedIndicators"><span class="speedBadge" title="Поточна швидкість, км/год"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round"><path d="M3 19a10 10 0 1 1 18 0M12 12l5-5"/><circle cx="12" cy="12" r="1"/></svg><strong id="cardSpeed2">—</strong></span><span class="speedBadge maxBadge" title="Максимальна середня швидкість за запуск, км/год"><b>MAX</b><strong id="cardMax2">—</strong></span></span><span id="state2" class="state off level-0"><span id="batteryIcon2" class="batteryIcon unknown" title="Заряд невідомий"><i id="batteryFill2"></i><span id="batteryPct2">—</span></span><i class="signal"><b></b><b></b><b></b><b></b></i><span class="stateLabel">офлайн</span></span><svg class="cart" viewBox="0 0 210 100" aria-label="каретка з тросом знизу"><path class="cable" d="M4 78H206"/><path class="carriage-stem" d="M79 46H131L124 77Q123 86 113 86H97Q87 86 86 77Z"/><path class="carriage-bar" d="M30 23H180Q190 23 190 33V47Q190 55 180 55H30Q20 55 20 47V33Q20 23 30 23Z"/><path class="carriage-panel" d="M54 31H156L151 47H59Z"/><circle class="wheel-shell" cx="30" cy="39" r="14"/><circle class="wheel-face" cx="30" cy="39" r="7"/><circle class="wheel-hub" cx="30" cy="39" r="2"/><circle class="wheel-shell" cx="180" cy="39" r="14"/><circle class="wheel-face" cx="180" cy="39" r="7"/><circle class="wheel-hub" cx="180" cy="39" r="2"/><circle class="led-halo" cx="105" cy="39" r="12"/><circle class="led-core" cx="105" cy="39" r="5"/></svg></button></section>
<section class="telemetry" aria-label="Стан каретки"><details id="telemetryDetails"><summary>Телеметрія</summary><div class="telemetryPanel"><div id="sharedTelemetry" hidden><article id="sharedTelemetry1"></article><article id="sharedTelemetry2"></article></div><section id="battery" class="telemetryBlock"><h3>Живлення каретки</h3><div class="powerGrid"><div class="metric"><small>Напруга, В</small><strong id="liveV">—</strong></div><div class="metric"><small>Струм, А</small><strong id="liveA">—</strong></div><div class="metric"><small>Потужність, Вт</small><strong id="liveW">—</strong></div><div class="metric"><small>Заряд, ≈ %</small><strong id="liveCharge">—</strong></div></div></section><section id="liveMotors" class="telemetryBlock"><h3>Приводи · зараз</h3><div class="targetRow"><span>Цільова швидкість</span><strong id="liveTarget">—</strong></div><div class="motorGrid"><article class="motorCard"><h4>M1 · праве</h4><div class="metric hero"><small>Швидкість, км/год</small><strong id="liveSpeed1">—</strong></div><div class="metricRow"><div class="metric"><small>RPM</small><strong id="liveRpm1">—</strong></div><div class="metric"><small>ШІМ, %</small><strong id="livePwm1">—</strong></div></div><div class="pwmBar"><i id="liveBar1"></i></div><div class="metricRow"><div class="metric"><small>Відліки</small><strong id="liveTicks1">—</strong></div><div class="metric"><small>Відл./с</small><strong id="liveRate1">—</strong></div></div></article><article class="motorCard"><h4>M2 · ліве</h4><div class="metric hero"><small>Швидкість, км/год</small><strong id="liveSpeed2">—</strong></div><div class="metricRow"><div class="metric"><small>RPM</small><strong id="liveRpm2">—</strong></div><div class="metric"><small>ШІМ, %</small><strong id="livePwm2">—</strong></div></div><div class="pwmBar"><i id="liveBar2"></i></div><div class="metricRow"><div class="metric"><small>Відліки</small><strong id="liveTicks2">—</strong></div><div class="metric"><small>Відл./с</small><strong id="liveRate2">—</strong></div></div></article></div></section><section id="balanceTelemetry" class="telemetryBlock"><h3>Балансування коліс</h3><div class="powerGrid"><div class="metric"><small>Різниця швидкості, км/год</small><strong id="balanceSpeedDiff">—</strong></div><div class="metric"><small>Розбіжність позицій, см</small><strong id="balancePositionDiff">—</strong></div></div><p class="runMeta">Різниця позицій — від останньої встановленої мітки, не від початку поїздки.</p></section><div id="ganTelemetry" hidden></div><div id="odometry" hidden></div><section id="runSummary" class="telemetryBlock" hidden><h3 id="runTitle">Останній запуск</h3><div class="powerGrid"><div class="metric"><small>Макс. середня, км/год</small><strong id="runMean">—</strong></div><div class="metric"><small>Ціль у момент піку</small><strong id="runGoal">—</strong></div><div class="metric"><small>Пік струму, А</small><strong id="runCurrent">—</strong></div><div class="metric"><small>Тривалість, с</small><strong id="runTime">—</strong></div></div><p class="runMeta" id="runMeta"></p><h3>Обидва колеса в момент спільного максимуму</h3><div class="motorGrid"><article class="motorCard"><h4>M1 · праве</h4><div class="metric hero"><small>Швидкість, км/год</small><strong id="runSpeed1">—</strong></div><div class="metricRow"><div class="metric"><small>RPM</small><strong id="runRpm1">—</strong></div><div class="metric"><small>ШІМ, %</small><strong id="runPwm1">—</strong></div></div><div class="metricRow"><div class="metric"><small>Діапазон ШІМ, %</small><strong id="runCap1">—</strong></div><div class="metric"><small>Запас, п.п.</small><strong id="runReserve1">—</strong></div></div><div class="metricRow"><div class="metric"><small>Пік км/год</small><strong id="runPeakSpeed1">—</strong></div><div class="metric"><small>Пік ШІМ, %</small><strong id="runPeakPwm1">—</strong></div></div><div class="metricRow"><div class="metric"><small>Пік RPM</small><strong id="runPeakRpm1">—</strong></div><div class="metric"><small>Використання діапазону, %</small><strong id="runPeakUse1">—</strong></div></div></article><article class="motorCard"><h4>M2 · ліве</h4><div class="metric hero"><small>Швидкість, км/год</small><strong id="runSpeed2">—</strong></div><div class="metricRow"><div class="metric"><small>RPM</small><strong id="runRpm2">—</strong></div><div class="metric"><small>ШІМ, %</small><strong id="runPwm2">—</strong></div></div><div class="metricRow"><div class="metric"><small>Діапазон ШІМ, %</small><strong id="runCap2">—</strong></div><div class="metric"><small>Запас, п.п.</small><strong id="runReserve2">—</strong></div></div><div class="metricRow"><div class="metric"><small>Пік км/год</small><strong id="runPeakSpeed2">—</strong></div><div class="metric"><small>Пік ШІМ, %</small><strong id="runPeakPwm2">—</strong></div></div><div class="metricRow"><div class="metric"><small>Пік RPM</small><strong id="runPeakRpm2">—</strong></div><div class="metric"><small>Використання діапазону, %</small><strong id="runPeakUse2">—</strong></div></div></article></div><p class="runMeta">Окремі піки можуть бути в інший момент. Запас — до доступної межі PWM, не до порога струму.</p></section><a class="networkLink" href="/logs#networkLog" target="_blank" rel="noopener">Журнал зв’язку (Wi-Fi / WebSocket)</a></div></details><div id="parkingStatus" role="status" hidden></div><p id="lowBattery" role="status" hidden>Низький заряд. Замініть батарею. Максимальна швидкість — 5 км/год.</p><div id="interlock" role="status"></div><div id="notice" role="status"></div><p id="operatorGrace" class="runMeta" role="status"></p><div id="driveFault" class="driveFault" role="alert" hidden></div><label class="runMeta" id="feedbackVerifiedLabel" hidden><input type="checkbox" id="feedbackVerified"> Колеса нерухомі, фізичне положення відповідає відображенню.</label><button type="button" id="feedbackReset" hidden>Відновити приводи без обнулення центра</button><button type="button" id="batteryReset" hidden>Скинути блокування після заряджання</button></section><div class="readout"><strong id="pos">0.00</strong><strong> м</strong> <span>від центру · <b id="which">каретка 1</b></span></div>
<div class="railWrap"><div id="rail" class="rail"></div><span id="node1" class="nodeMarker" hidden><strong>K1</strong><svg viewBox="0 0 400 520" aria-hidden="true"><path d="M154 90H246L335 204V292L246 430H154L65 292V204Z"/><path fill="none" d="M154 94H246L292 204V289L246 396H154L108 289V204Z"/></svg></span><span id="node2" class="nodeMarker" hidden><strong>K2</strong><svg viewBox="0 0 400 520" aria-hidden="true"><path d="M154 90H246L335 204V292L246 430H154L65 292V204Z"/><path fill="none" d="M154 94H246L292 204V289L246 396H154L108 289V204Z"/></svg></span><div class="centre"></div><svg id="targetIcon" class="ipsc" viewBox="0 0 400 520" style="left:50%" aria-label="IPSC мішень"><path class="target-outline" d="M154 90H246L335 204V292L246 430H154L65 292V204Z"/><path class="target-rim" d="M156 94H244L331 206V290L244 426H156L69 290V206Z"/><path class="target-zone" d="M154 94H246L292 204V289L226 361H174L108 289V204Z"/><path class="target-zone" d="M186 106H214L244 204V257L214 304H186L156 257V204Z"/><text x="200" y="218">A</text><text x="138" y="218">C</text><text x="262" y="218">C</text><text x="92" y="218">D</text><text x="308" y="218">D</text></svg><i id="targetDot" class="targetDot" style="left:50%" aria-label="вибрана точка"></i><input id="target" class="target" type="range" step="any" value="0"><div class="ticks"></div></div>

<div id="speedControls">
<p class="sectionTitle" id="speedLabel">Максимальна швидкість, км/год</p>
<div id="speedPresets" class="speed" role="group" aria-labelledby="speedLabel"><button type="button" data-speed="5">5</button><button type="button" data-speed="7.5">7,5</button><button type="button" data-speed="10">10</button><button type="button" data-speed="15">15</button><button type="button" data-speed="20">20</button></div>
</div><p id="sharedBlockHint" class="runMeta" role="status" hidden><span id="sharedBlockText"></span> · <a href="/logs/shared" target="_blank" rel="noopener">Спільні логи K1 / K2</a></p><button type="button" id="sharedRecover" hidden>Скинути парний захист</button><button id="stop" class="stop">СТАРТ</button><button id="hardStop" type="button" class="stop" style="margin-top:8px;min-height:44px;background:#78382e;border-color:#a23f36" disabled>АВАРІЙНИЙ СТОП</button><label class="sharedModeToggle" id="sharedToggleLabel" hidden><input id="sharedModeToggle" type="checkbox">Спільна робота на одному тросі</label><button id="pairProgram" type="button" aria-pressed="false" hidden>Парна робота<small>Підготовка → синхронний прохід → розведення</small></button><div class="controlHeadings"><p class="sectionTitle">Режими роботи</p><p class="sectionTitle">Керування сервоприводом</p></div>
<div class="automation"><div class="programs"><button data-program="1" class="active">Маятник<small>від краю до краю</small></button><button data-program="2">Драбинка<small>від центра, розмах 2–4–6 м і назад</small></button><button data-program="3">Маневр<small>переходи 6–14 м у межах троса</small></button><button data-program="4">Рандом<small>довгі переходи від 4 м</small></button></div><section class="servoPanel"><div class="servoButtons"><button id="servoOff" class="active" aria-pressed="true">Закрити</button><button id="servoOn" aria-pressed="false">Відкрити</button></div><div class="servoArc"><svg id="servoArc" viewBox="0 0 200 170" role="slider" tabindex="0" aria-label="Нуль серво від 0 до 90 градусів" aria-valuemin="0" aria-valuemax="90" aria-valuenow="0"><path class="servoArcTrack" d="M 16 116 A 84 84 0 0 1 184 116"/><path class="servoArcRange" id="servoArcRange" d="M 16 116 A 84 84 0 0 1 100 32"/><circle id="servoCloseMarker" r="8" cx="16" cy="116"/><circle id="servoOpenMarker" r="7" cx="100" cy="32"/><text x="7" y="132">0°</text><text x="7" y="52">45°</text><text x="89" y="24">90°</text><text x="168" y="52">135°</text><text x="165" y="132">180°</text><text class="servoValue" x="100" y="88" text-anchor="middle">Нуль / закрито: <tspan id="servoClosedValue">0°</tspan></text><text class="servoValue secondary" x="100" y="103" text-anchor="middle">Відкрито: <tspan id="servoOpen">90°</tspan></text></svg></div><div class="servoVisual" aria-hidden="true"><div class="servoDial"><i id="servoArm" class="servoArm"></i></div></div><div id="servoState" class="servoState">закрито · 0°</div></section></div>
<details id="calibration"><summary>Ручне калібрування</summary><div class="manual"><button id="left">Вліво</button><button id="zero" class="zero">Позначити поточне місце як центр</button><button id="right">Вправо</button></div><p id="manualJogHint" class="runMeta" role="status" hidden></p><label class="runMeta" id="calibrationVerifiedLabel" hidden><input type="checkbox" id="calibrationVerified"> Каретка під візуальним контролем, трос вільний.</label><button id="calibrationPrepare" type="button" hidden>Підготувати ручне калібрування</button><section id="wheelTestPanel" class="calibrationPanel"><p><strong>Перевірка коліс</strong> · один оберт уперед і повернення до початкового відліку. Закріпіть каретку й підніміть колеса.</p><div class="testRow"><button type="button" id="wheelTest1" disabled>Поворот колеса M1</button><button type="button" id="wheelTest2" disabled>Поворот колеса M2</button></div><label class="runMeta"><input type="checkbox" id="wheelStandVerified"> Каретка закріплена, обидва колеса підняті, аварійний вимикач доступний.</label><p id="wheelTestStatus" role="status"></p></section><section id="sharedSetup" hidden><p id="sharedInstructions"></p><button type="button" id="survey">Відкалібрувати обидві до центра</button> <button type="button" id="clearReference">Скинути мітку вибраної</button><p id="surveyState" role="status"></p></section><section id="rampPanel" class="calibrationPanel"><p><strong>Профіль швидкості</strong> · зони адаптуються до заданої швидкості в межах часток дистанції. За недостатньої гальмівної дистанції цільова швидкість зменшується ще до розгону.</p><form id="rampSettings">
<label>Стартова швидкість, км/год<input id="startKmh" type="number" min="0.5" max="5" step="0.1" inputmode="decimal" required></label>
<label>Кінцева швидкість, км/год<input id="finishKmh" type="number" min="0.5" max="5" step="0.1" inputmode="decimal" required></label>
<label>Базова зона гальмування, м<input id="decelM" type="number" min="0.5" max="10" step="0.1" inputmode="decimal" required></label>
<label>Стартова ділянка, м<input id="holdM" type="number" min="0" max="10" step="0.1" inputmode="decimal" required></label>
<label>Базова ділянка розгону, м<input id="accelM" type="number" min="0.1" max="10" step="0.1" inputmode="decimal" required></label>
<label>Фінальна ділянка, м<input id="finalM" type="number" min="0.05" max="1" step="0.01" inputmode="decimal" required></label>
<label>Час набору стартової швидкості, с<input id="startTime" type="number" min="0.1" max="3" step="0.1" inputmode="decimal" required></label>
<label>Прискорення, км/год за с<input id="accelRate" type="number" min="0.5" max="10" step="0.1" inputmode="decimal" required></label>
<label>Гальмівне прискорення, км/год за с<input id="decelRate" type="number" min="0.5" max="10" step="0.1" inputmode="decimal" required></label>
<label>Запас зупинки до цілі, м<input id="stopM" type="number" min="0.011" max="0.100" step="0.001" inputmode="decimal" required></label>
<label>Макс. частка старту й розгону, %<input id="accelShare" type="number" min="10" max="70" step="1" required></label>
<label>Макс. частка гальмування, %<input id="brakeShare" type="number" min="10" max="70" step="1" required></label>
<button id="applyRamp" type="submit">Застосувати</button></form><p id="rampStatus" role="status"></p></section>
<section id="servoTimingPanel" class="calibrationPanel"><p>Час серво в автоматичних режимах · вибрана каретка</p><form id="servoTimingSettings">
<label>Відкрито, с<input id="servoOpenSeconds" type="number" min="0.1" max="10" step="0.1" inputmode="decimal" required></label>
<label>Закрито, с<input id="servoClosedSeconds" type="number" min="0.1" max="10" step="0.1" inputmode="decimal" required></label>
<button id="applyServoTiming" type="submit">Застосувати</button></form><p id="servoTimingStatus" role="status"></p></section>
<section id="trackSettingsPanel" class="calibrationPanel"><p>Загальна довжина троса · вибрана каретка</p><form id="trackSettings">
<label>Довжина, м<input id="trackLength" type="number" min="1" max="100" step="0.1" inputmode="decimal" value="19.0" required></label>
<button id="applyTrackLength" type="submit">Застосувати</button></form><p id="trackStatus" role="status">Стандартна довжина: 19,0 м. Після зміни повторно позначте центр.</p></section>
<section id="currentLimitPanel" class="calibrationPanel" hidden><p>Захист за струмом INA226 · вибрана каретка</p><form id="currentLimitSettings">
<label>Поріг, А<input id="currentLimit" type="number" min="0.5" max="8" step="0.1" inputmode="decimal" value="8" required></label>
<button id="applyCurrentLimit" type="submit">Застосувати</button></form><p id="currentLimitStatus" role="status">Стандартний поріг: 8 А. Діє до перезавантаження.</p><p class="muted">R010: межа вимірювання близько 8,19 А. Насичення датчика активує захист незалежно від налаштованого порога.</p></section>
<section class="calibrationPanel"><p>Перевірка підсвітки</p><div class="testRow"><button data-light="red">Червоний</button><button data-light="green">Зелений</button><button data-light="mosfet">Строб 12 В</button></div><p id="lightStatus" role="status">Кожен тест блимає 3 секунди.</p></section></details>
</main><div id="replaceBattery" role="alert" hidden><strong>Замініть батарею</strong></div><div id="noConnection" role="status"><i class="connectionPulse" aria-hidden="true"></i><strong>Немає зв’язку · дані застарілі</strong><div id="connectionReason">Підключення…</div><button id="staleStop" type="button" disabled style="min-height:44px;background:#a23f36;color:white;border:0;border-radius:8px;padding:8px 18px;font-weight:800">Аварійний СТОП</button><a href="/network" target="_blank" rel="noopener">Діагностика мережі</a></div><script>
(()=>{
const single=__SINGLE__,legacyShared=__SHARED__,mixedGan=__MIXED_GAN__;
let shared=legacyShared,sharedAvailable=false,sharedMismatch=false,sharedModeMismatch=false,serverSharedReady=false,sharedPairAvailable=false,pairSelected=false,sharedMaxKmh=15,pairRunning=false,pairCorridor=false,pairTestMaxKmh=1.8,pairAligning=false;
let sharedJogLeft=[false,false],sharedJogRight=[false,false],calJogKmh=1.08,calJogSettling=false;
let sharedTargetBlock="—",sharedPairBlock="—",sharedUnderlyingBlock="—",sharedMotionPending=false,sharedJogNode=0;
const blockNames={PHYSICAL_END:"межа фізичного троса",OK:"дозволено",LATCHED:"потрібне скидання захисту",PAIR_CORRIDOR:"закрийте парний коридор (скидання захисту)",K1_POWER:"K1: захист живлення",K2_POWER:"K2: захист живлення",K1_MOTOR_FAULT:"K1: помилка моторів",K2_MOTOR_FAULT:"K2: помилка моторів",K1_NOT_READY:"K1 не готова",K2_NOT_READY:"K2 не готова",K1_NO_CENTRE:"K1: немає центра",K2_NO_CENTRE:"K2: немає центра",K1_OUTSIDE_ZONE:"K1 поза зоною",K2_OUTSIDE_ZONE:"K2 поза зоною",JOG_SETTLING:"очікуємо зупинки",MANUAL_JOG:"ручний рух",WAIT_QUIET:"очікуємо нерухомості обох",COMMAND_ACK:"очікуємо підтвердження команди",RADIO_STALE:"застаріла телеметрія",RADIO_SESSION:"немає радіосесії",ZONE_LIMIT:"межа зеленої зони",ZONE_GAP:"недостатній проміжок",GAP_TOO_SMALL:"недостатній проміжок",PAIR_GAP:"недостатня дистанція",WHEEL_GEOMETRY:"розбіжність коліс",SERVO_ACTIVE:"серво активне",OTHER_MOVING:"інша каретка рухається",SELECTED_BUSY:"каретка зайнята",PAIR_ACTIVE:"парний сценарій триває",PAIR_TRACK_GEOMETRY:"недостатня довжина троса",MODE_MISMATCH:"режим не підтверджений",SETUP_ACK:"очікуємо підтвердження режиму",LENGTH_MISMATCH:"різна довжина троса"};
const explainBlock=code=>(blockNames[code]||code)+(code&&code!=="OK"?" ["+code+"]":"");
let sharedBlock="—",sharedLeftBlock=["—","—"],sharedRightBlock=["—","—"],sharedRecoveryAvailable=false,lastSharedFault="";
document.title="Керування каретками";
document.querySelector("h1").textContent=single?"Каретка":"Каретки";
if(single){document.getElementById("link").hidden=true;document.querySelector('[data-carriage="2"]').hidden=true;}
const $=id=>document.getElementById(id),all=q=>[...document.querySelectorAll(q)];
const carriageScroller=document.querySelector(".carriages");
carriageScroller.tabIndex=0;carriageScroller.setAttribute("aria-label","Каретки. Прокручуйте горизонтально");
carriageScroller.addEventListener("wheel",e=>{if(carriageScroller.scrollWidth<=carriageScroller.clientWidth)return;const delta=Math.abs(e.deltaX)>Math.abs(e.deltaY)?e.deltaX:e.deltaY;carriageScroller.scrollLeft+=delta;e.preventDefault()},{passive:false});
let lastStateAt=0,connected=false,hasState=false,lastBoot=0;
let ws,selected=1,linked=false,drag=false,dragCarriage=0,jogTimer,jogPointer=null,jogCarriage=0,state=[];
let cancelledTargetDrag=false,pendingSetting="";
const pendingDrafts=new Map();
const rampDraft=[null,null], servoDraft=[null,null], servoTimingDraft=[null,null], trackDraft=[null,null], currentLimitDraft=[null,null], trackLengths=[19,19];
const rampFields=["startKmh","finishKmh","decelM","holdM","accelM","finalM","startTime","accelRate","decelRate","stopM","accelShare","brakeShare"];
let outer=8.8584195,inner=0.6415805,rail=9.5,limit=8.8584195,compiledLimit=8.8584195,wheelbase=0.283161,surveying=false,parking=false,parkWaitMs=0,geometry="",wheelTestReady=false;
$("sharedSetup").hidden=!shared;
if(shared)$("calibration").open=true;
const servoVisual=[{angle:0,last:performance.now()},{angle:0,last:performance.now()}];
const send=x=>{if(ws&&ws.readyState===1&&(connected||x.type==="stop"||x.type==="brake"||(x.type==="jog"&&x.direction==="stop")))ws.send(JSON.stringify({carriage:selected,...x}))};
const active=()=>state[selected-1]||{position:0,target:0,speed:5,program:1,mode:"стоп",servoAngle:90,servoClosed:0,servoPosition:0,servoEnabled:false,servoTravel90Ms:350};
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
 const total=Number(trackLengths[selected-1]);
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
let lastServoZeroSentAt=0,servoDragging=false;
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
 // Alignment alone does not select the paired passage.
 const full=shared&&!legacyShared&&!pairAligning&&pairSelected;
 const key=[shared,full,outer,inner,rail,limit,wheelbase].join("/");
 if(key===geometry)return;
 geometry=key;
 $("rail").classList.toggle("shared",shared);
 $("rail").replaceChildren();
 const edge=outer+wheelbase/2, middle=Math.max(0,inner-wheelbase/2);
 for(const [lo,hi] of shared?(full?[[-edge,edge]]:[[-edge,-middle],[middle,edge]]):[]){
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
 if(legacyShared)$("sharedInstructions").textContent="Поставте каретку 1 ліворуч, каретку 2 праворуч. Відміряйте від кожного краю "+(rail-outer-wheelbase/2).toFixed(3)+" м до центра зовнішнього колеса. Утримуйте кнопку в напрямку свого краю, відпустіть на мітці, виберіть «Позначити край». Коли обидва краї позначено, запустіть калібрування.";
}
const criticalBattery=()=>Boolean(state[0]?.batteryCritical);
function updateBatteryOverlay(){
 const blocked=criticalBattery();
 $("replaceBattery").hidden=true;
 document.querySelector("main").inert=!connected;
 if(blocked||state.some(x=>x.batteryCritical||x.powerReason==="low_voltage"))stopJog();
}
function setConnected(value){
 connected=value;
 if(!value)for(const id of ["wheelStandVerified","feedbackVerified","calibrationVerified"])$(id).checked=false;
 $("noConnection").hidden=value;
 $("staleStop").disabled=!(ws&&ws.readyState===1);
 $("hardStop").disabled=!(ws&&ws.readyState===1);
 updateBatteryOverlay();
 $("dot").classList.toggle("ok",value);
 $("status").textContent=value?"Сайт онлайн":"Офлайн";
 if(!value)$("mainUptime").textContent="— с";
 if(!value)stopJog();
}
function metricValue(id,v,d=1,suffix=""){ $(id).textContent=Number.isFinite(v)?v.toFixed(d)+suffix:"—"; }
function drawTelemetry(c,gan){
 const live=v=>c.online?v:undefined;
 $("battery").hidden=c.hasIna226===false;
 metricValue("liveV",live(c.volts),2);metricValue("liveA",live(c.amps),2);metricValue("liveW",live(c.watts),1);metricValue("liveCharge",live(c.charge),0);
 $("liveMotors").hidden=gan;$("ganTelemetry").hidden=!gan;$("ganTelemetry").textContent=gan?"GAN · позиція за часом · ШІМ "+(c.speed??"—")+"%":"";
 metricValue("liveTarget",live(c.targetKmh),2," км/год");
 for(let i=1;i<=2;i++){
  metricValue("liveSpeed"+i,live(c["wheelSpeed"+i]*3.6),2);metricValue("liveRpm"+i,live(c["wheelRpm"+i]),0);metricValue("livePwm"+i,live(c["wheelPwm"+i]),1);
  metricValue("liveTicks"+i,live(c["enc"+i]),0);metricValue("liveRate"+i,live(c["countsPerSec"+i]),0);
  $("liveBar"+i).style.width=(c.online?Math.max(0,Math.min(100,Number(c["wheelPwm"+i])||0)):0)+"%";
 }
 $("balanceTelemetry").hidden=gan;
 metricValue("balanceSpeedDiff",live(Math.abs(c.wheelSpeed1-c.wheelSpeed2)*3.6),2);
 metricValue("balancePositionDiff",live(Math.abs(c.rightWheelM-c.leftWheelM-wheelbase)*100),2);
 const r=c.run;$("runSummary").hidden=!r?.seen||gan;
 if(!r?.seen||gan)return;
 $("runTitle").textContent=r.active?"Поточний запуск":"Останній запуск";
 metricValue("runMean",r.peakKmh,2);metricValue("runGoal",Math.abs(r.goalAtPeak),2);metricValue("runCurrent",r.peakA,2,r.clipped?"+":"");metricValue("runTime",r.elapsed/1000,1);
 $("runMeta").textContent=[!c.online?"Офлайн · останні дані":"",r.incomplete?"Дані неповні":"",r.fault?"Завершення з помилкою"+(r.faultMotor?" M"+r.faultMotor:""):"",r.clipped?"INA226: насичення":"",Number.isFinite(r.peakGoal)?"Макс. ціль "+r.peakGoal.toFixed(2)+" км/год":"",(r.samples??0)+" вимірів"].filter(Boolean).join(" · ");
 for(let i=1;i<=2;i++){
  const w=r.wheels?.[i-1]||{};
  metricValue("runSpeed"+i,Math.abs(w.speedAtPeak),2);metricValue("runRpm"+i,Math.abs(w.rpmAtPeak),0);metricValue("runPwm"+i,Math.abs(w.pwmAtPeak),1);
  metricValue("runCap"+i,w.capAtPeak,1);metricValue("runReserve"+i,Math.max(0,w.capAtPeak-Math.abs(w.pwmAtPeak)),1);
  metricValue("runPeakSpeed"+i,w.peakKmh,2);metricValue("runPeakPwm"+i,w.peakPwm,1);metricValue("runPeakRpm"+i,w.peakRpm,0);metricValue("runPeakUse"+i,w.peakUse,1);
 }
}
function drawLink(c,i){
 const id=i+1,e=$("state"+id),r=c.rssi,known=c.online&&Number.isFinite(r)&&r<0&&r>-127;
 const level=!known?0:r>=-55?4:r>=-67?3:r>=-75?2:1;
 e.className="state "+(c.online?"online":"off")+" level-"+level;e.querySelector(".stateLabel").textContent=c.online?"онлайн":"офлайн";
 e.title=known?"RSSI "+r+" dBm · "+(i===0?"ESP32 → роутер":"ESP-NOW → головна"):"RSSI недоступний";
 const valid=c.online&&Number.isFinite(c.charge),charge=valid?Math.max(0,Math.min(100,c.charge)):0;
 $("batteryIcon"+id).classList.toggle("unknown",!valid);$("batteryIcon"+id).classList.toggle("low",valid&&charge<=20);
 $("batteryIcon"+id).title=valid?"Оцінка заряду за напругою":"Заряд недоступний";
 $("batteryFill"+id).style.width=valid?"100%":"0";
 $("batteryPct"+id).textContent=valid?Math.round(charge)+"%":"—";
 const speed=c.online&&Number.isFinite(c.wheelSpeed1)&&Number.isFinite(c.wheelSpeed2)?Math.abs((c.wheelSpeed1+c.wheelSpeed2)*1.8):undefined;
 metricValue("cardSpeed"+id,speed,1);metricValue("cardMax"+id,c.run?.seen?c.run.peakKmh:undefined,1);
}
function redraw(){
 const c=active(),p=Number(c.position)||0,centreTarget=Number(c.target)||0;
 $("wheelTestPanel").hidden=selected!==1;
 $("wheelTest1").disabled=$("wheelTest2").disabled=!connected||!wheelTestReady||!c.ready||!!c.moving;
 $("wheelTestStatus").textContent=c.wheelTest?"Колесо виконує тест. СТОП перерве рух.":"";
 updateBatteryOverlay();
 $("lowBattery").hidden=!c.batteryLow||Boolean(c.batteryCritical);
 const t=!shared&&!(mixedGan&&selected===2)?targetOnRail(centreTarget):centreTarget;
 const visual=servoVisual[selected-1],now=performance.now(),targetAngle=Number(c.servoPosition)||0;
 const maxStep=Math.max(0,now-visual.last)*90/Math.max(1,Number(c.servoTravel90Ms)||350);
 const delta=targetAngle-visual.angle;
 visual.angle+=Math.sign(delta)*Math.min(Math.abs(delta),maxStep);visual.last=now;
 const gan=mixedGan&&selected===2;
 $("speedControls").hidden=gan;
 const draft=rampDraft[selected-1];
 if(draft&&rampFields.every(key=>draft[key]===c[key]))rampDraft[selected-1]=null;
 const ramp=rampDraft[selected-1];
 $("rampPanel").hidden=gan;
 $("applyRamp").disabled=!c.online||gan||c.moving;
 for(const key of rampFields){
  const input=$(key),value=(ramp??c)[key];
  input.disabled=$("applyRamp").disabled;
  renderDraft(key,key,value);
 }
 $("rampStatus").textContent=!c.online?"Каретка офлайн.":ramp?(selected===2&&pendingSetting==="ramp"?"Очікуємо підтвердження каретки.":"Натисни «Застосувати»."):
   "Діє на вибраній каретці до перезавантаження. Застосовуйте після 350 мс спокою коліс.";
 const timing=servoTimingDraft[selected-1];
 if(timing&&timing.openMs===c.servoOpenMs&&timing.closedMs===c.servoClosedMs)servoTimingDraft[selected-1]=null;
 const pendingTiming=servoTimingDraft[selected-1];
 $("servoTimingPanel").hidden=gan;
 $("applyServoTiming").disabled=!c.online||gan;
 for(const [id,key] of [["servoOpenSeconds","openMs"],["servoClosedSeconds","closedMs"]]){
  const input=$(id),value=(pendingTiming??{openMs:c.servoOpenMs,closedMs:c.servoClosedMs})[key];
  input.disabled=$("applyServoTiming").disabled;
  renderDraft(id,key,value,1000);
 }
 $("servoTimingStatus").textContent=!c.online?"Каретка офлайн.":pendingTiming?
   (selected===2&&pendingSetting==="timing"?"Очікуємо підтвердження каретки.":"Натисни «Застосувати»."):
   "Діє на вибраній каретці до перезавантаження. Застосовуйте після 350 мс спокою коліс.";
 const pendingTrack=trackDraft[selected-1];
 if(pendingTrack&&Math.abs(pendingTrack.metres-trackLengths[selected-1])<.001)trackDraft[selected-1]=null;
 const currentTrack=trackDraft[selected-1];
 $("trackSettingsPanel").hidden=gan||legacyShared;
 $("applyTrackLength").disabled=!c.online||gan||legacyShared||c.moving||(shared&&state.some(x=>x.moving||x.servoEnabled));
 $("trackLength").disabled=$("applyTrackLength").disabled;
 renderDraft("trackLength","metres",Number(currentTrack?.metres??trackLengths[selected-1]));
 $("trackStatus").textContent=!c.online?"Каретка офлайн.":c.moving?"Спочатку зупиніть каретку.":currentTrack?
   (selected===2&&pendingSetting==="track"?"Очікуємо підтвердження каретки.":"Натисни «Застосувати»."):
   `Стандартна довжина: ${trackLengths[selected-1].toFixed(1)} м. Межі та режими масштабуються автоматично.`;
 const draftLimit=currentLimitDraft[selected-1];
 if(draftLimit&&Math.abs(draftLimit.amps-Number(c.currentLimitA))<.001)currentLimitDraft[selected-1]=null;
 const pendingLimit=currentLimitDraft[selected-1];
 $("currentLimitPanel").hidden=!c.hasIna226||gan;
 $("applyCurrentLimit").disabled=!c.online||!c.hasIna226||c.moving||c.servoEnabled||c.locked;
 $("currentLimit").disabled=$("applyCurrentLimit").disabled;
 renderDraft("currentLimit","amps",Number(pendingLimit?.amps??c.currentLimitA??8));
 $("currentLimitStatus").textContent=!c.online?"Каретка офлайн.":c.moving||c.servoEnabled?"Спочатку зупиніть мотори й серво.":c.locked?"Скиньте блокування після перевірки.":pendingLimit?
   (selected===2&&pendingSetting==="current"?"Очікуємо підтвердження каретки.":"Натисни «Застосувати»."):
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
  $("zero").disabled=!c.online||!c.canZero||c.moving;
  $("left").disabled=$("right").disabled=!c.online||!c.ready||!c.calibrated||c.servoEnabled;
 }
 const positionKnown=c.online&&c.centered&&c.calibrated;
 const unknownReference=!positionKnown||(shared&&!legacyShared&&state.some(x=>!x.centered));
 $("manualJogHint").hidden=gan||legacyShared;
 $("manualJogHint").textContent=unknownReference?
   "Утримуйте Вліво / Вправо · до "+calJogKmh.toFixed(2)+" км/год. Центр ще невідомий: контролюйте трос і відстань візуально.":
   "Утримуйте Вліво / Вправо · до "+calJogKmh.toFixed(2)+" км/год. Зелені зони обмежують автоматичний рух, не калібрування. Контролюйте трос візуально.";
 $("odometry").hidden=!positionKnown||!Number.isFinite(c.fromReference);
 if(!$("odometry").hidden){
  const reference=legacyShared?"Від зовнішньої мітки":"Від точки відліку";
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
 const bothStopped=state.length===2&&state.every(x=>x.online&&!x.moving&&!(Number(x.outputPwm)||0));
 if(!shared&&linked&&!bothStopped)$("zero").disabled=true;
 const sharedReady=legacyShared?bothReady&&state.every(x=>x.surveyed):serverSharedReady;
 $("sharedToggleLabel").hidden=!sharedAvailable;
 $("sharedModeToggle").checked=shared&&!legacyShared;
 $("sharedModeToggle").disabled=pairRunning||!bothStopped||state.some(x=>x.servoEnabled);
 $("sharedModeToggle").title=sharedMismatch?"Підтвердьте режим повторно після зупинки обох кареток":"";
 $("pairProgram").hidden=!shared||legacyShared;
 $("pairProgram").disabled=pairRunning||!sharedPairAvailable;
 $("pairProgram").title=sharedPairAvailable?`Тестовий парний сценарій · до ${pairTestMaxKmh.toFixed(1)} км/год`:explainBlock(sharedPairBlock);
 $("pairProgram").classList.toggle("active",pairSelected);
 $("pairProgram").setAttribute("aria-pressed",String(pairSelected));
 document.querySelector(".readout").hidden=shared;
 document.querySelector(".railWrap").classList.toggle("sharedRail",shared);
 $("sharedSetup").hidden=!legacyShared;
 $("sharedTelemetry").hidden=!shared;
 if(shared)state.forEach((item,i)=>{const a=$("sharedTelemetry"+(i+1));if(!a)return;const fmt=(v,n=1)=>Number.isFinite(v)?v.toFixed(n):"—";a.innerHTML=`<h3>K${i+1}</h3><p>Позиція <strong>${item.centered?fmt(item.position,3):"—"} м</strong></p><p>Швидкість <strong>${fmt(Math.abs((item.wheelSpeed1+item.wheelSpeed2)*1.8))} км/год</strong></p><p>Напруга <strong>${fmt(item.volts,2)} В</strong> · струм <strong>${fmt(item.amps,2)} А</strong></p><p>M1 <strong>${fmt(item.wheelPwm1)}%</strong> · M2 <strong>${fmt(item.wheelPwm2)}%</strong></p>`;});
 if(!shared){$("node1").hidden=$("node2").hidden=true;$("zero").textContent="Позначити поточне місце як центр";}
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
  const edge=outer+wheelbase/2,middle=inner-wheelbase/2;
  const left=pct(legacyShared?lo:selected===1?-edge:middle),right=pct(legacyShared?hi:selected===1?-middle:edge);
  $("target").style.left=left;$("target").style.width="calc("+right+" - "+left+")";
  $("zero").textContent=legacyShared?"Позначити край":"Позначити поточне місце як центр";
  $("zero").disabled=!bothStopped||!c.canZero||(legacyShared&&c.centered)||surveying||parking||(!legacyShared&&(sharedModeMismatch||pairCorridor))||calJogSettling||sharedJogNode!==0;
  $("left").disabled=legacyShared?(!bothReady||surveying||(!sharedReady&&(selected!==1||c.centered))):!sharedJogLeft[selected-1];
  $("right").disabled=legacyShared?(!bothReady||surveying||(!sharedReady&&(selected!==2||c.centered))):!sharedJogRight[selected-1];
  $("clearReference").disabled=!bothStopped||surveying||parking||!c.centered||(!c.ready&&!c.referenceFault);
  $("survey").disabled=!bothReady||surveying||!state.every(x=>x.atOuterMark);
  $("surveyState").textContent=surveying?"Каретки їдуть до меж своїх зон…":sharedReady?"Трос відкалібровано":state.map((x,i)=>"Каретка "+(i+1)+(x.centered?" · край позначено":" · позначте край")).join(" | ");
 }
 if(shared&&!legacyShared&&!sharedReady&&bothStopped)$("surveyState").textContent="";
 drawTelemetry(c,gan);
 const lightBlock=!c.online?"Каретка офлайн.":!c.powered?"Перевір живлення каретки та повідомлення про помилки.":
   c.moving||c.servoEnabled?"Зупини рух і вимкни серво, щоб перевірити підсвітку.":"";
 $("lightStatus").textContent=lightBlock||(lightNames[c.lightTest]?lightNames[c.lightTest]+" блимає…":"Кожен тест блимає 3 секунди.");
 all("[data-light]").forEach(button=>button.disabled=Boolean(lightBlock));
 const faults=state.flatMap((item,i)=>{
  if(!item.online)return [];
  const prefix=single?"":"Каретка "+(i+1)+" · ";
  const alerts=[];
  if(item.targetNotReached)alerts.push(prefix+"Не досягнуто точки"+(item.faultMotor?" · M"+item.faultMotor+": недостатній приріст":" · загальне недосягнення цілі")+". Перевірте ENDPOINT у журналі: відліки, PWM та різниця від початку гальмування.");
  else if(item.fault)alerts.push(prefix+(item.faultMotor?"M"+item.faultMotor+(item.referenceFault?(item.faultMotor===1?" (праве колесо, ймовірно випереджає; перевірте пробуксовування або зупинку M2)":" (ліве колесо, ймовірно випереджає; перевірте пробуксовування або зупинку M1)"):"")+" · ":"")+item.fault+
    (item.referenceFault?(shared?(legacyShared?". Зупиніть обидві каретки та перевірте зовнішню мітку.":". Перевірте енкодери й відновіть фізичний центр.") :
      item.canZero?". Перевірте причину, поставте каретку у фізичний центр і натисніть «Позначити поточне місце як центр».":". Дочекайтеся зупинки обох коліс (350 мс без відліків).") : ""));
  if(item.recenterRequired)alerts.push(prefix+"Координата недостовірна. Підготуйте ручне калібрування, підведіть каретку до фізичного центра й позначте його.");
  if(item.overCurrent)alerts.push(prefix+"Двигуни та сервопривід зупинено: INA226 зафіксував "+Number(item.tripAmps).toFixed(2)+" А (поріг "+Number(item.currentLimitA||8).toFixed(1)+" А). Програма завершена. Перевірте навантаження та скиньте помилку вручну.");
  if(item.batteryCritical)alerts.push(prefix+"Критична напруга. Очікування автоматичного відновлення після 10,2 В."+(item.voltageTripMv?" Напруга спрацювання: "+(item.voltageTripMv/1000).toFixed(3)+" В.":""));
  else if(item.powerReason==="low_voltage")alerts.push(prefix+"Просідання напруги. Очікування стабільного відновлення живлення.");
  else if(item.powerReason&&item.powerReason!=="none"&&!item.overCurrent)alerts.push(prefix+"INA226: "+item.powerReason+".");
  return alerts;
 });
 const message=faults.join("\n");
 if($("driveFault").textContent!==message)$("driveFault").textContent=message;
 $("driveFault").hidden=!faults.length;
 $("interlock").textContent=!c.online?"Офлайн":c.overCurrent?"Зупинка · перевищено поріг струму "+Number(c.currentLimitA||8).toFixed(1)+" А. Перевірте навантаження та скиньте помилку вручну.":c.locked?"Зупинка · захист живлення":c.fault?"":!c.ready?(c.powerReason&&c.powerReason!=="none"?"Приводи заблоковані · INA226: "+c.powerReason:"Приводи заблоковані"):gan&&!c.calibrated?"Внесіть заміри в обидва боки та довжину троса в PairSettings.h":gan&&ganLimit<=0.01?"Запас вичерпано. Встановіть каретку в центр та підтвердьте мітку":!Number.isFinite(c.maxSpeed)?"Швидкість ще не відкалібрована":!positionKnown?"Для руху в метрах позначте точку відліку":shared&&!sharedReady?"Для руху в метрах відкалібруйте обидві каретки":"";
 const feedbackNodes=shared&&!legacyShared?state:[c];
 const feedbackFault=feedbackNodes.some(x=>x.feedbackFault);
 const calibrationFault=c.calibrationFault&&!gan&&!legacyShared;
 $("calibrationPrepare").hidden=gan||legacyShared||(!calibrationFault&&!c.centered);
 $("calibrationVerifiedLabel").hidden=$("calibrationPrepare").hidden;
 if($("calibrationPrepare").hidden)$("calibrationVerified").checked=false;
 $("calibrationPrepare").textContent=calibrationFault?"Підготувати ручне калібрування":"Скинути стару мітку центра";
 $("calibrationPrepare").disabled=!c.online||!c.canZero||c.moving||c.locked||c.overCurrent||c.servoEnabled||
   pairRunning||calJogSettling||(shared&&!bothStopped);
 $("feedbackReset").hidden=mixedGan||!feedbackFault;
 $("feedbackVerifiedLabel").hidden=$("feedbackReset").hidden;
 if($("feedbackReset").hidden)$("feedbackVerified").checked=false;
 $("feedbackReset").disabled=pairRunning||calJogSettling||feedbackNodes.some(x=>!x.online||x.moving||x.servoEnabled||x.locked||x.overCurrent||(x.fault&&!x.feedbackFault));
 $("batteryReset").hidden=c.batteryCritical||(!c.fault&&!c.locked&&!c.overCurrent)||((c.feedbackFault||calibrationFault)&&!mixedGan&&!c.overCurrent&&!c.locked);
 $("batteryReset").textContent=c.overCurrent?"Скинути помилку струму":c.fault?"Скинути помилку приводів":"Скинути блокування після заряджання";
 $("zero").title=!c.online?"Каретка офлайн":c.servoEnabled?"Вимкніть сервопривід":c.canZero?"Встановити нову мітку без перезапуску":"Зупиніть колеса та перевірте енкодери";
 $("target").disabled=!c.ready||!positionKnown||!Number.isFinite(c.maxSpeed)||(gan&&ganLimit<=0.01)||(shared&&(legacyShared?!sharedReady:sharedTargetBlock!=="OK"));
 $("target").title=shared&&!legacyShared?explainBlock(sharedTargetBlock):"Вибрати точку";
 if(shared&&!legacyShared&&!sharedReady&&!c.fault&&!c.locked&&!c.overCurrent)
  $("interlock").textContent=sharedMismatch?"Підтвердьте режим після зупинки обох кареток.":(sharedJogLeft[selected-1]||sharedJogRight[selected-1])?("Ручне центрування · до "+calJogKmh.toFixed(2)+" км/год. Позначте спільний фізичний центр і перемістіть каретку у свою зону."):"Ручний рух заблоковано: перевірте другу каретку, зв’язок і проміжок.";
 $("sharedBlockHint").hidden=!shared||legacyShared;
 $("sharedBlockText").textContent="Ціль: "+explainBlock(sharedTargetBlock)+" · Парна: "+explainBlock(sharedPairBlock)+
   " · ← "+explainBlock(sharedLeftBlock[selected-1])+" · → "+explainBlock(sharedRightBlock[selected-1])+
   (sharedBlock==="LATCHED"?" · Поточна перевірка: "+explainBlock(sharedUnderlyingBlock):"")+
   (lastSharedFault?" · Історія (не поточний стан): "+lastSharedFault:"");
 $("left").title=shared&&!legacyShared?explainBlock(sharedLeftBlock[selected-1]):"Вліво";
 $("right").title=shared&&!legacyShared?explainBlock(sharedRightBlock[selected-1]):"Вправо";
 $("targetIcon").hidden=shared||!positionKnown;
 $("targetDot").hidden=!positionKnown;
 $("pos").textContent=positionKnown?p.toFixed(3):"—";$("which").textContent=mixedGan?(gan?"GAN · оцінка":"BK370"):"каретка "+selected;
 $("targetIcon").style.left=pct(p);
 if(!drag){$("targetDot").style.left=targetPct(t);$("target").value=t;}
 all("[data-speed]").forEach(b=>{
  b.disabled=pairRunning||pairCorridor||gan||!c.online||(shared&&Number(b.dataset.speed)>sharedMaxKmh);
  b.setAttribute("aria-pressed",!gan&&Math.min(shared?sharedMaxKmh:20,Number(c.speed))===Number(b.dataset.speed));
 });
 const activeNode=x=>x.online&&(x.moving||x.servoEnabled||x.lightTest);
 const operating=pairRunning||((legacyShared||linked)?state.some(activeNode):activeNode(c))||
   (sharedMotionPending&&(linked||selected===2))||(sharedJogNode!==0&&(linked||sharedJogNode===selected))||surveying||parking||parkWaitMs>0;
 $("stop").textContent=operating?"СТОП":"СТАРТ";
 $("stop").title=operating?(pairRunning||legacyShared||linked?"Зупинити обидві каретки":"Зупинити вибрану каретку K"+selected):"Запуск";
 $("sharedRecover").hidden=!sharedRecoveryAvailable;
 $("sharedRecover").disabled=!bothStopped||pairRunning||calJogSettling;
 const canStart=c.ready&&positionKnown&&(!gan||ganLimit>0.01)&&(!shared||sharedReady);
 $("stop").disabled=!operating&&!(pairSelected?sharedPairAvailable:(canStart||(pairCorridor&&sharedPairAvailable)));
 all("[data-program]").forEach(b=>b.disabled=pairRunning||!(canStart||(pairCorridor&&sharedPairAvailable)));
 if(pairRunning||pairCorridor){$("target").disabled=true;$("left").disabled=$("right").disabled=$("zero").disabled=true;$("servoOn").disabled=$("servoOff").disabled=true;}else{$("servoOn").disabled=$("servoOff").disabled=!c.online;}
 const phase=visual.angle<targetAngle-1?"відкривається":visual.angle>targetAngle+1?"закривається":targetAngle?"відкрито":"закрито";
 $("servoState").textContent=c.servoEnabled?phase+" · "+Math.round(visual.angle)+"°":"вимкнено · 0°";
 $("servoArm").style.transform="translateY(-50%) rotate("+(visual.angle-90)+"deg)";
 all(".carriage").forEach(b=>{const carriage=state[Number(b.dataset.carriage)-1];b.classList.toggle("active",Number(b.dataset.carriage)===selected);b.classList.toggle("moving",Boolean(carriage&&carriage.online&&Math.abs(Number(carriage.outputPwm)||0)>0))});
 all("[data-program]").forEach(b=>b.classList.toggle("active",!pairSelected&&Number(b.dataset.program)===Number(c.program)));
 for(const [id,pressed] of [["servoOff",!c.servoEnabled],["servoOn",!!c.servoEnabled]]){
  $(id).classList.toggle("active",pressed);
  $(id).setAttribute("aria-pressed",pressed);
 }
}
function setState(s){
 shared=legacyShared||!!s.sharedMode;sharedAvailable=!!s.sharedAvailable;sharedMismatch=!!s.sharedMismatch;
 sharedModeMismatch=typeof s.sharedModeMismatch==="boolean"?s.sharedModeMismatch:(sharedMismatch&&s.sharedBlock!=="LATCHED");
 serverSharedReady=!!s.sharedReady;sharedPairAvailable=!!s.sharedPairAvailable;sharedMaxKmh=Number(s.sharedMaxKmh)||15;
 const wasPairRunning=pairRunning;
 pairRunning=!!s.pairRunning;pairCorridor=!!s.pairCorridor;pairTestMaxKmh=Number(s.pairTestMaxKmh)||1.8;
 pairAligning=!!s.pairAligning;
 if(pairAligning||(wasPairRunning&&!pairRunning)||(!pairRunning&&!pairCorridor&&Number(s.pairPhase)===15))pairSelected=false;
 else if(pairRunning&&Number(s.pairPhase)<16)pairSelected=true;
 sharedTargetBlock=s.sharedTargetBlock||"—";sharedPairBlock=s.sharedPairBlock||"—";
 sharedUnderlyingBlock=s.sharedUnderlyingBlock||"—";sharedMotionPending=!!s.sharedMotionPending;
 sharedJogNode=Number(s.calJogNode)||0;
 sharedJogLeft=[!!s.sharedJogLeft1,!!s.sharedJogLeft2];
 sharedJogRight=[!!s.sharedJogRight1,!!s.sharedJogRight2];
 calJogSettling=!!s.calJogSettling;calJogKmh=Number(s.calJogKmh)||1.08;
 sharedBlock=s.sharedBlock||"—";sharedRecoveryAvailable=!!s.sharedRecoveryAvailable;lastSharedFault=s.lastSharedFault||"";
 sharedLeftBlock=[s.sharedLeftBlock1||"—",s.sharedLeftBlock2||"—"];
 sharedRightBlock=[s.sharedRightBlock1||"—",s.sharedRightBlock2||"—"];
 if(!shared)pairSelected=false;
 wheelTestReady=!!s.wheelTestReady;
 state=s.carriages||state;linked=!!s.linked;surveying=!!s.surveying;parking=!!s.parking;parkWaitMs=Number(s.parkWaitMs)||0;
 if(Array.isArray(s.trackLengths))for(let i=0;i<2;i++)if(Number.isFinite(Number(s.trackLengths[i])))trackLengths[i]=Number(s.trackLengths[i]);
 if(s.ui){
  pendingSetting=s.ui.pendingSetting||"";
  const next=Number(s.ui.selected);
  if(next>=1&&next<=state.length&&next!==selected){
   stopJog();cancelledTargetDrag=drag;drag=false;dragCarriage=0;servoDragging=false;
   if(document.activeElement instanceof HTMLElement)document.activeElement.blur();
   for(const id of ["wheelStandVerified","feedbackVerified","calibrationVerified"])$(id).checked=false;
   selected=next;geometry="";
  }
  for(const id of ["calibration","telemetryDetails"]){
   if(typeof s.ui[id]==="boolean"&&$(id).open!==s.ui[id]){
    $(id).dataset.serverOpen=String(s.ui[id]);$(id).open=s.ui[id];
   }
  }
  state.forEach((c,i)=>{
   const d=s.ui.drafts?.[i]||{};
   rampDraft[i]=rampFields.some(key=>Number.isFinite(d[key]))?Object.fromEntries(rampFields.map(key=>[key,d[key]??c[key]])):null;
   servoTimingDraft[i]=Number.isFinite(d.openMs)||Number.isFinite(d.closedMs)?{openMs:d.openMs??c.servoOpenMs,closedMs:d.closedMs??c.servoClosedMs}:null;
   trackDraft[i]=Number.isFinite(d.metres)?{metres:d.metres}:null;
   currentLimitDraft[i]=Number.isFinite(d.amps)?{amps:d.amps}:null;
   if(!servoDragging||i!==selected-1)servoDraft[i]=Number(c.servoClosed)||0;
  });
 }
 if(typeof s.notice==="string")$("notice").textContent=s.notice;
 if(s.boot&&lastBoot&&s.boot!==lastBoot)pendingDrafts.clear();
 if(s.boot)lastBoot=s.boot;
 $("mainUptime").textContent=Number.isFinite(s.uptimeMs)?Math.floor(s.uptimeMs/1000)+" с":"— с";


 showServoAngles();
 if(Number.isFinite(s.railM))rail=s.railM;
 if(Number.isFinite(s.limitM)){limit=s.limitM;compiledLimit=s.limitM;}
 if(Number.isFinite(s.wheelbaseM))wheelbase=s.wheelbaseM;
 if(shared&&Number.isFinite(s.outerM)&&Number.isFinite(s.innerM)){outer=s.outerM;inner=s.innerM;}
 const nodeConnected=!!s.nodeOnline;
 $("link").classList.toggle("active",linked);$("link").setAttribute("aria-pressed",linked);
 $("link").classList.toggle("offline",!nodeConnected);
 $("syncLabel").textContent=!nodeConnected?"ОФЛАЙН":linked?"СИНХР.":"ОКРЕМО";
 $("link").title=!nodeConnected?"Немає сигналу другої каретки":linked?"Синхронні команди для обох кареток":"Окремі команди для кожної каретки";
 $("link").setAttribute("aria-label",$("link").title);
 autonomousRun=Boolean(s.autonomous);
 const age=Number(s.operatorAgeMs)||0, grace=Number(s.operatorGraceMs)||0;
 $("operatorGrace").textContent=autonomousRun?(age>=1500?`Автономний рух · без оператора · до зупинки ${Math.ceil(grace/1000)} с`:"Автономний рух · контроль присутності 120 с"):"";
 lastStateAt=performance.now();hasState=true;if(!connected)setConnected(true);
 $("status").textContent="Сайт онлайн";
 $("status").title=s.motionOwned?"Керування активне":"Керування вільне";
 state.forEach(drawLink);
 redraw()
}
let autonomousRun=false;
function disconnect(socket,reason="WebSocket закрито"){
 if(ws!==socket)return;
 ws=null; hasState=false;
 $("connectionReason").textContent=reason;
 setConnected(false);
 socket.close();
 setTimeout(connect,1000);
}
function connect(){
 const socket=new WebSocket("ws://"+location.hostname+":81/");
 ws=socket;
 socket.onopen=()=>{if(ws===socket)$("staleStop").disabled=false};
 let receivedState=false;
 socket.onmessage=e=>{
  if(socket!==ws)return;
  try{const s=JSON.parse(e.data);if(s.type==="battery_standby"){$("replaceBattery").hidden=false;document.querySelector("main").inert=true;location.replace("/");return;}if(s.type==="state"){const first=!receivedState;setState(s);receivedState=true;if(first&&socket.readyState===1)socket.send(JSON.stringify({type:"heartbeat",carriage:selected}));}if(s.type==="notice")$("notice").textContent=s.message}catch(error){
   console.error("BK370 telemetry/UI",error);
   receivedState=false;hasState=false;
   $("connectionReason").textContent="Помилка інтерфейсу: "+String(error.message||error);
   setConnected(false);
  }
 };
 socket.onclose=e=>disconnect(socket,"WebSocket закрито · код "+(e?.code??"—"));
 socket.onerror=()=>disconnect(socket,"Помилка WebSocket");
 setTimeout(()=>{if(ws===socket&&!receivedState)disconnect(socket,"Немає початкової телеметрії 60 с")},60000);
}
all(".carriage").forEach(b=>b.onclick=()=>{stopJog();send({type:"ui_select",carriage:Number(b.dataset.carriage)})});
for(const id of ["calibration","telemetryDetails"])$(id).ontoggle=()=>{
 const panel=$(id),expected=panel.dataset.serverOpen;
 delete panel.dataset.serverOpen;
 if(expected===String(panel.open))return;
 send({type:"ui_panel",panel:id,open:panel.open});
};
function shareDraft(key,value){
 if(!Number.isFinite(value))return;
 pendingDrafts.set(selected+":"+key,{value,until:performance.now()+500});
 send({type:"ui_draft",key,value});
}
function renderDraft(id,key,value,scale=1){
 const input=$(id),pendingKey=selected+":"+key,pending=pendingDrafts.get(pendingKey);
 if(pending){
  if(Math.abs(pending.value-value)<.001||performance.now()>=pending.until)pendingDrafts.delete(pendingKey);
  else return;
 }
 if(document.activeElement===input&&!input.validity.valid)return;
 if(!Number.isFinite(value)){input.value="";return}
 const displayed=value/scale;
 if(!Number.isFinite(input.valueAsNumber)||Math.abs(input.valueAsNumber-displayed)>.0001)
  input.value=scale===1000?displayed.toFixed(1):String(displayed);
}
$("staleStop").onclick=$("hardStop").onclick=()=>{if(ws&&ws.readyState===1)ws.send(JSON.stringify({type:"emergency_stop"}))};
$("link").onclick=()=>send({type:"link",enabled:!linked});
$("sharedModeToggle").onchange=event=>{
  send({type:"shared_mode",enabled:event.target.checked,metres:trackLengths[selected-1]});
};
$("pairProgram").onclick=()=>{if(!sharedPairAvailable)return;pairSelected=true;redraw()};
all("[data-speed]").forEach(b=>b.onclick=()=>send({type:"speed",speed:Number(b.dataset.speed)}));
function readRampFields(){return Object.fromEntries(rampFields.map(key=>[key,$(key).valueAsNumber]))}
for(const key of rampFields)$(key).oninput=()=>{
 if($(key).validity.valid)shareDraft(key,$(key).valueAsNumber);
};
$("rampSettings").onsubmit=event=>{
 event.preventDefault();
 if(!event.currentTarget.checkValidity())return;
 const ramp=readRampFields();
 if(ramp.accelShare+ramp.brakeShare>90){$("rampStatus").textContent="Залиште щонайменше 10% дистанції для рівномірного руху.";return;}
 if(ramp.finalM>=ramp.decelM||ramp.stopM>=ramp.finalM){$("rampStatus").textContent="Відстані мають відповідати: запас зупинки < фінальна ділянка < зона гальмування.";return;}
 send({type:"speed_profile",...ramp,start:ramp.startKmh,finish:ramp.finishKmh});
};
function readServoTiming(){return {openMs:Math.round($("servoOpenSeconds").valueAsNumber*1000),closedMs:Math.round($("servoClosedSeconds").valueAsNumber*1000)}}
for(const [id,key] of [["servoOpenSeconds","openMs"],["servoClosedSeconds","closedMs"]])$(id).oninput=()=>{if($(id).validity.valid)shareDraft(key,Math.round($(id).valueAsNumber*1000))};
$("servoTimingSettings").onsubmit=event=>{
 event.preventDefault();
 if(!event.currentTarget.checkValidity())return;
 const timing=readServoTiming();
 send({type:"servo_timing",...timing});
};
$("trackLength").oninput=()=>{if($("trackLength").validity.valid)shareDraft("metres",$("trackLength").valueAsNumber)};
$("trackSettings").onsubmit=event=>{
 event.preventDefault();
 if(!event.currentTarget.checkValidity())return;
 const metres=$("trackLength").valueAsNumber;
 send({type:"track_length",metres});
};
$("currentLimit").oninput=()=>{if($("currentLimit").validity.valid)shareDraft("amps",$("currentLimit").valueAsNumber)};
$("currentLimitSettings").onsubmit=event=>{
 event.preventDefault();
 if(!event.currentTarget.checkValidity())return;
 const amps=$("currentLimit").valueAsNumber;
 send({type:"current_limit",amps});
};
let sharedTargetPointer=null;
function sharedPointerMetres(e){
 const r=$("rail").getBoundingClientRect();
 return r.width>0?((e.clientX-r.left)/r.width*2-1)*rail:NaN;
}
function previewSharedTarget(e){
 const x=sharedPointerMetres(e),lo=Number($("target").min),hi=Number($("target").max);
 if(!Number.isFinite(x))return;
 const value=Math.max(lo,Math.min(hi,x));
 $("target").value=value;$("targetDot").style.left=targetPct(value);
}
$("target").onpointerdown=e=>{
 if($("target").disabled||e.button!==0)return;
 cancelledTargetDrag=false;drag=true;dragCarriage=selected;
 if(shared&&!legacyShared){
  e.preventDefault();sharedTargetPointer=e.pointerId;$("target").setPointerCapture(e.pointerId);
  previewSharedTarget(e);
 }
};
$("target").onpointermove=e=>{if(sharedTargetPointer===e.pointerId)previewSharedTarget(e)};
$("target").onpointerup=e=>{
 if(sharedTargetPointer!==e.pointerId)return;
 e.preventDefault();previewSharedTarget(e);
 const carriage=dragCarriage,x=sharedPointerMetres(e),edge=outer+wheelbase/2,middle=inner-wheelbase/2;
 const inside=carriage===1?x>=-edge&&x<=-middle:x>=middle&&x<=edge;
 const valid=drag&&!cancelledTargetDrag&&carriage===selected&&inside&&!$("target").disabled;
 sharedTargetPointer=null;drag=false;dragCarriage=0;cancelledTargetDrag=false;
 if(valid){pairSelected=false;send({type:"target",position:Number($("target").value),carriage});}
 else redraw();
};
$("target").onpointercancel=()=>{
 sharedTargetPointer=null;drag=false;dragCarriage=0;redraw();
};
$("target").onlostpointercapture=e=>{
 if(sharedTargetPointer!==e.pointerId)return;
 sharedTargetPointer=null;drag=false;dragCarriage=0;redraw();
};
$("target").oninput=()=>$("targetDot").style.left=targetPct(+$("target").value);
$("target").onchange=()=>{
 if(sharedTargetPointer!==null)return;
 const carriage=dragCarriage||selected;drag=false;dragCarriage=0;
 if(!cancelledTargetDrag&&carriage===selected&&!$("target").disabled){
  if(shared&&!legacyShared)pairSelected=false;
  send({type:"target",position:+$("target").value,carriage});
 }
 cancelledTargetDrag=false;
};
$("survey").onclick=()=>send({type:"survey"});
$("clearReference").onclick=()=>send({type:"clear_reference"});
$("stop").onclick=()=>{const starting=$("stop").textContent==="СТАРТ";const angles=starting?readServoAngles():{};if(angles!==null)send({type:starting?(pairSelected?"shared_pair":"start"):"stop",...angles})};
for(const motor of [1,2])$("wheelTest"+motor).onclick=()=>{
 if(!wheelTestReady||selected!==1||$("wheelTest"+motor).disabled)return;
 if(!$("wheelStandVerified").checked){$("wheelTestStatus").textContent="Підтвердьте готовність стенда на сторінці.";return;}
 $("wheelStandVerified").checked=false;
 send({type:"wheel_test",motor,stand:true});
};
all("[data-light]").forEach(b=>b.onclick=()=>send({type:"light_test",output:b.dataset.light}));
$("feedbackReset").onclick=()=>{
 if($("feedbackReset").disabled)return;
 if(!$("feedbackVerified").checked){$("notice").textContent="Підтвердьте фізичне положення каретки на сторінці.";return;}
 $("feedbackVerified").checked=false;
 send({type:"feedback_reset",verified:true});
};
$("batteryReset").onclick=()=>send({type:"battery_reset"});
$("sharedRecover").onclick=()=>send({type:"shared_recover"});
$("calibrationPrepare").onclick=()=>{
 const c=state[selected-1];
 const invalidate=!c?.calibrationFault;
 if($("calibrationPrepare").disabled)return;
 if(!$("calibrationVerified").checked){$("notice").textContent="Підтвердьте візуальний контроль каретки на сторінці.";return;}
 $("calibrationVerified").checked=false;
 $("calibration").open=true;send({type:"calibration_prepare",verified:true,invalidate});
};
$("zero").onclick=()=>{
 if($("zero").disabled)return;
 if(!connected||!ws||ws.readyState!==1){$("notice").textContent="Немає зв’язку. Мітку не змінено.";return;}
 $("notice").textContent="Очікуємо підтвердження центрування каретки "+selected+"…";
 send({type:"zero"});
};
all("[data-program]").forEach(b=>b.onclick=()=>{pairSelected=false;const angles=readServoAngles();if(angles)send({type:"program",id:+b.dataset.program,...angles})});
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
 if(servoDragging)previewServoZero(true);
 servoDragging=false;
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
 servoDragging=true;
 $("servoArc").setPointerCapture(event.pointerId);
 setServoZeroFromArc(event);
};
$("servoArc").onpointermove=event=>{if(servoDragging&&$("servoArc").hasPointerCapture(event.pointerId))setServoZeroFromArc(event)};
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
 const carriage=jogCarriage;jogCarriage=0;
 send({type:"jog",direction:"stop",carriage});
}
for(const [id,dir] of [["left","left"],["right","right"]]){
 const b=$(id);
 b.onpointerdown=e=>{
  if(e.button!==0||b.disabled||jogPointer!==null||!ws||ws.readyState!==WebSocket.OPEN)return;
  e.preventDefault();
  b.setPointerCapture(e.pointerId);
  jogPointer=e.pointerId;jogCarriage=selected;
  const refresh=()=>send({type:"jog",direction:dir,carriage:jogCarriage});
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
 if(!hasState||!ws)return;
 const age=performance.now()-lastStateAt;
 if(connected&&age>=500){$("connectionReason").textContent="Телеметрія затримується; нові команди заблоковано";setConnected(false)}
 if(age>=60000)disconnect(ws,"Немає телеметрії понад 60 с");
},100);
setInterval(()=>{
 if(hasState&&ws&&ws.readyState===1&&performance.now()-lastStateAt<(autonomousRun?5000:500))
   ws.send(JSON.stringify({type:"heartbeat",carriage:selected}));
},500);
setConnected(false);
connect()
})();
</script></body></html>
)HTML";
}
