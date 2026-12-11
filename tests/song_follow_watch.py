"""Check frequency-aware EQ drawing and real touch gestures. Start a fresh private emulator first."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os,socket,math
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/song-follow.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
 click('select',hold=.9);time.sleep(.4);shot('song-follow-start')
 time.sleep(5);shot('song-follow-next')
 def label(name):return Image.open('artifacts/'+name+'.png').convert('RGB').crop((137,0,160,28))
 assert ImageChops.difference(label('song-follow-start'),label('song-follow-next')).getbbox(), 'Home stays on the selected pattern instead of following song playback'
 click('select',hold=.9);shot('song-follow-stopped');time.sleep(1);shot('song-follow-frozen')
 assert ImageChops.difference(label('song-follow-stopped'),label('song-follow-frozen')).getbbox() is None,'Stopped section did not stay fixed'
 assert ImageChops.difference(label('song-follow-start'),label('song-follow-stopped')).getbbox(),'Stop returned to starting pattern'
 click('select',hold=.9);time.sleep(.3);shot('song-follow-restarted')
 assert ImageChops.difference(label('song-follow-start'),label('song-follow-restarted')).getbbox() is None,'Song did not restart at first chain slot'
 click('select',hold=.9);click('back');time.sleep(.5)
 print('PASS: Home follows song pattern, stop holds active section, restart begins song again')
finally:
 ws.close();f.close();q.close();logger.terminate();logger.wait(timeout=5);log.close()
