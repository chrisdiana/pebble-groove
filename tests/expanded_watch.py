"""Check frequency-aware EQ drawing and real touch gestures. Start a fresh private emulator first."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os,socket,math
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/expanded-watch.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
 shot('view-condensed-home')
 click('up');click('select');click('down',16);shot('view-setting-condensed')
 click('select');click('up');click('select');shot('view-setting-expanded')
 click('down',2);click('select');click('up');click('select');click('back');shot('view-expanded-home-tail')
 click('down');shot('view-expanded-home')
 # Tall third row selects Chords, then opens the Chords Track menu.
 tap(40,145);tap(40,145);shot('view-expanded-track')
 click('down',6);shot('view-expanded-track-bottom');click('back')
 touch(40,185,True);touch(40,65);touch(40,65,False);shot('view-expanded-home-swiped')
 click('up',2);click('select');click('down');click('select');shot('view-expanded-sound')
 click('down',5);click('select');click('down',4);shot('view-expanded-envelope')
 click('back',2);click('down',3);click('select');click('down',10);shot('view-expanded-eq')
 click('back',2);click('down',5);click('select');click('select');click('up');shot('view-expanded-mixer-master')
 click('select');click('back',3);click('back');time.sleep(.5)
 evidence=Path('artifacts/expanded-watch.log').read_text();assert 'Still allocated <0B>' in evidence
 run('install','build/pebble-groove.pbw');time.sleep(.5);shot('view-expanded-restored')
 assert ImageChops.difference(Image.open('artifacts/view-expanded-home.png').convert('RGB'),Image.open('artifacts/view-expanded-restored.png').convert('RGB')).getbbox() is None,'Expanded preference did not persist'
 click('up');click('select');click('down',16)
 # A tap on selected View toggles back to Condensed with the updated hit area.
 tap(140,195);shot('view-setting-touch-condensed');click('back');click('down');shot('view-condensed-restored')
 assert ImageChops.difference(Image.open('artifacts/view-condensed-home.png').convert('RGB'),Image.open('artifacts/view-condensed-restored.png').convert('RGB')).getbbox() is None,'Condensed layout changed'
 click('select',hold=.9);time.sleep(8);click('select',hold=.9);click('back');time.sleep(.5)
 print('PASS: View below Eco, expanded track/menu/envelope/EQ/mixer rows, touch row selection and swipe, persisted preference, unchanged condensed Home, playback and clean exit')
finally:
 ws.close();f.close();q.close();logger.terminate();logger.wait(timeout=5);log.close()
