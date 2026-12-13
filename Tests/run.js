// Node runner uses the exact script order loaded by the embedded QuickJS runtime.
const fs=require('node:fs'),path=require('node:path'),vm=require('node:vm');
globalThis.window=globalThis;
globalThis.assert=require('node:assert/strict');
function run(file){vm.runInThisContext(fs.readFileSync(file,'utf8'),{filename:file});}
const root=path.dirname(__dirname);
const bridge=fs.readFileSync(path.join(root,'Source/ALongLife/AlderSimulation.cpp'),'utf8');
for(const [,file] of bridge.matchAll(/TEXT\("([a-z]+\.js)"\)/g))run(path.join(root,'Content/Rules',file));
for(const file of fs.readdirSync(__dirname).filter(s=>s.endsWith('.spec.js')).sort()){
  if(process.argv.length===2||process.argv.slice(2).includes(file)){run(path.join(__dirname,file));console.log('PASS',file);}
}
