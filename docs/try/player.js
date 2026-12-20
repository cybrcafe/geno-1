// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
// Copyright (C) 2026 illuminus5 (Skiff's changes and additions)
// Copyright (C) 2026 Cyber Café
// Panel adapter after Skiff web/emu/index.html and charlesvestal's X0X.
// Changed 2026-12-20. GENO-1 events, rendering, keyboard and audio. See CREDITS.txt.
"use strict";
const $=id=>document.getElementById(id);
const canvas=$("screen"), ctx=canvas.getContext("2d",{alpha:false});
const lcd=ctx.createImageData(240,240), svg=$("panel"), device=$("device");
const moduleBytes=Uint8Array.from(atob(genoBytes),v=>v.charCodeAt(0));
const synth=new WebAssembly.Instance(new WebAssembly.Module(moduleBytes)).exports;
const read=synth.check,t0=performance.now(),now=()=>Math.floor(performance.now()-t0);
const send=(kind,id,v=0)=>synth.ev(now(),kind,id,v);
synth.boot();

// Keep the exact GENO-1 WASM instance on the UI thread. Transfer its stereo
// output to the audio thread in blocks of 256 frames. The browser MASTER
// control is downstream of the engine, independent of presets and saves.
let ac,node,out,starting,muted=false,master=70,peak=0,maxSignal=0,stream="";
// A very short first tap can end before Web Audio has pulled a single
// buffer. Keep that note through its first three blocks (~17 ms), then
// deliver its release. Retriggers, focus loss and Panic clear it at once.
let rendered=0;
const startedAt=new Map(),pendingOff=new Map();
function endNote(id){
  pendingOff.delete(id);startedAt.delete(id);send(5,id-14);
}
function fill(b){
  const src=new Int32Array(synth.memory.buffer,synth.samples(),512);
  let top=0;
  for(let i=0;i<512;i++){b[i]=src[i]/32768;top=Math.max(top,Math.abs(b[i]));}
  peak=top;maxSignal=Math.max(maxSignal,top);
  rendered++;
  for(const [id,due] of pendingOff)if(rendered>=due)endNote(id);
}
function fail(s){$("error").hidden=false;$("error").textContent=s;}
function audioStatus(){
  const ready=!!node&&ac.state==="running";
  $("power").setAttribute("aria-pressed",String(ready&&!muted));
  $("power").querySelector("span").textContent=ready?(muted?"Unmute":"Audio on"):"Enable audio";
  $("power").title=ready&&!muted?"Mute output":"Enable audio output";
}
async function connect(){
  out=ac.createGain();out.gain.value=muted?0:master/100;
  out.connect(ac.destination);
  if(ac.audioWorklet && location.protocol!=="file:"){
    try{
      await ac.audioWorklet.addModule("output.js");
      const sink=new AudioWorkletNode(ac,"geno-output",{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[2]});
      function push(b){fill(b);sink.port.postMessage(b,[b.buffer]);}
      sink.port.onmessage=e=>push(e.data);
      sink.onprocessorerror=()=>fail("Playback stopped. Reload this page or use Classic player.");
      for(let i=0;i<4;i++)push(new Float32Array(512));
      node=sink;stream="worklet";
    }catch(e){/* Use the original browser build's Web Audio path below. */}
  }
  if(!node){
    node=ac.createScriptProcessor(1024,0,2);stream="classic";
    const block=new Float32Array(512);
    node.onaudioprocess=({outputBuffer:o})=>{
      const l=o.getChannelData(0),r=o.getChannelData(1);
      for(let i=0;i<1024;i+=256){
        fill(block);
        for(let j=0;j<256;j++){l[i+j]=block[2*j];r[i+j]=block[2*j+1];}
      }
    };
  }
  node.connect(out);
}
function listen(){
  try{
    if(!ac){ac=new AudioContext({sampleRate:44100});ac.onstatechange=audioStatus;}
    if(ac.sampleRate!==44100)throw new Error("Unsupported sample rate");
    if(ac.state!=="running")ac.resume().then(audioStatus).catch(()=>fail("Tap Enable audio to resume playback."));
    if(!starting)starting=connect().then(audioStatus).catch(()=>{starting=null;fail("Audio could not start. Try Classic player.");});
  }catch(e){fail("A browser supporting 44.1 kHz Web Audio is required.");}
}
function volume(){
  if(out)out.gain.setTargetAtTime(muted?0:master/100,ac.currentTime,.008);
}
$("power").onclick=()=>{
  if(node&&ac.state==="running"){muted=!muted;volume();}
  else listen();
  audioStatus();
};

// The panel's own bit and role numbers differ from the GENO-1 browser ABI.
const buttonID=["OCT-","OCT+","FX","SEL","ENV","LFO","EDIT","GLO","HOME","SAVE","ARP","SEQ","PLAY","REC"];
const encID=["SELECT","ALGORITHM","KNOB 1","KNOB 2","KNOB 3","KNOB 4","PRESETS","MASTER"];
const notes="AWSEDRFGYHUJKILO;P", row="1234567890-=";
const modes=["HOME","GROW","GENES","FX","PRESETS","ENV","LFO","ARP","SEQ"];
const state=new Map(), owners=new Map(), angles=new Array(8).fill(0);
let buttons=[],knobs=[],keys=[],layout="",selected=6,zoom=false;
function led(c,v){
  if(c.hit.dataset.led===String(v))return;
  c.hit.dataset.led=String(v);
  c.g.classList.toggle("lit",v===1);
  c.g.classList.toggle("dim",v===2);
  c.g.classList.toggle("green",c.hit.id==="b12"&&v===1);
}
function held(c,on){
  c.g.classList.toggle("held",on);
  c.hit.setAttribute("aria-pressed",String(on));
}
function press(c,source){
  if(state.has(source))return;
  listen();
  const id=c.id, n=owners.get(id)||0;
  state.set(source,c);owners.set(id,n+1);
  if(n)return;
  held(c,true);
  if(id>=14){
    if(pendingOff.has(id))endNote(id);
    startedAt.set(id,rendered);send(4,id-14,105);
  }else send(1,id);
}
function release(source){
  const c=state.get(source);
  if(!c)return;
  state.delete(source);
  const id=c.id,n=owners.get(id)-1;
  owners.set(id,n);
  if(n)return;
  held(c,false);
  if(id>=14){
    const due=startedAt.get(id)+3;
    if(rendered<due)pendingOff.set(id,due);else endNote(id);
  }else send(2,id);
}
function releaseAll(){
  synth.panic(); // cancel pending long-press gestures before sending releases
  for(const source of Array.from(state.keys()))release(source);
  for(const id of pendingOff.keys())endNote(id);
}
$("hush").onclick=releaseAll;
window.addEventListener("blur",releaseAll);
document.addEventListener("visibilitychange",()=>{if(document.hidden)releaseAll();});
function bindKey(c,id){
  c.id=id;c.hit.id=id<14?"b"+id:"k"+(id-14);
  held(c,false);
  const src=e=>"p"+e.pointerId;
  let lastPointer=-Infinity;
  c.hit.onpointerdown=e=>{
    if(e.button!==0)return;
    lastPointer=now();e.preventDefault();c.hit.setPointerCapture(e.pointerId);press(c,src(e));
  };
  c.hit.onpointerup=c.hit.onlostpointercapture=e=>{lastPointer=now();release(src(e));};
  c.hit.onpointercancel=e=>{if(state.has(src(e)))releaseAll();};
  c.hit.onkeydown=e=>{
    if(e.key===" "||e.key==="Enter"){e.preventDefault();e.stopPropagation();if(!e.repeat)press(c,"f"+id);}
  };
  c.hit.onkeyup=e=>{if(e.key===" "||e.key==="Enter"){e.preventDefault();release("f"+id);}};
  c.hit.onblur=()=>release("f"+id);
  // Assistive technologies can emit a click without a pointer sequence.
  // A touch-generated click can also have zero detail. Never count it twice.
  c.hit.onclick=e=>{
    if(e.detail===0&&!e.pointerType&&!e.sourceCapabilities?.firesTouchEvents&&now()-lastPointer>650){
      press(c,"a"+id);release("a"+id);
    }
  };
}
function select(id){
  selected=id;
  $("target").textContent=id===7?"VOL "+master+"%":encID[id];
  for(const k of knobs)k.g.classList.toggle("active-knob",k.id===id);
  for(const n of ["inc","dec"])$(n).setAttribute("aria-label",(n==="inc"?"Increase ":"Decrease ")+encID[id]);
}
function drawKnob(k){
  const n=k.id===7?-135+master*2.7:angles[k.id];
  if(k.ind)k.ind.setAttribute("transform","rotate("+n+" "+k.x+" "+k.y+")");
  if(k.id===7)k.hit.setAttribute("aria-valuenow",master);
}
function turn(id,d){
  if(!d)return;
  listen();
  if(id===7){master=Math.min(100,Math.max(0,master+d));volume();}
  else{angles[id]=(angles[id]+18*d)%360;send(3,id,d);}
  select(id);drawKnob(knobs[id]);
}
$("inc").onclick=e=>turn(selected,e.shiftKey?5:1);
$("dec").onclick=e=>turn(selected,e.shiftKey?-5:-1);
function bindKnob(k){
  const id=k.id,h=k.hit;
  h.id="n"+id;h.title=k.name+" · drag, scroll or use arrows";
  if(id===7){
    h.setAttribute("role","slider");h.setAttribute("aria-valuemin","0");h.setAttribute("aria-valuemax","100");
  }else h.setAttribute("aria-description","Relative encoder. Use arrow keys or select for the minus and plus buttons.");
  h.onfocus=()=>select(id);
  h.onclick=()=>select(id);
  let drag=null,wheel=0;
  h.onpointerdown=e=>{
    if(e.button!==0||drag)return;
    e.preventDefault();select(id);h.setPointerCapture(e.pointerId);
    drag={id:e.pointerId,y:e.clientY,acc:0};
  };
  h.onpointermove=e=>{
    if(!drag||drag.id!==e.pointerId)return;
    drag.acc+=drag.y-e.clientY;drag.y=e.clientY;
    const step=id===7||id>=2&&id<=5?3:8,d=Math.trunc(drag.acc/step);
    if(d){drag.acc-=step*d;turn(id,d*(e.shiftKey?5:1));}
  };
  h.onpointerup=h.onpointercancel=h.onlostpointercapture=e=>{if(drag&&drag.id===e.pointerId)drag=null;};
  h.addEventListener("wheel",e=>{
    if(e.ctrlKey||e.metaKey)return;
    e.preventDefault();
    const dy=e.deltaMode===1?e.deltaY*33:e.deltaY;
    wheel-=dy;
    const n=Math.abs(dy)>=50?Math.sign(-dy):Math.trunc(wheel/25);
    if(n){wheel=Math.abs(dy)>=50?0:wheel-n*25;turn(id,n*(e.shiftKey?5:1));}
  },{passive:false});
  h.onkeydown=e=>{
    const n={ArrowUp:1,ArrowRight:1,ArrowDown:-1,ArrowLeft:-1}[e.key];
    if(n){turn(id,n*(e.shiftKey?5:1));e.preventDefault();e.stopPropagation();}
    if(id===7&&(e.key==="Home"||e.key==="End")){turn(id,e.key==="Home"?-master:100-master);e.preventDefault();}
  };
}
// Keep 240 CSS pixels for the LCD on small portrait screens by moving
// the lower controls as a group. Leave the pinned panel.js unchanged.
const originalTall=PANEL.LAYOUTS.tall;
let lastSize=0,resizePending=false;
function build(name){
  const w=device.clientWidth;
  const side=Math.min(536,Math.max(340,Math.round(256*600/w)));
  if(layout===name&&(name!=="tall"||lastSize===side))return;
  if(state.size){resizePending=true;return;}
  if(name==="tall"){
    const L=originalTall,move=side-340;
    const below=([x,y,...rest])=>[x,y+move,...rest];
    PANEL.LAYOUTS.tall={...L,h:L.h+move,screen:[(L.w-side)/2,104,side],
      knobs:L.knobs.map((a,i)=>i<4?a:below(a)),trays:L.trays.map(below),
      oct:L.oct.map(below),grid:below(L.grid),keybed:below(L.keybed)};
    lastSize=side;
  }
  layout=name;device.dataset.layout=name;
  for(const item of device.querySelectorAll(".hit"))item.remove();
  const P=PANEL.draw(svg,name,{knobFont:"DotGothic16,Arial,sans-serif"}),L=P.L;
  device.style.aspectRatio=L.w+"/"+L.h;
  svg.insertAdjacentHTML("afterbegin",'<defs><linearGradient id="cap" x2="0" y2="100%"><stop stop-color="#404348"/><stop offset="1" stop-color="#2b2d31"/></linearGradient></defs>');
  function rect(el,x,y,w,h){
    Object.assign(el.style,{left:x/L.w*100+"%",top:y/L.h*100+"%",width:w/L.w*100+"%",height:h/L.h*100+"%"});
  }
  rect(canvas,...P.screen,P.screen[2]);
  function hit(c,cls){
    const b=c.g.getBBox(),d=document.createElement("button");
    d.type="button";d.className="hit "+cls;d.setAttribute("aria-label",c.name);d.title=c.name;
    rect(d,b.x,b.y,b.width,b.height);
    d.oncontextmenu=e=>e.preventDefault();
    c.hit=d;device.append(d);
  }
  knobs=[];buttons=[];keys=P.keys;
  for(const k of P.knobs){
    k.id=encID.indexOf(k.name);knobs[k.id]=k;
    hit(k,"knob");bindKnob(k);drawKnob(k);
  }
  for(const b of P.buttons){
    const id=buttonID.indexOf(b.g.dataset.ctrl);
    buttons[id]=b;hit(b,"mode");bindKey(b,id);
  }
  keys.forEach((k,i)=>{hit(k,"key");bindKey(k,i+14);});
  select(selected);
}
const narrow=matchMedia("(max-width: 700px) and (orientation:portrait), (max-width:540px)");
function resize(){
  build(narrow.matches?"tall":zoom?"side":"wide");
  $("size").hidden=narrow.matches;
  $("size").setAttribute("aria-pressed",String(zoom));
  $("size").textContent=zoom?"Wide panel":"Larger LCD";
}
window.addEventListener("resize",resize);
narrow.addEventListener("change",resize);
$("size").onclick=()=>{zoom=!zoom;resize();};
resize();

window.addEventListener("keydown",e=>{
  if(e.metaKey||e.altKey||e.ctrlKey||e.target.closest?.("input,textarea,select,[contenteditable]"))return;
  const arrow={ArrowLeft:[6,-1],ArrowRight:[6,1],ArrowUp:[e.shiftKey?1:0,1],ArrowDown:[e.shiftKey?1:0,-1]}[e.key];
  if(arrow){e.preventDefault();turn(...arrow);return;}
  const n=notes.indexOf(e.key.toUpperCase()),b=row.indexOf(e.key);
  const c=e.key==="Escape"?buttons[8]:e.key==="["?buttons[0]:e.key==="]"?buttons[1]:b>=0?buttons[b+2]:n>=0?keys[n]:null;
  if(!c)return;
  e.preventDefault();if(!e.repeat)press(c,"c"+(e.code||e.key));
});
window.addEventListener("keyup",e=>release("c"+(e.code||e.key)));

const help=[
 "Play A + D + G for a chord. K1 grows the sound, K2 sets mutation, K3 space and K4 voices. SEL opens Grow. EDIT opens Genes.",
 "ALGORITHM selects a branch. K1 grows it. Tap SEL to plant or hold SEL to undo. SELECT adjusts glide.",
 "ALGORITHM chooses a group. K1–K4 edit the four genes. SELECT focuses a gene. Tap SEL to lock or unlock. EDIT returns to Grow.",
 "ALGORITHM steps through FX groups. K1–K4 edit values. EDIT opens all genes.",
 "ALGORITHM chooses a family. SELECT browses. Hold PLAY to listen, release, then tap SEL to load. GLO cancels.",
 "ENV or ALGORITHM switches envelope groups. K1–K4 edit values. EDIT opens all genes.",
 "LFO or ALGORITHM switches modulation groups. K1–K4 edit values. EDIT opens all genes.",
 "Hold ARP to arm or disarm. K1–K4 set tempo, rate, gate and order. ALGORITHM skips rate groups. Hold SEL for Shape.",
 "Hold SEL for Generate. Tap SEQ for Grid or Notes, hold to toggle a step. K1–K4 set tempo, length, gate and pitch."
];
function button(parent,id,text){
  const b=document.createElement("button");b.id=id;b.textContent=text;$(parent).append(b);return b;
}
clips.forEach((r,i)=>{
  const b=button("examples","demo"+i,r[8]);
  b.onclick=()=>{
    listen();
    $("notice").textContent=synth.example(now(),...r.slice(0,8))?"Previewing "+r[8]+". Hold EDIT to apply or tap SEQ to leave.":"Stop playback, recording and Save before choosing a phrase.";
  };
});
for(const [id,text,k,d] of [["part","Part A ›",4,1],["shorter","Hold −",5,-1],["longer","Hold +",5,1],["soundDown","Sound −",6,-1],["soundUp","Sound +",6,1],["seekBack","Seek ‹",0,-1],["seekNext","Seek ›",0,1]]){
  button("parts",id,text).onclick=()=>{
    if(read(2)!==8||read(26)||read(14))return;
    listen();send(1,11);send(3,k,d);send(2,11);
  };
}
function label(id,msg){if($(id).textContent!==msg)$(id).textContent=msg;}
let seen=-1,oldDemo=-2;
function update(){
  if(resizePending&&!state.size){resizePending=false;resize();}
  const ptr=synth.paint(now()),f=read(1);
  for(let i=0;i<14;i++)led(buttons[i],synth.led(i));
  for(let i=0;i<27;i++)led(keys[i],synth.led(i+14));
  if(f!==seen){
    const src=new Uint8Array(synth.memory.buffer,ptr,115200),d=lcd.data;
    for(let i=0,j=0;i<115200;i+=2,j+=4){
      const v=src[i]*256+src[i+1];
      d[j]=(v>>11)*255/31;d[j+1]=((v>>5)&63)*255/63;d[j+2]=(v&31)*255/31;d[j+3]=255;
    }
    ctx.putImageData(lcd,0,0);seen=f;
  }
  const page=read(2);
  let mode=modes[page],h=help[page];
  if(page<2&&read(21)===0)h="BULB assigns a branch per key. Tap PLAY while stopped to return to Keys. "+h;
  if(read(16)){mode="SAVE";h="SELECT chooses a user slot. SAVE writes. Occupied slots require confirmation. GLO cancels. Browser saves last until reload.";}
  else if(read(14)){mode="RECORD";h="Press a key to write and advance. Tap SEQ for a rest. Hold SEQ to switch views. REC ends recording.";}
  else if(read(26)){
    mode="GENERATE";
    h=(read(39)===4?(read(32)<=16?"Call only. Increase K3 for an answer. ":"Reply enters on step 17. "):"")+"ALGORITHM chooses a style, SELECT a seed. Tap EDIT for arrangement. PLAY previews, hold EDIT applies, SEL undoes and SEQ returns.";
  }else if(read(27)){mode="SHAPE";h="ALGORITHM or K4 selects a pattern. Try Pin Rush. SELECT changes seed. K1–K3 set pin, range and chords. Tap SEL to go back.";}
  else if(read(24))h="ARP armed. Hold keys to play. Hold ARP to disarm. "+(page===7?"Hold SEL for Shape.":h);
  else if(read(4)&&read(4)!==page)h=(read(4)===7?"ARP":"SEQ")+" running. PLAY stops it. "+h;
  label("mode",mode);label("help",h);
  $("parts").hidden=page!==8||!!read(26)||!!read(14);
  const sound=read(45+read(40))-1, soundName=sound<0?"Follow Main":sound>=24&&sound<124?"F"+String(sound-23).padStart(2,"0"):"U"+String(sound<24?sound+1:sound-99).padStart(2,"0");
  $("soundUp").textContent="Sound: "+soundName+" +";
  label("part","Part "+String.fromCharCode(65+read(40))+" ›");label("longer","Hold ×"+read(41)+" +");
  const demo=read(28)?clips.findIndex(a=>a[7]===read(39)&&a[2]===read(30)&&a[0]+23===read(3)&&a[1]===read(31)&&a[3]===read(42)&&a[4]===read(43)&&a[5]===read(44)&&a[6]===read(32)):-1;
  if(demo!==oldDemo){
    if(oldDemo>=0&&demo===-1)label("notice","");
    oldDemo=demo;
    clips.forEach((_,i)=>$("demo"+i).setAttribute("aria-pressed",String(i===demo)));
  }
  const voices=read(8).toString(2).split("1").length-1;
  label("status",!ac?"Tap a key":ac.state!=="running"?"Tap to resume":muted?"Muted":voices+" / 6 voices");
  requestAnimationFrame(update);
}
update();
