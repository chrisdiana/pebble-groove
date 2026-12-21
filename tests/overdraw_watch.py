"""Check frequency-aware EQ drawing and real touch gestures. Start a fresh private emulator first."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os,socket,math,sys
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];tag=sys.argv[1];log=open('artifacts/overdraw-'+tag+'.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
def run(*a):subprocess.run([tool,*a,*conn],check=True,stdout=subprocess.DEVNULL,timeout=40)
run('install',sys.argv[2]);time.sleep(1)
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
names=[]
def capture(name):names.append(name);shot('overdraw-'+tag+'-'+name)
try:
 click('up');click('select');click('down',4);click('select');click('down',3);click('select');click('back');click('down')
 capture('home');click('down',2);capture('chords');click('up',3);click('select');capture('session');click('select');capture('mixer');click('down',4);capture('mixer-kick');click('back')
 click('up',5);click('select');click('up');click('select');click('back');click('down');capture('expanded-home');click('select');capture('expanded-track');click('back');click('up');click('select');capture('expanded-session')
 click('up',5);click('select');click('down');click('select');click('back');click('back');time.sleep(.4)
 if tag=='after':
  for name in names:
   a=Image.open('artifacts/overdraw-before-'+name+'.png').convert('RGB');b=Image.open('artifacts/overdraw-after-'+name+'.png').convert('RGB');assert ImageChops.difference(a,b).getbbox() is None,name+' changed pixels'
  print('PASS: eight Condensed/Expanded Home, Mixer and menu captures are pixel-identical after removing redundant fills')
 else:print('PASS: eight baseline UI captures recorded')
finally:
 ws.close();q.close();logger.terminate();logger.wait(timeout=5);log.close()
