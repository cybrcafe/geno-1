# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 Cyber Café
# Run against an isolated loopback copy of the GitHub Pages subpath.
from playwright.sync_api import sync_playwright
from pathlib import Path as P
from http.server import SimpleHTTPRequestHandler,ThreadingHTTPServer
import os,threading,functools
os.chdir(P(__file__).resolve().parent.parent.parent)
class Server(SimpleHTTPRequestHandler):
 def log_message(self, *args):pass
 def translate_path(self, path):
  if path.startswith('/geno-1/'):path=path[len('/geno-1'):]
  return super().translate_path(path)
server=ThreadingHTTPServer(('127.0.0.1',0),functools.partial(Server,directory='docs'))
threading.Thread(target=server.serve_forever,daemon=True).start()
url=f'http://127.0.0.1:{server.server_port}/geno-1/try/'
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=os.environ.get("CHROMIUM") or None,headless=True)
 def page(w,h,t=False):
  x=b.new_page(viewport={'width':w,'height':h},has_touch=t,is_mobile=t)
  x.set_default_timeout(4200)
  x.on("pageerror",lambda e:errors.append(str(e)))
  x.on("console",lambda m:messages.append((m.type,m.text)))
  x.on("response",lambda r:errors.append(str((r.status,r.url))) if r.status>=400 else None)
  x.goto(url)
  x.wait_for_function('typeof read==="function"&&document.querySelectorAll(".hit").length===49')
  return x
 errors=[];messages=[]
 pg=page(1216,998)
 err=errors
 def click(s):pg.locator('#'+s).click()
 def tap(i):click('b'+str(i))
 def wait(s):pg.wait_for_function(s)
 def chk(i):return pg.evaluate(f'read({i})')
 def hold(i,ms=580):
  pg.locator('#b'+str(i)).hover();pg.mouse.down();pg.wait_for_timeout(ms);pg.mouse.up()
 def turn(i,n):
  pg.locator('#n'+str(i)).click()
  for _ in range(abs(n)//5):pg.locator('#inc' if n>0 else '#dec').click(modifiers=['Shift'])
  for _ in range(abs(n)%5):click('inc' if n>0 else 'dec')
 def chord(on):
  for key in 'adg':(pg.keyboard.down if on else pg.keyboard.up)(key)
 check=chk
 def key(i,down=True):
  pg.locator('#b'+str(i)).hover()
  if down:pg.mouse.down()
  else:pg.mouse.up()
 assert pg.locator('canvas').count()==1 and pg.evaluate("canvas.width===240&&canvas.height===240&&canvas.clientWidth===160&&canvas.clientHeight===160")
 assert pg.evaluate('''async()=>{
  const image=new Image();
  image.src=document.getElementById("instrument").getAttribute("href");
  await image.decode();
  await document.fonts.load("16px DotGothic16");
  const pos=canvas.getBoundingClientRect(),panel=device.getBoundingClientRect();
  return image.naturalWidth===2000 && image.naturalHeight===1248 &&
         pos.x-panel.x===308 && pos.y-panel.y===84 && document.fonts.check("16px DotGothic16");
 }''')
 assert pg.evaluate("""async()=>{
  const data=await fetch('classic.html').then(r=>r.text());
  const old=data.match(/atob\\("([^"]+)"\\)/)[1];
  if(old!==genoBytes)return false;
  const s=new WebAssembly.Instance(new WebAssembly.Module(moduleBytes)).exports;
  const t=new WebAssembly.Instance(new WebAssembly.Module(Uint8Array.from(atob(old),x=>x.charCodeAt(0)))).exports;
  const compare=(n,a,b)=>{const A=new Uint8Array(s.memory.buffer,a,n), B=new Uint8Array(t.memory.buffer,b,n);return A.every((v,i)=>v===B[i]);};
  for(const m of [s,t])m.boot();
  for(const clip of [clips[0],clips[2],clips[3],clips[5]]){
   for(const m of [s,t]){m.panic();m.example(3000,...clip.slice(0,8));}
   for(let i=0;i<240;i++){
    if(!compare(2048,s.samples(),t.samples()))return false;
    if(i%20===0&&!compare(115200,s.paint(3000+6*i),t.paint(3000+6*i)))return false;
   }
  }
  return true;
 }""")
 print("PASS WASM, 960 stereo blocks and 48 RGB565 frame comparisons with Classic")
 click('power');wait("stream==='worklet'&&ac.state==='running'")
 pg.evaluate("""()=>{window.testan=ac.createAnalyser();testan.fftSize=4096;out.connect(testan);window.playing=()=>{const b=new Float32Array(4096);testan.getFloatTimeDomainData(b);return b.some(x=>Math.abs(x)>.0001)}}""")
 chord(True);wait('read(8)>=3&&maxSignal>0.001');wait("playing()");turn(2,60);turn(1,4);assert check(12)==60 and check(2)==1
 chord(False);pg.locator('#demo2').click();wait('read(28)&&read(39)===4&&read(30)===53&&read(31)===1&&read(32)===32&&read(42)===57&&read(3)===90')
 assert check(764+16)>0 and not check(764+15)
 tap(12);assert not check(28)
 print('PASS README A D G > Grow 60 > ALGORITHM > Lead Reply F67 53 A3 B17 > STOP')
 pg.reload();wait('read(2)===0')
 tap(7);turn(1,3);turn(0,2);assert check(15)==32
 key(12);wait('read(3)===32');pg.mouse.up();assert check(3)==24
 tap(7);assert check(3)==24 and check(2)==0
 tap(3);turn(1,4);turn(2,54);assert check(12)==54
 tap(6);assert chk(2)==2 and chk(12)==54
 tap(6);assert chk(2)==1 and chk(12)==54
 tap(3);assert check(12)==0
 hold(3,780);assert check(12)==54
 tap(3);assert check(12)==0
 pg.locator('#hush').click()
 wait('!read(8)&&!read(38)')
 tap(9);turn(0,3);tap(9);assert check(10)==1 and check(3)==3
 tap(7);assert check(23)==1;tap(3);assert check(3)==3
 print('PASS GLO F09 preview cancel > F01 Plant 54 → 0 → undo 54 → replant 0 > SAVE U04 and explicit reload')
 pg.reload();tap(11);hold(3);turn(4,16)
 for _ in range(4):tap(6)
 assert [check(i) for i in (26,30,31,32,39,42,43,44)]==[1,1,1,32,4,50,0,0]
 tap(12);wait("read(28)&&read(8)>0");tap(12);hold(6)
 assert check(29) and check(18)==32
 tap(11);assert not check(11) and check(41)==3
 tap(11);assert check(11);tap(12);wait("read(37)===8");tap(12)
 hold(3);tap(3);assert check(18)==8 and not check(29)
 print('PASS Lead D3 minor 01 Full Reply 32 preview/apply, Notes A ×03, Grid play 09, undo to 8')
 pg.reload();tap(11);pg.locator('#part').click();assert check(40)==1;tap(13)
 for _ in range(8):
  if _ in [0,4]:pg.keyboard.press('g' if _==0 else 'd')
  else:tap(11)
 tap(13);assert not check(14) and check(17)==0
 for _ in range(3):pg.locator('#longer').click()
 assert check(41)==4 and check(364)==60 and check(368)==57 and not check(11)
 tap(11);assert check(11) and check(41)==4
 tap(12);wait("read(37)==2");tap(12)
 print('PASS REC step entry B1 C4 B5 A3, six rests, extension to ×4 and view switch')
 hold(10);turn(5,4);chord(True);wait('read(24)&&read(5)===3&&read(33)===4&&read(6)>0')
 hold(3);assert check(27);tap(3);assert not check(27)
 chord(False);wait('read(24)&&!read(5)&&!read(6)')
 tap(10);assert check(7)==18 and check(24);tap(10);assert check(7)==1 and check(24)
 hold(10);assert not check(24) and not check(4) and not check(13)
 assert not err,err
 print('PASS Pin Rush, Shape back, held chord release, 5:1 → 1/8, disarm, no console errors')

 pg.reload()
 for i,v in [(2,3),(6,2),(4,5),(5,6),(3,1),(7,4),(8,0),(10,7),(11,8)]:
  tap(i);assert chk(2)==v
 tap(8);tap(6);turn(0,1);tap(3);assert chk(20)
 tap(3);assert not chk(20)
 tap(8);tap(0);assert chk(25)==2;tap(1);assert chk(25)==3
 print('PASS all nine modes, lock and unlock, octave, main control map')
 pg.reload()
 pg.keyboard.press('a');wait('maxSignal>0.001')
 pg.keyboard.press('ArrowRight');assert chk(3)==25
 pg.keyboard.press('ArrowLeft');assert chk(3)==24
 pg.keyboard.press('0');assert chk(2)==8
 pg.keyboard.press('Escape');assert chk(2)==0
 pg.locator('#n2').hover();pg.mouse.wheel(0,-110);wait('read(12)===1')
 box=pg.locator('#n2').bounding_box()
 pg.mouse.down();pg.mouse.move(box['x']+box['width']/2,box['y']+box['height']/2-48,steps=8);pg.mouse.up();assert chk(12)>5
 pg.locator('#n7').focus();pg.keyboard.press('ArrowLeft');assert pg.evaluate('master===69')
 tap(8);click('size');assert pg.evaluate("layout==='side'&&canvas.clientWidth>=480")
 click('size');assert pg.evaluate("layout==='wide'&&read(12)>5")
 for i in range(27):
  pg.locator('#k'+str(i)).hover();pg.mouse.down()
  wait(f'document.querySelector("#k{i}").dataset.led==="1"')
  pg.mouse.up()
 click('hush');wait('read(8)===0')
 print('PASS keyboard control, wheel, drag, MASTER, Large LCD, 27 keys and LEDs')
 pg.reload();tap(11)
 def pattern():return pg.evaluate('Array.from({length:192},(_,i)=>read(300+i))')
 base=pattern()
 for i in range(10):
  pg.evaluate('maxSignal=0');click('demo'+str(i));wait('read(28)&&read(8)&&maxSignal>.0001')
  assert base==pattern()
  tap(12);wait('!read(4)')
 assert chk(10)==0 and chk(13)==0
 print('PASS ten musical demos with audio, preview protection, no lost events')
 sm=page(390,844,True);sm.locator('#k7').tap();sm.wait_for_function('maxSignal>.001&&stream==="worklet"')
 for width,height in [(320,740),(375,810),(430,932),(844,390),(390,844)]:
  sm.set_viewport_size({'width':width,'height':height});sm.wait_for_timeout(230)
  assert sm.evaluate('document.documentElement.scrollWidth===innerWidth')
  if width<450:assert sm.evaluate('layout==="tall"&&Math.abs(canvas.clientWidth-240)<=1')
 sm.locator('#b7').tap();assert sm.evaluate('read(2)===4')
 sm.locator('#b7').tap();assert sm.evaluate('read(2)===0')
 sm.locator('#b11').tap();assert sm.evaluate('read(2)===8&&!read(11)')
 sm.locator('#b11').tap();assert sm.evaluate('read(11)')
 sm.locator('#b8').tap()
 sm.locator('#b9').tap();assert sm.evaluate('read(16)&&!read(10)')
 sm.locator('#b7').tap();assert sm.evaluate('!read(16)&&!read(10)')
 # Use the browser's multi-contact touch model for a single chord and its release.
 cdp=sm.context.new_cdp_session(sm)
 def point(sel):
  r=sm.locator(sel).bounding_box()
  return dict(x=r['x']+r['width']/2,y=r['y']+r['height']/2)
 sm.evaluate('scrollTo(0,0)')
 points=[point('#k'+str(i)) for i in (0,4,7)]
 cdp.send('Input.dispatchTouchEvent',dict(type='touchStart',touchPoints=points))
 sm.wait_for_function('state.size===3&&document.querySelectorAll(`.key[data-led="1"]`).length===3')
 cdp.send('Input.dispatchTouchEvent',dict(type='touchEnd',touchPoints=[]))
 sm.wait_for_function('!owners.get(14)&&!state.size&&!document.querySelector(`.key[data-led="1"]`)')
 print('PASS first touch audio, three-contact chord, key release, resize on five viewports')
 assert not errors and not messages,(errors,messages)
 print('PASS no console warnings, errors or failed requests')
 b.close();server.shutdown()
