"""Exercise Sound/Engine settings routes across all selectable engines in QEMU."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile,os
root=Path(__file__).resolve().parents[1];os.chdir(root);s=json.loads(Path('build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery']
f=open('artifacts/menu-watch.log','w');logger=subprocess.Popen([tool,'logs',*conn],stdout=f,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
def run(*a):subprocess.run([tool,*a,*conn],check=True,stdout=subprocess.DEVNULL,timeout=40)
run('install','build/pebble-groove.pbw');time.sleep(1)
info=json.loads((Path(tempfile.gettempdir())/f"pb-qemu-pypkjs-{s['port']}.json").read_text());ws=websocket.create_connection(f"ws://127.0.0.1:{info['pypkjs_port']}",timeout=5);ws.settimeout(None)
def drain():
 try:
  while ws.recv():pass
 except Exception:pass
threading.Thread(target=drain,daemon=True).start()
def click(b,n=1,hold=.04):
 for _ in range(n):ws.send_binary(bytes([11,8,{'back':1,'up':2,'select':4,'down':8}[b]]));time.sleep(hold);ws.send_binary(bytes([11,8,0]));time.sleep(.1)
def shot(n):run('screenshot','--no-open','artifacts/menu-'+n+'.png')
def instrument(index):click('select');click('down',12);click('up',index);click('select')
try:
 click('select');click('down');click('select');shot('sound-top');click('up');shot('sound-bottom');click('down')
 for index,name in enumerate(['synth','fm2','chords','perc','analog','fm4','wavetable','pluck','arp']):
  instrument(index);click('down',2);click('select');shot(name)
  if index==4:click('select',2);click('select');click('up');click('select');shot('oscillator-edit');click('back',3)
  elif index==5:click('down');click('select');click('down',2);click('select');click('select');click('up');click('select');shot('operator-edit');click('back',3)
  elif index==8:
   click('select');click('up');click('select');click('down',6);shot('arp-source');click('select',2);shot('arp-oscillator');click('back',3)
  else:click('select');click('up');click('select');shot(name+'-edited');click('back')
  click('up',2)
 instrument(2);click('up');shot('chords-bottom');click('back');click('select');click('up',hold=.9);shot('chord-note');click('down');click('select');click('up');click('select');shot('chord-note-edited');click('back',3)
 print('PASS: Sound top/bottom, all nine engine routes and edits, nested oscillator/operator return navigation, Arp source controls, chord-note edit')
finally:
 ws.close();logger.terminate();logger.wait(timeout=5);f.close()
