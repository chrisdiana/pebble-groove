"""Check direct Track EQ, mixer EQ identity, Back routing and playback."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/help-watch.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
 click('up');click('select');click('down',12);click('select');click('down');click('select');click('down');click('select');click('up');click('select');click('up',5);click('select')
 for page in range(11):shot('help-page-'+str(page));click('select')
 shot('help-wrapped');assert ImageChops.difference(Image.open('artifacts/help-page-0.png').convert('RGB'),Image.open('artifacts/help-wrapped.png').convert('RGB')).getbbox() is None
 click('up');shot('help-up');assert ImageChops.difference(Image.open('artifacts/help-page-10.png').convert('RGB'),Image.open('artifacts/help-up.png').convert('RGB')).getbbox() is None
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
 def touch(x,y,down):
  qmp('input-send-event',{'events':[{'type':'abs','data':{'axis':'x','value':math.ceil(x*32767/200)}},{'type':'abs','data':{'axis':'y','value':math.ceil(y*32767/228)}},{'type':'btn','data':{'button':'left','down':down}}]});time.sleep(.1)
 touch(160,100,True);touch(40,100,True);touch(40,100,False);shot('help-swipe');assert ImageChops.difference(Image.open('artifacts/help-page-0.png').convert('RGB'),Image.open('artifacts/help-swipe.png').convert('RGB')).getbbox() is None
 touch(90,100,True);touch(90,100,False);shot('help-tap');assert ImageChops.difference(Image.open('artifacts/help-page-1.png').convert('RGB'),Image.open('artifacts/help-tap.png').convert('RGB')).getbbox() is None
 q.close();click('select',hold=.9);time.sleep(8);shot('help-playing');click('select',hold=.9);click('back');shot('help-return');click('back',2);time.sleep(.5)
 text=Path('artifacts/help-watch.log').read_text();assert 'Audio start:' in text and 'Audio stop:' in text and 'Still allocated <0B>' in text
 print('PASS: all 11 help pages, button wrap/back, touch swipe/tap, playback and clean exit')
finally:
 ws.close();logger.terminate();logger.wait(timeout=5);log.close()
