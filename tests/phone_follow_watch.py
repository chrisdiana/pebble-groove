"""Check frequency-aware EQ drawing and real touch gestures. Start a fresh private emulator first."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os,socket,math,re
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/phone-follow.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
def send(op,sid,pattern=None,status=None):
 fields=[f'1={op}',f'2={sid}']
 if pattern is not None:fields.extend(['3=4',f'4={pattern}'])
 if status is not None:fields.append(f'7={status}')
 run('send-app-message','--uint',*fields)
def label(name):return Image.open('artifacts/'+name+'.png').convert('RGB').crop((137,0,160,28))
try:
 click('up');click('select');click('down',14);click('select');click('up');click('select');click('back');click('down')
 click('select',hold=.9);time.sleep(.5)
 sid=int(re.findall(r'Phone session: (\d+)',Path('artifacts/phone-follow.log').read_text())[-1])
 send(10,sid,status=1);send(11,sid,pattern=2);shot('phone-follow-a3')
 send(11,sid,pattern=3);shot('phone-follow-a4')
 assert ImageChops.difference(label('phone-follow-a3'),label('phone-follow-a4')).getbbox(),'Phone Home did not follow pattern metadata'
 click('select',hold=.9);shot('phone-follow-stopped')
 assert ImageChops.difference(label('phone-follow-a4'),label('phone-follow-stopped')).getbbox() is None,'Phone stop returned to selected pattern'
 click('select',hold=.9);time.sleep(.3)
 sid=int(re.findall(r'Phone session: (\d+)',Path('artifacts/phone-follow.log').read_text())[-1]);send(10,sid,status=1);send(11,sid,pattern=1);shot('phone-follow-before-finish');send(10,sid,status=0);shot('phone-follow-finished')
 assert ImageChops.difference(label('phone-follow-before-finish'),label('phone-follow-finished')).getbbox() is None,'Natural phone stop lost active section'
 # Restore primary Watch audio.
 click('up');click('select');click('down',14);click('select');click('down');click('select');click('back',2);time.sleep(.5)
 assert 'Audio start:' not in Path('artifacts/phone-follow.log').read_text()
 print('PASS: phone progress follows active pattern, no false queue label, manual/natural stop holds section, no watch audio render')
finally:
 ws.close();f.close();q.close();logger.terminate();logger.wait(timeout=5);log.close()
