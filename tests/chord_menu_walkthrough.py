"""Verify conditional Chords note editing and menu return paths in private QEMU."""
from pathlib import Path
import subprocess,json,time,websocket,threading,tempfile
root=Path(__file__).resolve().parents[1];state=json.loads((root/'build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{state['port']}",'--pypkjs','--platform','emery']
def run(*args):subprocess.run([tool,*args,*conn],cwd=root,check=True,stdout=subprocess.DEVNULL,timeout=40)
run('install','build/pebble-groove.pbw');time.sleep(1)
info=json.loads((Path(tempfile.gettempdir())/f"pb-qemu-pypkjs-{state['port']}.json").read_text());ws=websocket.create_connection(f"ws://127.0.0.1:{info['pypkjs_port']}",timeout=5);ws.settimeout(None)
def drain():
 try:
  while ws.recv():pass
 except Exception:pass
threading.Thread(target=drain,daemon=True).start()
def click(button,count=1,hold=40):
 for _ in range(count):
  ws.send_binary(bytes([11,8,{'back':1,'up':2,'select':4,'down':8}[button]]));time.sleep(hold/1000);ws.send_binary(bytes([11,8,0]));time.sleep(.18)
def shot(name):run('screenshot','--no-open','artifacts/'+name+'.png')
click('down',2);click('select');click('select');click('up',hold=900);shot('chord-note-menu')
click('down');click('select');click('up');click('select');shot('chord-note-major')
click('down',6);click('select');shot('chord-note-locks');click('back');shot('chord-note-locks-return')
click('back',2);click('down');click('select');click('down',9);shot('chord-sound-menu')
click('select');shot('chord-osc-menu');click('back');click('down',5);click('select');click('down',5);shot('chord-voicing-menu')
click('down');click('select');click('back');shot('chord-voicing-return')
click('back',3);click('up',2);click('select');click('select');click('up',hold=900);shot('lead-note-menu');ws.close()
print('Captured Chord quality edit, locks/oscillator/voicing return paths, and ordinary Lead note menu.')
