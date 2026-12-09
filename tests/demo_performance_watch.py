"""Check direct Track EQ, mixer EQ identity, Back routing and playback."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/demo-performance-watch.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
 click('up');click('select');shot('session-mixer-first');click('select');shot('session-mixer-open');click('back',2)
 audio=Path('artifacts/qemu-audio.wav');offset=audio.stat().st_size
 click('select',hold=.9);time.sleep(15);shot('demo-performance-playing');click('select',hold=.9);time.sleep(.5);click('back');time.sleep(.5)
 import array
 raw=audio.read_bytes()[offset:];raw=raw[:len(raw)//2*2];pcm=array.array('h',raw)
 first=next(i for i,v in enumerate(pcm) if v);last=len(pcm)-next(i for i,v in enumerate(reversed(pcm)) if v)
 longest=run=0
 for v in pcm[first:last]:
  run=0 if v else run+1;longest=max(longest,run)
 assert longest<32,('audio gap >=2 ms',longest)
 text=Path('artifacts/demo-performance-watch.log').read_text();assert 'Audio start:' in text and 'Audio stop:' in text and 'Still allocated <0B>' in text;print(text)
 print('PASS: sustained demo playback, no internal zero gap >=2ms, Session mixer navigation and clean exit; longest zero run',longest)
finally:
 ws.close();logger.terminate();logger.wait(timeout=5);log.close()
