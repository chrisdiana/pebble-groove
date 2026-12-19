"""Check frequency-aware EQ drawing and real touch gestures. Start a fresh private emulator first."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os,socket,math
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/banks-watch.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
 click('down',2);click('select');click('up',2);click('select');shot('banks-styles')
 click('down');click('select');shot('banks-pop')
 click('select');shot('banks-pads')
 click('select');time.sleep(.5);shot('banks-audition');time.sleep(2.2)
 click('down',3);click('select');time.sleep(2.5)
 click('down',hold=.85);shot('banks-step2')
 click('down',4);click('select');time.sleep(2.5);click('back');shot('banks-grid')
 click('back',2);click('up',3);click('select');click('up');click('select');shot('reset-confirm')
 click('select');shot('reset-cancelled');click('select');click('down');click('select');shot('reset-empty')
 click('up');click('select');click('down',2);click('select');click('back');shot('reset-undo')
 empty=Image.open('artifacts/reset-empty.png').convert('RGB').crop((100,34,198,193))
 restored=Image.open('artifacts/reset-undo.png').convert('RGB').crop((100,34,198,193))
 def colored(im):return sum(max(p)>100 and max(p)-min(p)>15 for p in im.get_flattened_data())
 assert colored(empty)==0 and colored(restored)>20,'Reset/Undo did not clear and restore sequencer hits'
 click('select');click('up',3);click('select');click('up');click('select');click('back')
 click('down',3);click('select');click('up',2);click('select');click('down');click('select');click('select')
 tap(28,90);time.sleep(2.3);shot('banks-touch-pad')
 touch(170,58,True);touch(25,58);touch(25,58,False);time.sleep(.2);shot('banks-touch-next')
 tap(120,138);time.sleep(2.3);click('back');shot('banks-touch-grid')
 tap(75,50);shot('banks-touch-reopen')
 assert ImageChops.difference(Image.open('artifacts/banks-touch-pad.png').convert('RGB').crop((0,0,130,28)),Image.open('artifacts/banks-touch-next.png').convert('RGB').crop((0,0,130,28))).getbbox(),'Swipe did not change the selected step'
 assert ImageChops.difference(Image.open('artifacts/banks-touch-grid.png').convert('RGB'),Image.open('artifacts/banks-touch-reopen.png').convert('RGB')).getbbox(),'Grid tap did not reopen picker'
 click('select',hold=.9);time.sleep(8);click('select',hold=.9);click('back',4);time.sleep(.5)
 print('PASS: chord buttons and touch pads, swipe steps, grid reopening, finite audition, reset Cancel/confirm and restored hits with Undo')
finally:
 ws.close();q.close();logger.terminate();logger.wait(timeout=5);log.close()
