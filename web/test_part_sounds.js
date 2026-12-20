// SPDX-License-Identifier: GPL-3.0-only
const {readFileSync}=require('node:fs'),{createHash}=require('node:crypto'),assert=require('node:assert/strict');
const moduleBytes=new WebAssembly.Module(readFileSync('web/geno18.wasm'));
function capture(active,choices,option={}){
 const s=new WebAssembly.Instance(moduleBytes).exports;
 s.boot();
 let t=0;
 const ev=(k,id,v=0)=>s.ev(++t,k,id,v);
 const tap=id=>{ev(1,id);ev(2,id)};
 const shift=(k,v)=>{ev(1,11);ev(3,k,v);ev(2,11)};
 const choose=(l)=>{const d=l-s.check(40);if(d)shift(4,d);assert.equal(s.check(40),l)};
 tap(11);
 assert.equal(s.check(2),8);
 // One step per loop; arrange exactly the selected lanes, all at the same pitch.
 ev(3,3,-7);
 for(let l=0;l<3;l++){
  choose(l);
  if(l===0&&!active.includes(0))shiftToggle();
  if(l>0&&active.includes(l)){shiftToggle();const d=60-s.check(300+64*l);if(d)ev(3,5,d);}
 }
 function shiftToggle(){ev(1,11);t+=451;ev(2,11)}
 let priorNotes=Array.from({length:3},(_,l)=>s.check(300+64*l));
 assert.deepEqual(priorNotes,Array.from({length:3},(_,l)=>active.includes(l)?60:0));
 assert.deepEqual([s.check(45),s.check(46),s.check(47)],[0,0,0]);
 const main=s.check(3);
 choices.forEach((c,l)=>{if(c){choose(l);shift(6,c)}});
 choices.forEach((c,l)=>assert.equal(s.check(45+l),c?24+c:0));
 if(option.returnMain){choices.forEach((c,l)=>{if(c){choose(l);shift(6,-c)}})}
 assert.equal(s.check(3),main);
 assert.deepEqual(priorNotes,Array.from({length:3},(_,l)=>s.check(300+64*l)));
 if(option.live)ev(4,7,100);else tap(12);
 let energy=0;
 const digest=createHash('sha256');
 for(let i=0;i<96;i++){
  const b=new Int32Array(s.memory.buffer,s.samples(),512);
  for(const v of b)energy+=Math.abs(v);
  digest.update(Buffer.from(b.buffer,b.byteOffset,b.byteLength));
 }
 assert.equal(s.check(13),0);
 assert.ok(energy>10000,energy);
 return digest.digest('hex');
}
for(let l=0;l<3;l++){
 const none=[0,0,0], one=none.slice(), other=none.slice();
 one[l]=17;other[(l+1)%3]=17;
 const follow=capture([l],none);
 assert.equal(follow,capture([l],other));
 assert.equal(follow,capture([l],one,{returnMain:true}));
 assert.notEqual(follow,capture([l],one));
}
assert.notEqual(capture([0,1,2],[0,0,0]),capture([0,1,2],[17,24,75]));
assert.equal(capture([0],[0,0,0],{live:true}),capture([0],[17,24,75],{live:true}));
console.log('PASS all three lanes independently select sounds, retain notes, do not change live keys, can return byte-exactly to Follow Main, and sound together.');
const u=new WebAssembly.Instance(moduleBytes).exports;
let time=2000;u.boot();
const send=(type,id,arg=0)=>u.ev(++time,type,id,arg);
const tap=id=>{send(1,id);send(2,id)};
tap(9);tap(9);
assert.equal(u.check(10),1,'created one local saved sound');
tap(11);send(1,11);send(3,6,-1);send(2,11);
assert.equal(u.check(45),u.check(3)+1,'occupied user slot available before Follow Main');
assert.equal(u.check(10),1,'selecting never writes a save');
console.log('PASS occupied user sound selectable with no save writes.');
