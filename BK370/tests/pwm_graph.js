const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const js=fs.readFileSync(require('node:path').join(__dirname,'../src/LogPage.h'),'utf8').split('<script>')[1].split('</script>')[0];
const labels=[], elements=new Map();
const ctx=new Proxy({fillText:s=>labels.push(s)},{get:(t,p)=>t[p]??(()=>{})});
function el(id){
 if(!elements.has(id))elements.set(id,{hidden:false,value:'0',options:[{},{}],clientWidth:600,clientHeight:400,style:{},getContext:()=>ctx,addEventListener(){},parentElement:{querySelector:()=>({hidden:true,style:{}})}});
 return elements.get(id);
}
const sandbox={document:{getElementById:el,body:{classList:{toggle(){}}}},devicePixelRatio:1,addEventListener(){}};
vm.createContext(sandbox);vm.runInContext(js.replace(/\bpoll\(\);\s*$/,''),sandbox);
const run=s=>vm.runInContext(s,sandbox);
run('updatePower({pwmSources:3,pwm:[[100,0,30,25,0,0,2.1,2,2],[200,0,-35,-28,0,0,-3.1,-2.8,-3],[300,0,0,0,3,2,0,0,0],[250,1,-12,-15,0,0,-1.2,-1.5,-1.5]],pwmCursor:4})');
assert.equal(el('power').hidden,false);assert.equal(el('pwmSection').hidden,false);assert.equal(el('currentSection').hidden,true);
assert.match(el('pwmValues').textContent,/Немає відліків M2/);
assert.ok(labels.includes('-100 %')&&labels.includes('0 %')&&labels.includes('100 %'));
assert.equal(run('charts[4].axis.points[1][6]'),-3.1);assert.equal(run('charts[4].axis.points[1][8]'),-3);assert.equal(run('pwmCursor'),4);assert.equal(run('charts[0].axis.points[1][2]'),-35);
el('carriage').value='1';run('drawPower()');assert.match(el('pwmValues').textContent,/-12.0%.*-15.0%/);
run('updatePower({inaSources:2,pwmSources:3,power:[[260,1,2.3,2.6,12,0,16,80]],powerCursor:1,pwm:[[350,1,0,0,0,0]],pwmCursor:5})');
assert.equal(el('currentSection').hidden,false);assert.equal(run('charts[0].axis.end'),350);assert.equal(run('charts[1].axis.end'),350);
el('carriage').value='0';run('drawPower()');assert.equal(el('currentSection').hidden,true);
run('holdAt(300)');assert.equal(run('viewEnd'),300);run('showLive()');assert.equal(run('viewEnd'),null);
console.log('PASS signed PWM plot, fault text, independent carriage selection, without INA226, shared timeline and pause');

run('updatePower({pwmSources:3,runs:[{seen:true,active:false,peakKmh:5.1,goalAtPeak:5.2,peakGoal:5.2,elapsed:2000,samples:20,wheels:[{speedAtPeak:5.1,rpmAtPeak:380,pwmAtPeak:30,capAtPeak:35,peakKmh:5.1,peakRpm:380,peakPwm:35,peakUse:100}]}]})');
assert.match(el('runSummary').textContent,/5.10 км\/год/);assert.match(el('runSummary').textContent,/запас 5.0/);assert.equal(el('runSummary').hidden,false);
el('carriage').value='1';run('drawPower()');assert.equal(el('runSummary').hidden,true);
console.log('PASS per-carriage run summary in logs');
