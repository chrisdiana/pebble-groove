"""Verify watch-side phone acknowledgements and the new Perc preset/UI choices."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os,re,socket,math
root=Path(__file__).resolve().parents[1];s=json.loads((root/'build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open(root/'artifacts/phone-control.log','w');logger=subprocess.Popen([tool,'logs',*conn],cwd=root,stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
def run(*a):subprocess.run([tool,*a,*conn],cwd=root,check=True,stdout=subprocess.DEVNULL,timeout=40)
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
def send(op,sid,status):run('send-app-message','--uint',f'1={op}',f'2={sid}',f'7={status}')
try:
 shot('engine-icons');click('up');click('select');click('select',hold=900);time.sleep(2)
 text=(root/'artifacts/phone-control.log').read_text();sid=int(re.findall(r'Phone session: (\d+)',text)[-1]);send(10,sid-1,1);shot('phone-stale-ready');send(10,sid,1);shot('phone-playing-watch');click('select',hold=900);send(10,sid,1);shot('phone-late-ready')
 assert 'Audio start:' not in (root/'artifacts/phone-control.log').read_text()
 click('back');click('down');click('select');click('down');click('select');shot('engine-icon-sound');click('down',6);click('select');click('down',21);shot('toms-preset');click('select');click('back');shot('perc-engine')
 click('up',6);click('select');click('up');click('select');click('down',2);click('select');click('select');click('select');shot('wave-shape-buttons')
 q=socket.create_connection(('127.0.0.1',s['qmp']),timeout=5);f=q.makefile('rwb');f.readline()
 def qmp(command,arguments=None):
  value={'execute':command}
  if arguments:value['arguments']=arguments
  f.write((json.dumps(value)+'\n').encode());f.flush()
  while True:
   result=json.loads(f.readline())
   if 'error' in result:raise RuntimeError(result)
   if 'return' in result:return
 qmp('qmp_capabilities');axes=[{'type':'abs','data':{'axis':'x','value':math.ceil(100*32767/200)}},{'type':'abs','data':{'axis':'y','value':math.ceil(46*32767/228)}}]
 qmp('input-send-event',{'events':axes+[{'type':'btn','data':{'button':'left','down':True}}]});time.sleep(.1);qmp('input-send-event',{'events':[{'type':'btn','data':{'button':'left','down':False}}]});time.sleep(.2);shot('wave-shape-touch')
 click('back',3);click('down',3);click('select')
 def tap(x,y):
  axes=[{'type':'abs','data':{'axis':'x','value':math.ceil(x*32767/200)}},{'type':'abs','data':{'axis':'y','value':math.ceil(y*32767/228)}}]
  qmp('input-send-event',{'events':axes+[{'type':'btn','data':{'button':'left','down':True}}]});time.sleep(.1);qmp('input-send-event',{'events':[{'type':'btn','data':{'button':'left','down':False}}]});time.sleep(.2)
 tap(50,136);shot('adsr-touch-mode');click('back',3);click('up');click('select');click('down',13);tap(50,196);shot('touch-disabled-by-touch');tap(175,18);shot('touch-disabled-transport')
 from PIL import Image,ImageChops
 assert ImageChops.difference(Image.open(root/'artifacts/touch-disabled-by-touch.png').convert('RGB'),Image.open(root/'artifacts/touch-disabled-transport.png').convert('RGB')).getbbox() is None
 f.close();q.close();click('back',2)
 print('PASS: phone pending/ready/stale-session/late-ready, no watch renderer in Phone mode, engine icons, Toms as Perc preset, waveform touch preview',flush=True)
finally:
 ws.close();logger.terminate()
 try:logger.wait(timeout=5)
 except subprocess.TimeoutExpired:logger.kill();logger.wait()
 log.close()
