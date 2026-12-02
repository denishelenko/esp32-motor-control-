// Exercise actual chart rendering with a simulated canvas.
const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const src=fs.readFileSync(require('node:path').join(__dirname,'../src/LogPage.h'),'utf8');
const js=src.split('<script>')[1].split('</script>')[0];
const fn=js.slice(js.indexOf('function drawPlot('),js.indexOf('function inspect('));
const maxDecl=js.match(/currentAxisMax=\d+/)[0];
const labels=[];
const ctx=new Proxy({fillText:(s)=>labels.push(s)},{get:(t,p)=>t[p]??(()=>{})});
const sandbox={devicePixelRatio:1,isNumber:Number.isFinite,inspect(){},time(){return ''},chart:{canvas:{clientWidth:600,clientHeight:400,getContext:()=>ctx},series:[[2,'a'],[3,'b']],unit:'А'}};
vm.createContext(sandbox);vm.runInContext('const '+maxDecl+';'+fn,sandbox);
for(const [peak,expected] of [[2.3,'2.5 А'],[2.6,'3.0 А'],[8.19,'8.5 А'],[9.8,'10.0 А'],[12,'10.0 А']]){
 labels.length=0;sandbox.points=[[0,0,1,peak]];vm.runInContext('drawPlot(chart,points,0,1000)',sandbox);
 assert.equal(labels.filter(x=>x.endsWith(' А')).at(-1),expected);
 assert.equal(sandbox.chart.axis.points[0][3],peak);
}
assert.ok(js.includes('axisOverflow').valueOf());
console.log('PASS adaptive current axis up to 10 A; raw peaks preserved');
