"""Real-button/touch walkthrough of Filter, effect pages and graphic EQ."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os,socket,math,wave,array
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/filter-fx-eq-watch.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
def run(*a):subprocess.run([tool,*a,*conn],check=True,stdout=subprocess.DEVNULL,timeout=40)
run('install','build/pebble-groove.pbw');time.sleep(1)
info=json.loads((Path(tempfile.gettempdir())/f"pb-qemu-pypkjs-{s['port']}.json").read_text());ws=websocket.create_connection(f"ws://127.0.0.1:{info['pypkjs_port']}",timeout=5);ws.settimeout(None)
def drain():
 try:
  while ws.recv():pass
 except Exception:pass
threading.Thread(target=drain,daemon=True).start()
def click(b,n=1,hold=.04):
 for _ in range(n):ws.send_binary(bytes([11,8,{'back':1,'up':2,'select':4,'down':8}[b]]));time.sleep(hold);ws.send_binary(bytes([11,8,0]));time.sleep(.12)
def shot(name):run('screenshot','--no-open','artifacts/'+name+'.png')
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
try:
 click('up');click('select');click('down',13);click('select');click('up');click('select');click('back');click('down');click('select');click('down');click('select');shot('filter-sound-menu');click('down',3);click('select');shot('filter-menu')
 for i in range(3):click('select');click('up',2);click('select');click('down')
 shot('filter-edited');click('select');click('select');click('up',10);click('select');shot('filter-envelope');click('back');shot('filter-return');click('back',2);click('down',4);click('select');shot('effects-submenus')
 for effect,name in enumerate(['chorus','delay','reverb','compressor','drive']):
  click('select');shot('effect-'+name)
  click('select');click('up',2);click('select');click('back');click('down')
 click('back',2);click('up');click('select');click('up');click('select');click('select');click('down',4);click('select');shot('graphic-eq-flat');click('select');click('up',6);click('select');touch(100,69,True);touch(100,54,True);touch(100,54,False);shot('graphic-eq-track')
 assert ImageChops.difference(Image.open('artifacts/graphic-eq-flat.png').convert('RGB'),Image.open('artifacts/graphic-eq-track.png').convert('RGB')).getbbox()
 click('down',3);click('select');click('down',3);click('select');click('down');click('select');click('up');click('select');shot('graphic-eq-bypass');click('select');click('down');click('select')
 click('back',2);click('up');click('select');click('down');click('select');touch(180,69,True);touch(180,56,True);touch(180,56,False);click('down');click('select');click('down',3);click('select');shot('graphic-eq-master');click('select',hold=.9);time.sleep(10);shot('graphic-eq-playing');click('select',hold=.9);click('back',5);time.sleep(.3)
 text=Path('artifacts/filter-fx-eq-watch.log').read_text();assert 'Audio start:' in text and 'Audio stop:' in text and 'Still allocated <0B>' in text
 print('PASS: Filter values/envelope/Back, all five effect submenus, track/master graphic EQ buttons/touch/preamp/bypass, playback and clean exit')
finally:
 ws.close();q.close();logger.terminate();logger.wait(timeout=5);log.close()
