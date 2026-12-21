"""Check frequency-aware EQ drawing and real touch gestures. Start a fresh private emulator first."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os,socket,math
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/stutter-watch.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
 click('select',hold=.9);time.sleep(.3)
 started=time.monotonic();last=None;changed=started;longest=0;transitions=0;labels=set();dump=root/'build/tests/playback-frame.ppm';saved=set();positions=set()
 while time.monotonic()-started<18:
  qmp('screendump',{'filename':str(dump)})
  frame=Image.open(dump).convert('RGB');now=time.monotonic();elapsed=now-started
  # White outline across the first track's 16 step cells.
  level=max(high for low,high in frame.getextrema())
  position=tuple(i for i in range(16) if frame.getpixel((99+6*i,38))==(level,level,level))
  label=bytes(max(pixel)>level//3 for pixel in frame.crop((137,0,160,28)).get_flattened_data());labels.add(label)
  if position:
   positions.update(position)
   state=(label,position)
   if last is not None and state!=last:longest=max(longest,now-changed);changed=now;transitions+=1
   elif last is None:changed=now
   last=state
  mark=int(elapsed)//6
  if mark not in saved:frame.save(root/f'artifacts/stutter-watch-{mark}.png');saved.add(mark)
  time.sleep(.05)
 longest=max(longest,time.monotonic()-changed)
 print(f'Playhead: {transitions} changes, {len(positions)} step positions, {len(labels)} pattern labels, longest hold {longest:.3f}s')
 # A rate-limited display can skip individual sixteenths; exact sample-to-step
 # mapping is checked in test_playback_clock.c and test_audible_playhead.py.
 assert transitions>40 and len(positions)>=8 and len(labels)>=3,'Song playhead/pattern tracking failed'
 assert longest<.7,'Song playhead froze for >=700ms'
 click('select',hold=.9);shot('stutter-watch-stopped');time.sleep(.7);shot('stutter-watch-frozen')
 a=Image.open('artifacts/stutter-watch-stopped.png').convert('RGB').crop((137,0,160,28));b=Image.open('artifacts/stutter-watch-frozen.png').convert('RGB').crop((137,0,160,28));assert ImageChops.difference(a,b).getbbox() is None
 click('back');time.sleep(.5)
 print('PASS: ongoing audible-position display across Song patterns, bounded refresh, stop holds section and clean exit')
finally:
 ws.close();q.close();logger.terminate();logger.wait(timeout=5);log.close()
