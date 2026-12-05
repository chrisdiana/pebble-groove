"""Upgrade the private emulator from v7 and exercise v8 synthesis controls."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os,shutil,wave,array
root=Path(__file__).resolve().parents[1];s=json.loads((root/'build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery']
f=open(root/'artifacts/timbre-playback.log','w');logger=subprocess.Popen([tool,'logs',*conn],cwd=root,stdout=f,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
def run(*args):subprocess.run([tool,*args,*conn],cwd=root,check=True,stdout=subprocess.DEVNULL,timeout=40)
def cli_click(b):run('emu-button','click',b,'--duration','40')
ws=None
try:
 run('install','releases/pebble-groove-0.8.5.pbw');time.sleep(1);cli_click('back');time.sleep(.4)
 run('install','build/pebble-groove.pbw');time.sleep(1)
 info=json.loads((Path(tempfile.gettempdir())/f"pb-qemu-pypkjs-{s['port']}.json").read_text());ws=websocket.create_connection(f"ws://127.0.0.1:{info['pypkjs_port']}",timeout=5);ws.settimeout(None)
 def drain():
  try:
   while ws.recv():pass
  except Exception:pass
 threading.Thread(target=drain,daemon=True).start()
 def click(b,count=1,hold=40):
  for _ in range(count):ws.send_binary(bytes([11,8,{'back':1,'up':2,'select':4,'down':8}[b]]));time.sleep(hold/1000);ws.send_binary(bytes([11,8,0]));time.sleep(.18)
 def shot(n):run('screenshot','--no-open','artifacts/'+n+'.png')
 def edit(n):click('select');click('up',n);click('select')
 click('down');click('select');click('down');click('select');click('down',10);click('select');shot('timbre-mixer-default')
 click('down',3);edit(30);click('down');edit(20);shot('timbre-mixer')
 click('back');click('down',8);edit(1);shot('timbre-filter')
 click('up',6);click('select');click('select');click('down',3);edit(11);click('up');edit(50);shot('timbre-noise-lfo')
 click('back');click('down');click('select');click('down',3);edit(9);click('up');edit(40);shot('timbre-osc3-lfo')
 click('select',hold=900);time.sleep(20);shot('timbre-playing');click('select',hold=900);time.sleep(.4)
 shutil.copy2(root/'artifacts/qemu-audio.wav',root/'artifacts/timbre-audio.wav')
 with wave.open(str(root/'artifacts/timbre-audio.wav'),'rb') as w:rate=w.getframerate();data=array.array('h',w.readframes(w.getnframes()))[::w.getnchannels()]
 first=next(i for i,v in enumerate(data) if v);last=max(i for i,v in enumerate(data) if v);longest=length=0
 for v in data[first:last+1]:length=0 if v else length+1;longest=max(longest,length)
 assert longest/rate<.005,f'Internal silence {1000*longest/rate:.3f}ms'
 text=(root/'artifacts/timbre-playback.log').read_text();assert 'migrated 1' in text
 print(f'PASS: old v7 save migrated, sub/noise/LP4 and two new LFO routes edited; longest internal silence {1000*longest/rate:.3f}ms',flush=True)
finally:
 if ws:ws.close()
 logger.terminate()
 try:logger.wait(timeout=5)
 except subprocess.TimeoutExpired:logger.kill();logger.wait()
 f.close()
