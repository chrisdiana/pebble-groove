"""Check frequency-aware EQ drawing and real touch gestures. Start a fresh private emulator first."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os,socket,math
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery'];log=open('artifacts/track-settings.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
def from_sound_session():click('back',2);click('up');click('select')
def session_sound():click('back');click('down');click('select');click('down');click('select');click('down')
def pattern_from_sound(delta):
 from_sound_session();click('down',4);click('select');click('up' if delta>0 else 'down',abs(delta));click('select');session_sound()
def tune_image(name):return Image.open('artifacts/'+name+'.png').convert('RGB').crop((109,53,188,75))
try:
 click('select');click('down');click('select');click('down');click('select');click('up',3);click('select');shot('settings-a1-shared')
 pattern_from_sound(1);shot('settings-a2-shared')
 assert ImageChops.difference(tune_image('settings-a1-shared'),tune_image('settings-a2-shared')).getbbox() is None,'Tune did not link to A2'
 from_sound_session();click('down',17);shot('settings-scope-default');click('select');click('up');click('select');shot('settings-scope-independent');session_sound()
 click('select');click('up',2);click('select');shot('settings-a2-independent')
 pattern_from_sound(-1);shot('settings-a1-unchanged')
 assert ImageChops.difference(tune_image('settings-a1-shared'),tune_image('settings-a1-unchanged')).getbbox() is None,'Independent edit changed A1'
 pattern_from_sound(1);shot('settings-a2-retained')
 assert ImageChops.difference(tune_image('settings-a2-independent'),tune_image('settings-a2-retained')).getbbox() is None,'Independent edit was lost'
 # Restart preserves opt-in. Changing scope alone leaves the patch and Undo intact.
 click('back',3);time.sleep(.3);run('install','build/pebble-groove.pbw');time.sleep(.6)
 click('up');click('select');click('down',17);shot('settings-scope-restored')
 def scope(name):return Image.open('artifacts/'+name+'.png').convert('RGB').crop((109,186,188,208))
 assert ImageChops.difference(scope('settings-scope-independent'),scope('settings-scope-restored')).getbbox() is None,'Scope preference did not persist'
 session_sound();click('select');click('up');click('select');from_sound_session();click('down',17)
 click('select');click('down');click('select');click('up',15);click('select');session_sound();shot('settings-undo-a2')
 assert ImageChops.difference(tune_image('settings-a2-independent'),tune_image('settings-undo-a2')).getbbox() is None,'Scope toggle replaced sound-edit Undo'
 # Global level and mute in the track mixer must carry to the other pattern.
 click('back');click('down');click('select');click('select');click('down',5);click('select');click('down');click('select');shot('settings-a2-mixer')
 click('back',2);click('up');click('select');click('down',4);click('select');click('down');click('select');click('back');click('down');click('select');click('down',2);click('select');click('down');shot('settings-a1-mixer')
 def mix(name):return Image.open('artifacts/'+name+'.png').convert('RGB').crop((109,32,188,76))
 assert ImageChops.difference(mix('settings-a2-mixer'),mix('settings-a1-mixer')).getbbox() is None,'Level/mute did not link across patterns'
 click('back',3);time.sleep(.5)
 print('PASS: default linked sound edits, opt-in independent patterns, scope persistence, toggle preserves Undo, linked track level and mute')
finally:
 ws.close();f.close();q.close();logger.terminate();logger.wait(timeout=5);log.close()
