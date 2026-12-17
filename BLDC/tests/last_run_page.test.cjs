const {test}=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs');
const vm=require('node:vm');
const path=require('node:path');
const source=fs.readFileSync(path.join(__dirname,'../src/LastRunPage.h'),'utf8');
const script=source.match(/<script>([\s\S]+?)<\/script>/)[1];
test('missing optional report metrics do not prevent export',async()=>{
 const nodes=new Map();
 const get=id=>{if(!nodes.has(id))nodes.set(id,{});return nodes.get(id)};
 vm.runInNewContext(script,{document:{getElementById:get},AbortController,setTimeout,clearTimeout,fetch:async()=>({ok:true,json:async()=>({rows:0,run:1,boot:1,header:'report',hasIna:true})})});
 await get('refresh').onclick();
 assert.equal(get('report').value,'report');
 for(const id of ['duration','peak','voltage'])assert.equal(get(id).textContent,'—');
 assert.equal(get('copy').disabled,false);
 assert.equal(get('download').disabled,false);
});
