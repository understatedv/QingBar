// 全部检查只用下方的固定输入，不读取本机配置。
"use strict";
const fs=require('fs'),p=require('path'),assert=require('assert'),vm=require('vm');
const js=fs.readFileSync(p.join(__dirname,'./guard.js'),'utf8');
function compile(code) {
  const context = {};
  vm.createContext(context);
  vm.runInContext(code, context, {timeout: 1500});
  return context.main;
}
const initial = compile(js);
const main = compile(js.replace('var targetProfile = "";', 'var targetProfile = "Profile-A";'));
const example={proxies:['香港 01','香港 03 [0.3X]','东京 [0.30x]','香港 [1x]','[10.3X]','[0.33x]','新加坡 [0.3X] [1X]','[0.3X] 2倍','[0.3X] 10.3x','巴黎 [0.3]','[0.3X] [2.0]'].map(name=>({name})),
  'proxy-groups':[{name:'A',type:'select',proxies:['B','香港 01','DIRECT']},{name:'B',type:'fallback',proxies:['香港 01','东京 [0.30x]']},{name:'C',type:'select',proxies:['香港 01','DIRECT']}],
  rules:['MATCH,A','DOMAIN,example.org,香港 01,no-resolve','DOMAIN,test.invalid,DIRECT']};
function copy(o){return JSON.parse(JSON.stringify(o));}
assert.deepStrictEqual(copy(main(copy(example),'other')),example);
for (const name of ["", undefined, "Profile-A"]) {
  assert.deepStrictEqual(copy(initial(copy(example),name)), example);
}
for (const extra of [
  {"proxy-providers":{remote:{}}},
  {"proxy-groups":[{name:"dynamic",use:["remote"]}]},
  {"proxy-groups":[{name:"all",proxies:[],"include-all":true}]}
]) {
  const dynamic = Object.assign(copy(example),extra);
  assert.deepStrictEqual(copy(main(copy(dynamic),"Profile-A")), dynamic);
}
const t=main(copy(example),'Profile-A');
assert.deepStrictEqual(t.proxies.map(p=>p.name),['香港 03 [0.3X]','东京 [0.30x]']);
assert.deepStrictEqual(copy(t['proxy-groups'][0].proxies),['B','DIRECT']);
assert.deepStrictEqual(copy(t['proxy-groups'][1].proxies),['东京 [0.30x]']);
assert.deepStrictEqual(copy(t['proxy-groups'][2].proxies),['REJECT']);
assert.equal(t.rules[1],'DOMAIN,example.org,REJECT,no-resolve');
assert.equal(t.rules[2],example.rules[2]);
assert.ok(!t['proxy-groups'][1].use && !t['proxy-providers']);
assert.deepStrictEqual(copy(main(copy(t),'Profile-A')),copy(t));
const none=copy(example);none.proxies=[{name:'香港 01'}];
assert(main(none,'Profile-A')['proxy-groups'].every(g=>g.type==='select' && g.proxies.join()==='REJECT'));
console.log('PASS: exact tag, ambiguity, direct, fallback, stale leaf rule, empty list, idempotence, other profile');

const ambiguous = {proxies:[{name:"A [0.3x】"},{name:"B [0.3x]", "dialer-proxy":"C"},{name:"D 【0.30倍】"}]};
assert.deepStrictEqual(copy(main(copy(ambiguous),"Profile-A").proxies),[{name:"D 【0.30倍】"}]);
console.log("PASS: disabled by default, scoped profile, provider protection, exact brackets and chains");
