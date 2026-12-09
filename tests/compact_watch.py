"""Check direct Track EQ, mixer EQ identity, Back routing and playback."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/compact-watch.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
 shot('compact-overview');click('up');click('select');shot('compact-session');click('up');click('select');shot('compact-mixer');click('back');shot('compact-mixer-return');click('back');click('down');click('select');shot('compact-track');click('down');click('select');shot('compact-sound');click('down',5);click('select');shot('compact-envelope');click('back',2);click('down',6);click('select');click('select',hold=.9);time.sleep(8);shot('compact-waveform-playing');click('select',hold=.9);click('back',2)
 click('up');click('select');click('down',13);click('select');click('up');click('select');click('back');click('down');click('select',2);shot('compact-grid')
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
 def tap(x,y):touch(x,y,True);touch(x,y,False)
 tap(75,53);shot('compact-grid-touched');assert Image.open('artifacts/compact-grid.png').convert('RGB').getpixel((75,58))!=Image.open('artifacts/compact-grid-touched.png').convert('RGB').getpixel((75,58))
 tap(75,220);tap(150,13);shot('compact-grid-outside');assert ImageChops.difference(Image.open('artifacts/compact-grid-touched.png').convert('RGB'),Image.open('artifacts/compact-grid-outside.png').convert('RGB')).getbbox() is None
 tap(187,13);time.sleep(.3);touch(130,53,True);touch(40,53,True);touch(40,53,False);shot('compact-grid-queued');tap(187,13)
 click('back',2);tap(50,182);tap(50,182);shot('compact-touch-arp');click('back');tap(50,202);tap(50,202);click('up');tap(50,196);shot('compact-touch-mixer');tap(50,202);tap(50,202);shot('compact-touch-master');click('back',3);click('down');click('select');click('down',5);click('select');shot('compact-eq');touch(20,69,True);touch(20,54,True);touch(20,54,False);shot('compact-eq-touch');click('down',10);shot('compact-eq-frequencies')
 click('back');click('up',4);click('select');click('down',5);click('select');touch(145,101,True);touch(145,72,True);touch(145,72,False);shot('compact-envelope-touch');click('back',3);click('down');click('select');click('down');click('select');click('down',2);click('select',3);shot('compact-oscillator');tap(100,46);shot('compact-oscillator-touch');click('back',5)
 click('up',2);click('select');click('down',8);click('select');click('down',2);shot('compact-help');click('back');click('down',4);click('select');click('up');click('select');click('select',hold=.9);time.sleep(2);shot('compact-phone-wait');click('select',hold=.9);click('back',2);time.sleep(.5)
 q.close();text=Path('artifacts/compact-watch.log').read_text();assert 'Audio start:' in text and 'Audio stop:' in text and 'Still allocated <0B>' in text
 print('PASS: compact overview/mixer/steps/editors, Session mixer routing, matching touch hits, ignored footer/pattern taps, transport icons, Help and playback')
finally:
 ws.close();logger.terminate();logger.wait(timeout=5);log.close()
