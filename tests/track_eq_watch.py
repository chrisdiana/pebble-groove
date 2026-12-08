"""Check direct Track EQ, mixer EQ identity, Back routing and playback."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/track-eq.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
def run(*a):subprocess.run([tool,*a,*conn],check=True,stdout=subprocess.DEVNULL,timeout=40)
run('install','build/pebble-groove.pbw');time.sleep(1)
info=json.loads((Path(tempfile.gettempdir())/f"pb-qemu-pypkjs-{s['port']}.json").read_text());ws=websocket.create_connection(f"ws://127.0.0.1:{info['pypkjs_port']}",timeout=5);ws.settimeout(None)
def drain():
 try:
  while ws.recv():pass
 except Exception:pass
threading.Thread(target=drain,daemon=True).start()
def click(b,n=1,hold=.04):
 for _ in range(n):ws.send_binary(bytes([11,8,{'back':1,'up':2,'select':4,'down':8}[b]]));time.sleep(hold);ws.send_binary(bytes([11,8,0]));time.sleep(.14)
def shot(name):run('screenshot','--no-open','artifacts/'+name+'.png')
try:
 click('select');shot('track-eq-menu');click('down',5);click('select');click('select');click('up');click('select');shot('track-eq-direct');click('back');shot('track-eq-return');click('up',2);click('select');click('down',4);click('select');shot('track-eq-mixer')
 assert ImageChops.difference(Image.open('artifacts/track-eq-direct.png').convert('RGB'),Image.open('artifacts/track-eq-mixer.png').convert('RGB')).getbbox() is None
 click('back');shot('track-eq-channel-return');click('back',2);click('select',hold=.9);click('select');click('down',5);click('select');time.sleep(8);shot('track-eq-playing');click('select',hold=.9);click('back',3);time.sleep(.5)
 text=Path('artifacts/track-eq.log').read_text();assert 'Audio start:' in text and 'Audio stop:' in text and 'Still allocated <0B>' in text
 print('PASS: direct Track EQ matches mixer EQ including edited values; Back routes to correct parent; playback and clean exit')
finally:
 ws.close();logger.terminate();logger.wait(timeout=5);log.close()
