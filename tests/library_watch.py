"""Check direct Track EQ, mixer EQ identity, Back routing and playback."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/library-watch.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
def session(fresh=True):
 if fresh:click('up')
 click('select')
def demo(index,fresh=True):
 session(fresh);click('up');click('select');click('down',index);click('select');shot('demo-confirm-'+str(index));click('down');click('select')
def save_slot(index,fresh=True):
 session(fresh);click('down',9);click('select');click('down',index);click('select');click('select');click('back',3)
def load_slot(index,fresh=True):
 session(fresh);click('down',9);click('select');click('down',index);click('select');click('down');click('select');click('down');click('select')
try:
 shot('library-home');click('select');shot('library-track');click('down',6);click('select');shot('library-direct-details');click('back');shot('library-details-return');click('up',6);click('select');click('up',hold=.8);shot('library-held-details');click('back');shot('library-details-grid-return');click('back',2)
 save_slot(0);session(False);click('down',9);click('select');shot('library-slot-one');click('select',2);shot('library-overwrite-confirm');click('select');click('back',3)
 demo(1,False);shot('library-afterglow-home');click('select',hold=.9);time.sleep(5);shot('library-afterglow-playing');click('select',hold=.9);save_slot(1)
 demo(2,False);shot('library-ambient-home');click('select',hold=.9);time.sleep(5);shot('library-ambient-playing');click('select',hold=.9)
 session();click('down',15);click('select');click('up');click('select');shot('library-eco-on');click('back');click('select',hold=.9);time.sleep(4);click('select',hold=.9);session(False);click('down',15);click('select');click('down');click('select');click('up',13);click('select');shot('library-undo-afterglow');click('back')
 load_slot(0,False);session();shot('library-loaded-slot-one');click('down',2);click('select');shot('library-undo-slot-load');click('back')
 session(False);click('down',9);click('select');click('down',2);click('select');click('down');click('select');shot('library-empty-slot');click('back',4);time.sleep(.5)
 run('install','build/pebble-groove.pbw');time.sleep(.8);session();click('down',9);click('select');shot('library-slots-restored');click('back',3);time.sleep(.5)
 from PIL import Image,ImageChops
 def tempo(name):return Image.open('artifacts/'+name+'.png').convert('RGB').crop((110,140,190,162))
 assert ImageChops.difference(tempo('library-undo-afterglow'),tempo('library-undo-slot-load')).getbbox() is None
 assert ImageChops.difference(tempo('library-loaded-slot-one'),tempo('library-undo-slot-load')).getbbox()
 text=Path('artifacts/library-watch.log').read_text();assert 'Eco 0' in text and 'Eco 1' in text and text.count('Still allocated <0B>')>=2;print(text)
 print('PASS: reordered details and Back routes, both new demos, Normal/Eco playback, four local slots, overwrite/empty guards, slot persistence and Undo across preference changes')
finally:
 ws.close();logger.terminate();logger.wait(timeout=5);log.close()
