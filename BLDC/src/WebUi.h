#pragma once
#include <Arduino.h>
namespace bldc {
inline const char WEB_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>

<html lang="uk"><head>
<meta charset="utf-8"/><meta content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover" name="viewport"/>
<title>Керування каретками</title><style>
:root{color-scheme:dark;font-family:system-ui,-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;--ink:#171D19;--panel:#29332B;--mid:#465649;--accent:#D99A50;--paper:#F2EDE3;--line:#536153;--muted:#BAC2B2}*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}body{margin:0;background:var(--ink);color:var(--paper);min-height:100svh;padding:16px;display:grid;place-items:center}main{width:min(720px,100%);background:var(--panel);border:1px solid var(--line);border-radius:24px;padding:20px;box-shadow:0 22px 60px #0008}header{display:grid;grid-template-columns:1fr auto 1fr;align-items:center;gap:12px}h1{font-size:1.25rem;margin:0}.status{font-size:.78rem;color:var(--muted);display:flex;gap:7px;align-items:center;justify-self:end}.dot{width:9px;height:9px;border-radius:50%;background:var(--mid)}.dot.ok{background:var(--accent);box-shadow:0 0 8px var(--accent)}
.carriages{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;margin:18px 0 12px}.carriage{min-width:0;border:1px solid var(--mid);border-radius:17px;background:var(--ink);min-height:117px;padding:10px;cursor:pointer;color:var(--paper);position:relative;text-align:left}.carriage.active{border:2px solid var(--accent);background:#354339}.carriage .state{position:absolute;right:10px;top:11px;font-size:.67rem;color:var(--muted);display:flex;align-items:center;gap:5px}.carriage .state.online{color:#D99A50}.carriage .state.off{color:#B75E50}.signal{display:flex;align-items:flex-end;gap:2px;height:14px}.signal b{display:block;width:3px;background:var(--mid);border-radius:1px;opacity:.3}.signal b:nth-child(1){height:5px}.signal b:nth-child(2){height:8px}.signal b:nth-child(3){height:11px}.signal b:nth-child(4){height:14px}.state.level-1 .signal b:nth-child(1){background:#e15f57;opacity:1}.state.level-2 .signal b:nth-child(-n+2){background:#e1a14e;opacity:1}.state.level-3 .signal b:nth-child(-n+3),.state.level-4 .signal b{background:#fff;opacity:1}.state.off .signal b{background:#B75E50;opacity:.25}.cart{display:block;width:min(158px,100%);height:76px;margin:5px auto 0}.cart .cable{stroke:#aeb5aa;stroke-width:3;stroke-linecap:round}.cart .carriage-stem{fill:#090b0a;stroke:#667168;stroke-width:2}.cart .carriage-bar{fill:#0b0d0c;stroke:#828d84;stroke-width:2.4}.cart .carriage-panel{fill:#252b27;stroke:#7e897f;stroke-width:1.6}.cart .wheel-shell{fill:#c7ccc2;stroke:#252d28;stroke-width:3}.cart .wheel-face{fill:#414a43}.cart .wheel-hub{fill:#dce0d6}.cart .led-halo{fill:#f04a3b;opacity:0}.cart .led-core{fill:#6d2824}.carriage.moving .cart .led-core{animation:cartLed .65s steps(1,end) infinite}.carriage.moving .cart .led-halo{animation:cartHalo .65s steps(1,end) infinite}@keyframes cartLed{0%,49%{fill:#ff4d3d}50%,100%{fill:#6d2824}}@keyframes cartHalo{0%,49%{opacity:.5}50%,100%{opacity:0}}@media(prefers-reduced-motion:reduce){.carriage.moving .cart .led-core,.carriage.moving .cart .led-halo{animation:none}.carriage.moving .cart .led-core{fill:#ff4d3d}.carriage.moving .cart .led-halo{opacity:.25}}.chain{width:52px;height:26px;display:grid;place-items:center;padding:0;border:1px solid var(--mid);background:var(--mid);color:#fff;border-radius:999px;cursor:pointer}.chain svg{display:block;width:45px;height:16px;fill:currentColor}.chain .linkedIcon{display:none}.chain.active .linkedIcon{display:inline}.chain.active .brokenIcon{display:none}.chain.active{color:#fff;border-color:var(--ink);background:var(--ink);box-shadow:0 0 11px #D99A5044}
.readout{text-align:center;margin:8px 0}.readout strong{font-size:2.55rem;letter-spacing:-.06em}.readout span{font-size:.8rem;color:var(--muted)}.railWrap{position:relative;padding:34px 3px 30px}.rail{height:14px;border-radius:20px;background:#465649;box-shadow:inset 0 2px 5px #0009}.centre{position:absolute;left:50%;top:28px;width:2px;height:28px;background:var(--paper)}.targetDot{position:absolute;z-index:1;top:30px;width:10px;height:10px;margin-left:-5px;border-radius:50%;background:var(--accent);border:2px solid var(--paper);box-shadow:0 0 8px #D99A5099;pointer-events:none}input[type=range].target{position:absolute;left:0;top:4px;width:100%;height:55px;margin:0;opacity:.01;cursor:pointer;touch-action:pan-x;z-index:3}.ticks{display:flex;justify-content:space-between;margin-top:10px;color:var(--muted);font-size:.74rem}.speed{display:grid;grid-template-columns:auto 1fr 48px;align-items:center;gap:10px;margin:10px 0 16px;color:var(--muted)}input[type=range]{accent-color:var(--accent)}output{color:var(--paper);font-weight:800;text-align:right}.stop{width:100%;min-height:55px;border:1px solid var(--accent);border-radius:15px;background:#465649;color:var(--paper);font-weight:900;font-size:1rem;cursor:pointer}.programs{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin-top:13px}.programs button,.manual button{background:var(--ink);border:1px solid var(--mid);color:var(--paper);border-radius:12px;min-height:49px;font-weight:750;cursor:pointer}.programs button.active{background:var(--mid);border-color:var(--accent)}details{margin-top:14px;border-top:1px solid var(--line);padding-top:11px}summary{cursor:pointer;color:var(--muted)}.manual{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px;margin-top:10px}.manual .zero{grid-column:1/-1}button:disabled{opacity:.45}.sectionTitle{font-size:.8rem;color:var(--muted);margin:15px 0 7px;font-weight:700}.servo{display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin-top:12px}.servo span{font-size:.8rem;color:var(--muted);margin-right:auto}.servo button{min-width:58px;min-height:38px;border:1px solid var(--mid);border-radius:11px;background:var(--ink);color:var(--paper);font-weight:750;cursor:pointer}.servo button.active{background:var(--mid);border-color:var(--accent)}.servo small{flex-basis:100%;color:var(--muted);font-size:.72rem}.automation{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;align-items:start}.automation .programs{grid-template-columns:1fr;gap:8px;margin-top:0}.programs small{display:block;color:var(--accent);font-weight:500;margin-top:3px}.servoPanel{border:1px solid var(--line);border-radius:14px;padding:9px;min-height:100%}.servoButtons{display:grid;grid-template-columns:1fr 1fr;gap:8px}.servoButtons button{background:var(--ink);border:1px solid var(--mid);color:var(--paper);border-radius:12px;min-height:49px;font-weight:750;cursor:pointer}.servoButtons button.active{background:var(--mid);border-color:var(--paper)}.servoButtons button.selected{border-color:var(--paper)}.servoVisual{height:80px;display:grid;place-items:center;margin:7px 0 3px}.servoDial{position:relative;width:64px;height:64px;border:1px solid var(--mid);border-radius:50%;background:var(--ink)}.servoDial:after{content:"";position:absolute;left:50%;top:50%;width:9px;height:9px;transform:translate(-50%,-50%);border-radius:50%;background:var(--paper)}.servoArm{position:absolute;left:50%;top:50%;width:25px;height:4px;border-radius:4px;background:var(--paper);transform-origin:2px 50%;transform:translateY(-50%) rotate(-90deg)}.servoState{text-align:center;color:var(--muted);font-size:.75rem;min-height:18px}.manual{grid-template-columns:1fr 1.5fr 1fr}.manual .zero{grid-column:auto;font-size:.72rem;line-height:1.2;padding:5px}button{-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
@media(max-width:520px){body{padding:0;display:block}main{min-height:100svh;border:0;border-radius:0;padding:max(19px,env(safe-area-inset-top)) 16px max(24px,env(safe-area-inset-bottom));box-shadow:none}.carriages{margin-top:15px}.cart{transform:scale(.88);margin:-1px auto -3px}.programs{grid-template-columns:1fr 1fr}.programs button{min-height:55px}.readout strong{font-size:2.3rem}.manual button{min-height:55px}}
.readout strong{font-size:1rem;letter-spacing:normal}.chain{width:62.4px;height:27.3px}.chain svg{width:54px;height:16.8px}.railWrap{padding:44px 3px 38px}.centre{top:38px}.targetDot{top:46px}.ticks{position:relative;height:45px;margin-top:5px;font-size:.7rem}.tick{position:absolute;top:0;width:1px;height:8px;transform:translateX(-50%);background:var(--mid);font-style:normal}.tick.major{width:2px;height:15px;background:var(--accent)}.tick span{position:absolute;top:31px;left:50%;transform:translateX(-50%);white-space:nowrap}.tick:first-child span{left:0;transform:none}.tick:last-child span{left:0;transform:translateX(-100%)}input[type=range].target{top:16px;height:70px}
.chain.offline{position:relative;border-color:#B75E50;background:#383c38;box-shadow:none}.chain.offline .linkedIcon{display:none}.chain.offline .brokenIcon{display:inline}.chain.offline::before,.chain.offline::after{content:"";position:absolute;left:50%;top:50%;width:21px;height:2px;border-radius:2px;background:#e15f57;transform:translate(-50%,-50%) rotate(45deg)}.chain.offline::after{transform:translate(-50%,-50%) rotate(-45deg)}
.carriages{grid-template-columns:none;grid-auto-flow:column;grid-auto-columns:calc((100% - 10px)/2);overflow-x:auto;overscroll-behavior-inline:contain;scroll-snap-type:x mandatory;scrollbar-width:none;-ms-overflow-style:none;-webkit-overflow-scrolling:touch}
@media(min-width:700px){.carriages:has(.carriage:nth-child(3)){grid-auto-columns:calc((100% - 20px)/3)}}
.carriages::-webkit-scrollbar{display:none}
.carriage{width:100%;scroll-snap-align:start}
.railWrap{padding-left:0;padding-right:0}
.centre{transform:translateX(-50%)}

.automation{align-items:stretch;grid-template-columns:minmax(0,.9fr) minmax(0,1.1fr)}
.servoPanel{display:flex;flex-direction:column;align-items:stretch;padding:8px 6px}
.servoButtons{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}
.servoButtons button{width:100%;min-height:68px;font-size:1.05rem;padding:8px 3px}
.servoArc{display:block;width:100%;margin-top:4px;color:var(--muted);font-size:.75rem}.servoArc svg{display:block;width:100%;height:auto;touch-action:none;cursor:crosshair;border-radius:10px}.servoArc svg:focus-visible{outline:2px solid var(--paper);outline-offset:2px}.servoArcTrack{fill:none;stroke:var(--mid);stroke-width:5;stroke-linecap:round}.servoArcRange{fill:none;stroke:#D99A50;stroke-width:7;stroke-linecap:round}.servoArc circle{stroke:var(--ink);stroke-width:2}.servoArc #servoCloseMarker{fill:#fff}.servoArc #servoOpenMarker{fill:#D99A50}.servoArc text{fill:var(--muted);font-size:10px;font-weight:700;pointer-events:none}.servoArc .servoValue{fill:var(--paper);font-size:10px}.servoArc .servoValue.secondary{fill:var(--muted)}
.servoVisual,.servoState{display:none}
.calibrationPanel{margin-top:14px;padding:11px;border:1px solid var(--line);border-radius:12px}.calibrationPanel p{margin:0 0 9px;color:var(--muted);font-size:.76rem;line-height:1.4}.calibrationPanel button{flex:1;min-height:42px;border:1px solid var(--mid);border-radius:10px;background:var(--ink);color:var(--paper);font-weight:750}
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
#noConnection{position:relative;display:grid;place-items:center;background:#29332b;color:#fff;text-align:center}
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

#runSummary{display:block;white-space:pre-line;font-size:.95rem;line-height:1.55;font-weight:700;background:var(--ink);border:1px solid var(--line);border-radius:12px;padding:12px;margin:8px 0;color:var(--paper)}
#runSummary[hidden]{display:none}

/* Compact telemetry */
.powerCharts{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,240px),1fr));gap:10px;margin:10px 0}
.powerCharts figure{margin:0;padding:8px;min-width:0;border:1px solid var(--line);border-radius:8px}
.powerCharts figcaption{font-size:.77rem;color:var(--paper);font-weight:700}
.powerCharts small{display:inline-block;font-size:.68rem;color:var(--muted);font-weight:500;white-space:nowrap}
.powerCharts i{display:inline-block;width:9px;height:2px;vertical-align:middle;background:#9bd6a4}
.powerCharts i.powerSecondary{background:#ffbb70}
.powerCharts canvas{display:block;width:100%;height:114px}
#powerChartStatus{margin-bottom:0}

#noConnection{position:fixed;z-index:1000;left:50%;bottom:calc(12px + env(safe-area-inset-bottom,0px));transform:translateX(-50%);width:calc(100% - 24px);max-width:680px;box-sizing:border-box;margin:0;border:1px solid #b75e50;border-radius:12px;padding:10px 24px 10px 10px;gap:6px;box-shadow:0 6px 24px #0008;max-height:50vh;overflow:auto}#noConnection strong{font-size:1.05rem;text-shadow:none}#noConnection .connectionPulse{top:12px;right:12px;width:9px;height:9px}
.carriage .state{gap:5px;left:8px;right:9px;justify-content:flex-end;white-space:nowrap}.cart{margin-top:17px}.batteryIcon{position:relative;display:inline-grid;place-items:center;min-width:34px;height:17px;border:1px solid currentColor;border-radius:3px;isolation:isolate;margin-right:3px;font-size:10px;font-weight:800;color:var(--paper);overflow:visible}.batteryIcon:after{content:"";position:absolute;right:-4px;top:5px;width:3px;height:6px;border-radius:0 2px 2px 0;background:currentColor}.batteryIcon i{position:absolute;inset:2px;right:auto;width:0;background:#4D7C0F;border-radius:1px;z-index:-1}.batteryIcon.low i{background:#B75E50}.batteryIcon span{padding:0 3px}.batteryIcon.unknown{opacity:.55}.telemetryPanel{display:grid;gap:10px}.telemetryBlock{background:var(--ink);border:1px solid var(--line);border-radius:12px;padding:12px;min-width:0}.telemetryBlock h3{margin:0 0 9px;color:var(--paper);font-size:.87rem;font-weight:800}.powerGrid{display:grid;gap:8px;grid-template-columns:repeat(2,minmax(0,1fr))}.powerGrid{grid-template-columns:repeat(4,minmax(0,1fr))}.metric{min-width:0;display:grid;gap:2px}.metric small{font-size:.72rem;color:var(--muted);line-height:1.25}.metric strong{font-size:clamp(.85rem,3vw,1.18rem);line-height:1.25;color:var(--paper);font-variant-numeric:tabular-nums;overflow-wrap:anywhere}.targetRow{display:flex;align-items:center;justify-content:space-between;gap:8px;margin-bottom:10px;color:var(--muted)}.targetRow strong{color:var(--paper);font-size:1.12rem}.runMeta{margin:8px 0;font-size:.73rem;color:var(--muted)}#runSummary{white-space:normal;font-weight:400;padding:12px;margin:0;font-size:.8rem}#runSummary[hidden]{display:none}.networkLink{color:var(--paper);text-decoration:underline;font-size:.78rem}#connectionReason{font-size:.82rem;padding:0 18px;text-align:center}#noConnection a{color:white} @media(max-width:480px){.powerGrid{grid-template-columns:repeat(2,minmax(0,1fr))}.carriage .state{font-size:.62rem;gap:4px}.batteryIcon{min-width:29px;font-size:9px}}

/* Olive / Amber · battery is a status badge, not a fill gauge. */
.carriage .state.online{color:var(--paper)}.batteryIcon{min-width:40px;height:20px;color:#fff;border-color:#A3E635;background:#4D7C0F;font-size:11px;font-weight:900}.batteryIcon:after{background:#A3E635;top:6px}.batteryIcon i{display:none}.batteryIcon span{position:relative;color:#fff}.batteryIcon.low{background:#4D7C0F;border-color:#F0A299}.batteryIcon.low:after{background:#F0A299}.batteryIcon.unknown{background:var(--mid);border-color:var(--muted);opacity:.7}.batteryIcon.unknown:after{background:var(--muted)}
#calibration .manual{grid-template-columns:minmax(0,1fr) minmax(0,1.7fr) minmax(0,1fr);margin:12px 0 16px}#calibration .manual button{min-height:56px}#calibration .manual .zero{grid-column:auto;border-color:var(--accent);font-size:.76rem;overflow-wrap:anywhere}

#replaceBattery[hidden],#lowBattery[hidden]{display:none}
#replaceBattery{max-width:680px;margin:12px auto;border:1px solid #b75e50;border-radius:12px;padding:10px;color:#fff;text-align:center;background:#44322e}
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


/* Fold7 · Chrome viewport layout. Original artwork and palette. */
body{display:block;padding:12px 14px;min-height:100dvh}
main{width:100%;max-width:956px;margin:0 auto;padding:18px;border-radius:20px}
header{display:grid;grid-template-columns:1fr auto 1fr;gap:8px 12px;align-items:center}
header .logLink{grid-column:auto;font-size:.83rem}
.carriages{margin:12px 0 5px;gap:12px;grid-auto-columns:calc((100% - 12px)/2)}
.carriage{min-height:115px}
.fold-alerts{padding:0;margin:0;line-height:1.35}
.fold-alerts:has(> *:not([hidden]):not(:empty)){padding:0 0 4px}
.fold-alerts #driveFault{margin:5px 0}
.fold-alerts #notice:empty,.fold-alerts #interlock:empty,.fold-alerts #parkingStatus:empty{display:none}
.positionReadout{display:flex;flex-wrap:wrap;justify-content:center;gap:6px 16px}.positionReadout strong{font-variant-numeric:tabular-nums}
.railWrap{padding:26px 0 16px;margin:8px 0 10px}

.railWrap .centre{top:20px;height:26px}
.railWrap .targetDot{top:28px}
.railWrap input[type=range].target{top:4px;height:58px}
.railWrap .ticks{height:30px;margin-top:5px}
.railWrap .tick span{top:20px}
.railWrap.sharedRail .nodeMarker{top:0;gap:0}
.railWrap.sharedRail .nodeMarker strong{font-size:.68rem}
.railWrap.sharedRail .nodeMarker svg{width:26px;height:34px}
.fold-automation{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:14px;align-items:start;margin:0 0 16px}
.fold-column{min-width:0;display:flex;flex-direction:column;gap:8px}
.fold-column .sectionTitle{font-size:.86rem;color:var(--paper);margin:0 0 7px;text-align:left;font-weight:800}
.fold-column h2.fold-servo-title{margin:3px 0 0}
.fold-led-buttons{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:7px}
.fold-led-buttons button{min-width:0;min-height:48px;padding:5px 3px;border:1px solid #536153;border-radius:10px;background:#3c443e;color:#b5bbb4;font:750 .9rem system-ui;cursor:pointer}
.fold-led-buttons button[aria-pressed=true]{color:white;border:2px solid #e0e5dc}
.fold-led-buttons button[data-led-mode=green][aria-pressed=true]{background:#327a43;border-color:#a3e635}
.fold-led-buttons button[data-led-mode=red][aria-pressed=true]{background:#943e38;border-color:#ff8b79}
.fold-led-buttons button[data-led-mode=strobe][aria-pressed=true]{background:#554932;border-color:var(--accent);color:var(--paper)}
.fold-led-buttons button:disabled{opacity:.5;cursor:default}
.fold-left .servoPanel{min-height:0;padding:9px 10px 6px}
.fold-left .servoButtons{grid-template-columns:repeat(2,minmax(0,1fr));gap:5px}
#servoToggle2[aria-pressed=false]{background:#327a43;border-color:#76c981;color:white}
#servoToggle2[aria-pressed=true]{background:#943e38;border-color:#f47f70;color:white}
.fold-left .servoButtons button{min-width:0;font-size:.78rem!important;overflow-wrap:anywhere}
.fold-left #servoToggle{min-height:52px;font-size:1rem}
.fold-left .servoArc{margin:2px auto 0;max-width:238px}
.fold-left .servoArc svg{max-height:176px;width:100%;height:auto;margin:auto}
.fold-left .servoState{display:block;font-size:.75rem;min-height:16px;margin-top:-3px}
.fold-right .programs{grid-template-columns:1fr;gap:7px;margin:0}
.fold-right .programs button{min-height:53px;padding:7px 10px;font-size:.95rem}
.fold-right .programs small{font-size:.72rem}
.fold-right .sharedModeToggle{margin:1px 0 0;min-height:38px;font-size:.81rem;line-height:1.2}
.fold-right #pairProgram{min-height:46px;margin:0;font-size:.85rem}
#speedControls{margin-top:5px}
#speedControls .sectionTitle{margin:0 0 7px}
#speedPresets{margin-bottom:10px;gap:9px}
#speedPresets button{min-height:48px}
#stop{min-height:55px;margin:0}
#hardStop{min-height:48px!important;margin-top:7px!important}
#calibration{margin-top:12px}
main>section.telemetry:not(.fold-alerts){padding:8px 0 0;margin-top:6px;border-top:1px solid var(--line)}
#telemetryDetails summary{padding:10px 0}
.carriage .cart .led-core,.carriage .cart .led-halo{animation:none}
.carriage[data-led-state=green] .cart .led-core{fill:#a3e635;animation:none}
.carriage[data-led-state=green] .cart .led-halo{fill:#a3e635;opacity:.5;animation:none}
.carriage[data-led-state=red] .cart .led-core{fill:#ff4d3d;animation:none}
.carriage[data-led-state=red] .cart .led-halo{fill:#ff4d3d;opacity:.5;animation:none}
.carriage[data-led-state=off] .cart .led-core{fill:#39443c;animation:none}
.carriage[data-led-state=off] .cart .led-halo{opacity:0;animation:none}
.carriage[data-led-state=strobe] .cart .led-core{fill:#fff4b8;animation:ledStrobe .25s steps(1,end) infinite}
.carriage[data-led-state=strobe] .cart .led-halo{fill:#fff4b8;animation:cartHalo .25s steps(1,end) infinite}
@keyframes ledStrobe{0%,49%{fill:#fff4b8}50%,100%{fill:#39443c}}
@media(prefers-reduced-motion:reduce){.carriage[data-led-state=strobe] .cart .led-core,.carriage[data-led-state=strobe] .cart .led-halo{animation:none}}
@media (min-width:721px){
 .fold-automation{grid-template-columns:minmax(0,.95fr) minmax(0,1.05fr)}
 .fold-column .sectionTitle{font-size:.96rem}
 .fold-led-buttons button{font-size:1rem;min-height:52px}
 .fold-left .servoPanel{padding:9px 14px 6px}
 .fold-left .servoArc{max-width:260px}
 .fold-right .programs button{min-height:58px}
 .fold-right .programs small{font-size:.78rem}
 .fold-right .sharedModeToggle{font-size:.9rem}
 #speedPresets button{min-height:51px}
}
@media (max-width:520px){
 body{padding:0}main{border-radius:0;padding:12px 12px 20px;min-height:100dvh}
 .fold-automation{gap:9px}.fold-column .sectionTitle{font-size:.73rem}
 .fold-led-buttons{gap:3px}.fold-led-buttons button{font-size:.67rem;min-height:44px;padding:3px 1px}
 .fold-left .servoPanel{padding:6px 5px}.fold-left #servoToggle{min-height:45px;font-size:.9rem}
 .fold-right .programs button{min-height:51px;padding:4px;font-size:.84rem}
 .fold-right .programs small{font-size:.64rem}.fold-right .sharedModeToggle{font-size:.68rem}
 .fold-right #pairProgram{font-size:.74rem}
 .fold-left .servoState{font-size:.68rem}
 #speedPresets{gap:5px}
}

/* Fold7: movement controls above the program presets. */
.fold-motion-actions{display:grid;grid-template-columns:1fr;gap:7px}
.fold-motion-actions #stop,.fold-motion-actions #hardStop{width:100%;margin:0!important;min-height:50px!important}
.fold-motion-actions #hardStop{font-size:.92rem}
.fold-shared-actions{display:grid;gap:5px}
.fold-shared-actions .sharedModeToggle{min-height:40px;margin:0;padding:5px 8px;border:0;border-radius:10px;background:transparent}
.fold-shared-actions .sharedModeToggle input:not(:checked){background:transparent}
.fold-shared-actions .sharedModeToggle:focus-within{outline:2px solid var(--accent);outline-offset:2px}
.fold-shared-actions #pairProgram{min-height:46px;margin:0}
.fold-right>.sectionTitle{margin:2px 0 0}
.fold-right .programs{grid-template-columns:repeat(2,minmax(0,1fr));gap:7px}
.fold-right .programs button{min-width:0;min-height:62px;padding:7px 8px;text-align:left;overflow-wrap:anywhere;line-height:1.15}
.fold-right .programs small{line-height:1.2;font-size:.73rem}
@media(max-width:520px){.fold-motion-actions #stop,.fold-motion-actions #hardStop{min-height:44px!important;font-size:.78rem;padding:5px 2px}.fold-shared-actions .sharedModeToggle{padding:5px 4px;gap:5px}.fold-right .programs{gap:4px}.fold-right .programs button{font-size:.72rem;padding:5px 3px;min-height:62px}.fold-right .programs small{font-size:.61rem}}

/* Fold7 V4 servo controls */
.fold-left .servoArc{max-width:100%;margin:8px auto 0}
.fold-left .servoArc svg{max-height:270px;width:100%;height:auto;cursor:default;touch-action:none}
#servoArc .servoArcTrack{stroke-width:7}
#servoArc .servoArcRange{stroke:#D99A50;stroke-width:13;stroke-linecap:round}
#servoArc #servoCloseMarker{fill:#63c773;stroke:#e5f6e5;stroke-width:2;cursor:grab}
#servoArc #servoOpenMarker{fill:#e45e55;stroke:#ffe0dc;stroke-width:2;cursor:grab}
#servoArc [role=slider]:focus-visible{outline:none;stroke:#fff;stroke-width:4}
#servoArc[data-locked=true]{opacity:.65;pointer-events:none}
#servoArc .servoValue{font-size:11px}
#servoToggle[aria-pressed=false]{background:#327a43!important;border-color:#76c981!important;color:white!important}
#servoToggle[aria-pressed=true]{background:#943e38!important;border-color:#f47f70!important;color:white!important}
#servoState{display:none!important}
@media(max-width:520px){.fold-left .servoArc svg{max-height:220px}}

/* Fold7 V5: two independent servo handles and taller presets. */
#servoArc #servoCloseMarker{fill:#63c773;stroke:#e5f6e5}
#servoArc #servoOpenMarker{fill:#e45e55;stroke:#ffe0dc}
#servoArc .servoArcRange{pointer-events:none}
.fold-right .programs button{min-height:76px}
.fold-right .fold-shared-actions #pairProgram{min-height:64px}
@media(max-width:520px){.fold-right .programs button{min-height:72px}.fold-right .fold-shared-actions #pairProgram{min-height:60px}}

/* Fold7 V6: labels inside the arc. */
#servoArc .servoValue{pointer-events:none}
.fold-left .servoArc svg{max-height:225px}
@media(max-width:520px){.fold-left .servoArc svg{max-height:183px}}

/* Top recovery controls */
#markRecovery .manual{grid-template-columns:repeat(3,minmax(0,1fr));gap:8px;margin:8px 0}
#markRecovery .manual button{min-height:44px;padding:6px;overflow-wrap:anywhere}
#markRecovery button[hidden],#brakeVerifiedLabel[hidden],#trackSoloLabel[hidden]{display:none}
#rampSettings #brakeVerifiedLabel,#trackSettings #trackSoloLabel{display:flex;align-items:center;gap:8px;flex-basis:100%}
#rampSettings #brakeVerified,#trackSettings #trackSoloVerified{width:18px;height:18px;padding:0;flex:none}
#rampSettings #brakeVerifiedLabel[hidden],#trackSettings #trackSoloLabel[hidden]{display:none}

#endpointWarning{margin:6px 0;padding:9px 11px;background:#443b25;color:#ffd78a;border:1px solid #a87b39;border-radius:9px;font-size:.91rem;white-space:pre-line}
#recoveryActions{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;margin:6px 0 0}
#recoveryActions[hidden],#quickCalibration[hidden],#recoveryActions button[hidden],#endpointWarning[hidden]{display:none!important}
#recoveryActions button{width:100%;min-height:54px;padding:8px 10px;font-weight:800;font-size:.95rem;line-height:1.2;margin:0;border-radius:12px}
#recoveryActions:has(button[hidden]) button:not([hidden]){grid-column:1/-1}
#recoveryReset{background:#465649;border:1px solid #718373}
#recoveryCenter{background:#51432e;border:1px solid var(--accent)}
#quickCalibration{margin:8px 0 0;padding:0}
#quickCalibrationTitle{margin:0 0 6px;color:var(--accent);font-size:.84rem;font-weight:750;text-align:center}
#quickCalibration .manual{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,2fr) minmax(0,1fr);gap:8px;margin:0}
#quickCalibration button{min-height:54px;font-weight:750;font-size:.93rem;line-height:1.2;padding:6px 8px;touch-action:none}
#quickZero{border-color:var(--accent);background:#51432e}
#quickCalibration button:disabled,#recoveryActions button:disabled{opacity:.42}
#driveFault{font-size:.91rem;padding:9px 11px}
#targetDot[hidden],.nodeMarker[hidden]{display:none!important}
@media(max-width:520px){#recoveryActions button,#quickCalibration button{font-size:.76rem;min-height:48px}}
header{grid-template-columns:1fr auto!important}
header .status{grid-column:2;grid-row:1}
header .logLink{grid-row:2}
header .syncGroup{display:flex;align-items:center;justify-content:center;gap:8px;grid-column:1/-1;grid-row:3!important}
header .syncGroup .sharedModeToggle{margin:0;font-size:.75rem;min-height:34px}
.fold-shared-actions{grid-template-columns:repeat(2,minmax(0,1fr))}
.fold-shared-actions #pairProgram{grid-column:1/-1}
.fold-shared-actions .sharedModeToggle{font-size:.75rem;overflow-wrap:anywhere}
#servoAutoStrobe:indeterminate{border-color:var(--accent)}
#servoAutoStrobe:indeterminate::after{content:"";width:9px;height:2px;background:var(--accent)}
#servoTimingSettings input:disabled,#servoTimingSettings button:disabled{opacity:.42}
#rampSettings{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));align-items:stretch;gap:10px}
.profileGroup{min-width:0;margin:0;padding:10px;border:1px solid var(--line);border-radius:8px;background:var(--ink)}
.profileGroup legend{color:var(--accent);font-weight:700;font-size:.85rem;padding:0 4px}
.profileFields{display:grid;grid-template-columns:minmax(0,1fr);gap:10px}
#rampSettings .profileFields label{min-width:0;display:grid;grid-template-columns:minmax(0,1fr) minmax(65px,92px);align-items:center;gap:4px 10px;padding-bottom:8px;border-bottom:1px solid var(--line)}
#rampSettings .profileField small{grid-column:1/-1;color:var(--muted);font-size:.72rem;line-height:1.35}
#rampSettings .profileCoefficient>span{color:var(--accent);font-weight:600}
#rampSettings .profileField:last-child{border-bottom:0;padding-bottom:0}
.profileNote,#applyRamp,.profileSimple,.profileAdvanced{grid-column:1/-1}
.profileAdvanced summary{cursor:pointer;padding:12px 4px;color:var(--muted);font-weight:700}
.profileAdvancedGrid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}
#rampSettings label[hidden]{display:none!important}
#adaptiveEstimate{margin:0;line-height:1.55}
@media(max-width:620px){.profileAdvancedGrid{grid-template-columns:1fr}}
@media(max-width:520px){#rampSettings{grid-template-columns:1fr}}

/* Fold compact V6: taller touch targets and identical rail markers. */
:root{--topHeight:85px;--speedSide:58px;--speedGap:21px;--controlHeight:396px}
body{padding:0!important;display:block!important;background:var(--ink)}
main{max-width:1000px!important;width:100%!important;min-height:100dvh;padding:12px!important;border-radius:0!important;box-shadow:none!important}
.foldTop{display:grid;grid-template-columns:1fr 1fr;gap:10px;align-items:stretch;margin:0 0 8px}
.foldTopActions{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:6px;align-items:stretch}
.foldTopActions>button,#link.chain.syncButton{min-width:0!important;width:100%!important;height:var(--topHeight)!important;min-height:var(--topHeight)!important;padding:4px!important;border:1px solid var(--line);border-radius:10px;background:var(--ink);color:var(--paper);font:750 clamp(10px,1.4vw,14px) system-ui;cursor:pointer;display:flex!important;flex-direction:column;justify-content:center;align-items:center;gap:7px!important}
.foldTopActions .syncGroup{display:contents}.foldTopActions #link svg{width:20px!important;height:16px!important;flex:none}
.foldTopActions #link.active,#recordPath.active,#playPath.active{border-color:var(--accent);color:var(--accent)}
.foldTop .carriages{display:grid!important;grid-template-columns:repeat(2,minmax(0,1fr))!important;grid-auto-columns:auto!important;grid-auto-flow:row!important;gap:6px!important;margin:0!important;overflow:visible!important}
.foldTop .carriage{height:var(--topHeight)!important;min-height:0!important;padding:4px!important;border-radius:10px!important;overflow:hidden}
.foldTop .carriage .cart{height:57px!important;width:100%!important;max-width:164px!important;margin:20px auto 0!important;transform:none!important}
.foldTop .speedIndicators{top:5px!important;left:5px!important;gap:3px!important}.foldTop .speedBadge{padding:2px 3px!important;font-size:10px!important;line-height:1!important}.foldTop .speedBadge svg{width:10px!important;height:10px!important}
.foldTop .carriage .state{left:auto!important;right:5px!important;top:5px!important;font-size:10px!important;gap:4px!important}
.foldTop .stateLabel{display:none!important}.foldTop .carriage:after{content:"K" attr(data-carriage);position:absolute;bottom:4px;left:6px;font-size:11px;font-weight:800}
.foldTop .carriage.active{border-color:var(--accent)}
#manualCalibration{margin:7px 0 0;padding:0;border:1px solid var(--line);border-radius:10px;background:var(--ink)}
#manualCalibration summary{min-height:52px;padding:15px 12px!important;font-size:1rem;font-weight:800;cursor:pointer;list-style-position:inside}
#manualCalibration .manual{display:grid!important;grid-template-columns:1fr 1.65fr 1fr!important;gap:6px;margin:0!important;padding:2px 10px 10px}
#manualCalibration .manual button{min-height:60px!important;grid-column:auto!important;border-radius:8px;font-size:.9rem!important;padding:4px;touch-action:none}
#manualCalibration #zero{border-color:var(--accent)}
.railWrap{margin-inline:22px!important;padding-left:0!important;padding-right:0!important}
.railWrap.sharedRail{padding-top:54px!important}
.railWrap.sharedRail .nodeMarker{top:0!important;grid-template-rows:13px 48px!important;height:61px!important;align-items:start;gap:0;min-width:16px;overflow:visible}
.railWrap.sharedRail .nodeMarker strong{line-height:13px;white-space:nowrap;font-size:10px!important}
.railWrap.sharedRail .nodeMarker svg{width:100%!important;height:48px!important;overflow:visible!important;stroke:none;filter:none}
.markerBody{fill:#73866d;stroke:#172019;stroke-width:1.2;vector-effect:non-scaling-stroke}
.markerPanel{fill:#485849;stroke:#a4b39b;stroke-width:.7;vector-effect:non-scaling-stroke}
.markerWheel{fill:#202923;stroke:#bec7b8;stroke-width:1.1;vector-effect:non-scaling-stroke}
.markerHub{fill:#aeb9a8;stroke:none}.markerStem{fill:#536153;stroke:#172019;stroke-width:1;vector-effect:non-scaling-stroke}
.markerPointer{fill:none;stroke:var(--paper);stroke-width:1.3;stroke-linecap:round;vector-effect:non-scaling-stroke}
.nodeMarker.selected .markerBody{stroke:var(--accent);stroke-width:1.5}.nodeMarker.selected .markerPointer{stroke:var(--accent)}
.railWrap.sharedRail .centre{top:48px!important;height:26px!important;background:var(--muted)!important;width:1px!important;opacity:.7}
.railWrap.sharedRail .targetDot{top:56px!important;z-index:3;pointer-events:none}
.railWrap.sharedRail input[type=range].target{top:35px!important;height:53px!important;z-index:4}
.railWrap.calibrationRail #target,.railWrap.calibrationRail #targetDot{display:none!important}
.ticks .tick:first-child span,.ticks .tick:last-child span{left:50%!important;transform:translateX(-50%)!important}
.fold-automation{grid-template-columns:var(--speedSide) minmax(0,1fr) minmax(0,.64fr)!important;align-items:stretch!important;gap:12px!important;min-height:var(--controlHeight);margin-bottom:8px!important}
#speedControls{grid-column:1;grid-row:1;margin:0!important;padding:0!important;align-self:start;min-width:0}
#speedLabel{text-align:center!important;font-size:11px!important;white-space:nowrap;margin:0 0 7px!important}
#speedPresets{display:grid!important;grid-template-columns:1fr!important;gap:var(--speedGap)!important;margin:0!important}
#speedPresets button{width:100%!important;aspect-ratio:1!important;min-height:0!important;padding:0!important;font-size:1rem!important;border-radius:9px!important}
#speedPresets button:disabled{background:#353b36!important;color:#788078!important;border-color:#485047!important;opacity:.65!important;cursor:not-allowed!important}
.fold-left{grid-column:2;grid-row:1;height:var(--controlHeight);min-height:0!important}.fold-right{grid-column:3;grid-row:1;height:var(--controlHeight);min-height:0!important}
.fold-column{gap:5px!important}.fold-left .servoPanel{flex:1;min-height:0!important;display:flex!important;flex-direction:column;border:0!important;background:transparent!important;box-shadow:none!important;padding:0!important;width:100%!important}
.fold-left .servoButtons button,.fold-left #servoToggle{min-height:60px!important;height:60px!important;padding:3px!important}
.fold-left .fold-led-buttons button{min-height:54px!important;padding-block:8px!important}
.fold-left .servoArc{flex:1;min-height:0;width:100%!important;max-width:none!important;margin:4px 0 0!important;display:flex;align-items:flex-end;justify-content:center}
.fold-left .servoArc svg{width:100%!important;height:100%!important;max-height:none!important;max-width:100%!important;min-height:0!important}
.fold-right .programs{flex:1;min-height:0!important;grid-template-columns:repeat(2,minmax(0,1fr))!important;grid-template-rows:repeat(2,minmax(0,1fr));align-content:stretch;gap:6px!important}
.fold-right .programs button{height:100%!important;min-height:0!important;aspect-ratio:auto!important;font-size:.83rem!important;text-align:center!important;padding:4px!important}
.fold-right .programs small{font-size:.64rem!important}
.fold-right .fold-shared-actions{grid-template-columns:repeat(2,minmax(0,1fr))!important;gap:4px!important}
.fold-shared-actions .sharedModeToggle{min-height:33px!important;padding:4px!important}
.fold-right .fold-motion-actions #stop{min-height:62px!important;max-width:100%}
.fold-right .fold-shared-actions #pairProgram{min-height:64px!important;padding-block:8px!important;font-size:.76rem!important}
.splitLayout .fold-right .programs{flex:0 1 auto;grid-template-rows:repeat(2,56px)}
#hardStop,#manualJogHint{display:none!important}
.foldLogs{display:flex;align-items:center;gap:12px;flex-wrap:wrap;margin:8px 0 0!important;padding:5px 2px!important;color:var(--muted);font-size:.76rem}
.foldLogs .logLink{color:var(--paper);text-decoration:none}.foldLogs .status{margin-left:auto;font-size:.7rem}.foldLogs button{min-width:34px;min-height:32px;background:var(--ink);color:var(--paper);border:1px solid var(--line);border-radius:8px}
#calibration>summary,#telemetryDetails>summary{min-height:62px;padding:19px 0!important;font-size:1.04rem;font-weight:800;color:var(--paper)}
.fold-alerts #interlock:not(:empty){border:1px solid #a87b39;border-radius:8px;padding:7px 9px;color:#ffd78a;background:#443b25;margin:5px 0}
#notice:not(:empty){border:1px solid var(--accent);color:var(--paper);background:var(--ink);border-radius:8px;padding:8px}
@media(max-width:620px){
 :root{--controlHeight:290px;--speedSide:40px;--speedGap:17.5px}
 .foldTop{gap:5px}.foldTopActions{gap:3px}.foldTopActions>button,#link.chain.syncButton{font-size:9px!important;overflow-wrap:anywhere}
 .foldTopActions #link svg{display:none}.foldTop .carriage .state{top:22px!important;font-size:8px!important}.foldTop .carriage .cart{height:40px!important;margin-top:38px!important}
 .foldTop .speedBadge svg{display:none}.foldTop .signal{display:none}.foldTop .batteryIcon{min-width:28px;height:13px!important}.foldTop .speedBadge{font-size:8px!important}
 .fold-automation{gap:6px!important}#speedLabel{font-size:9px!important}#speedPresets button{font-size:.8rem!important}
 .fold-right .programs button{font-size:.66rem!important}.fold-right .programs small{font-size:.54rem!important}.splitLayout .fold-right .programs{grid-template-rows:repeat(2,43px)}
 .fold-left .fold-led-buttons button{min-height:44px!important}.fold-left .servoButtons button,.fold-left #servoToggle{min-height:48px!important;height:48px!important}
 .fold-right .fold-motion-actions #stop{min-height:52px!important}.fold-right .fold-shared-actions #pairProgram{min-height:52px!important}.fold-right #pairProgram small{display:none}
 #manualCalibration summary{min-height:48px;padding:12px!important;font-size:.9rem}#manualCalibration .manual button{min-height:54px!important;font-size:.78rem!important}
 #calibration>summary,#telemetryDetails>summary{min-height:54px;padding:15px 0!important}.foldLogs{gap:7px}.railWrap{margin-inline:17px!important}
}
/* Initial geometry and calibration. */
#initialTrack[hidden],#unknownRailMarkers[hidden],.unknownMarker[hidden]{display:none!important}
#initialTrack{padding:10px;border:1px solid var(--accent);border-radius:10px;margin:6px 0}
#initialTrack label{font-weight:750;color:var(--accent)}
.initialTrackRow{display:grid;grid-template-columns:1fr 1.5fr;gap:8px;margin-top:8px}
.initialTrackRow input,.initialTrackRow button{min-height:48px}
#initialTrackSolo{font-size:.8rem;color:var(--muted);margin:8px 0 0}
#unknownRailMarkers{display:flex;align-items:center;justify-content:center;gap:8px;color:var(--muted);font-size:.75rem}
.unknownMarker{display:inline-flex;align-items:center;gap:4px}.unknownMarker svg{height:30px;width:20px;opacity:.7}.unknownMarker .markerPointer{display:none}
#quickCalibration button{min-height:60px}
.railWrap.sharedRail .nodeMarker:not([hidden]){display:grid!important;min-width:26px}
/* Preserve marker proportions at every track length. */
.railWrap .nodeMarker:not([hidden]){display:grid!important;grid-template-rows:13px 48px!important;justify-items:center;align-items:start;gap:0;top:0!important;width:64px!important;min-width:64px!important;height:61px!important;padding:0!important;background:transparent!important;border:0!important;outline:none!important;overflow:visible}
.railWrap .nodeMarker strong{color:var(--paper);font-size:10px!important;line-height:13px;white-space:nowrap}
.railWrap .nodeMarker svg{display:block;width:64px!important;height:48px!important;overflow:visible;fill:none;stroke:none;filter:none}
.foldTop #link[hidden]{display:none!important}
.foldTopActions:has(#link[hidden]){grid-template-columns:repeat(2,minmax(0,1fr))}
.foldTop .carriages:has([data-carriage="2"][hidden]){grid-template-columns:1fr!important}
#markRecovery:not([hidden]),#markConfirmPanel:not([hidden]){position:fixed;left:50%;top:50%;transform:translate(-50%,-50%);z-index:10000;width:min(92vw,480px);box-sizing:border-box;box-shadow:0 0 0 100vmax #0008;}
</style></head><body><div hidden="" id="replaceBattery" role="alert"><strong>Замініть батарею</strong></div><div id="noConnection" role="status"><i aria-hidden="true" class="connectionPulse"></i><strong>Немає зв’язку · дані застарілі</strong><div id="connectionReason">Підключення…</div><button disabled="" id="staleStop" style="min-height:44px;background:#a23f36;color:white;border:0;border-radius:8px;padding:8px 18px;font-weight:800" type="button">СТОП</button><a href="/network" rel="noopener" target="_blank">Діагностика мережі</a></div><main>
<div class="foldTop"><div class="foldTopActions"><button id="recordPath" type="button" title="Запис підтверджених точок позиціонування">● Запис</button><button id="playPath" type="button" title="Відтворення записаних точок по черзі">▶ Відтворити</button><div class="syncGroup"><button aria-pressed="false" class="chain syncButton" id="link" title="Окремі команди для кожної каретки"><svg aria-hidden="true" viewbox="0 0 24 24"><g class="linkedIcon"><path d="M10 13a5 5 0 0 0 7.54.54l3-3a5 5 0 0 0-7.07-7.07l-1.72 1.71"></path><path d="M14 11a5 5 0 0 0-7.54-.54l-3 3a5 5 0 0 0 7.07 7.07l1.71-1.71"></path></g><g class="brokenIcon"><path d="m18.84 12.25 1.72-1.71h-.02a5.004 5.004 0 0 0-.12-7.07 5.006 5.006 0 0 0-6.95 0l-1.72 1.71"></path><path d="m5.17 11.75-1.71 1.71a5.004 5.004 0 0 0 .12 7.07 5.006 5.006 0 0 0 6.95 0l1.71-1.71"></path><path d="M8 2v3M2 8h3m11 11v3m3-6h3"></path></g></svg><span id="syncLabel">ОКРЕМО</span></button></div></div><section class="carriages"><button class="carriage active" data-carriage="1"><span class="speedIndicators"><span class="speedBadge" title="Поточна швидкість, км/год"><svg fill="none" stroke="currentColor" stroke-linecap="round" stroke-width="2" viewbox="0 0 24 24"><path d="M3 19a10 10 0 1 1 18 0M12 12l5-5"></path><circle cx="12" cy="12" r="1"></circle></svg><strong id="cardSpeed1">—</strong></span><span class="speedBadge maxBadge" title="Максимальна середня швидкість за запуск, км/год"><b>MAX</b><strong id="cardMax1">—</strong></span></span><span class="state online level-4" id="state1"><span class="batteryIcon unknown" id="batteryIcon1" title="Заряд невідомий"><i id="batteryFill1"></i><span id="batteryPct1">—</span></span><i class="signal"><b></b><b></b><b></b><b></b></i><span class="stateLabel">онлайн</span></span><svg aria-label="каретка з тросом знизу" class="cart" viewbox="0 0 210 100"><path class="cable" d="M4 78H206"></path><path class="carriage-stem" d="M79 46H131L124 77Q123 86 113 86H97Q87 86 86 77Z"></path><path class="carriage-bar" d="M30 23H180Q190 23 190 33V47Q190 55 180 55H30Q20 55 20 47V33Q20 23 30 23Z"></path><path class="carriage-panel" d="M54 31H156L151 47H59Z"></path><circle class="wheel-shell" cx="30" cy="39" r="14"></circle><circle class="wheel-face" cx="30" cy="39" r="7"></circle><circle class="wheel-hub" cx="30" cy="39" r="2"></circle><circle class="wheel-shell" cx="180" cy="39" r="14"></circle><circle class="wheel-face" cx="180" cy="39" r="7"></circle><circle class="wheel-hub" cx="180" cy="39" r="2"></circle><circle class="led-halo" cx="105" cy="39" r="12"></circle><circle class="led-core" cx="105" cy="39" r="5"></circle></svg></button><button class="carriage" data-carriage="2"><span class="speedIndicators"><span class="speedBadge" title="Поточна швидкість, км/год"><svg fill="none" stroke="currentColor" stroke-linecap="round" stroke-width="2" viewbox="0 0 24 24"><path d="M3 19a10 10 0 1 1 18 0M12 12l5-5"></path><circle cx="12" cy="12" r="1"></circle></svg><strong id="cardSpeed2">—</strong></span><span class="speedBadge maxBadge" title="Максимальна середня швидкість за запуск, км/год"><b>MAX</b><strong id="cardMax2">—</strong></span></span><span class="state off level-0" id="state2"><span class="batteryIcon unknown" id="batteryIcon2" title="Заряд невідомий"><i id="batteryFill2"></i><span id="batteryPct2">—</span></span><i class="signal"><b></b><b></b><b></b><b></b></i><span class="stateLabel">офлайн</span></span><svg aria-label="каретка з тросом знизу" class="cart" viewbox="0 0 210 100"><path class="cable" d="M4 78H206"></path><path class="carriage-stem" d="M79 46H131L124 77Q123 86 113 86H97Q87 86 86 77Z"></path><path class="carriage-bar" d="M30 23H180Q190 23 190 33V47Q190 55 180 55H30Q20 55 20 47V33Q20 23 30 23Z"></path><path class="carriage-panel" d="M54 31H156L151 47H59Z"></path><circle class="wheel-shell" cx="30" cy="39" r="14"></circle><circle class="wheel-face" cx="30" cy="39" r="7"></circle><circle class="wheel-hub" cx="30" cy="39" r="2"></circle><circle class="wheel-shell" cx="180" cy="39" r="14"></circle><circle class="wheel-face" cx="180" cy="39" r="7"></circle><circle class="wheel-hub" cx="180" cy="39" r="2"></circle><circle class="led-halo" cx="105" cy="39" r="12"></circle><circle class="led-core" cx="105" cy="39" r="5"></circle></svg></button></section></div><details id="manualCalibration"><summary>Ручне калібрування</summary><div class="manual"><button id="left">Вліво</button><button class="zero" id="zero">Позначити поточне місце</button><button id="right">Вправо</button></div></details><section aria-label="Помилки та стан кареток" class="telemetry fold-alerts"><div hidden="" id="parkingStatus" role="status"></div><p hidden="" id="lowBattery" role="status">Низький заряд. Замініть батарею. Максимальна швидкість — 5 км/год.</p><div id="interlock" role="status"></div><div id="notice" role="status"></div><div class="driveFault" hidden="" id="driveFault" role="alert"></div><div id="endpointWarning" role="status" hidden></div><div id="recoveryActions" hidden><button id="recoveryReset" type="button" hidden>Скинути помилку</button><button id="recoveryCenter" type="button" hidden>Позначити поточне місце</button></div><button hidden="" id="feedbackReset" type="button">Відновити приводи без обнулення центра</button><button hidden="" id="batteryReset" type="button">Скинути блокування після заряджання</button><p class="runMeta" hidden="" id="sharedBlockHint" role="status"><span id="sharedBlockText"></span> · <a href="/logs/shared" rel="noopener" target="_blank">Спільні логи K1 / K2</a></p><button hidden="" id="sharedRecover" type="button">Скинути парний захист</button></section>
<div class="readout positionReadout"><span>Енкодер <strong id="centreRawTicks">—</strong> тіків</span>
 <span>Дистанція <strong id="pos">—</strong></span></div>
<p class="driveFault" id="trackOverrun" role="alert" hidden></p>
<p class="runMeta" id="faultResetResult" role="status" hidden></p>
<section class="calibrationPanel" id="markRecovery" hidden aria-labelledby="markLabel"><p id="markLabel"><strong>Позначити поточне місце як:</strong></p>
 <div class="manual"><button type="button" data-recovery-mark="-1">Лівий край</button><button type="button" data-recovery-mark="0">Центр</button><button type="button" data-recovery-mark="1">Правий край</button></div>
 <p class="runMeta" id="markRecoveryHint"></p><button type="button" id="markCancel">Скасувати</button></section>
<section class="calibrationPanel" id="markConfirmPanel" hidden><p id="markConfirmText" role="status"></p><div class="manual"><button type="button" id="markConfirmYes">Підтвердити мітку</button><button type="button" id="markConfirmNo">Скасувати</button></div></section>
<p class="runMeta">Вибрана точка <output id="targetMetres">—</output></p><p class="runMeta" id="activeSegment" hidden></p>
<section id="initialTrack" hidden><form id="initialTrackForm"><label for="initialTrackLength">Спочатку вкажіть довжину троса, м</label><div class="initialTrackRow"><input id="initialTrackLength" type="number" inputmode="decimal" min="1" max="100" step="0.1" required/><button id="initialTrackApply" type="submit">Підтвердити</button></div><p id="initialTrackSolo" hidden>Якщо K2 не підключена, підтверджуйте лише коли на тросі фізично знаходиться одна каретка K1.</p></form></section><div id="quickCalibration" hidden><p id="quickCalibrationTitle">Центр не позначено</p><div class="manual"><button id="quickLeft" type="button">Вліво</button><button id="quickZero" type="button">Позначити поточне місце</button><button id="quickRight" type="button">Вправо</button></div></div><div id="unknownRailMarkers" hidden><span>Позиція ще невідома:</span><span id="unknownMarker1" class="unknownMarker" hidden><svg aria-hidden="true" viewBox="0 0 60 90" preserveAspectRatio="none"><rect class="markerBody" x="1" y="3" width="58" height="39" rx="6"/><rect class="markerPanel" x="17" y="10" width="26" height="22" rx="3"/><circle class="markerWheel" cx="12" cy="22" r="9"/><circle class="markerWheel" cx="48" cy="22" r="9"/><circle class="markerHub" cx="12" cy="22" r="3"/><circle class="markerHub" cx="48" cy="22" r="3"/><path class="markerStem" d="M24 42H36L33 59H27Z"/><path class="markerPointer" d="M30 59V78"/></svg> K1 ?</span><span id="unknownMarker2" class="unknownMarker" hidden><svg aria-hidden="true" viewBox="0 0 60 90" preserveAspectRatio="none"><rect class="markerBody" x="1" y="3" width="58" height="39" rx="6"/><rect class="markerPanel" x="17" y="10" width="26" height="22" rx="3"/><circle class="markerWheel" cx="12" cy="22" r="9"/><circle class="markerWheel" cx="48" cy="22" r="9"/><circle class="markerHub" cx="12" cy="22" r="3"/><circle class="markerHub" cx="48" cy="22" r="3"/><path class="markerStem" d="M24 42H36L33 59H27Z"/><path class="markerPointer" d="M30 59V78"/></svg> K2 ?</span></div><div class="railWrap"><div class="rail" id="rail"></div><span class="nodeMarker" hidden="" id="node1"><strong>K1</strong><svg aria-hidden="true" viewBox="0 0 60 78" preserveAspectRatio="xMidYMin meet"><rect class="markerBody" x="1" y="3" width="58" height="39" rx="6"/><rect class="markerPanel" x="17" y="10" width="26" height="22" rx="3"/><circle class="markerWheel" cx="12" cy="22" r="9"/><circle class="markerWheel" cx="48" cy="22" r="9"/><circle class="markerHub" cx="12" cy="22" r="3"/><circle class="markerHub" cx="48" cy="22" r="3"/><path class="markerStem" d="M24 42H36L33 59H27Z"/><path class="markerPointer" d="M30 59V78"/></svg></span><span class="nodeMarker" hidden="" id="node2"><strong>K2</strong><svg aria-hidden="true" viewBox="0 0 60 78" preserveAspectRatio="xMidYMin meet"><rect class="markerBody" x="1" y="3" width="58" height="39" rx="6"/><rect class="markerPanel" x="17" y="10" width="26" height="22" rx="3"/><circle class="markerWheel" cx="12" cy="22" r="9"/><circle class="markerWheel" cx="48" cy="22" r="9"/><circle class="markerHub" cx="12" cy="22" r="3"/><circle class="markerHub" cx="48" cy="22" r="3"/><path class="markerStem" d="M24 42H36L33 59H27Z"/><path class="markerPointer" d="M30 59V78"/></svg></span><div class="centre"></div><i aria-label="вибрана точка" class="targetDot" id="targetDot" style="left:50%"></i><input aria-label="Координата центра каретки" class="target" id="target" step="any" type="range" value="0"/><div class="ticks"></div></div><div class="automation fold-automation"><div id="speedControls">
<p class="sectionTitle" id="speedLabel">км/год</p>
<div aria-labelledby="speedLabel" class="speed" id="speedPresets" role="group"><button data-speed="5" type="button">5</button><button data-speed="7.5" type="button">7,5</button><button data-speed="10" type="button">10</button><button data-speed="15" type="button">15</button><button data-speed="20" type="button">20</button></div>
</div><section class="fold-column fold-left"><section aria-label="Керування LED" class="fold-led-panel"><h2 class="sectionTitle">Керування LED</h2><div aria-label="Виходи LED" class="fold-led-buttons" role="group"><button aria-pressed="false" data-led-mode="green" type="button">Зелений</button><button aria-pressed="false" data-led-mode="red" type="button">Червоний</button><button aria-pressed="false" data-led-mode="strobe" type="button">Строб</button></div><p class="runMeta" id="lightStatus" role="status" hidden></p></section><h2 class="sectionTitle fold-servo-title">Керування сервоприводом</h2><section class="servoPanel"><div class="servoButtons"><button aria-pressed="false" id="servoToggle" type="button">K1 · ЗАКРИТО</button><button aria-pressed="false" id="servoToggle2" type="button">K2 · ЗАКРИТО</button></div><div class="servoArc"><svg id="servoArc" viewBox="0 0 240 150" role="group" aria-label="Налаштування кутів сервопривода">
<path class="servoArcTrack" d="M 20 124 A 100 100 0 0 1 220 124"/>
<path class="servoArcRange" id="servoArcRange" d="M 20 124 A 100 100 0 0 1 120 24"/>
<circle id="servoCloseMarker" cx="20" cy="124" r="9" tabindex="0" role="slider" aria-label="Кут закриття" aria-valuemin="0" aria-valuemax="179" aria-valuenow="0"/>
<circle id="servoOpenMarker" cx="120" cy="24" r="9" tabindex="0" role="slider" aria-label="Кут відкриття" aria-valuemin="1" aria-valuemax="180" aria-valuenow="90"/>
<text x="12" y="143">0°</text><text x="28" y="45">45°</text><text x="120" y="11" text-anchor="middle">90°</text><text x="212" y="45" text-anchor="end">135°</text><text x="228" y="143" text-anchor="end">180°</text>
<text class="servoValue" x="120" y="94" text-anchor="middle">Нуль: <tspan id="servoClosedValue">0°</tspan></text>
<text class="servoValue secondary" x="120" y="111" text-anchor="middle">Відкриття: <tspan id="servoOpen">90°</tspan></text></svg></div><div aria-hidden="true" class="servoVisual"><div class="servoDial"><i class="servoArm" id="servoArm"></i></div></div><div id="servoState" hidden></div></section></section><section class="fold-column fold-right"><div aria-label="Керування рухом" class="fold-motion-actions" role="group"><button class="stop" id="stop">СТАРТ</button><button id="hardStop" type="button" hidden aria-hidden="true" tabindex="-1"></button></div><div class="fold-shared-actions"><label class="sharedModeToggle" id="splitToggleLabel" hidden><input id="splitCable" type="checkbox"/>Розподіл троса</label><label class="sharedModeToggle" id="mirrorLabel" hidden><input id="mirrorCable" type="checkbox"/>Віддзеркалення</label><button aria-pressed="false" hidden="" id="pairProgram" type="button">Парна робота<small>Підготовка → синхронний прохід → розведення</small></button></div><h2 class="sectionTitle">Режими роботи</h2><div class="programs"><button class="active" data-program="1">Маятник<small>від краю до краю</small></button><button data-program="2">Драбинка<small>від центра, розмах 2–4–6 м і назад</small></button><button data-program="3">Маневр<small>переходи 6–14 м у межах троса</small></button><button data-program="4">Рандом<small>довгі переходи від 4 м</small></button></div></section></div>
<div id="bldcLimits" class="runMeta" role="status">BLDC · очікування кінцевиків</div><div class="foldLogs"><a class="logLink" href="/logs" rel="noopener" target="_blank">Журнал</a><a class="logLink" href="/logs2" rel="noopener" target="_blank">Останній запуск</a><div class="status"><i class="dot" id="dot"></i><span id="status">підключення…</span><strong id="mainUptime" title="Час роботи головної ESP32">— с</strong></div><button id="fullscreen" title="На весь екран" type="button">⛶</button></div><section aria-label="Стан каретки" class="telemetry"><details id="telemetryDetails"><summary>Телеметрія</summary><div class="telemetryPanel"><div hidden="" id="sharedTelemetry"><article id="sharedTelemetry1"></article><article id="sharedTelemetry2"></article></div><section class="telemetryBlock" id="battery"><h3>Живлення каретки</h3><div class="powerGrid"><div class="metric"><small>Напруга, В</small><strong id="liveV">—</strong></div><div class="metric"><small>Середній струм, А</small><strong id="liveA">—</strong></div><div class="metric"><small>Потужність, Вт</small><strong id="liveW">—</strong></div><div class="metric"><small>Заряд, ≈ %</small><strong id="liveCharge">—</strong></div><div class="metric"><small>Мінімум напруги, В</small><strong id="liveMinV">—</strong></div><div class="metric"><small>Пік струму за інтервал, А</small><strong id="livePeakA">—</strong></div></div>
<p class="runMeta" id="powerChartStatus" role="status">Очікування даних живлення</p>
<div class="powerCharts">
<figure><figcaption>Напруга, В <small><i class="powerSecondary"></i> мінімум за інтервал</small></figcaption><canvas id="voltageChart" height="114" role="img" aria-label="Напруга і її мінімум за останню хвилину"></canvas></figure>
<figure><figcaption>Струм, А <small><i></i> середній <i class="powerSecondary"></i> пік</small></figcaption><canvas id="currentChart" height="114" role="img" aria-label="Середній і піковий струм за останню хвилину"></canvas></figure>
<figure><figcaption>Оцінка заряду за напругою, %</figcaption><canvas id="chargeChart" height="114" role="img" aria-label="Оцінка заряду за останню хвилину"></canvas></figure>
</div><a class="networkLink" href="/logs#power" rel="noopener" target="_blank">Історія живлення</a></section><section class="telemetryBlock" id="liveMotors"><h3>Приводи · зараз</h3><div class="targetRow"><span>Задана межа швидкості</span><strong id="liveRequested">—</strong></div><div class="targetRow"><span>Швидкість за профілем</span><strong id="liveTarget">—</strong></div><div class="targetRow"><span>Швидкість центрального енкодера</span><strong id="liveActual">—</strong></div><div class="targetRow"><span>Команда обом ESC</span><strong id="liveDshot">—</strong></div></section><div hidden="" id="ganTelemetry"></div><section class="telemetryBlock" hidden="" id="runSummary"><h3 id="runTitle">Останній запуск</h3><div class="powerGrid"><div class="metric"><small>Пік швидкості каретки, км/год</small><strong id="runMean">—</strong></div><div class="metric"><small>Ціль у момент піку</small><strong id="runGoal">—</strong></div><div class="metric"><small>Пік струму, А</small><strong id="runCurrent">—</strong></div><div class="metric"><small>Тривалість, с</small><strong id="runTime">—</strong></div></div><p class="runMeta" id="runMeta"></p></section><a class="networkLink" href="/logs#networkLog" rel="noopener" target="_blank">Журнал зв’язку (Wi-Fi / WebSocket)</a></div></details></section>
<details id="calibration"><summary>Налаштування</summary><p class="runMeta" hidden="" id="manualJogHint" role="status"></p><section hidden="" id="sharedSetup"><p id="sharedInstructions"></p><button id="survey" type="button">Відкалібрувати обидві до центра</button> <button id="clearReference" type="button">Скинути мітку вибраної</button><p id="surveyState" role="status"></p></section><section class="calibrationPanel" id="rampPanel"><p><strong>Профіль швидкості</strong> · вибрана каретка</p><p class="muted">Максимальна швидкість задається вище. Гальмівний запас має пріоритет.</p><form id="rampSettings"><fieldset class="profileGroup profileSimple"><legend>Рух · основні параметри</legend><div class="profileFields"><label class="profileField"><span>Стартова швидкість, км/год</span><input id="startKmh" inputmode="decimal" max="5" min="0.5" required="" step="0.1" type="number"/><small>Швидкість після короткого плавного старту.</small></label><label class="profileField"><span>Плавний старт, с</span><input id="startTime" inputmode="decimal" max="3" min="0.1" required="" step="0.1" type="number"/><small>Час початкового набору швидкості.</small></label><label class="profileField"><span>Інтенсивність розгону, км/год/с</span><input id="accelRate" inputmode="decimal" max="10" min="0.5" required="" step="0.1" type="number"/><small>Після старту розгін триває до доступної швидкості.</small></label><label class="profileField"><span>A–B · орієнтир розгону, %</span><input id="accelShare" min="10" max="70" step="1" type="number" required/><small>Частка дистанції для плавного розгону.</small></label><label class="profileField"><span>C–D · штатне сповільнення, %</span><input id="brakeShare" min="5" max="70" step="1" type="number" required/><small>Частка шляху від старту до цілі. Захист може обмежити швидкість раніше.</small></label></div></fieldset><p id="adaptiveEstimate" class="profileNote muted" aria-live="polite"></p><details class="profileAdvanced"><summary>Розширене калібрування</summary><div class="profileAdvancedGrid"><fieldset class="profileGroup"><legend>Фізичні обмеження</legend><div class="profileFields"><label class="profileField profileCoefficient"><span>Виміряне сповільнення, м/с²</span><input id="brakeEstimate" type="number" min="0.5" max="2" step="0.1" required/><small>Змінювати лише після вимірювання гальмівного шляху під навантаженням.</small></label><label class="profileField profileCoefficient"><span>Час реакції, мс</span><input id="reactionMs" type="number" min="160" max="460" step="20" required/><small>Затримка приводу в моделі гальмування.</small></label><label class="profileField profileCoefficient"><span>Коефіцієнт запасу швидкості</span><input id="boundaryFactor" type="number" min="0.5" max="0.95" step="0.05" required/><small>Частка розрахованої безпечної швидкості.</small></label><label class="profileField"><span>Темп гальмування, км/год/с</span><input id="decelRate" inputmode="decimal" max="10" min="0.5" required="" step="0.1" type="number"/><small>Верхня межа розрахункового темпу; фізична модель може обмежити сильніше.</small></label><label class="profileField"><span>Відсічення тяги до D, м</span><input id="stopM" inputmode="decimal" max="0.100" min="0.011" required="" step="0.001" type="number"/><small>Резерв до точки зупинки.</small></label></div></fieldset><fieldset class="profileGroup"><legend>Синхронні та парні режими</legend><div class="profileFields"><label class="profileField"><span>Стартова ділянка спецрежимів, м</span><input id="holdM" inputmode="decimal" max="10" min="0" required="" step="0.1" type="number"/><small>Не обмежує час розгону адаптивного руху.</small></label><label class="profileField"><span>Базовий розгін спецрежимів, м</span><input id="accelM" inputmode="decimal" max="10" min="0.1" required="" step="0.1" type="number"/><small>Не обмежує швидкість адаптивного руху.</small></label><label class="profileField"><span>Кінцева швидкість спецрежимів, км/год</span><input data-legacy-brake="true" id="finishKmh" inputmode="decimal" max="5" min="0.5" required="" step="0.1" type="number"/><small>Для старих синхронних і парних профілів.</small></label><label class="profileField"><span>Фінальна ділянка спецрежимів, м</span><input data-legacy-brake="true" id="finalM" inputmode="decimal" max="1" min="0.05" required="" step="0.01" type="number"/><small>Для старих синхронних і парних профілів.</small></label><label class="profileField"><span>Базове гальмування спецрежимів, м</span><input data-legacy-brake="true" id="decelM" inputmode="decimal" max="10" min="0.5" required="" step="0.1" type="number"/><small>Для старих синхронних і парних профілів.</small></label><label hidden class="profileField profileCoefficient"><span>Коефіцієнт наближення</span><input id="approachGain" type="number" min="0.5" max="2" step="0.1" required/><small>Обмеження швидкості за залишком дистанції.</small></label></div></fieldset></div><p class="muted">Фізичні обмеження залишаються активними. Синхронні та парні режими використовують власні захищені профілі.</p></details><label class="sharedModeToggle" id="brakeVerifiedLabel" hidden><input id="brakeVerified" type="checkbox"/>Гальмівний шлях перевірено під навантаженням</label><button id="applyRamp" type="submit">Застосувати</button></form><p id="rampStatus" role="status"></p></section>
<section class="calibrationPanel" id="servoTimingPanel"><label class="sharedModeToggle" style="font-size:.8rem;margin:0 0 7px;min-height:28px"><input id="servoAutoStrobe" type="checkbox"/>Строб при відкритті</label><label class="sharedModeToggle" style="font-size:.8rem;margin:0 0 7px;min-height:28px"><input id="servoAutoCycle" type="checkbox"/>Автоматична робота серво</label><p>Час серво в автоматичних режимах · K1 / K2</p><form id="servoTimingSettings">
<label>Відкрито, с<input id="servoOpenSeconds" inputmode="decimal" max="10" min="0.1" required="" step="0.1" type="number"/></label>
<label>Закрито, с<input id="servoClosedSeconds" inputmode="decimal" max="10" min="0.1" required="" step="0.1" type="number"/></label>
<button id="applyServoTiming" type="submit">Застосувати</button></form><p id="servoTimingStatus" role="status"></p></section>
<section class="calibrationPanel" id="trackSettingsPanel"><p>Загальна довжина троса · K1 / K2</p><form id="trackSettings">
<label>Фізична довжина троса, м<input id="trackLength" inputmode="decimal" max="100" min="1" required="" step="0.1" type="number" value="19.0"/></label>
<label class="sharedModeToggle" id="trackSoloLabel" hidden><input id="trackSoloVerified" type="checkbox"/>На тросі фізично є лише K1</label><button id="applyTrackLength" type="submit">Застосувати</button></form><p id="trackStatus" role="status">Стандартна довжина: 19,0 м. Після зміни повторно позначте центр.</p><form id="workingSpanSettings" hidden><label>Робочий хід центра, м<input id="workingSpan" min="0.1" max="100" step="0.001" type="number" required/></label><button id="applyWorkingSpan" type="submit">Застосувати робочі межі</button><p class="muted" id="workingSpanStatus"></p></form></section>
<section class="calibrationPanel" hidden="" id="currentLimitPanel"><p>Захист за струмом Matek · вибрана каретка</p><form id="currentLimitSettings">
<label>Поріг, А<input id="currentLimit" inputmode="decimal" max="8.192" min="0.5" required="" step="0.001" type="number" value="8.192"/></label>
<label id="currentConfirmLabel">Час перевищення, мс<input id="currentConfirmMs" inputmode="numeric" min="500" max="10000" step="1" type="number" value="500" required/></label><button id="applyCurrentLimit" type="submit">Застосувати</button></form><p id="currentLimitStatus" role="status">Стандартно: 8,192 А / 500 мс.</p><p class="muted">Введіть 500–10000 мс вручну. Зупинка лише після безперервного перевищення заданого порога протягом заданого часу. Matek R0002: 8,192 А — програмний поріг, не межа датчика. Налаштування діють до перезавантаження.</p></section>
<section class="calibrationPanel" id="encoderDirectionPanel" hidden><label class="sharedModeToggle"><input id="encoderReverse" type="checkbox"/>Інвертувати напрямок енкодера</label><button type="button" id="applyEncoderDirection" disabled>Застосувати напрямок</button><p>Змінюйте лише після зупинки. Після зміни повторно позначте поточне місце. Налаштування зберігається після перезапуску.</p></section>
<section class="calibrationPanel" id="dshotPanel" hidden><p><strong>BLDC · Обмеження тяги DShot</strong></p><form id="dshotSettings" style="display:grid;grid-template-columns:minmax(0,1fr);gap:10px"><label style="flex:1;display:grid;gap:4px">Максимальна тяга, %<input id="dshotPercent" type="number" inputmode="numeric" min="0" max="100" step="1" required value="80" style="width:100%;box-sizing:border-box;padding:8px;background:var(--ink);color:var(--paper);border:1px solid var(--line);border-radius:8px"/></label><label style="display:grid;gap:4px">Межа 100%, DShot<input id="rawCeiling" type="number" inputmode="numeric" min="1000" max="2047" step="1" value="1000" required style="width:100%;box-sizing:border-box;padding:8px;background:var(--ink);color:var(--paper);border:1px solid var(--line);border-radius:8px"/></label><button id="applyDshot" type="submit" style="width:100%;box-sizing:border-box">Застосувати</button></form><p id="dshotPreview" class="muted"></p><p id="dshotStatus" role="status"></p><p class="muted">0% = STOP · 1% = DShot 80 · 100% = вибрана межа DShot (1000–2047). Одна команда обом ESC. Змінюйте межу після зупинки. Налаштування зберігається.</p></section></details>
</main><script>
(()=>{
const single=__SINGLE__,legacyShared=__SHARED__,mixedGan=__MIXED_GAN__;
let splitCable=false,mirrorCable=false;
let shared=legacyShared,sharedAvailable=false,sharedMismatch=false,sharedModeMismatch=false,serverSharedReady=false,sharedPairAvailable=false,pairSelected=false,sharedMaxKmh=15,pairRunning=false,pairCorridor=false,pairTestMaxKmh=1.8,pairAligning=false;
let sharedJogLeft=[false,false],sharedJogRight=[false,false],calJogKmh=1.08,calJogSettling=false;
let sharedTargetBlock="—",sharedPairBlock="—",sharedUnderlyingBlock="—",sharedMotionPending=false,sharedJogNode=0;
const blockNames={PHYSICAL_END:"межа фізичного троса",OK:"дозволено",LATCHED:"потрібне скидання захисту",PAIR_CORRIDOR:"закрийте парний коридор (скидання захисту)",K1_POWER:"K1: захист живлення",K2_POWER:"K2: захист живлення",K1_MOTOR_FAULT:"K1: помилка моторів",K2_MOTOR_FAULT:"K2: помилка моторів",K1_NOT_READY:"K1 не готова",K2_NOT_READY:"K2 не готова",K1_NO_CENTRE:"K1: немає центра",K2_NO_CENTRE:"K2: немає центра",K1_OUTSIDE_ZONE:"K1 поза зоною",K2_OUTSIDE_ZONE:"K2 поза зоною",JOG_SETTLING:"очікуємо зупинки",MANUAL_JOG:"ручний рух",WAIT_QUIET:"очікуємо нерухомості обох",COMMAND_ACK:"очікуємо підтвердження команди",RADIO_STALE:"застаріла телеметрія",RADIO_SESSION:"немає радіосесії",ZONE_LIMIT:"межа зеленої зони",ZONE_GAP:"недостатній проміжок",GAP_TOO_SMALL:"недостатній проміжок",PAIR_GAP:"недостатня дистанція",SERVO_ACTIVE:"серво активне",OTHER_MOVING:"інша каретка рухається",SELECTED_BUSY:"каретка зайнята",PAIR_ACTIVE:"парний сценарій триває",PAIR_TRACK_GEOMETRY:"недостатня довжина троса",MODE_MISMATCH:"режим не підтверджений",SETUP_ACK:"очікуємо підтвердження режиму",LENGTH_MISMATCH:"різна довжина троса"};
const explainBlock=code=>(blockNames[code]||code)+(code&&code!=="OK"?" ["+code+"]":"");
let sharedBlock="—",sharedLeftBlock=["—","—"],sharedRightBlock=["—","—"],sharedRecoveryAvailable=false,lastSharedFault="";
document.title="Керування каретками";
document.title=single?"Каретка BLDC":"BLDC · керування каретками";
if(single){document.getElementById("link").hidden=true;document.querySelector('[data-carriage="2"]').hidden=true;}
const $=id=>document.getElementById(id),all=q=>[...document.querySelectorAll(q)];
const carriageScroller=document.querySelector(".carriages");
carriageScroller.tabIndex=0;carriageScroller.setAttribute("aria-label","Каретки. Прокручуйте горизонтально");
carriageScroller.addEventListener("wheel",e=>{if(carriageScroller.scrollWidth<=carriageScroller.clientWidth)return;const delta=Math.abs(e.deltaX)>Math.abs(e.deltaY)?e.deltaX:e.deltaY;carriageScroller.scrollLeft+=delta;e.preventDefault()},{passive:false});
let lastStateAt=0,connected=false,hasState=false,lastBoot=0;
let ws,selected=1,linked=false,drag=false,dragCarriage=0,jogTimer,jogPointer=null,jogCarriage=0,state=[];
let pendingMark=null;
let pendingSetting="",trackSyncNeeded=false,trackConfirmed=true,soloReady=false,soloVerifyRequired=false;
const pendingDrafts=new Map();
const rampDraft=[null,null], servoDraft=[null,null], servoTimingDraft=[null,null], trackDraft=[null,null], currentLimitDraft=[null,null], trackLengths=[19,19];
let workingSpanDraft=null;
const rampFields=["startKmh","finishKmh","decelM","holdM","accelM","finalM","startTime","accelRate","decelRate","stopM","accelShare","brakeShare","brakeEstimate","reactionMs","boundaryFactor","approachGain"];
let outer=8.8584195,inner=0.6415805,rail=9.5,limit=8.8584195,compiledLimit=8.8584195,wheelbase=0.283161,surveying=false,parking=false,parkWaitMs=0,geometry="";
$("sharedSetup").hidden=!shared;
if(shared)$("manualCalibration").open=true;
const servoVisual=[{angle:0,last:performance.now()},{angle:0,last:performance.now()}];
let pathRecording=false,pathPlaying=false,pathPoints=[],pathPending=null,pathIndex=0,pathSignature="",pathSentAt=0,pathWait=null,pathHint="";
const sendRaw=x=>{if(!ws||ws.readyState!==1||(!connected&&!["stop","brake","emergency_stop"].includes(x.type)&&!(x.type==="jog"&&x.direction==="stop")))return false;ws.send(JSON.stringify({carriage:selected,...x}));return true};
function resetPath(){pathRecording=pathPlaying=false;pathPoints=[];pathPending=pathWait=null;pathIndex=0;pathHint=""}
function globalStop(){pathPlaying=false;pathRecording=false;pathWait=pathPending=null;stopJog();sendRaw({type:"emergency_stop"});}
const pathContext=()=>JSON.stringify([lastBoot,shared,splitCable,rail,linked,state.map(x=>[x.centered,x.calibrated,x.online])]);
const pathHealthy=()=>connected&&trackConfirmed&&!linked&&!pairRunning&&!pairCorridor&&!sharedMotionPending&&(!shared||sharedTargetBlock==="OK")&&(!sharedAvailable||shared||soloReady)&&state.filter(x=>x.online).length>0&&state.filter(x=>!soloReady||x.online).every(x=>x.online&&x.ready&&x.centered&&x.calibrated&&!x.fault&&!x.recenterRequired&&!x.locked&&!x.overCurrent&&!x.batteryCritical&&!x.servoEnabled&&!x.endpointWarning);
const pathQuiet=()=>state.filter(x=>!soloReady||x.online).every(x=>!x.moving&&!(Number(x.outputPwm)||0)&&(!x.centralEncoder||(Number.isFinite(x.actualKmh)&&Math.abs(x.actualKmh)<.072)));
const send=x=>{
 if(pathPlaying){globalStop();$("notice").textContent="Відтворення зупинено: нова команда";return}
 if(["zero","clear_reference","shared_mode","track_length","link","calibration_prepare","battery_reset","recovery_reset","feedback_reset","shared_recover","survey"].includes(x.type))resetPath();
 const msg={carriage:selected,...x};
 if(pathRecording&&x.type==="target"&&pathHealthy()&&pathQuiet()&&pathPoints.length<128&&Number.isFinite(msg.position)){
   pathPending={carriage:msg.carriage,position:msg.position,at:performance.now(),seen:false};
 }else if(pathRecording&&["start","program","shared_pair","jog","servo"].includes(x.type))pathPending=null;
 return sendRaw(msg);
};
function pathUi(){
 const a=$("recordPath"),b=$("playPath");
 a.textContent=pathRecording?"■ Стоп запис":"● Запис";b.textContent=pathPlaying?"■ Стоп відтв.":"▶ Відтворити";
 a.classList.toggle("active",pathRecording);b.classList.toggle("active",pathPlaying);
 a.disabled=pathPlaying||(!pathRecording&&(!pathHealthy()||!pathQuiet()));
 b.disabled=pathRecording||(!pathPlaying&&(!pathPoints.length||!pathHealthy()||!pathQuiet()||pathSignature!==pathContext()));
}
function showNotice(message){
 const info=/^(Спільний трос: координати збережено|Каретка [12]: мітку встановлено|Каретка [12]: край позначено|Вирівнювання завершено|Одночасне вирівнювання|Вирівнювання K1 \/ K2 біля|Парна робота: (одночасна підготовка|обидві каретки готові|одиночний цикл|синхронний прохід|підготовка стартових позицій)|Парна робота завершена|СТОП: обидві каретки\.)/u;
 $("notice").textContent=info.test(String(message))?"":String(message??"");
}
function servicePath(){
 const now=performance.now();
 if(pathRecording&&pathContext()!==pathSignature)resetPath();
 if(pathRecording&&pathPending){
   const q=pathPending,x=state[q.carriage-1];
   if(!x||!x.online||x.fault||x.endpointWarning||x.targetNotReached||now-q.at>120000)pathPending=null;
   else if(x.moving)q.seen=true;
   else if(pathQuiet()&&q.seen){
     const wanted=q.position;
     if(Math.abs(x.position-wanted)<=.04){pathPoints.push({carriage:q.carriage,position:q.position});}
     pathPending=null;
   }
 }
 if(pathPlaying){
   if(pathContext()!==pathSignature||!connected||state.filter(x=>!soloReady||x.online).some(x=>!x.online||!x.ready||x.fault||x.endpointWarning||x.targetNotReached||x.locked||x.overCurrent||x.recenterRequired)||linked||pairRunning||pairCorridor){globalStop();pathHint="Відтворення зупинено: захист або зміна конфігурації";}
   else if(pathWait){
     const x=state[pathWait.carriage-1];
     if(x?.moving)pathWait.seen=true;
     if(!x||now-pathSentAt>120000){globalStop();pathHint="Відтворення: немає підтвердження точки";}
     else if(pathQuiet()&&!sharedMotionPending&&now-pathSentAt>500){
       const wanted=pathWait.position;
       if(Math.abs(x.position-wanted)<=.04){pathWait=null;pathIndex++}
       else if(now-pathSentAt>3000&&!pathWait.seen){globalStop();pathHint="Відтворення: точку відхилено";}
       else if(pathWait.seen){globalStop();pathHint="Відтворення: точку не досягнуто";}
     }
   }else if(pathIndex>=pathPoints.length){pathPlaying=false;}
   else if(pathHealthy()&&pathQuiet()){
     pathWait={...pathPoints[pathIndex],seen:false};pathSentAt=now;
     if(!sendRaw({type:"target",carriage:pathWait.carriage,position:pathWait.position})){globalStop();}
   }
 }
 if(pathHint)$("notice").textContent=pathHint;
 pathUi();
}

const active=()=>state[selected-1]||{position:0,target:0,speed:5,program:1,mode:"стоп",servoAngle:90,servoClosed:0,servoPosition:0,servoEnabled:false,servoTravel90Ms:350};
function arcPoint(degrees){const radians=Math.PI*(1-degrees/180);return {x:120+100*Math.cos(radians),y:124-100*Math.sin(radians)}}
const servoOpenDraft=[null,null];
function showServoAngles(){
 const {servoClosed:close,servoOpen:open}=readServoAngles();
 $("servoClosedValue").textContent=close+"°";$("servoOpen").textContent=open+"°";
 const a=arcPoint(close),b=arcPoint(open);
 for(const [id,p] of [["servoCloseMarker",a],["servoOpenMarker",b]]){
  $(id).setAttribute("cx",p.x);$(id).setAttribute("cy",p.y);
 }
 const d=`M ${a.x} ${a.y} A 100 100 0 0 1 ${b.x} ${b.y}`;
 $("servoArcRange").setAttribute("d",d);
 $("servoCloseMarker").setAttribute("aria-valuenow",close);$("servoOpenMarker").setAttribute("aria-valuenow",open);
 $("servoArc").dataset.locked=String(pairRunning||pairCorridor||active().moving||!active().online||mixedGan||pendingSetting==="servo_angles");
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
 const close=Math.max(0,Math.min(179,Number(servoDraft[selected-1]??active().servoClosed)||0));
 const open=Math.max(close+1,Math.min(180,Number(servoOpenDraft[selected-1]??active().servoAngle??90)));
 return {servoClosed:close,servoOpen:open};
}
let servoDragging=false,servoDrag=null;
function commitServoAngles(){send({type:"servo_angles",...readServoAngles()})}
const lightNames=["","Червоний LED","Зелений LED","Строб 12 В"];
const pct=v=>Math.max(0,Math.min(100,(v+rail)/(2*rail)*100))+"%";
const targetPct=v=>pct(v);
const absolutePosition=c=>c.online&&c.centered&&c.calibrated&&(!c.recenterRequired||c.trackOverrun)&&Number.isFinite(c.position)?c.position:null;
const positionPct=v=>(v+rail)/(2*rail)*100+"%";
function drawRail(){
 // Alignment alone does not select the paired passage.
 const full=shared&&!legacyShared&&!pairAligning&&pairSelected;
 const key=[shared,full,outer,inner,rail,limit,wheelbase].join("/");
 if(key===geometry)return;
 geometry=key;
 $("rail").classList.toggle("shared",shared);
 $("rail").replaceChildren();
 const edge=outer+wheelbase/2, middle=Math.max(0,inner-wheelbase/2); // Display actual protected zones.
 for(const [lo,hi] of shared?(full?[[-edge,edge]]:[[-edge,-middle],[middle,edge]]):[]){
  const zone=document.createElement("span");
  zone.style.left=pct(lo);zone.style.right=pct(-hi);
  $("rail").append(zone);
 }
 const ticks=document.querySelector(".ticks");
 ticks.replaceChildren();
 const stop=Number(rail.toFixed(2));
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
 if(!value&&(pathPlaying||pathRecording)){resetPath();globalStop();}
 $("noConnection").hidden=value;
 $("staleStop").disabled=!(ws&&ws.readyState===1);
 $("hardStop").disabled=!(ws&&ws.readyState===1);
 updateBatteryOverlay();
 $("dot").classList.toggle("ok",value);
 $("status").textContent=value?"Сайт онлайн":"Офлайн";
 if(!value)$("mainUptime").textContent="— с";
 if(!value){
  stopJog();cancelTarget();cancelMarkConfirmation();drawMarkControls(false);
  $("recoveryReset").disabled=true;
  $("brakeVerified").checked=$("trackSoloVerified").checked=false;
  encoderDirectionDraft=null;
  drawTelemetry(active(),mixedGan&&selected===2);
 }
}
function metricValue(id,v,d=1,suffix=""){ $(id).textContent=Number.isFinite(v)?v.toFixed(d)+suffix:"—"; }
const ledBits={red:1,green:2,strobe:4};
const powerWindowMs=60000,powerGapMs=1000,powerSampleMs=200;
let powerHistory=[],powerBoot,powerTime;
function recordPower(s){
 const t=s.uptimeMs;
 if(!Number.isFinite(t))return;
 if(s.boot!==powerBoot||t<powerTime){powerHistory=[];powerBoot=s.boot;}
 powerTime=t;
 state.forEach((c,i)=>{
  const rows=powerHistory[i]??(powerHistory[i]=[]);
  const last=rows.at(-1);
  if(last&&t-last.t<powerSampleMs)return;
  const online=c.online&&c.hasIna226;
  rows.push({t,
   volts:online?c.volts:undefined,
   minVolts:online&&Number.isFinite(c.volts)&&c.voltageMinMv>0?c.voltageMinMv/1000:undefined,
   amps:online?c.amps:undefined,
   peakA:online?c.peakA:undefined,
   charge:online?c.charge:undefined
  });
  while(rows[0].t<t-powerWindowMs)rows.shift();
 });
}
function powerPlot(id,rows,keys,unit,range){
 const canvas=$(id),ctx=canvas.getContext?.("2d");
 if(!ctx)return;
 const width=canvas.clientWidth,height=canvas.clientHeight,scale=Math.min(window.devicePixelRatio||1,2);
 if(width<90||height<50)return;
 const pixelWidth=Math.round(width*scale),pixelHeight=Math.round(height*scale);
 if(canvas.width!==pixelWidth||canvas.height!==pixelHeight){canvas.width=pixelWidth;canvas.height=pixelHeight;}
 ctx.setTransform(scale,0,0,scale,0,0);
 ctx.clearRect(0,0,width,height);
 const values=rows.flatMap(row=>keys.map(key=>row[key]).filter(Number.isFinite));
 if(!values.length)return;
 const lo=Math.min(...values),hi=Math.max(...values),pad=Math.max(unit==="В"?.1:.2,(hi-lo)*.12);
 const [min,max]=range??[lo-pad,hi+pad];
 const left=45,right=width-10,top=10,bottom=height-20;
 const x=t=>right-(powerTime-t)/powerWindowMs*(right-left);
 const y=value=>bottom-(value-min)/(max-min)*(bottom-top);
 ctx.font="11px system-ui";ctx.fillStyle="#c1cac0";ctx.strokeStyle="#526255";ctx.lineWidth=1;
 ctx.textAlign="right";ctx.textBaseline="middle";
 for(const value of [min,(min+max)/2,max]){
  const line=y(value);
  ctx.fillText(value.toFixed(unit==="%"?0:1),left-5,line);
  ctx.beginPath();ctx.moveTo(left,line);ctx.lineTo(right,line);ctx.stroke();
 }
 ctx.textAlign="left";ctx.fillText("−60 с",left,bottom+11);
 ctx.textAlign="right";ctx.fillText("зараз",right,bottom+11);
 keys.forEach((key,i)=>{
  ctx.strokeStyle=i===0?"#9bd6a4":"#ffbb70";ctx.fillStyle=ctx.strokeStyle;ctx.lineWidth=1.6;
  ctx.beginPath();
  let last;
  rows.forEach(row=>{
   if(!Number.isFinite(row[key])){last=undefined;return;}
   if(last&&row.t-last.t<=powerGapMs)ctx.lineTo(x(row.t),y(row[key]));
   else ctx.moveTo(x(row.t),y(row[key]));
   last=row;
  });
  ctx.stroke();
  if(last)ctx.fillRect(x(last.t)-1,y(last[key])-1,2,2);
 });
}
function drawPowerCharts(){
 if(!$("telemetryDetails").open||$("battery").hidden)return;
 const rows=powerHistory[selected-1]??[];
 const available=rows.some(row=>[row.volts,row.amps,row.peakA,row.charge].some(Number.isFinite));
 $("powerChartStatus").textContent=available?(connected&&active().online?"Останні 60 с":"Останні отримані дані · офлайн"):"Очікування даних живлення";
 powerPlot("voltageChart",rows,["volts","minVolts"],"В");
 powerPlot("currentChart",rows,["amps","peakA"],"А");
 powerPlot("chargeChart",rows,["charge"],"%",[0,100]);
}
function drawTelemetry(c,gan){
 const live=v=>connected&&c.online?v:undefined;
 $("battery").hidden=c.hasIna226===false;
 metricValue("liveV",live(c.volts),2);metricValue("liveA",live(c.amps),2);metricValue("liveW",live(c.watts),1);metricValue("liveCharge",live(c.charge),0);
 metricValue("liveMinV",live(Number.isFinite(c.volts)&&c.voltageMinMv>0?c.voltageMinMv/1000:undefined),2);
 metricValue("livePeakA",live(c.peakA),2,c.peakClipped?"+":"");
 drawPowerCharts();
 $("liveMotors").hidden=gan;$("ganTelemetry").hidden=!gan;$("ganTelemetry").textContent=gan?"GAN · позиція за часом · ШІМ "+(c.speed??"—")+"%":"";
 metricValue("liveRequested",live(c.requestedKmh),1," км/год");
 metricValue("liveTarget",live(c.targetKmh),2," км/год");
 metricValue("liveActual",live(c.actualKmh),2," км/год");
 metricValue("liveDshot",live(c.dshotOutput),0," DShot");
 const r=c.run;$("runSummary").hidden=!r?.seen||gan;
 if(!r?.seen||gan)return;
 $("runTitle").textContent=r.active?"Поточний запуск":"Останній запуск";
 metricValue("runMean",r.peakKmh,2);metricValue("runGoal",Math.abs(r.goalAtPeak),2);metricValue("runCurrent",r.peakA,2,r.clipped?"+":"");metricValue("runTime",r.elapsed/1000,1);
 $("runMeta").textContent=[!c.online?"Офлайн · останні дані":"",r.incomplete?"Дані неповні":"",r.fault?"Завершення з помилкою":"",r.clipped?"Matek: насичення":"",Number.isFinite(r.peakGoal)?"Макс. ціль "+r.peakGoal.toFixed(2)+" км/год":"",(r.samples??0)+" вимірів"].filter(Boolean).join(" · ");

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
 const speed=c.online&&Number.isFinite(c.actualKmh)?Math.abs(c.actualKmh):undefined;
 metricValue("cardSpeed"+id,speed,1);metricValue("cardMax"+id,c.run?.seen?c.run.peakKmh:undefined,1);
}
let dshotDraft=null,encoderDirectionDraft=null;
let rawDraft=null;
function dshotValue(percent,cap=1000){
 const n=Math.floor(Math.max(0,Math.min(100,Number(percent)||0))*1023/100);
 return n===0?0:n<=10?80:n>=1023?cap:80+Math.floor(((n-10)*(cap-80)+506)/1013);
}
function dshotDraw(c){
 $("encoderDirectionPanel").hidden=!c.encoderReverseAvailable;
 const encoderBlocked=!connected||!c.online||!c.encoderReverseAvailable||c.moving||c.servoEnabled||pairRunning||pairCorridor;
 if(encoderBlocked||encoderDirectionDraft===!!c.encoderReverse)encoderDirectionDraft=null;
 $("encoderReverse").checked=encoderDirectionDraft??!!c.encoderReverse;
 $("encoderReverse").disabled=encoderBlocked;
 $("applyEncoderDirection").disabled=encoderBlocked||encoderDirectionDraft===null;
 $("dshotPanel").hidden=!c.centralEncoder||!!c.dshotFixed;
 const input=$("dshotPercent");
 const maximum=Number(c.dshotHardPercent)||100;
 input.max=String(maximum);
 if(dshotDraft!==null&&Number(c.maxPwm)===dshotDraft)dshotDraft=null;
 if(dshotDraft===null&&document.activeElement!==input&&Number.isFinite(c.maxPwm))input.value=String(c.maxPwm);
 input.disabled=$("applyDshot").disabled=!connected||!c.online||!c.centralEncoder||c.moving||pairRunning||pairCorridor;
 const raw=$("rawCeiling");
 if(rawDraft===Number(c.rawCeiling))rawDraft=null;
 if(rawDraft===null&&document.activeElement!==raw)raw.value=String(c.rawCeiling??1000);
 raw.value="1000";raw.disabled=true;raw.parentElement.hidden=true;
 $("dshotPreview").textContent=input.validity.valid&&raw.validity.valid?"Нова межа: DShot "+dshotValue(input.valueAsNumber,raw.valueAsNumber):"Введіть 0–"+maximum+"%.";
 $("dshotStatus").textContent="Активна межа: "+(c.maxPwm??"—")+"% / DShot "+(c.dshotLimit??"—")+" · Поточна тяга: DShot "+(c.dshotOutput??"—");
}
function redraw(){
 const c=active(),position=absolutePosition(c),centreTarget=Number(c.target)||0;
 const positionKnown=position!==null;
 all('[data-legacy-brake]').forEach(x=>x.closest('label').hidden=single&&!!c.centralEncoder);
 $("centreRawTicks").textContent=connected&&c.online&&typeof c.centreRawTicks==="string"&&/^-?\d+$/.test(c.centreRawTicks)?c.centreRawTicks:"—";
 const distance=positionKnown?(c.trackOverrun?String(position)+" м":formatTarget(position)):"—";
 $("pos").textContent=distance;
 const low=c.trackMinM,high=c.trackMaxM;
 const excess=positionKnown&&Number.isFinite(low)&&Number.isFinite(high)?Math.max(0,low-position,position-high):0;
 $("trackOverrun").hidden=!c.trackOverrun;
 $("trackOverrun").textContent="TrackOverrun · приводи заблоковано"+(positionKnown?
    ". Дистанція "+distance+(excess>0?". Межа "+String(position<low?low:high)+" м"+
        ". Перевищення "+String(Number(excess.toPrecision(6)))+" м":""):"");
 const result=$("faultResetResult");
 result.hidden=!c.faultResetResult;
 result.textContent=c.faultResetResult?"Остання спроба · "+c.faultResetResult:"";
 const limitReadout=$("bldcLimits");
 limitReadout.hidden=!c.centralEncoder;
 limitReadout.textContent=c.centralEncoder?(c.limitsEnabled===false?"Кінцевики вимкнені":c.limitMask===3?"Обидва кінцевики розімкнено":c.limitMask===1?"Лівий кінцевик / обрив":c.limitMask===2?"Правий кінцевик / обрив":"Кінцевики: NC замкнені")+(c.motionLocked?" · програмне блокування руху":""):"";
 updateBatteryOverlay();
 $("lowBattery").hidden=!c.batteryLow||Boolean(c.batteryCritical);
 const t=centreTarget;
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
 dshotDraw(c);
 $("applyRamp").disabled=!connected||!c.online||gan||c.moving||pairRunning||pairCorridor;
 for(const key of rampFields){
  const input=$(key),value=(ramp??c)[key];
  input.disabled=$("applyRamp").disabled;
  renderDraft(key,key,value);
 }
 $("brakeVerifiedLabel").hidden=!brakeVerificationNeeded(readRampFields());
 if($("applyRamp").disabled||$("brakeVerifiedLabel").hidden)$("brakeVerified").checked=false;
 $("adaptiveEstimate").textContent=adaptiveEstimate(ramp??c,c);
 const segment=c.segment;
 $("activeSegment").hidden=!segment;
 if(segment) {
   const phase=["Підготовка","A–B · розгін","B–C · набір або утримання","C–D · сповільнення"][segment.phase]||"";
   const marks=["a","b","c","d"].map(k=>k.toUpperCase()+" "+formatTarget(segment[k]));
   const ceiling=Number.isFinite(segment.ceilingKmh)?" · межа "+segment.ceilingKmh.toFixed(1)+" км/год":"";
   $("activeSegment").textContent=marks.join(" · ")+" · "+phase+ceiling;
 }
 $("rampStatus").textContent=!c.online?"Каретка офлайн.":ramp?(selected===2&&pendingSetting==="ramp"?"Очікуємо підтвердження каретки.":"Натисни «Застосувати»."):
   (c.profileStatus||"Змінюйте профіль після зупинки.");
 if(c.profileStatus&&ramp&&rampFields.some(key=>String(c[key])!==String(ramp[key])))
  $("rampStatus").textContent+=" "+c.profileStatus;
 const timing=servoTimingDraft[selected-1];
 if(timing&&timing.openMs===c.servoOpenMs&&timing.closedMs===c.servoClosedMs)servoTimingDraft[selected-1]=null;
 const pendingTiming=servoTimingDraft[selected-1];
 $("servoTimingPanel").hidden=gan;
  const localStrobe=!!c.localLedControl;
  const strobeNodes=single||localStrobe?[c]:state.slice(0,2);
  const strobeReady=strobeNodes.length===(single||localStrobe?1:2)&&strobeNodes.every(x=>x.online&&!x.ledPending);
  const strobeOn=strobeNodes.length>0&&strobeNodes.every(x=>x.servoAutoStrobe);
  $("servoAutoStrobe").checked=strobeOn;
  $("servoAutoStrobe").indeterminate=!strobeOn&&strobeNodes.some(x=>x.servoAutoStrobe);
  $("servoAutoStrobe").disabled=!connected||!strobeReady||gan||(!localStrobe&&(pairRunning||pairCorridor));
  $("servoAutoStrobe").title=single||localStrobe?"Строб при відкритті":"Спільне налаштування K1/K2, незалежно від синхронізації";
 const cycleOn=strobeNodes.length>0&&strobeNodes.every(x=>x.servoAutoCycle);
 $("servoAutoCycle").checked=cycleOn;
 $("servoAutoCycle").indeterminate=!cycleOn&&strobeNodes.some(x=>x.servoAutoCycle);
 $("servoAutoCycle").disabled=$("servoAutoStrobe").disabled||pairRunning||pairCorridor;
 $("applyServoTiming").disabled=!cycleOn||!strobeReady||gan||pairRunning||pairCorridor||strobeNodes.some(x=>x.moving);
 for(const [id,key] of [["servoOpenSeconds","openMs"],["servoClosedSeconds","closedMs"]]){
  const input=$(id),value=(pendingTiming??{openMs:c.servoOpenMs,closedMs:c.servoClosedMs})[key];
  input.disabled=$("applyServoTiming").disabled;
  renderDraft(id,key,value,1000);
 }
 $("servoTimingStatus").textContent=!c.online?"Каретка офлайн.":pendingTiming?
   (selected===2&&pendingSetting==="timing"?"Очікуємо підтвердження каретки.":"Натисни «Застосувати»."):
   "Спільний час K1/K2 до перезавантаження. Застосовуйте після зупинки.";
 const trackNode=single||mixedGan?selected-1:0;
 const pendingTrack=trackDraft[trackNode];
 if(pendingTrack&&Math.abs(pendingTrack.metres-trackLengths[trackNode])<.001)trackDraft[trackNode]=null;
 const currentTrack=trackDraft[trackNode];
 $("trackSettingsPanel").hidden=gan||legacyShared;
 const trackCar=state[trackNode]||c;
 const commonTrack=!single&&!mixedGan;
 $("applyTrackLength").disabled=!connected||!trackCar.online||gan||legacyShared||trackCar.moving||trackCar.servoEnabled||pairRunning||pairCorridor||pendingSetting==="track"||(commonTrack&&state.some(x=>x.online&&(x.moving||x.servoEnabled)));
 $("trackLength").disabled=$("applyTrackLength").disabled;
 $("trackSoloLabel").hidden=!soloVerifyRequired;
 if(!soloVerifyRequired||$("applyTrackLength").disabled)$("trackSoloVerified").checked=false;
 renderDraft("trackLength","metres",Number(currentTrack?.metres??trackLengths[trackNode]));
 $("trackStatus").textContent=!trackCar.online?"Каретка офлайн.":trackCar.moving?"Спочатку зупиніть каретку.":pendingSetting==="track"?"Очікуємо підтвердження довжини.":currentTrack?"Натисни «Застосувати».":
   commonTrack&&trackSyncNeeded?`K1: ${trackLengths[0].toFixed(1)} м · очікуємо підтвердження K2.`:
   commonTrack&&!state[1]?.online?`K1: ${trackLengths[0].toFixed(1)} м · K2 офлайн. Довжину можна змінювати.`:
   `${commonTrack?"Спільна довжина K1/K2":"Довжина троса"}: ${trackLengths[trackNode].toFixed(1)} м.`;
 const localWork=single&&!mixedGan&&!legacyShared&&Number.isFinite(c.workingSpanM);
  if(localWork){$("trackSettingsPanel").querySelector("p").textContent="Робоча дистанція";$("trackLength").parentElement.firstChild.textContent="Робоча дистанція, м";$("trackStatus").textContent=`Робочі межі ±${(c.workingSpanM/2).toFixed(3)} м; запас по 0,5 м зовні.`;}
  $("workingSpanSettings").hidden=localWork||!Number.isFinite(c.workingSpanM)||!Number.isFinite(c.maxWorkingSpanM)||!single||mixedGan;
 if(!$("workingSpanSettings").hidden){
  const work=$("workingSpan");
  work.max=(Math.floor(c.maxWorkingSpanM*1000)/1000).toFixed(3);
  if(workingSpanDraft!==null&&Math.abs(workingSpanDraft-c.workingSpanM)<.001)workingSpanDraft=null;
  if(workingSpanDraft===null&&document.activeElement!==work)work.value=(Math.floor(c.workingSpanM*1000)/1000).toFixed(3);
  work.disabled=$("applyWorkingSpan").disabled=$("applyTrackLength").disabled||!c.centered||!c.calibrated;
  $("workingSpanStatus").textContent=`Робочі точки: ±${(c.workingSpanM/2).toFixed(3)} м. Фізичний захист незалежний. Після зміни довжини або перезапуску задайте робочий хід знову.`;
 }
 const draftLimit=currentLimitDraft[selected-1];
 if(draftLimit&&Math.abs(draftLimit.amps-Number(c.currentLimitA))<.001&&Number(draftLimit.confirmMs??c.currentConfirmMs)===Number(c.currentConfirmMs))currentLimitDraft[selected-1]=null;
 const pendingLimit=currentLimitDraft[selected-1];
 $("currentLimitPanel").hidden=!c.hasIna226||gan;
 const confirmSupported=Number.isInteger(c.currentConfirmMs)&&!mixedGan;
 $("currentConfirmLabel").hidden=!confirmSupported;
 $("applyCurrentLimit").disabled=!connected||!c.online||!c.hasIna226||c.moving||c.servoEnabled||c.locked||pairRunning||pairCorridor||(selected===2&&pendingSetting==="current");
 $("currentLimit").disabled=$("applyCurrentLimit").disabled;
 $("currentConfirmMs").disabled=!confirmSupported||$("applyCurrentLimit").disabled;
 renderDraft("currentConfirmMs","confirmMs",Number(pendingLimit?.confirmMs??c.currentConfirmMs??500));
 renderDraft("currentLimit","amps",Number(pendingLimit?.amps??c.currentLimitA??8.192));
 $("currentLimitStatus").textContent=!c.online?"Каретка офлайн.":c.moving||c.servoEnabled?"Спочатку зупиніть мотори й серво.":c.locked?"Скиньте блокування після перевірки.":pendingLimit?
   (selected===2&&pendingSetting==="current"?"Очікуємо підтвердження каретки.":"Натисни «Застосувати»."):
   "Підтверджено: "+Number(c.currentLimitA??8.192).toFixed(3)+" А"+(confirmSupported?" / "+c.currentConfirmMs+" мс":"")+". До перезавантаження.";
 selectTrackGeometry();
 const ganLimit=Number(c.estimatedTravelLimit)||0;
 drawRail();
 if(!shared){
  const edge=gan?ganLimit:limit;
  const half=localWork?c.workingSpanM/2:Infinity;
  const lo=Math.max(-half,Number.isFinite(c.targetMinM)?c.targetMinM:-edge);
  const hi=Math.min(half,Number.isFinite(c.targetMaxM)?c.targetMaxM:edge);
  $("target").min=lo;
  $("target").max=hi;
  $("target").style.left=pct(lo);
  $("target").style.width="calc("+pct(hi)+" - "+pct(lo)+")";
 }
 if(mixedGan){
  $("zero").disabled=gan&&(!c.online||!c.calibrated||c.moving);
  $("left").disabled=$("right").disabled=gan&&(!c.online||!c.centered||ganLimit<=0.01);
 }
 if(!shared&&!gan){
  $("zero").disabled=!c.online||!c.canZero||c.moving;
  $("left").disabled=$("right").disabled=!c.online||!c.ready||!c.calibrated||c.servoEnabled;
 }
 const unknownReference=!positionKnown||(shared&&!legacyShared&&state.some(x=>!x.centered));
 $("manualJogHint").hidden=true;
 $("manualJogHint").textContent=unknownReference?
   "Утримуйте Вліво / Вправо · до "+calJogKmh.toFixed(2)+" км/год. Центр ще невідомий: контролюйте трос і відстань візуально.":
   "Утримуйте Вліво / Вправо · до "+calJogKmh.toFixed(2)+" км/год. Зелені зони обмежують автоматичний рух, не калібрування. Контролюйте трос візуально.";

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
 $("splitToggleLabel").hidden=!sharedAvailable;
 $("splitCable").checked=shared&&splitCable;
 $("mirrorLabel").hidden=!shared||!splitCable;
 $("mirrorCable").checked=mirrorCable;
 $("mirrorCable").disabled=!splitCable||!bothStopped||pairRunning||!connected;
 $("splitCable").disabled=!trackConfirmed||!shared||!connected||!sharedAvailable||!bothStopped||pairRunning||state.some(x=>!x.online||x.servoEnabled);
 $("pairProgram").hidden=!shared||legacyShared||splitCable;
 $("pairProgram").disabled=pairRunning||!sharedPairAvailable;
 $("pairProgram").title=sharedPairAvailable?`Тестовий парний сценарій · до ${pairTestMaxKmh.toFixed(1)} км/год`:explainBlock(sharedPairBlock);
 $("pairProgram").classList.toggle("active",pairSelected);
 $("pairProgram").setAttribute("aria-pressed",String(pairSelected));
 document.querySelector(".railWrap").classList.toggle("sharedRail",shared||sharedAvailable);
 $("sharedSetup").hidden=!legacyShared;
 $("sharedTelemetry").hidden=!shared;
 if(shared)state.forEach((item,i)=>{const a=$("sharedTelemetry"+(i+1));if(!a)return;const fmt=(v,n=1)=>Number.isFinite(v)?v.toFixed(n):"—";a.innerHTML=`<h3>K${i+1}</h3><p>Позиція <strong>${item.centered?fmt(item.position,3):"—"} м</strong></p><p>Швидкість <strong>${fmt(Math.abs(item.actualKmh))} км/год</strong></p><p>Напруга <strong>${fmt(item.volts,2)} В</strong> · струм <strong>${fmt(item.amps,2)} А</strong></p><p>Команда DShot <strong>${item.dshotOutput??"—"}</strong></p>`;});
 if(!shared)$("zero").textContent="Позначити поточне місце";
 // Draw real coordinates in both solo and paired operation.
 state.forEach((x,i)=>{
   const marker=$("node"+(i+1));if(!marker)return;
   const measured=absolutePosition(x);
   marker.hidden=measured===null;
   marker.style.left=measured===null?"0%":positionPct(measured);
   marker.style.removeProperty("width");
   marker.classList.toggle("selected",i===selected-1);
 });
 for(let i=state.length;i<2;i++)$("node"+(i+1)).hidden=true;
 if(shared){
  const [lo,hi]=selected===1?[-outer,-inner]:[inner,outer];
  $("target").min=lo;
  $("target").max=hi;
  const edge=outer+wheelbase/2,middle=inner-wheelbase/2;
  const left=pct(legacyShared?lo:selected===1?-edge:middle),right=pct(legacyShared?hi:selected===1?-middle:edge);
  $("target").style.left=left;$("target").style.width="calc("+right+" - "+left+")";
  $("zero").textContent=legacyShared?"Позначити край":"Позначити поточне місце";
  $("zero").disabled=!bothStopped||!c.canZero||(legacyShared&&c.centered)||surveying||parking||(!legacyShared&&(sharedModeMismatch||pairCorridor))||calJogSettling||sharedJogNode!==0;
  $("left").disabled=legacyShared?(!bothReady||surveying||(!sharedReady&&(selected!==1||c.centered))):!sharedJogLeft[selected-1];
  $("right").disabled=legacyShared?(!bothReady||surveying||(!sharedReady&&(selected!==2||c.centered))):!sharedJogRight[selected-1];
  $("clearReference").disabled=!bothStopped||surveying||parking||!c.centered||(!c.ready&&!c.trackOverrun);
  $("survey").disabled=!bothReady||surveying||!state.every(x=>x.atOuterMark);
  $("surveyState").textContent=surveying?"Каретки їдуть до меж своїх зон…":sharedReady?"Трос відкалібровано":state.map((x,i)=>"Каретка "+(i+1)+(x.centered?" · край позначено":" · позначте край")).join(" | ");
 }
 if(shared&&!legacyShared&&!sharedReady&&bothStopped)$("surveyState").textContent="";
 drawTelemetry(c,gan);
 const lightStatus=$("lightStatus");
 lightStatus.textContent=c.ledSuppressed?"LED вимкнено критичним захистом живлення":
  c.ledMuted?"Виходи вимкнено. Натисніть потрібну кнопку.":
  c.ledAutoStrobeActive?"Автоматичний строб активний":"";
 lightStatus.hidden=!lightStatus.textContent;
 const faults=state.flatMap((item,i)=>{
  if(!item.online)return [];
  const prefix=single?"":"Каретка "+(i+1)+" · ";
  const alerts=[];
  if(item.dshotFault)alerts.push(prefix+item.dshotFault);
  else if(item.targetNotReached)alerts.push(prefix+"Не досягнуто точки. Час відсічення, координата і швидкість є у звіті останнього запуску.");
  else if(item.fault)alerts.push(prefix+item.fault+
    (item.trackOverrun?". Дочекайтеся зупинки й перевірте мітку фізичного положення.":""));
  if(item.recenterRequired&&!item.trackOverrun)alerts.push(prefix+"Після зупинки перевірте фізичну мітку та повторно позначте положення.");
  if(item.limitMask)alerts.push(prefix+(item.limitOpen?"Кінцевик NC розімкнений. Перевірте проводку.":"Кінцевик спрацював. Перевірте положення перед скиданням."));
  if(item.overCurrent)alerts.push(prefix+"Двигуни та сервопривід зупинено: Matek зафіксував "+Number(item.tripAmps).toFixed(3)+" А (поріг "+Number(item.currentLimitA||8.192).toFixed(3)+" А"+(Number.isInteger(item.currentConfirmMs)?" / "+item.currentConfirmMs+" мс":"")+"). Перевірте навантаження та скиньте помилку вручну.");
  if(item.batteryCritical)alerts.push(prefix+"Критична напруга. Відновіть живлення."+(item.voltageTripMv?" Напруга спрацювання: "+(item.voltageTripMv/1000).toFixed(3)+" В.":""));
  else if(item.powerReason==="low_voltage")alerts.push(prefix+"Просідання напруги. Очікування стабільного відновлення живлення.");
  else if(item.powerReason&&item.powerReason!=="none"&&!item.overCurrent)alerts.push(prefix+"Matek: "+item.powerReason+".");
  return alerts;
 });
 const message=[...new Set(faults)].join("\n");
 if($("driveFault").textContent!==message)$("driveFault").textContent=message;
 $("driveFault").hidden=!faults.length;
 const warnings=state.flatMap((item,i)=>item.online&&item.endpointWarning&&!item.fault?["Каретка "+(i+1)+" · Попередження: не досягнуто точки. Рух завершено, центр збережено. Можна подати нову команду."]:[]);
 $("endpointWarning").textContent=warnings.join("\n");$("endpointWarning").hidden=!warnings.length;
 $("interlock").textContent=!c.online?"Офлайн":c.overCurrent?"Зупинка · перевищено поріг струму "+Number(c.currentLimitA||8.192).toFixed(3)+" А. Перевірте навантаження та скиньте помилку вручну.":c.locked?"Зупинка · захист живлення":c.fault?"":!c.ready?(c.powerReason&&c.powerReason!=="none"?"Приводи заблоковані · Matek: "+c.powerReason:c.motionLocked?"Приводи заблоковані програмно":Number(c.maxPwm)===0?"Приводи заблоковані · тяга 0%":"Приводи заблоковані · перевірте ESC та енкодер"):gan&&!c.calibrated?"Внесіть заміри в обидва боки та довжину троса в PairSettings.h":gan&&ganLimit<=0.01?"Запас вичерпано. Встановіть каретку в центр та підтвердьте мітку":(!c.centralEncoder&&!Number.isFinite(c.maxSpeed))?"Швидкість ще не відкалібрована":!positionKnown?"Для руху в метрах позначте точку відліку":shared&&!sharedReady?"Для руху в метрах відкалібруйте обидві каретки":"";
 const feedbackNodes=shared&&!legacyShared?state:[c];
 const feedbackFault=feedbackNodes.some(x=>x.feedbackFault);
 const calibrationFault=c.calibrationFault&&!gan&&!legacyShared;
 $("feedbackReset").hidden=mixedGan||!feedbackFault;
 $("feedbackReset").disabled=pairRunning||calJogSettling||feedbackNodes.some(x=>!x.online||x.moving||x.servoEnabled||x.locked||x.overCurrent||(x.fault&&!x.feedbackFault));
 const calibrationRecovery=calibrationFault&&!c.locked&&!c.overCurrent&&!c.batteryCritical;
 $("batteryReset").hidden=c.batteryCritical||(!c.fault&&!c.locked&&!c.overCurrent)||(c.feedbackFault&&!calibrationRecovery&&!mixedGan&&!c.overCurrent&&!c.locked);
 $("batteryReset").disabled=calibrationRecovery&&(!c.online||!c.canZero||c.moving||c.servoEnabled||pairRunning||calJogSettling||(shared&&!bothStopped));
 $("batteryReset").textContent=calibrationRecovery?"Скинути помилку для ручного центрування":c.overCurrent?"Скинути помилку струму":c.fault?"Скинути помилку приводів":"Скинути блокування після заряджання";
 $("zero").title=!c.online?"Каретка офлайн":c.servoEnabled?"Вимкніть сервопривід":c.canZero?"Встановити нову мітку без перезапуску":"Зупиніть колеса та перевірте енкодер";
 $("target").disabled=!c.ready||!positionKnown||(!c.centralEncoder&&!Number.isFinite(c.maxSpeed))||(gan&&ganLimit<=0.01)||(shared&&(legacyShared?!sharedReady:sharedTargetBlock!=="OK"));
 $("target").title=shared&&!legacyShared?explainBlock(sharedTargetBlock):"Вибрати точку";
 if(shared&&!legacyShared&&!sharedReady&&!c.fault&&!c.locked&&!c.overCurrent)
  $("interlock").textContent=sharedMismatch?"Підтвердьте режим після зупинки обох кареток.":(sharedJogLeft[selected-1]||sharedJogRight[selected-1])?("Ручне центрування · до "+calJogKmh.toFixed(2)+" км/год. Позначте спільний фізичний центр і перемістіть каретку у свою зону."):"Ручний рух заблоковано: перевірте другу каретку, зв’язок і проміжок.";
 $("sharedBlockHint").hidden=!shared||legacyShared||sharedBlock==="OK";
 $("sharedBlockText").textContent="Ціль: "+explainBlock(sharedTargetBlock)+" · Парна: "+explainBlock(sharedPairBlock)+
   " · ← "+explainBlock(sharedLeftBlock[selected-1])+" · → "+explainBlock(sharedRightBlock[selected-1])+
   (sharedBlock==="LATCHED"?" · Поточна перевірка: "+explainBlock(sharedUnderlyingBlock):"")+
   (lastSharedFault?" · Історія (не поточний стан): "+lastSharedFault:"");
 $("left").title=shared&&!legacyShared?explainBlock(sharedLeftBlock[selected-1]):"Вліво";
 $("right").title=shared&&!legacyShared?explainBlock(sharedRightBlock[selected-1]):"Вправо";
 $("targetDot").hidden=!positionKnown;
 if(!drag){
  $("target").value=t;
  $("targetDot").style.left=targetPct(t);
  $("targetMetres").textContent=positionKnown?formatTarget(t):"—";
 }
 all("[data-speed]").forEach(b=>{
  b.disabled=pairRunning||pairCorridor||gan||!c.online||(shared&&Number(b.dataset.speed)>sharedMaxKmh);
  b.setAttribute("aria-pressed",!gan&&Math.min(shared?sharedMaxKmh:20,Number(c.speed))===Number(b.dataset.speed));
 });
 const activeNode=x=>x.online&&x.moving;
 const operating=pairRunning||state.some(activeNode)||sharedMotionPending||sharedJogNode!==0||surveying||parking||parkWaitMs>0||pathPlaying;
 $("stop").textContent=operating?"СТОП":"СТАРТ";
 $("stop").title=operating?"Зупинити всі приводи":"Запуск";
 $("sharedRecover").hidden=!sharedRecoveryAvailable;
 $("sharedRecover").disabled=!bothStopped||pairRunning||calJogSettling;
 const canStart=c.ready&&positionKnown&&(!gan||ganLimit>0.01)&&(!shared||sharedReady);
 $("stop").disabled=!operating&&!(pairSelected?sharedPairAvailable:(canStart||(pairCorridor&&sharedPairAvailable)));
 all("[data-program]").forEach(b=>b.disabled=pairRunning||!(canStart||(pairCorridor&&sharedPairAvailable)));
 if(pairRunning||pairCorridor){$("target").disabled=true;$("left").disabled=$("right").disabled=$("zero").disabled=true;$("servoToggle").disabled=true;}else{$("servoToggle").disabled=!c.online;}
 const recoverySafe=connected&&c.online&&!sharedMotionPending&&!sharedJogNode&&!surveying&&!parking&&jogPointer===null&&!c.moving&&!c.servoEnabled&&!(Number(c.outputPwm)||0)&&!pairRunning&&!pairCorridor&&!calJogSettling&&(!(shared||linked)||bothStopped);
 const resetAllowed=!!c.recoveryResetAllowed&&!c.batteryCritical&&!mixedGan&&!legacyShared;
 const centerAllowed=!!c.fault&&!!c.recoveryCenterAllowed&&!c.locked&&!c.overCurrent&&!c.batteryCritical&&!mixedGan&&!legacyShared;
 const localReset=!!c.localFaultReset;
 const localProblem=!!(c.fault||c.dshotFault||c.trackOverrun||c.endpointWarning||c.overCurrent||c.locked||c.limitMask||c.batteryCritical);
 const showReset=localReset?localProblem:resetAllowed;
 const showCenter=!localReset&&centerAllowed;
 $("recoveryActions").hidden=!showReset&&!showCenter;
 $("recoveryReset").hidden=!showReset;
 $("recoveryCenter").hidden=!showCenter;
 $("recoveryReset").disabled=!showReset||!recoverySafe||!!c.batteryCritical||!!c.resetBlocked||!!c.limitOpen||
   !(localReset?c.localResetReady:c.recoveryReady);
 $("recoveryCenter").disabled=!showCenter||!recoverySafe||$("zero").disabled;
 if(!mixedGan&&!legacyShared){$("feedbackReset").hidden=true;$("batteryReset").hidden=true;}
 const unknown=state.filter(item=>item.online&&!item.centered);
 const quick=!!c.online&&!c.centered&&!c.fault&&!c.overCurrent&&!c.locked&&!mixedGan&&!legacyShared;
 const prepare=!!c.recenterRequired&&centerAllowed;
 const needLength=sharedAvailable&&!trackConfirmed;
 $("initialTrack").hidden=!needLength;
 $("initialTrackSolo").hidden=!soloVerifyRequired;
 if(needLength&&!$("initialTrackLength").value)$("initialTrackLength").value=String(trackLengths[0]);
 $("initialTrackApply").disabled=!connected||!state[0]?.online||pendingSetting==="track"||state.some(x=>x.online&&(x.moving||x.servoEnabled))||pairRunning||pairCorridor;
 $("initialTrackApply").textContent=pendingSetting==="track"?"Очікуємо…":soloVerifyRequired?"Підтвердити · лише K1":"Підтвердити";
 const waitingPeer=sharedAvailable&&!shared&&!soloReady;
 if(needLength||waitingPeer){$("left").disabled=$("right").disabled=$("zero").disabled=true;$("target").disabled=true;all("[data-program]").forEach(b=>b.disabled=true);if(!operating)$("stop").disabled=true;}
 $("quickCalibration").hidden=needLength||(!quick&&!prepare);
 document.querySelector(".railWrap").classList.toggle("calibrationRail",needLength||!positionKnown);
 $("unknownRailMarkers").hidden=!sharedAvailable||!state.some(x=>x.online&&(!x.centered||!x.calibrated||x.recenterRequired));
 for(let i=0;i<2;i++){const x=state[i];$("unknownMarker"+(i+1)).hidden=!(x?.online&&(!x.centered||!x.calibrated||x.recenterRequired));}
 $("quickCalibrationTitle").textContent=prepare?"K"+selected+" · натисніть напрямок для підготовки, потім утримуйте для руху":unknown.length===2?"K1 і K2 · центр не позначено · вибрано K"+selected:"K"+selected+" · центр не позначено";
 $("quickLeft").disabled=prepare?(!recoverySafe||!c.recoveryPrepare):$("left").disabled||!connected;
 $("quickRight").disabled=prepare?(!recoverySafe||!c.recoveryPrepare):$("right").disabled||!connected;
 if(prepare&&!needLength&&!waitingPeer){$("left").disabled=$("quickLeft").disabled;$("right").disabled=$("quickRight").disabled;}
 if(needLength||waitingPeer){$("quickLeft").disabled=$("quickRight").disabled=true;}
 $("quickZero").disabled=$("zero").disabled||!connected||!!c.locked||!!c.overCurrent;
 drawMarkControls(recoverySafe&&c.canZero&&!$("zero").disabled&&!c.locked&&!c.overCurrent&&!c.batteryCritical);
 const phase=visual.angle<targetAngle-1?"відкривається":visual.angle>targetAngle+1?"закривається":targetAngle?"відкрито":"закрито";
 $("servoState").textContent=c.servoEnabled?phase+" · "+Math.round(visual.angle)+"°":"вимкнено · 0°";
 $("servoArm").style.transform="translateY(-50%) rotate("+(visual.angle-90)+"deg)";
 all(".carriage").forEach(b=>{const carriage=state[Number(b.dataset.carriage)-1];b.classList.toggle("active",Number(b.dataset.carriage)===selected);b.classList.toggle("moving",Boolean(carriage&&carriage.online&&Math.abs(Number(carriage.outputPwm)||0)>0))});
 all("[data-program]").forEach(b=>b.classList.toggle("active",!pairSelected&&Number(b.dataset.program)===Number(c.program)));
 for(let i=0;i<2;i++){
  const node=state[i],button=$(i?"servoToggle2":"servoToggle");
  const open=!!node?.servoEnabled&&Number(node.servoPosition)!==Number(node.servoClosed);
  button.hidden=!node;
  button.disabled=!connected||!node?.online||pairRunning||pairCorridor||(linked&&state.some(x=>!x.online));
  button.textContent="K"+(i+1)+" · "+(open?"ВІДКРИТО":"ЗАКРИТО");
  button.setAttribute("aria-pressed",String(open));
 }
 const lightMask=c.ledMuted?0:(c.ledMask??0);
 all("[data-led-mode]").forEach(b=>{
  const output=ledBits[b.dataset.ledMode];
  b.setAttribute("aria-pressed",String(!!(lightMask&output)));
  b.disabled=c.localLedControl?(!connected||!c.online):(pairRunning||pairCorridor||!connected||!c.online||mixedGan||!!c.ledPending||(linked&&state.some(x=>!x.online||x.ledPending)));
 });
 all(".carriage").forEach(b=>{
  const item=state[Number(b.dataset.carriage)-1];
  const requested=(item?.ledMask??0)|(item?.ledAutoStrobeActive?ledBits.strobe:0);
   const mask=!item?.online||item.ledMuted||item.ledSuppressed?0:(requested&ledBits.strobe)|((requested&(ledBits.red|ledBits.strobe))?ledBits.red:ledBits.green);
  b.dataset.ledState=mask&ledBits.strobe?"strobe":mask&ledBits.red?"red":mask&ledBits.green?"green":"off";
 });
}
function setState(s){
 trackSyncNeeded=!!s.trackSyncNeeded;trackConfirmed=s.trackConfirmed!==false;soloReady=!!s.soloReady;soloVerifyRequired=!!s.soloVerifyRequired;
 shared=legacyShared||!!s.sharedMode;splitCable=!!s.splitCable;mirrorCable=!!s.mirrorCable;sharedAvailable=!!s.sharedAvailable;sharedMismatch=!!s.sharedMismatch;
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
 if(!shared||splitCable)pairSelected=false;
 document.querySelector("main").classList.toggle("splitLayout",splitCable);state=s.carriages||state;linked=!!s.linked;surveying=!!s.surveying;parking=!!s.parking;parkWaitMs=Number(s.parkWaitMs)||0;
 if(Array.isArray(s.trackLengths))for(let i=0;i<2;i++)if(Number.isFinite(Number(s.trackLengths[i])))trackLengths[i]=Number(s.trackLengths[i]);
 if(s.ui){
  pendingSetting=s.ui.pendingSetting||"";
  const next=soloReady?1:Number(s.ui.selected);
  if(next>=1&&next<=state.length&&next!==selected){
   stopJog();cancelTarget();servoDragging=false;
   if(document.activeElement instanceof HTMLElement)document.activeElement.blur();
   selected=next;geometry="";cancelMarkConfirmation();
   $("brakeVerified").checked=$("trackSoloVerified").checked=false;
   encoderDirectionDraft=null;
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
   currentLimitDraft[i]=Number.isFinite(d.amps)||Number.isFinite(d.confirmMs)?{amps:d.amps??c.currentLimitA,confirmMs:d.confirmMs??c.currentConfirmMs}:null;
   if(!servoDragging||i!==selected-1){servoDraft[i]=Number(c.servoClosed)||0;servoOpenDraft[i]=Number(c.servoAngle??90);}
  });
 }
 if(typeof s.notice==="string")showNotice(s.notice);
 if(s.boot&&lastBoot&&s.boot!==lastBoot){pendingDrafts.clear();resetPath();cancelMarkConfirmation();}
 if(s.boot)lastBoot=s.boot;
 recordPower(s);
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

 lastStateAt=performance.now();hasState=true;if(!connected)setConnected(true);
 $("status").textContent="Сайт онлайн";
 $("status").title=s.motionOwned?"Керування активне":"Керування вільне";
 state.forEach(drawLink);
 servicePath();redraw()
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
  try{const s=JSON.parse(e.data);if(s.type==="battery_standby"){$("replaceBattery").hidden=false;document.querySelector("main").inert=true;location.replace("/");return;}if(s.type==="state"){const first=!receivedState;setState(s);receivedState=true;if(first&&socket.readyState===1){socket.send(JSON.stringify({type:"heartbeat",carriage:selected}));if(new URLSearchParams(location.search||"").get("carriage")==="2"&&!single)send({type:"ui_select",carriage:2});}}if(s.type==="notice")showNotice(s.message)}catch(error){
   console.error("BLDC telemetry/UI",error);
   receivedState=false;hasState=false;
   $("connectionReason").textContent="Помилка інтерфейсу: "+String(error.message||error);
   setConnected(false);
  }
 };
 socket.onclose=e=>disconnect(socket,"WebSocket закрито · код "+(e?.code??"—"));
 socket.onerror=()=>disconnect(socket,"Помилка WebSocket");
 setTimeout(()=>{if(ws===socket&&!receivedState)disconnect(socket,"Немає початкової телеметрії 60 с")},60000);
}
all(".carriage").forEach(b=>b.onclick=()=>{const n=Number(b.dataset.carriage);if(!state[n-1]?.online)return;stopJog();cancelTarget();send({type:"ui_select",carriage:n})});
$("manualCalibration").ontoggle=()=>{if(!$("manualCalibration").open)stopJog()};
$("fullscreen").onclick=async()=>{try{if(document.fullscreenElement)await document.exitFullscreen();else await document.documentElement.requestFullscreen()}catch(e){$("notice").textContent="Повноекранний режим не підтримується браузером"}};
for(const id of ["calibration","telemetryDetails"])$(id).ontoggle=()=>{
 const panel=$(id),expected=panel.dataset.serverOpen;
 if(id==="telemetryDetails"&&panel.open)drawPowerCharts();
 delete panel.dataset.serverOpen;
 if(expected===String(panel.open))return;
 send({type:"ui_panel",panel:id,open:panel.open});
};
window.addEventListener("resize",drawPowerCharts);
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
$("staleStop").onclick=$("hardStop").onclick=globalStop;
$("link").onclick=()=>send({type:"link",enabled:!linked});
$("splitCable").onchange=event=>send({type:"shared_mode",enabled:true,split:event.target.checked,metres:trackLengths[selected-1]});
$("mirrorCable").onchange=event=>send({type:"mirror_cable",enabled:event.target.checked});
$("pairProgram").onclick=()=>{if(!sharedPairAvailable)return;pairSelected=true;redraw()};
all("[data-speed]").forEach(b=>b.onclick=()=>send({type:"speed",speed:Number(b.dataset.speed)}));
function adaptiveEstimate(t,c){
 if(linked||pairRunning||pairCorridor||legacyShared)return "Синхронні та парні режими мають окремі профілі.";
 const accel=Number(t.accelShare),brake=Number(t.brakeShare);
 if(!Number.isFinite(accel)||!Number.isFinite(brake))return "";
 return "B · орієнтир розгону після "+accel+"% шляху. На B–C каретка може далі набирати швидкість. "+
   "C · початок сповільнення щонайменше за "+brake+"% до D. Прошивка може почати сповільнення раніше за розрахунком запасу. "+
   "Стеля локального ходу: 1–5 м — 1–5 км/год; 6 м — 7,5; 10 м — 15; 15 м — 20 км/год. D — точка зупинки, без окремої D–E.";
}
$("rawCeiling").oninput=()=>{rawDraft=$("rawCeiling").valueAsNumber;dshotDraw(active());};
$("dshotPercent").oninput=()=>{
 dshotDraft=$("dshotPercent").validity.valid?$("dshotPercent").valueAsNumber:null;
 dshotDraw(active());
};
$("dshotSettings").onsubmit=event=>{
 event.preventDefault();
 if(!event.currentTarget.checkValidity()||$("applyDshot").disabled)return;
 dshotDraft=$("dshotPercent").valueAsNumber;
 send({type:"bldc_dshot_limit",percent:dshotDraft,rawCeiling:$("rawCeiling").valueAsNumber});
};
function brakeVerificationNeeded(ramp){return ramp.brakeEstimate>.8001||ramp.boundaryFactor>.8001||ramp.approachGain>.9001;}
function readRampFields(){return Object.fromEntries(rampFields.map(key=>[key,$(key).valueAsNumber]))}
for(const key of rampFields)$(key).oninput=()=>{
 $("brakeVerified").checked=false;
 $("brakeVerifiedLabel").hidden=!brakeVerificationNeeded(readRampFields());
 if($(key).validity.valid){shareDraft(key,$(key).valueAsNumber);$("adaptiveEstimate").textContent=adaptiveEstimate(readRampFields(),active());}
};
$("rampSettings").onsubmit=event=>{
 event.preventDefault();
 if(!event.currentTarget.checkValidity())return;
 const ramp=readRampFields();
 if(ramp.finalM>=ramp.decelM||ramp.stopM>=ramp.finalM){$("rampStatus").textContent="Відстані мають відповідати: запас зупинки < фінальна ділянка < зона гальмування.";return;}
 if(ramp.accelShare+ramp.brakeShare>90){$("rampStatus").textContent="Сума зон розгону та гальмування — не більше 90%.";return;}
 if($("applyRamp").disabled)return;
 const needsVerification=brakeVerificationNeeded(ramp);
 if(needsVerification&&!$("brakeVerified").checked){$("brakeVerifiedLabel").hidden=false;$("brakeVerified").focus();return;}
 if(send({type:"speed_profile",...ramp,start:ramp.startKmh,finish:ramp.finishKmh,brakeVerified:needsVerification}))
  $("brakeVerified").checked=false;
};
function readServoTiming(){return {openMs:Math.round($("servoOpenSeconds").valueAsNumber*1000),closedMs:Math.round($("servoClosedSeconds").valueAsNumber*1000)}}
for(const [id,key] of [["servoOpenSeconds","openMs"],["servoClosedSeconds","closedMs"]])$(id).oninput=()=>{if($(id).validity.valid)shareDraft(key,Math.round($(id).valueAsNumber*1000))};
$("servoTimingSettings").onsubmit=event=>{
 event.preventDefault();
 if(!event.currentTarget.checkValidity())return;
 const timing=readServoTiming();
 send({type:"servo_timing",...timing});
};
$("trackLength").oninput=()=>{if($("trackLength").validity.valid){
 const value=$("trackLength").valueAsNumber;
 if(single||mixedGan)shareDraft("metres",value);
 else {pendingDrafts.set(selected+":metres",{value,until:performance.now()+500});send({type:"ui_draft",carriage:1,key:"metres",value});}
}};
$("initialTrackForm").onsubmit=event=>{
 event.preventDefault();
 if($("initialTrackApply").disabled||!event.currentTarget.checkValidity())return;
 send({type:"track_length",carriage:1,metres:$("initialTrackLength").valueAsNumber,soloVerified:soloVerifyRequired});
};
$("trackSettings").onsubmit=event=>{
 event.preventDefault();
 if(!event.currentTarget.checkValidity())return;
 const metres=$("trackLength").valueAsNumber;
 if($("applyTrackLength").disabled)return;
 workingSpanDraft=null;
 if(soloVerifyRequired&&!$("trackSoloVerified").checked){$("trackSoloVerified").focus();return;}
 if(send({type:"track_length",metres,carriage:single||mixedGan?selected:1,soloVerified:soloVerifyRequired}))
  $("trackSoloVerified").checked=false;
};
$("workingSpan").oninput=()=>{workingSpanDraft=$("workingSpan").validity.valid?$("workingSpan").valueAsNumber:null;};
$("workingSpanSettings").onsubmit=event=>{
 event.preventDefault();
 if($("applyWorkingSpan").disabled||!event.currentTarget.checkValidity())return;
 workingSpanDraft=$("workingSpan").valueAsNumber;
 send({type:"bldc_working_span",carriage:1,metres:workingSpanDraft});
};
$("currentLimit").oninput=()=>{if($("currentLimit").validity.valid)shareDraft("amps",$("currentLimit").valueAsNumber)};
$("currentConfirmMs").oninput=()=>{if($("currentConfirmMs").validity.valid)shareDraft("confirmMs",$("currentConfirmMs").valueAsNumber)};
$("currentLimitSettings").onsubmit=event=>{
 event.preventDefault();
 if($("applyCurrentLimit").disabled||!event.currentTarget.checkValidity())return;
 const amps=$("currentLimit").valueAsNumber;
 const confirmMs=$("currentConfirmMs").valueAsNumber;
 send($("currentConfirmMs").disabled?{type:"current_limit",amps}:{type:"current_limit",amps,confirmMs});
};
let targetPointer=null;
const formatTarget=value=>value.toFixed(3)+" м";
function showTargetDraft(value){
 $("targetDot").style.left=targetPct(value);
 $("targetMetres").textContent=formatTarget(value);
}
function cancelTarget(){
 const pointer=targetPointer;
 targetPointer=null;drag=false;dragCarriage=0;
 if(pointer!==null&&$("target").hasPointerCapture(pointer.id))$("target").releasePointerCapture(pointer.id);
}
function pointerMetres(e){
 const bounds=$("rail").getBoundingClientRect();
 return bounds.width>0?((e.clientX-bounds.left)/bounds.width*2-1)*rail:NaN;
}
function targetGeometry(){
 const input=$("target");
 return [shared,legacyShared,rail,input.min,input.max].join("/");
}
function previewTarget(e){
 const input=$("target"),x=pointerMetres(e);
 if(!Number.isFinite(x))return;
 input.value=Math.max(Number(input.min),Math.min(Number(input.max),x));
 showTargetDraft(Number(input.value));
}
function sendTarget(carriage,position){
 if(!connected||carriage!==selected||$("target").disabled||!Number.isFinite(position))return;
 if(!shared){
  const input=$("target"),c=active();
  const half=single&&!mixedGan&&Number.isFinite(c.workingSpanM)?c.workingSpanM/2:Infinity;
  const lo=Math.max(-half,Number(input.min)),hi=Math.min(half,Number(input.max));
  if(!Number.isFinite(lo)||!Number.isFinite(hi)||lo>hi)return;
  position=Math.max(lo,Math.min(hi,position));
  input.value=String(position);showTargetDraft(position);
 }
 if(shared&&!legacyShared)pairSelected=false;
 send({type:"target",position,carriage});
}
$("target").onpointerdown=e=>{
 if(!connected||document.hidden||$("target").disabled||e.button!==0||targetPointer!==null)return;
 e.preventDefault();
 targetPointer={id:e.pointerId,geometry:targetGeometry()};
 drag=true;dragCarriage=selected;
 $("target").focus({preventScroll:true});
 $("target").setPointerCapture(e.pointerId);
 previewTarget(e);
};
$("target").onpointermove=e=>{if(targetPointer?.id===e.pointerId)previewTarget(e)};
$("target").onpointerup=e=>{
 if(targetPointer?.id!==e.pointerId)return;
 e.preventDefault();
 const carriage=dragCarriage,x=pointerMetres(e),edge=outer+wheelbase/2,middle=inner-wheelbase/2;
 const inside=!shared||legacyShared||(carriage===1?x>=-edge&&x<=-middle:x>=middle&&x<=edge);
 const valid=inside&&Number.isFinite(x)&&targetPointer.geometry===targetGeometry();
 if(valid)previewTarget(e);
 const position=Number($("target").value);
 cancelTarget();
 if(valid)sendTarget(carriage,position);
 else redraw();
};
$("target").onpointercancel=$("target").onlostpointercapture=e=>{
 if(targetPointer?.id!==e.pointerId)return;
 cancelTarget();redraw();
};
$("target").oninput=()=>showTargetDraft(Number($("target").value));
$("target").onchange=()=>{
 if(targetPointer===null)sendTarget(selected,Number($("target").value));
};
$("survey").onclick=()=>send({type:"survey"});
$("clearReference").onclick=()=>send({type:"clear_reference"});
$("stop").onclick=()=>{if($("stop").textContent!=="СТАРТ"||pathPlaying){globalStop();return}const angles=readServoAngles();if(angles!==null)send({type:pairSelected?"shared_pair":"start",...angles})};
$("encoderReverse").onchange=event=>{
 encoderDirectionDraft=event.target.checked;
 dshotDraw(active());
};
$("applyEncoderDirection").onclick=()=>{
 if($("applyEncoderDirection").disabled||encoderDirectionDraft===null)return;
 if(send({type:"bldc_encoder_reverse",reverse:encoderDirectionDraft})){
  encoderDirectionDraft=null;
  dshotDraw(active());
 }
};
$("recoveryReset").onclick=()=>{if(!$("recoveryReset").disabled&&connected&&performance.now()-lastStateAt<500)send({type:active().localFaultReset?"fault_reset":"recovery_reset"})};
$("recoveryCenter").onclick=()=>{if(!$("recoveryCenter").disabled)$("zero").onclick()};
$("quickZero").onclick=()=>{if(!$("quickZero").disabled)$("zero").onclick()};
$("feedbackReset").onclick=()=>{
 if($("feedbackReset").disabled)return;
 send({type:"feedback_reset",verified:true});
};
$("batteryReset").onclick=()=>{
 if($("batteryReset").disabled)return;
 const c=state[selected-1];
 if(c?.calibrationFault&&!mixedGan&&!legacyShared&&!c.locked&&!c.overCurrent&&!c.batteryCritical){
  $("manualCalibration").open=true;
  send({type:"calibration_prepare",verified:true,invalidate:true});
 }else send({type:"battery_reset"});
};
$("sharedRecover").onclick=()=>send({type:"shared_recover"});
let markRequested=false;
function drawMarkControls(available){
 if(pendingMark&&(!available||!validMarkConfirmation(pendingMark)))cancelMarkConfirmation();
 const c=active();
 $("markRecovery").hidden=!connected||!markRequested||!!pendingMark;
 $("markRecoveryHint").textContent=available?"Перевірте фізичне положення перед вибором мітки.":
   c.dshotFault|| (c.limitMask?"Перевірте кінцевики та скиньте блокування.":
   "Для калібрування зупиніть каретку, вимкніть серво та перевірте живлення і зв’язок.");
 all("[data-recovery-mark]").forEach(b=>{
  const mark=Number(b.dataset.recoveryMark);
  b.hidden=legacyShared&&mark!==0;
  b.textContent=mark===0?(legacyShared?"Позначити край":shared&&!splitCable?"Спільний центр":"Центр"):
    mark<0?(splitCable?"Ліва межа зони":"Лівий край"):(splitCable?"Права межа зони":"Правий край");
  b.disabled=!available||b.hidden||(shared&&!splitCable&&mark!==0&&mark!==(selected===1?-1:1));
 });
}
$("zero").onclick=()=>{
 if(!$("zero").disabled){markRequested=true;$("markRecovery").hidden=false;}
};

$("markCancel").onclick=()=>{markRequested=false;$("markRecovery").hidden=true;cancelMarkConfirmation();};
function markContext(){
 const c=active();
 return JSON.stringify([lastBoot,selected,shared,splitCable,trackLengths[selected-1],c.centered,c.calibrated]);
}
function validMarkConfirmation(p){
 const c=active();
 return !!p&&p.node===selected&&connected&&!document.hidden&&c.online&&c.canZero&&!c.moving&&!$("zero").disabled&&performance.now()-lastStateAt<1500&&p.context===markContext()&&
   (!shared||splitCable||p.mark===0||p.mark===(selected===1?-1:1));
}
function cancelMarkConfirmation(){
 pendingMark=null;
 $("markConfirmPanel").hidden=true;
}
function confirmMark(node,mark,context=markContext()) {
 const p={node,mark,context};
 if(!validMarkConfirmation(p)||![-1,0,1].includes(mark))return;
 if(single&&!mixedGan&&!legacyShared){
  send({type:"zero",carriage:node,mark,verified:true});
  markRequested=false;$("markRecovery").hidden=true;
  return;
 }
 pendingMark=p;
 const name=mark<0?"лівий край":mark>0?"правий край":"центр";
 $("markConfirmText").textContent="Фізично перевірте положення K"+node+": "+name+".";
 $("markConfirmPanel").hidden=false;
}
$("markConfirmNo").onclick=cancelMarkConfirmation;
$("markConfirmYes").onclick=()=>{
 const p=pendingMark;
 cancelMarkConfirmation();
 if(!validMarkConfirmation(p))return;
 send({type:"zero",carriage:p.node,mark:p.mark,verified:true});
 markRequested=false;$("markRecovery").hidden=true;
};
all("[data-recovery-mark]").forEach(b=>b.onclick=()=>{
 if(!b.disabled)confirmMark(selected,Number(b.dataset.recoveryMark));
});
all("[data-program]").forEach(b=>b.onclick=()=>{pairSelected=false;const angles=readServoAngles();if(angles)send({type:"program",id:+b.dataset.program,...angles})});
function applyServoRange(close,open){
 servoDraft[selected-1]=Math.round(close);servoOpenDraft[selected-1]=Math.round(open);showServoAngles();
}
function servoPointerAngle(event){
 const svg=$("servoArc"),p=svg.createSVGPoint();p.x=event.clientX;p.y=event.clientY;
 const q=p.matrixTransform(svg.getScreenCTM().inverse());
 return Math.max(0,Math.min(180,180-Math.atan2(Math.max(0,124-q.y),q.x-120)*180/Math.PI));
}
function moveServoRange(kind,delta,start){
 const {servoClosed:c,servoOpen:o}=start;
 if(kind==="close")applyServoRange(Math.max(0,Math.min(o-1,c+delta)),o);
 else if(kind==="open")applyServoRange(c,Math.max(c+1,Math.min(180,o+delta)));
}
$("servoArc").onpointerdown=event=>{
 if(event.button!==0||pairRunning||pairCorridor||active().moving||!active().online||mixedGan||pendingSetting==="servo_angles")return;
 const kinds={servoCloseMarker:"close",servoOpenMarker:"open"};
 const kind=kinds[event.target.id];if(!kind)return;
 event.preventDefault();servoDragging=true;servoDrag={kind,angle:servoPointerAngle(event),start:readServoAngles(),pointer:event.pointerId,carriage:selected};
 $("servoArc").setPointerCapture(event.pointerId);
};
$("servoArc").onpointermove=event=>{if(servoDragging&&servoDrag?.pointer===event.pointerId&&servoDrag.carriage===selected)moveServoRange(servoDrag.kind,servoPointerAngle(event)-servoDrag.angle,servoDrag.start)};
function finishServoArc(event,commit){
 if(!servoDragging||servoDrag?.pointer!==event.pointerId)return;
 const drag=servoDrag;servoDragging=false;servoDrag=null;
 if(drag.carriage===selected){if(commit)commitServoAngles();else applyServoRange(drag.start.servoClosed,drag.start.servoOpen)}
 if($("servoArc").hasPointerCapture(event.pointerId))$("servoArc").releasePointerCapture(event.pointerId);
}
$("servoArc").onpointerup=e=>finishServoArc(e,true);
$("servoArc").onpointercancel=e=>finishServoArc(e,false);
$("servoArc").onlostpointercapture=e=>finishServoArc(e,false);
$("servoArc").onkeydown=e=>{
 if(pairRunning||pairCorridor||active().moving||!active().online||mixedGan||pendingSetting==="servo_angles")return;
 const kinds={servoCloseMarker:"close",servoOpenMarker:"open"},kind=kinds[e.target.id];if(!kind)return;
 const d=["ArrowLeft","ArrowDown"].includes(e.key)?-1:["ArrowRight","ArrowUp"].includes(e.key)?1:0;if(!d)return;
 e.preventDefault();moveServoRange(kind,d,readServoAngles());commitServoAngles();
};
for(let i=0;i<2;i++){
 const button=$(i?"servoToggle2":"servoToggle");
 button.onclick=()=>{const node=state[i];if(!button.disabled&&node)send({type:"servo",carriage:i+1,enabled:!(node.servoEnabled&&Number(node.servoPosition)!==Number(node.servoClosed))});};
}
$("servoAutoStrobe").onchange=event=>(active().localLedControl?sendRaw:send)({type:"servo_auto_strobe",enabled:event.target.checked});
$("servoAutoCycle").onchange=event=>send({type:"servo_auto_cycle",enabled:event.target.checked});
all("[data-led-mode]").forEach(b=>b.onclick=()=>{if(!b.disabled)(active().localLedControl?sendRaw:send)({type:"light_toggle",mode:b.dataset.ledMode})});
function stopJog(event){
 if(jogPointer===null||(event&&event.pointerId!==undefined&&event.pointerId!==jogPointer))return;
 jogPointer=null;
 clearInterval(jogTimer);
 const carriage=jogCarriage;jogCarriage=0;
 sendRaw({type:"jog",direction:"stop",carriage});
}
for(const [id,dir] of [["left","left"],["right","right"],["quickLeft","left"],["quickRight","right"]]){
 const b=$(id);
 b.onpointerdown=e=>{
  if(e.button!==0||document.hidden||b.disabled||jogPointer!==null||!ws||ws.readyState!==WebSocket.OPEN)return;
  e.preventDefault();
  cancelMarkConfirmation();drawMarkControls(false);
  if(active().recenterRequired&&!active().localFaultReset){
   if(active().recoveryPrepare)send({type:"calibration_prepare",verified:true,invalidate:true});
   return;
  }
  b.setPointerCapture(e.pointerId);
  jogPointer=e.pointerId;jogCarriage=selected;
  const refresh=()=>{
   if(!connected||jogCarriage!==selected||b.disabled){stopJog();return;}
   send({type:"jog",direction:dir,carriage:jogCarriage});
  };
  refresh();
  jogTimer=setInterval(refresh,100);
 };
 b.onpointerup=stopJog;
 b.onpointercancel=stopJog;
 b.onlostpointercapture=stopJog;
}
function abandonManualInput(){stopJog();cancelTarget();cancelMarkConfirmation();if(hasState)redraw();}
window.addEventListener("blur",abandonManualInput);
document.addEventListener("visibilitychange",()=>{if(document.hidden)abandonManualInput();});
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
$("recordPath").onclick=()=>{if(pathPlaying)return;if(pathRecording){pathRecording=false;pathPending=null}else if(pathHealthy()&&pathQuiet()){pathPoints=[];pathPending=null;pathRecording=true;pathSignature=pathContext();pathHint=""}pathUi()};
$("playPath").onclick=()=>{if(pathPlaying){globalStop();pathUi();return}if(!pathRecording&&pathPoints.length&&pathHealthy()&&pathQuiet()&&pathSignature===pathContext()){pathIndex=0;pathWait=null;pathPlaying=true;pathHint="";servicePath()}};
window.addEventListener("blur",()=>{if(pathPlaying)globalStop()});document.addEventListener("visibilitychange",()=>{if(document.hidden&&pathPlaying)globalStop()});
setConnected(false);pathUi();
connect()
})();
</script></body></html>
)HTML";
}
