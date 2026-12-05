// Run the actual embedded UI in two independent simulated browser contexts.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const root=require('node:path').resolve(__dirname,'..');
function script(name){return fs.readFileSync(`${root}/src/${name}.h`,'utf8').split('<script>')[1].split('</script>')[0].replaceAll('__SINGLE__','false').replaceAll('__SHARED__','false').replaceAll('__MIXED_GAN__','false')}
class Element {
 constructor(){this.value='0';this.style={};this.dataset={};this.attributes={};this.flags=new Set();this.classList={toggle:(k,on)=>on?this.flags.add(k):this.flags.delete(k)};this.validity={valid:true};this.children=[];this.open=false;this.checked=false;this.type='number';this.disabled=false;}
 get valueAsNumber(){return this.value===''?NaN:Number(this.value)}
 setAttribute(k,v){this.attributes[k]=String(v)}
 querySelector(){return this.label??=new Element()}
 addEventListener(){} replaceChildren(){this.children=[]} append(v){this.children.push(v)} blur(){} setPointerCapture(){} hasPointerCapture(){return false} releasePointerCapture(){} checkValidity(){return true} reportValidity(){}
}
function browser(name){
 const nodes=new Map(),e=id=>{if(!nodes.has(id))nodes.set(id,new Element());return nodes.get(id)};
 const list=(prefix,values,key)=>values.map(v=>{const b=e(prefix+v);b.dataset[key]=String(v);return b});
 const buttons={'.carriage':list('carriage',[1,2],'carriage'),'[data-speed]':list('speed',[1,2,5,7.5,10,15,20,25],'speed'),'[data-program]':list('program',[1,2,3,4],'program'),'[data-light]':list('light',['red','green','mosfet'],'light'),'[data-direction]':list('dir',['left','right'],'direction'),'[data-motor]':list('motor',[1,2,3],'motor')};
 e('units').type='select-one';e('units').value='turns';e('motors').type='select-one';e('smooth').type=e('balance').type='checkbox';e('speed').type='range';for(const id of ['bench','benchBalance','benchMismatch','benchOpenLoop'])e(id).type='checkbox';
 const sockets=[],messages=[],intervals=[];let clock=1000;
 const document={getElementById:e,querySelector:e,querySelectorAll:s=>buttons[s]||[],createElement:()=>new Element(),activeElement:null,addEventListener(){}};
 class WebSocket{static OPEN=1;constructor(){this.readyState=1;sockets.push(this)}send(msg){messages.push(JSON.parse(msg))}close(){this.readyState=3}}
 const context=vm.createContext({document,window:{addEventListener(){}},HTMLElement:Element,WebSocket,location:{hostname:'motor-control.local'},performance:{now:()=>clock},setInterval:fn=>{intervals.push(fn);return intervals.length},clearInterval(){},setTimeout(){},clearTimeout(){},confirm:()=>{throw new Error("Unexpected native dialog")},alert:()=>{throw new Error("Unexpected native dialog")},prompt:()=>{throw new Error("Unexpected native dialog")},console,URLSearchParams,AbortController,fetch:()=>new Promise(()=>{})});
 vm.runInContext(script(name),context);
 return {e,sockets,messages,intervals,context,buttons,advance:ms=>{clock+=ms;},send:s=>sockets[0].onmessage({data:JSON.stringify(s)})};
}
assert.doesNotMatch(script('WebUi'),/\b(?:alert|confirm|prompt)\s*\(/);
assert.doesNotMatch(script('WebUi'),/wheelStandVerified|feedbackVerified|calibrationVerified|calibrationPrepare/);
assert.doesNotMatch(fs.readFileSync(root+'/previews/BK370_main_olive.html','utf8'),/\b(?:alert|confirm|prompt)\s*\(/);
const a=browser('WebUi'),b=browser('WebUi');
const sample={online:true,rssi:-55,position:0,target:0,speed:5,maxPwm:35,program:1,ready:true,centered:true,calibrated:true,canZero:true,powered:true,moving:false,servoEnabled:false,servoClosed:0,servoAngle:90,servoPosition:0,servoTravel90Ms:350,servoOpenMs:1200,servoClosedMs:2000,startKmh:2,finishKmh:1,decelM:1.5,holdM:.1,accelM:1.5,finalM:.15,startPwm:35,risePct:50,startTime:.5,accelRate:6.3,decelRate:4,balancePct:50,stopM:.015,accelShare:33,brakeShare:33,hasIna226:true,currentLimitA:8,maxSpeed:1.9};
const data={type:'state',linked:false,nodeOnline:true,trackLengths:[19,19],railM:9.5,limitM:9.3584195,wheelbaseM:.283161,carriages:[{...sample},{...sample}],ui:{selected:1,calibration:false,telemetryDetails:false,metricPresets:[5,5],drafts:[{},{}]},notice:''};
const feed=()=>{a.send(data);b.send(data)};
data.carriages[0].run={seen:true,active:false,peakKmh:5.1,goalAtPeak:5.2,peakGoal:5.2,elapsed:2300,samples:23,peakA:4.2,wheels:[{speedAtPeak:5.0,rpmAtPeak:380,pwmAtPeak:30,capAtPeak:35,peakKmh:5.2,peakRpm:390,peakPwm:35,peakUse:100},{speedAtPeak:5.2,rpmAtPeak:390,pwmAtPeak:25,capAtPeak:35,peakKmh:5.3,peakRpm:395,peakPwm:31,peakUse:88.6}]};
Object.assign(data.carriages[0],{volts:11.8,amps:2.6,watts:30.68,charge:75,enc1:100,enc2:98,wheelSpeed1:1.2,wheelSpeed2:1.1,wheelRpm1:300,wheelRpm2:280,wheelPwm1:30,wheelPwm2:25});
feed();for(const tab of [a,b]){assert.equal(tab.e('runMean').textContent,'5.10');assert.equal(tab.e('runPwm1').textContent,'30.0');assert.equal(tab.e('runReserve1').textContent,'5.0');assert.equal(tab.e('liveA').textContent,'2.60');assert.equal(tab.e('livePwm2').textContent,'25.0');assert.equal(tab.e('batteryPct1').textContent,'75%');assert.equal(tab.e('batteryPct2').textContent,'—');}

feed();assert.equal(a.e('status').textContent,'Сайт онлайн · керування вільне');assert.equal(b.e('zero').disabled,false);
a.e('startKmh').value='2.4';a.e('startKmh').oninput();assert.deepEqual(a.messages.at(-1),{carriage:1,type:'ui_draft',key:'startKmh',value:2.4});
data.ui.drafts[0]={startKmh:2.4,metres:12,openMs:2000,amps:4.5};feed();
for(const tab of [a,b]){assert.equal(Number(tab.e('startKmh').value),2.4);assert.equal(Number(tab.e('trackLength').value),12);assert.equal(Number(tab.e('target').max),9.5);assert.equal(Number(tab.e('servoOpenSeconds').value),2);assert.equal(Number(tab.e('currentLimit').value),4.5)}
assert.equal(a.e('startPwm').oninput,undefined);assert.equal(a.e('risePct').oninput,undefined);
data.ui.drafts[0].stopM=.03;data.ui.drafts[0].accelShare=30;data.ui.drafts[0].brakeShare=35;feed();assert.equal(Number(b.e('stopM').value),.03);assert.equal(Number(b.e('accelShare').value),30);assert.equal(Number(b.e('brakeShare').value),35);
a.e('rampSettings').onsubmit({preventDefault(){},currentTarget:a.e('rampSettings')});assert.equal(a.messages.at(-1).type,'speed_profile');assert.equal(a.messages.at(-1).startPwm,undefined);assert.equal(a.messages.at(-1).stopM,.03);assert.equal(a.messages.at(-1).accelShare,30);assert.equal(a.messages.at(-1).brakeShare,35);assert.ok(JSON.stringify(a.messages.at(-1)).length<384);
a.e('speed7.5').onclick();assert.equal(a.messages.at(-1).speed,7.5);
data.carriages[0].stopM=.03;delete data.ui.drafts[0].stopM;
data.carriages[0].startKmh=2.4;data.trackLengths[0]=12;delete data.ui.drafts[0].metres;delete data.ui.drafts[0].startKmh;feed();assert.equal(Number(a.e('target').max),6);assert.equal(Number(b.e('target').max),6);
data.carriages[0].speed=15;data.carriages[0].servoClosed=12;data.carriages[0].servoAngle=102;data.ui.metricPresets[0]=15;data.ui.calibration=true;data.ui.telemetryDetails=true;feed();
for(const tab of [a,b]){assert.equal(tab.e('speed15').attributes['aria-pressed'],'true');assert.equal(tab.e('speed5').attributes['aria-pressed'],'false');assert.equal(tab.e('servoClosedValue').textContent,'12°');assert.equal(tab.e('calibration').open,true);assert.equal(tab.e('telemetryDetails').open,true)}
data.carriages[0].speed=7.5;feed();for(const tab of [a,b]){assert.equal(tab.e('speed7.5').attributes['aria-pressed'],'true');assert.equal(tab.e('speed15').attributes['aria-pressed'],'false');assert.equal(tab.e('speedPresets').hidden,undefined);}
data.carriages[0].ready=false;data.carriages[0].fault='Розбіжність';data.carriages[0].referenceFault=true;data.carriages[0].canZero=false;feed();assert.equal(a.e('zero').disabled,true);assert.equal(b.e('zero').disabled,true);
data.carriages[0].canZero=true;feed();assert.equal(a.e('zero').disabled,false);assert.equal(b.e('zero').disabled,false);
a.e('zero').onclick();assert.equal(a.messages.at(-1).type,'zero');data.carriages[0].ready=true;delete data.carriages[0].fault;data.carriages[0].referenceFault=false;data.notice='Центр встановлено';feed();assert.equal(a.e('notice').textContent,b.e('notice').textContent);
a.e('left').onpointerdown({button:0,pointerId:1,preventDefault(){}});assert.deepEqual(a.messages.at(-1),{carriage:1,type:'jog',direction:'left'});
b.buttons['.carriage'][1].onclick();assert.deepEqual(b.messages.at(-1),{carriage:2,type:'ui_select'});data.ui.selected=2;feed();assert.deepEqual(a.messages.at(-1),{carriage:1,type:'jog',direction:'stop'});assert.equal(a.e('which').textContent,'каретка 2');assert.equal(b.e('which').textContent,'каретка 2');
console.log('PASS two independent UI contexts: drafts, confirmed geometry, metric speed presets, PWM telemetry, servo, panels, zero, notice, selection and pinned jog');
const trip=browser('WebUi');
const tripData={...data,ui:{...data.ui,selected:1},carriages:[{...sample,ready:false,powered:false,locked:true,overCurrent:true,tripAmps:8}, {...sample}]};
trip.send(tripData);assert.equal(trip.e('driveFault').hidden,false);assert.match(trip.e('driveFault').textContent,/Двигуни та сервопривід зупинено/);assert.match(trip.e('driveFault').textContent,/8.00/);assert.equal(trip.e('batteryReset').hidden,false);assert.equal(trip.e('batteryReset').textContent,'Скинути помилку струму');trip.e('batteryReset').onclick();assert.equal(trip.messages.at(-1).type,'battery_reset');
console.log('PASS overcurrent alert and manual reset in main UI');
const direct=browser('WebUi');
direct.send({...data,linked:false,ui:{...data.ui,selected:1},wheelTestReady:true,carriages:[{...sample},{...sample}]});
direct.e('wheelTest1').onclick();assert.equal(direct.messages.at(-1).type,'wheel_test');
assert.equal(direct.messages.at(-1).motor,1);
direct.e('wheelTest2').onclick();assert.equal(direct.messages.at(-1).motor,2);
direct.send({...data,linked:false,ui:{...data.ui,selected:1},carriages:[{...sample,ready:false,fault:'Endpoint',feedbackFault:true},{...sample}]});
direct.e('feedbackReset').onclick();assert.equal(direct.messages.at(-1).type,'feedback_reset');
direct.send({...data,linked:false,ui:{...data.ui,selected:1},carriages:[{...sample,ready:false,fault:'WheelMismatch',calibrationFault:true},{...sample}]});
direct.e('batteryReset').onclick();assert.equal(direct.messages.at(-1).type,'calibration_prepare');
assert.equal(direct.messages.at(-1).invalidate,true);
console.log('PASS direct wheel test and stationary fault reset commands');
const recovery=browser('WebUi');
const recoveryData={...data,linked:false,ui:{...data.ui,selected:1},sharedMode:true,sharedAvailable:true,
 sharedMismatch:true,sharedModeMismatch:false,sharedBlock:'LATCHED',sharedReady:false,
 carriages:[{...sample,ready:false,centered:false,canZero:true,fault:'Endpoint',calibrationFault:true},{...sample}]};
recovery.send(recoveryData);assert.equal(recovery.e('zero').disabled,false);
assert.equal(recovery.e('program1').disabled,true);
recovery.e('zero').onclick();assert.equal(recovery.messages.at(-1).type,'zero');
recovery.send({...recoveryData,sharedModeMismatch:true});assert.equal(recovery.e('zero').disabled,true);
recovery.send({...recoveryData,pairCorridor:true});assert.equal(recovery.e('zero').disabled,true);
recovery.send({...recoveryData,carriages:[{...recoveryData.carriages[0],canZero:false},{...sample}]});
assert.equal(recovery.e('zero').disabled,true);
console.log('PASS reference recovery during shared fault latch without enabling motion');
const lowBattery=browser('WebUi');
const powerData={...data,ui:{...data.ui,selected:1},carriages:[{...sample,batteryLow:true},{...sample}]};
lowBattery.send(powerData);
assert.equal(lowBattery.e('lowBattery').hidden,false);
assert.equal(lowBattery.e('main').inert,false);
Object.assign(powerData.carriages[0],{batteryCritical:true,powered:false,locked:true,ready:false});
lowBattery.send(powerData);
assert.equal(lowBattery.e('replaceBattery').hidden,false);
assert.equal(lowBattery.e('main').inert,true);
const sentWhileCritical=lowBattery.messages.length;
lowBattery.e('stop').onclick();lowBattery.e('servoOn').onclick();
assert.equal(lowBattery.messages.length,sentWhileCritical);
Object.assign(powerData.carriages[0],{batteryLow:false,batteryCritical:false,powered:true,locked:false,ready:true});
lowBattery.send(powerData);
assert.equal(lowBattery.e('replaceBattery').hidden,true);
assert.equal(lowBattery.e('main').inert,false);
console.log('PASS battery warning, critical overlay and automatic recovery in main UI');

const c=browser('MotorCalibration'),d=browser('MotorCalibration');
const cu={session:7,revision:10,motors:3,units:1,turns:2,metres:4,speed:5,ticksM1:409.2,ticksM2:410,settings:1,encoderDetails:1};
for(const tab of [c,d]){tab.context.nextUi=cu;vm.runInContext('applySharedUi(nextUi)',tab.context);assert.equal(Number(tab.e('motors').value),3);assert.equal(tab.e('units').value,'metres');assert.equal(Number(tab.e('speed').value),5);assert.equal(tab.e('motor3').attributes['aria-pressed'],'true');assert.equal(tab.e('motor1').attributes['aria-pressed'],'false');assert.equal(tab.e('speed5').attributes['aria-pressed'],'true');assert.equal(tab.e('ticksM2').onchange,undefined);assert.equal(tab.e('startM2').oninput,undefined);}
for(const tab of [c,d]){tab.context.nextUi={...cu,revision:9,speed:1};vm.runInContext('applySharedUi(nextUi)',tab.context);assert.equal(Number(tab.e('speed').value),5);tab.context.nextUi={...cu,session:8,revision:1,speed:2};vm.runInContext('applySharedUi(nextUi)',tab.context);assert.equal(Number(tab.e('speed').value),2)}
for(const tab of [c,d]){tab.context.nextUi={...cu,session:8,revision:2,bench:1,benchBalance:0,benchMismatch:0,benchOpenLoop:1,speed:25,units:2};vm.runInContext('applySharedUi(nextUi)',tab.context);assert.equal(tab.e('bench').checked,true);assert.equal(tab.e('benchBalance').checked,false);assert.equal(tab.e('benchMismatch').checked,false);assert.equal(tab.e('benchOpenLoop').checked,true);assert.equal(tab.e('benchBalance').disabled,true);assert.equal(tab.e('benchOptions').hidden,false);assert.equal(Number(tab.e('speed').value),25);assert.equal(tab.e('units').value,'timed');assert.equal(tab.e('turnsField').hidden,true);}
console.log('PASS two calibration UI contexts: shared parameters, bench options, stale revision, reboot');

const net=browser('WebUi');net.send(data);net.advance(600);net.intervals[0]();assert.equal(net.sockets[0].readyState,1);assert.equal(net.e('main').inert,true);const staleBefore=net.messages.length;net.intervals[1]();assert.equal(net.messages.length,staleBefore);net.e('staleStop').onclick();assert.equal(net.messages.at(-1).type,'emergency_stop');net.send(data);assert.equal(net.e('main').inert,false);
net.send({...data,autonomous:true,operatorAgeMs:1000,operatorGraceMs:119000});net.advance(1364);net.intervals[0]();let before=net.messages.length;net.intervals[1]();assert.equal(net.messages.length,before+1);assert.equal(net.messages.at(-1).type,'heartbeat');assert.equal(net.sockets[0].readyState,1);
net.advance(5000);before=net.messages.length;net.intervals[1]();assert.equal(net.messages.length,before);net.advance(53635);net.intervals[0]();assert.equal(net.sockets[0].readyState,1);net.advance(1);net.intervals[0]();assert.equal(net.sockets[0].readyState,3);console.log('PASS autonomous heartbeat during 1.364 s delay; 60 s WS watchdog; stale commands blocked');
