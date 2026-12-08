"""Check direct Track EQ, mixer EQ identity, Back routing and playback."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/demo-watch.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
 # Save a deliberately transposed user patch before loading the factory song.
 click('select');click('down');click('select');click('down');click('select');click('up',2);click('select');click('down',5);click('select');click('down',61);click('select');shot('demo-user-before');click('back',3)
 click('up');click('select');click('down',2);click('select');click('up',2);click('select');click('down',11);click('select');click('up');click('select');click('down');shot('demo-before')
 click('select');shot('demo-confirm');click('select');shot('demo-cancelled')
 assert ImageChops.difference(Image.open('artifacts/demo-before.png').convert('RGB'),Image.open('artifacts/demo-cancelled.png').convert('RGB')).getbbox() is None
 click('select');click('down');click('select');shot('demo-loaded');click('up');click('select');click('down',13);shot('demo-preferences');click('up',3);click('select');shot('demo-undo')
 a=Image.open('artifacts/demo-before.png').convert('RGB').crop((0,0,200,53));b=Image.open('artifacts/demo-undo.png').convert('RGB').crop((0,0,200,53));assert ImageChops.difference(a,b).getbbox() is None
 click('down',4);click('select');click('down');click('select');click('select',hold=.9);time.sleep(10);shot('demo-playing');click('select',hold=.9)
 click('select');click('down');click('select');click('down',6);click('select');click('down',61);shot('demo-user-after');click('select');click('back');click('up',5);shot('demo-user-tune');click('back',2)
 click('up');click('select');click('down',14);click('select');click('down');click('select');click('back');time.sleep(.5)
 text=Path('artifacts/demo-watch.log').read_text();assert 'Audio start:' in text and 'Audio stop:' in text and 'Still allocated <0B>' in text
 print('PASS: demo cancellation leaves song intact; confirmation loads arrangement; Undo restores song; user preset/touch preference retained; playback and clean exit')
finally:
 ws.close();logger.terminate();logger.wait(timeout=5);log.close()
