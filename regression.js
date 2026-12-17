const fs=require('fs'),vm=require('vm'),assert=require('assert');
const code=fs.readFileSync('reader.js','utf8');
function piece(tagName,text,attrs={}) {
 return {tagName,textContent:text,getAttribute:k=>attrs[k]||null,alt:attrs.alt||'',remove(){this.gone=true},replaceWith(t){this.textContent=t}};
}
function fragment(parts) {return {querySelectorAll:q=>parts.filter(p=>!p.gone&&(q==='*'||p.tagName==='IMG')),get textContent(){return parts.filter(p=>!p.gone).map(p=>p.textContent).join('')}};}
function row(body,fallback) {
 const author={innerText:'SamiNo.1',cloneNode:()=>fragment([piece('SPAN','Sami'),piece('SPAN','No.1',{class:'UserRankBadge'})])};
 return {author,body,querySelectorAll:()=>[],closest:()=>null,getAttribute:()=>null,querySelector:q=>q.includes('username')?author:fallback?null:body};
}
const rows=[];const path='/@player/live',origin='https://www.tiktok.com';
const ctx=vm.createContext({location:{origin,hostname:'www.tiktok.com',pathname:path},expectedPath:path,expectedOrigin:origin,window:{},document:{
 querySelector:()=>({querySelectorAll:()=>rows}),createRange:()=>({selectNodeContents(n){this.node=n},setStartAfter(){this.fallback=true},cloneContents(){return (this.fallback?this.node.body:this.node)()}})}});
const run=()=>Array.from(vm.runInContext(code,ctx));run();
for(const fallback of [false,true]){
 rows.push(row(()=>fragment([piece('IMG','',{alt:'No.1'}),piece('SPAN','No.2',{class:'TopGifterBadge'}),piece('SPAN','No.1 مرحبا '),piece('IMG','',{alt:'🙂'})]),fallback));
 // Inside a message box the viewer's words stay as written; in a row without one a leading rank is TikTok's.
 assert.deepEqual(run(),['ready','Sami',fallback?'مرحبا 🙂':'No.1 مرحبا 🙂','0']);assert.deepEqual(run(),['ready']);
}
rows.push(row(()=>fragment([piece('DIV','No.1'),piece('SPAN','رسالة')]),false));assert.deepEqual(run(),['ready','Sami','رسالة','0']);
rows.push(row(()=>fragment([piece('SPAN','followed the host')]),true));assert.deepEqual(run(),['ready','Sami','تابع القناة','1']);
rows.push(row(()=>fragment([piece('SPAN','sent '),piece('IMG','',{alt:'Rose'}),piece('SPAN',' ×5')]),true));assert.deepEqual(run(),['ready','Sami','sent Rose ×5','3']);
rows.push(row(()=>fragment([piece('SPAN','sent a gift to everyone')]),false));assert.deepEqual(run(),['ready','Sami','sent a gift to everyone','0']);
rows.push(row(()=>fragment([piece('IMG','',{alt:'No.1'})]),true));assert.deepEqual(run(),['ready']);
console.log('TikTok rank, author, body, emoji, fallback, event and duplicate checks passed');
