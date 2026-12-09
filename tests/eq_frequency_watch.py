"""Check crossover editing, direct/mixer identity, master EQ and saved frequencies."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/eq-frequency.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
 click('select');click('down',5);click('select');click('select');click('up',6);click('select');click('down',7);shot('eq-frequency-default')
 for split in range(4):
  click('select');click('up');click('select')
  if split<3:click('down')
 shot('eq-frequency-track');click('back');click('up',2);click('select');click('down',4);click('select');click('down',10);shot('eq-frequency-mixer')
 assert ImageChops.difference(Image.open('artifacts/eq-frequency-track.png').convert('RGB'),Image.open('artifacts/eq-frequency-mixer.png').convert('RGB')).getbbox() is None
 click('back',3);click('up');click('select');click('up');click('select');click('up');click('select');click('down');click('select');click('down',10);click('select');click('down');click('select');shot('eq-frequency-master');click('down');click('select');click('up',3);click('select');click('select',hold=.9);time.sleep(8);shot('eq-frequency-playing');click('select',hold=.9);click('back',5);time.sleep(.5)
 text=Path('artifacts/eq-frequency.log').read_text();assert 'Audio start:' in text and 'Audio stop:' in text and 'Still allocated <0B>' in text
 run('install','build/pebble-groove.pbw');time.sleep(1);click('select');click('down',5);click('select');click('down',10);shot('eq-frequency-restored')
 assert ImageChops.difference(Image.open('artifacts/eq-frequency-track.png').convert('RGB'),Image.open('artifacts/eq-frequency-restored.png').convert('RGB')).getbbox() is None
 click('back',3)
 print('PASS: four crossover edits, shared direct/mixer EQ, master frequency controls, playback, saved frequencies restored and clean exit')
finally:
 ws.close();logger.terminate();logger.wait(timeout=5);log.close()
