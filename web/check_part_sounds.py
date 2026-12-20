# SPDX-License-Identifier: GPL-3.0-only
import os
from pathlib import Path
from playwright.sync_api import sync_playwright
from functools import partial
from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
from threading import Thread
os.chdir(Path(__file__).resolve().parents[1])
d=ThreadingHTTPServer(('127.0.0.1',0),partial(SimpleHTTPRequestHandler,directory='docs'))
Thread(target=d.serve_forever,daemon=True).start()
with sync_playwright() as p:
 b=p.chromium.launch(executable_path=os.environ.get('CHROMIUM') or None,args=['--no-sandbox'])
 for url in (Path('index.html').resolve().as_uri(),f'http://127.0.0.1:{d.server_port}/try/'):
  pg=b.new_page(viewport={'width':950,'height':850})
  err=[];pg.on('pageerror', lambda e:err.append(str(e)))
  pg.goto(url); pg.locator('#b11').click(); pg.locator('#soundUp').click()
  pg.wait_for_function('read(45)===25')
  pg.locator('#part').click();pg.locator('#soundUp').click();pg.locator('#soundUp').click()
  pg.wait_for_function('read(46)===26')
  pg.locator('#part').click();pg.locator('#soundUp').click()
  pg.wait_for_function('read(47)===25')
  pg.locator('#soundDown').click()
  pg.wait_for_function('read(47)===0')
  assert pg.evaluate('read(45)===25&&read(46)===26&&read(3)===24')
  pg.wait_for_function('document.querySelector("#soundUp").textContent.includes("Follow Main")');
  assert 'Follow Main' in pg.locator('#soundUp').inner_text() and not err,err
  print('PASS real controls: '+url)
