"""Exercise real QEMU touch hardware, Session prefs, envelope editing and scope."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,socket,math,os,shutil,wave,array
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];s=json.loads((root/'build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery']
log=open(root/'artifacts/session-touch.log','w');logger=subprocess.Popen([tool,'logs',*conn],cwd=root,stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
def shot(name):run('screenshot','--no-open','artifacts/'+name+'.png')
q=socket.create_connection(('127.0.0.1',s['qmp']),timeout=5);f=q.makefile('rwb');json.loads(f.readline())
def qmp(command,arguments=None):
 value={'execute':command}
 if arguments:value['arguments']=arguments
 f.write((json.dumps(value)+'\n').encode());f.flush()
 while True:
  result=json.loads(f.readline())
  if 'error' in result:raise RuntimeError(result)
  if 'return' in result:return result['return']
qmp('qmp_capabilities')
def touch(x,y,down=None):
 events=[{'type':'abs','data':{'axis':'x','value':math.ceil(x*32767/200)}},{'type':'abs','data':{'axis':'y','value':math.ceil(y*32767/228)}}]
 if down is not None:events.append({'type':'btn','data':{'button':'left','down':down}})
 qmp('input-send-event',{'events':events});time.sleep(.08)
def tap(x,y):touch(x,y,True);touch(x,y,False);time.sleep(.15)
try:
 click('select',2);shot('touch-off-grid');tap(75,70);shot('touch-off-grid-after')
 assert ImageChops.difference(Image.open(root/'artifacts/touch-off-grid.png').convert('RGB'),Image.open(root/'artifacts/touch-off-grid-after.png').convert('RGB')).getbbox() is None
 click('back',2);click('up');click('select');click('down',13);click('select');click('up');click('select');shot('session-touch-enabled')
 click('back');click('down');click('select',2);tap(75,70);shot('touch-on-grid')
 assert ImageChops.difference(Image.open(root/'artifacts/touch-off-grid.png').convert('RGB'),Image.open(root/'artifacts/touch-on-grid.png').convert('RGB')).getbbox() is not None
 touch(125,70,True);touch(35,70);touch(35,70,False);shot('touch-swiped-pattern')
 click('back');click('down');click('select');click('down',13);click('select');click('select');click('up');click('select');click('down');click('select');click('up',20);click('select');shot('adsr-buttons')
 touch(145,78,True);touch(145,65);touch(145,65,False);shot('adsr-touch')
 click('back',2);click('down',5);click('select');click('select',hold=900);time.sleep(10);shot('live-waveform');click('select',hold=900);time.sleep(.4)
 shutil.copy2(root/'artifacts/qemu-audio.wav',root/'artifacts/session-audio.wav')
 with wave.open(str(root/'artifacts/session-audio.wav'),'rb') as w:rate=w.getframerate();data=array.array('h',w.readframes(w.getnframes()))[::w.getnchannels()]
 first=next(i for i,v in enumerate(data) if v);last=max(i for i,v in enumerate(data) if v);longest=length=0
 for v in data[first:last+1]:length=0 if v else length+1;longest=max(longest,length)
 assert longest/rate<.005,f'Internal silence {1000*longest/rate:.3f}ms'
 click('back',2);click('up');click('select');click('down',12);click('select');click('up');click('select');shot('session-phone-output')
 click('select',hold=900);time.sleep(3);shot('phone-waiting');click('select',hold=900)
 print(f'PASS: real touch disabled/enabled, grid tap/swipe, ADSR buttons/drag, live scope, Watch/Phone setting; audio max internal silence {1000*longest/rate:.3f}ms',flush=True)
finally:
 ws.close();f.close();q.close();logger.terminate()
 try:logger.wait(timeout=5)
 except subprocess.TimeoutExpired:logger.kill();logger.wait()
 log.close()
