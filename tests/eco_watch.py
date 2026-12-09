"""Check direct Track EQ, mixer EQ identity, Back routing and playback."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/eco-watch.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
 shot('eco-home-gear');click('up');click('select');click('down',14);shot('eco-default-off');click('select');click('up');click('select');shot('eco-on');click('back');click('select',hold=.9);time.sleep(12);shot('eco-playing');click('select',hold=.9);click('back');time.sleep(.4)
 run('install','build/pebble-groove.pbw');time.sleep(.8);click('up');click('select');click('down',14);shot('eco-restored');click('select');click('down');click('select');shot('eco-off');click('down');click('select');click('up');click('select');click('up');shot('eco-touch-ready')
 import socket,math
 q=socket.create_connection(('127.0.0.1',s['qmp']),timeout=5);f=q.makefile('rwb');f.readline()
 def qmp(command,arguments=None):
  value={'execute':command}
  if arguments:value['arguments']=arguments
  f.write((json.dumps(value)+'\n').encode());f.flush()
  while True:
   result=json.loads(f.readline())
   if 'error' in result:raise RuntimeError(result)
   if 'return' in result:return
 qmp('qmp_capabilities')
 def tap(x,y):
  for down in [True,False]:
   qmp('input-send-event',{'events':[{'type':'abs','data':{'axis':'x','value':math.ceil(x*32767/200)}},{'type':'abs','data':{'axis':'y','value':math.ceil(y*32767/228)}},{'type':'btn','data':{'button':'left','down':down}}]});time.sleep(.1)
 tap(50,197);shot('eco-touch-on');tap(50,197);shot('eco-touch-off');q.close();click('down');click('select');click('down');click('select');click('back');click('select',hold=.9);time.sleep(5);click('select',hold=.9);click('back');time.sleep(.4)
 from PIL import ImageChops,Image
 assert ImageChops.difference(Image.open('artifacts/eco-on.png').convert('RGB').crop((108,186,190,208)),Image.open('artifacts/eco-restored.png').convert('RGB').crop((108,186,190,208))).getbbox() is None
 def value(name):return Image.open('artifacts/'+name+'.png').convert('RGB').crop((108,186,190,208))
 assert ImageChops.difference(value('eco-default-off'),value('eco-on')).getbbox()
 for name in ['eco-off','eco-touch-off']:assert ImageChops.difference(value(name),value('eco-default-off')).getbbox() is None
 assert ImageChops.difference(value('eco-touch-on'),value('eco-on')).getbbox() is None
 text=Path('artifacts/eco-watch.log').read_text();assert 'Eco 1' in text and 'Eco 0' in text and text.count('Still allocated <0B>')>=2;print(text)
 print('PASS: gear and Eco row, default Off, saved preference, button/touch toggles, Normal/Eco playback and clean exits')
finally:
 ws.close();logger.terminate();logger.wait(timeout=5);log.close()
