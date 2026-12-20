# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path as P
from playwright.sync_api import sync_playwright
import os
os.chdir(P(__file__).resolve().parent)
P('../proof').mkdir(exist_ok=True)
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=os.getenv("CHROMIUM","/usr/bin/chromium"),headless=True,args=['--no-sandbox'])
 pg=b.new_page(viewport={'width':900,'height':780});err=[]
 pg.on("pageerror",lambda m:err.append(str(m)))
 url=P('../index.html').resolve().as_uri()
 def chk(i):return pg.evaluate(f'read({i})')
 def click(n):pg.locator('#'+n).click(timeout=2000)
 def tap(i):click("b"+str(i))
 def wait(s):pg.wait_for_function(s,timeout=7500)
 def snap(n):pg.locator('canvas').screenshot(path='../proof/'+n+'.png')
 pg.goto(url)
 assert not err,err
 assert pg.locator('details pre').count()==1 and 'Spleen' in pg.locator('details pre').text_content()
 assert pg.evaluate("canvas.width===240&&canvas.height===240&&canvas.getBoundingClientRect().width===240")
 assert chk(9)
 pg.keyboard.down('a');wait("!read(9)&&read(8)>0&&maxSignal>0.001");pg.keyboard.up('a')
 assert chk(3)==24;click("n6p");assert chk(3)==25;pg.keyboard.press("ArrowRight");assert chk(3)==26;pg.keyboard.press("ArrowLeft");assert chk(3)==25
 print("PASS intro key skip, audio peak",pg.evaluate('maxSignal'),"F01 > F02 > F03 > F02")
 click('n2p');pg.keyboard.press("ArrowLeft");pg.keyboard.press("ArrowRight");assert chk(12)==1
 tap(10);tap(12)
 for key in ['a','d','g']:pg.keyboard.down(key)
 wait('read(5)===3&&read(6)>0');assert chk(4)==7 and chk(7)==1
 click("n1p");assert chk(7)==7
 tap(10);assert chk(7)==18
 click('n3p');assert chk(7)==19
 for i in (2,4,5):click(f'n{i}p')
 pg.wait_for_timeout(130);snap("browser-arp")
 pg.screenshot(path='../proof/web.png',full_page=True)
 click("n6p");assert chk(3)==26 and chk(4)==7 and chk(5)==3
 tap(11);tap(11);assert chk(11);tap(7);tap(7);assert chk(2)==8 and chk(11)
 tap(9);assert chk(4)==7 and not chk(16)
 for key in ['a','d','g']:pg.keyboard.up(key)
 wait('read(5)===0&&read(6)===0')
 tap(12);assert not chk(4)
 print("PASS held chord, rate group, Odd, rate, gate and order, preset, Notes/Grid, browser Back, save guard, releases")
 tap(13);assert chk(14);click("n6p");assert chk(3)==26
 pg.keyboard.press('g');assert chk(17)==1;tap(13)
 for btn,v in [(2,3),(4,5),(5,6),(6,1),(8,0),(3,2)]:
  tap(btn);assert chk(2)==v
 click("n1p");click("n5p");tap(3);assert chk(20)
 tap(7);click("n6p");assert chk(15)==27
 pg.locator('#b12').hover();pg.mouse.down();wait("read(3)===27");pg.mouse.up();assert chk(3)==26
 tap(3);assert chk(3)==27 and chk(2)==0
 print("PASS REC, all nine modes, lock, PLAY hold and release, SEL explicit load")
 click("hush");wait("!read(8)&&!read(38)");pg.wait_for_timeout(100)
 tap(9);assert chk(16);click("n0p");tap(9);assert chk(10)==1 and chk(3)==1
 pg.keyboard.press("ArrowRight");assert chk(3)==24
 pg.keyboard.press("ArrowLeft");assert chk(3)==1
 tap(9);tap(9);assert chk(10)==1;tap(7);assert not chk(16)
 assert not chk(13)
 print("PASS explicit save U02, recall, cancel overwrite, no event losses")
 pg.reload();pg.wait_for_timeout(1550);snap('browser-logo')
 wait('!read(9)');assert chk(3)==24 and not chk(10)
 tap(7);click('n1m');assert chk(23)==8 and chk(15)==27
 for j in range(7):click('n0p')
 assert chk(15)==123
 pg.locator('#b12').hover();pg.mouse.down();wait("read(3)===123&&maxSignal>0");pg.mouse.up();assert chk(3)==24
 tap(3);assert chk(3)==123;pg.keyboard.press('ArrowRight');assert chk(3)==24
 tap(7)
 for sec in range(1,9):
  click("n1p");assert chk(23)==sec
 tap(7);assert not chk(10)
 click('hush');wait("!read(8)");pg.wait_for_timeout(300)
 tap(9)
 pg.keyboard.down('Shift')
 for j in range(6):click('n0p')
 pg.keyboard.up('Shift');assert chk(15)==127;tap(9);assert chk(10)==1 and chk(3)==127
 pg.keyboard.press("ArrowRight");assert chk(3)==24
 pg.keyboard.press("ArrowLeft");assert chk(3)==127
 print("PASS all nine lists, audition F100, load and wrap, U28 save and quick recall")
 tap(8)
 def holdArp():
  pg.locator('#b10').hover();pg.mouse.down();pg.wait_for_timeout(530);pg.mouse.up()
 holdArp();assert chk(24)==1
 for key in ['g','j','k']:pg.keyboard.down(key)
 wait("""read(5)===3&&document.querySelectorAll('#keys [data-led="1"]').length===1""")
 assert not (chk(0)&4096)
 tap(5);click("n6p");assert chk(24) and chk(5)==3
 for key in ['g','j','k']:pg.keyboard.up(key)
 wait("""!read(5)&&!document.querySelector('#keys [data-led="1"]')""")
 assert chk(24);tap(11);tap(12);wait('!read(24)&&read(4)===8&&(read(0)&4096)')
 tap(12);wait('!read(4)&&!(read(0)&4096)')
 holdArp();assert chk(24);holdArp();assert not chk(24) and not chk(4) and not chk(13)
 print("PASS hold-to-arp without PLAY, render-driven lit keys, releases, SEQ handoff, stop and disarm")
 def hold(i):
  pg.locator('#b'+str(i)).hover();pg.mouse.down();pg.wait_for_timeout(560);pg.mouse.up()
 def pattern(i=100,n=64):return pg.evaluate(f'Array.from({{length:{n}}},(_,j)=>read(j+{i}))')
 tap(11);tap(11);assert chk(11);base=pattern();hold(3);assert chk(26) and chk(2)==8
 a=pattern(200,16);click('n0p');assert chk(30)==2 and a!=pattern(200,16)
 click('n0m');assert a==pattern(200,16)
 click('n1p');click('n2p');click('n3p');click('n4p');click('n5p')
 assert chk(32)==17 and chk(31)==2 and pattern()==base
 tap(12);wait("read(28)&&read(4)===8&&read(8)>0");snap('phrase')
 tap(6);assert not chk(29) and pattern()==base
 tap(11);assert not chk(26) and not chk(4) and chk(11) and pattern()==base
 hold(3);cand=pattern(200,17);tap(12);hold(6);assert chk(29) and not chk(28) and chk(18)==17 and pattern(100,17)==cand
 tap(11);assert chk(11);tap(11);assert not chk(11);hold(3);tap(3);assert not chk(29) and pattern()==base and chk(18)==8
 tap(11);tap(13);hold(3);assert chk(14) and not chk(26);tap(13)
 print("PASS generated repeat, separate preview, protection on short EDIT, GRID restore, apply 17, NOTES undo, recording guard")
 hold(10);hold(3);assert chk(27) and chk(24)
 for j in range(4):click('n5p')
 assert chk(33)==4
 for k in ['a','d','g']:pg.keyboard.down(k)
 wait("read(5)===3 && read(6)>0");snap("pin")
 for j in [0,2,3,4]:click(f'n{j}p')
 assert chk(34)==1 and chk(35)==2 and chk(36)==1
 for j in range(5,9):
  click("n1p");assert chk(33)==j and not(chk(0)&4096)
 tap(3);assert not chk(27) and chk(24)
 tap(11);hold(3);assert chk(26) and chk(4)==7;tap(12);assert not chk(4) and not chk(28)
 for k in ['a','d','g']:pg.keyboard.up(k)
 tap(12);wait("read(28)&&read(4)===8");tap(8);wait("read(2)===0&&!read(4)&&!read(28)")
 assert not chk(13) and chk(10)==1
 print("PASS 5 new arp modes, Shape controls, held-key arp with PLAY dark, preview takeover, HOME stops preview")
 pg.reload();wait('read(2)===0')
 tap(11);base=pattern()
 for j in range(3):click('longer')
 assert chk(41)==4 and pattern()==base
 tap(12);wait('read(37)==2&&read(6)==60')
 click('seekNext');assert chk(17)==1
 tap(12);wait('!read(4)&&!read(6)')
 click('part');assert chk(40)==1
 hold(11);assert chk(41)==1
 click('longer');assert chk(41)==2
 click('part');assert chk(40)==2
 idx=428+chk(17);tap(13);pg.keyboard.down('g');pg.keyboard.up('g');assert chk(idx)>0;tap(13)
 click('part');assert chk(40)==0
 saved=pattern(300,192)+pattern(500,192);tap(11);assert chk(11)
 hold(3);assert chk(26) and not chk(39)
 for k in range(1,8):
  tap(6);assert chk(39)==k%7
 assert saved==pattern(300,192)+pattern(500,192)
 print('PASS manual 4-step hold, seek and stop, part B toggle and hold, C record, seven arrangements without writing')
 for j,fm in enumerate([0,2,4,3,1,6,5,6,2,3]):
  pg.evaluate('maxSignal=0')
  click('demo'+str(j));wait('read(28)&&read(8)>0&&maxSignal>0.001')
  assert chk(26) and chk(39)==fm and saved==pattern(300,192)+pattern(500,192)
  if j==2:
   assert pattern(764,16)==[0]*16 and chk(780)>0 and not any(pattern(716,16))
   snap('answer16')
   for n in [16,32,48,64]:
    d=n-chk(32)
    for i in range(abs(d)//5):
     pg.keyboard.down('Shift');click('n4p' if d>0 else 'n4m');pg.keyboard.up('Shift')
    for i in range(abs(d)%5):click('n4p' if d>0 else 'n4m')
    assert chk(32)==n
    a=pattern(700,n);reply=pattern(764,n)
    for pos in range(n):
     if pos%16==0:assert (a if (pos//16)%2==0 else reply)[pos]>0
     assert (reply if (pos//16)%2==0 else a)[pos]==0
    if n==16:snap('callOnly')
   print("PASS live Reply 16/32/48/64, B first onset at step 17 and second at 49, shorter loop call only")
  if j==3:snap('harmony')
  if j==7:snap('orbit')
 print('PASS all ten browser auditions make audio, no change to pattern')
 click('demo3');wanted=pattern(700,192);hold(6)
 assert chk(29) and not chk(28)
 for k in range(3):assert pattern(300+k*64,32)==wanted[64*k:64*k+32]
 tap(11);snap('durations');tap(11);snap('spheres')
 hold(3);tap(3);assert saved==pattern(300,192)+pattern(500,192) and not chk(29)
 tap(11);tap(13);click('demo1');assert chk(14) and not chk(28);tap(13)
 assert not chk(13) and not chk(10)
 print('PASS apply and undo all parts, no flash writes, audition during REC blocked')
 pg.set_viewport_size({'width':375,'height':840})
 assert pg.evaluate('document.documentElement.scrollWidth<=375')
 pg.screenshot(path='../proof/mobile.png',full_page=True)
 print("PASS no writes after reload, mobile 375px, 240px canvas, no page errors",err)
 assert not err,err
 assert pg.locator('details pre').count()==1 and 'Spleen' in pg.locator('details pre').text_content()
 b.close()
