"""Check frequency-aware EQ drawing and real touch gestures. Start a fresh private emulator first."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os,socket,math
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/eq-graph.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
 click('select');click('down',4);click('select')
 click('select');click('up',4);click('select');click('down',7);click('select');click('down',8);click('select');shot('eq-graph-before')
 click('select');click('up');click('select');shot('eq-graph-after')
 before=Image.open('artifacts/eq-graph-before.png').convert('RGB').crop((15,36,185,106))
 after=Image.open('artifacts/eq-graph-after.png').convert('RGB').crop((15,36,185,106))
 assert ImageChops.difference(before,after).getbbox(), 'EQ graph does not move when frequency changes'
 # Graph is unchanged by a gesture while app touch is disabled.
 touch(50,98,True);touch(130,98);touch(130,98,False);shot('eq-touch-disabled')
 assert ImageChops.difference(after,Image.open('artifacts/eq-touch-disabled.png').convert('RGB').crop((15,36,185,106))).getbbox() is None
 click('back',2);click('up');click('select');click('down',17);click('select');click('up');click('select');click('back');click('down');click('select');click('down',4);click('select')
 shot('eq-touch-before')
 touch(45,56,True);touch(45,44);touch(45,44,False);shot('eq-touch-gain')
 before_gain=Image.open('artifacts/eq-touch-before.png').convert('RGB').crop((15,36,185,106))
 gain=Image.open('artifacts/eq-touch-gain.png').convert('RGB').crop((15,36,185,106))
 assert ImageChops.difference(before_gain,gain).getbbox(), 'Touch gain did not change graph'
 # A horizontal gain-dot gesture moves frequency without changing its gain.
 touch(32,44,True);touch(58,44);touch(58,44,False);shot('eq-dot-horizontal')
 horizontal=Image.open('artifacts/eq-dot-horizontal.png').convert('RGB')
 assert ImageChops.difference(Image.open('artifacts/eq-touch-gain.png').convert('RGB').crop((15,36,185,90)),horizontal.crop((15,36,185,90))).getbbox(), 'Horizontal gain-dot drag did not move curve'
 assert ImageChops.difference(Image.open('artifacts/eq-touch-gain.png').convert('RGB').crop((6,110,194,127)),horizontal.crop((6,110,194,127))).getbbox() is None, 'Horizontal drag changed gain'
 def dot_left(im):return min(x for x in range(16,184) for y in range(38,90) if all(c>200 for c in im.getpixel((x,y))))
 assert dot_left(horizontal)>dot_left(Image.open('artifacts/eq-touch-gain.png').convert('RGB')), 'Selected gain dot did not move right'
 # Locate actual first split marker; the starting frequency depends on saved state.
 im=Image.open('artifacts/eq-dot-horizontal.png').convert('RGB')
 marker=min(x for x in range(17,183) if im.getpixel((x,98))[1]>100 and im.getpixel((x,98))[2]>100)
 touch(marker+3,98,True);touch(20,98);touch(20,98,False);shot('eq-touch-frequency')
 im_after=Image.open('artifacts/eq-touch-frequency.png').convert('RGB')
 marker_after=min(x for x in range(17,183) if im_after.getpixel((x,98))[1]>100 and im_after.getpixel((x,98))[2]>100)
 assert marker_after<marker, 'Split marker did not move left'
 moved=Image.open('artifacts/eq-touch-frequency.png').convert('RGB').crop((15,36,185,106))
 assert ImageChops.difference(gain,moved).getbbox(), 'Touch frequency did not move graph'
 click('back',2);click('up');click('select');click('select');click('up');click('select');click('down');click('select');shot('eq-touch-master-before')
 touch(45,64,True);touch(45,48);touch(45,48,False);shot('eq-touch-master-after')
 assert ImageChops.difference(Image.open('artifacts/eq-touch-master-before.png').convert('RGB').crop((15,36,185,106)),Image.open('artifacts/eq-touch-master-after.png').convert('RGB').crop((15,36,185,106))).getbbox(), 'Master EQ touch failed'
 click('select',hold=.9);time.sleep(5);click('select',hold=.9);click('back',5);time.sleep(.5)
 evidence=Path('artifacts/eq-graph.log').read_text()
 assert 'Audio start:' in evidence and 'Audio stop:' in evidence and 'Still allocated <0B>' in evidence
 print('PASS: frequency edits move graph, disabled touch is inert, real QMP track two-axis gain-dot/frequency and master gain touch, playback and clean exit')
finally:
 ws.close();f.close();q.close();logger.terminate();logger.wait(timeout=5);log.close()
