const fs = require('fs'), vm = require('vm'), assert = require('assert');
const script = fs.readFileSync('reader.js','utf8');
for (const [host,path] of [['kick.com','/popout/player/chat'],['www.tiktok.com','/@player/live']]) {
 const rows=[];
 const makeRow=(name,text)=>({querySelectorAll:()=>[],closest:()=>null,getAttribute:()=>null,
  querySelector:selector=>selector.includes('username')||selector.includes('owner-name')?{innerText:name,cloneNode:()=>({textContent:name,querySelectorAll:()=>[]})}:{textContent:text}});
 const ctx=vm.createContext({expectedOrigin:'https://'+host,expectedPath:path,location:{origin:'https://'+host,pathname:path,hostname:host}, window:{},
 document:{querySelector:()=>({querySelectorAll:()=>rows}),createRange:()=>({selectNodeContents(el){this.el=el;},cloneContents(){return {textContent:this.el.textContent,querySelectorAll:()=>[]};}})}});
 const run=()=>Array.from(vm.runInContext(script,ctx));
 rows.push(makeRow('A','old')); assert.deepEqual(run(),['ready']); rows.push(makeRow('Sami','مرحبا 👋'));assert.deepEqual(run(),['ready','Sami','مرحبا 👋','0']);assert.deepEqual(run(),['ready']);
 rows.push(makeRow('Sami','مرحبا 👋'));assert.deepEqual(run(),['ready','Sami','مرحبا 👋','0']);ctx.location.pathname='/elsewhere';assert.deepEqual(run(),['page']);
}
