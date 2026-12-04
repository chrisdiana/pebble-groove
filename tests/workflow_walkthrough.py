"""Walk the v0.5 editors on the private Emery emulator."""
from pathlib import Path
import subprocess,json,time,websocket,threading
root=Path(__file__).resolve().parents[1];state=json.loads((root/'build/emulator.json').read_text());pebble=str(Path.home()/'.local/bin/pebble');connection=['--qemu',f"127.0.0.1:{state['port']}",'--pypkjs','--platform','emery']
def run(*args):
 r=subprocess.run([pebble,*args,*connection],cwd=root,capture_output=True,text=True,timeout=40)
 if r.returncode:raise RuntimeError(r.stdout+r.stderr)
ws=websocket.create_connection(f"ws://127.0.0.1:{json.loads((Path(__import__('tempfile').gettempdir())/('pb-qemu-pypkjs-'+str(state['port'])+'.json')).read_text())['pypkjs_port']}",timeout=5)
ws.settimeout(None)
def drain():
 try:
  while ws.recv():pass
 except Exception:pass
threading.Thread(target=drain,daemon=True).start()
def click(button,count=1,hold=40):
 for i in range(count):
  ws.send_binary(bytes([11,8,{'back':1,'up':2,'select':4,'down':8}[button]]));time.sleep(hold/1000);ws.send_binary(bytes([11,8,0]));time.sleep(.18)
def shot(name):run('screenshot','--no-open',f'artifacts/{name}.png');print('Captured',name,flush=True)
def edit(delta):click('select');click('up' if delta>0 else 'down',abs(delta));click('select')
run('install','build/pebble-groove.pbw');time.sleep(1)
click('select');click('down');click('select') # Lead sound
click('down',9);edit(24);shot('extended-chord-quality')
click('down',6);click('select') # Voice/chord
click('down');edit(4);click('down');edit(12);click('down',2);edit(1);shot('voice-chord')
click('down',2);edit(2);click('down');click('select');edit(1);shot('chord-voicing')
click('down');edit(4);click('down',7);edit(3);shot('custom-intervals')
click('back',2);click('down',13);click('select');edit(1);click('down',3);edit(10);click('down');edit(10);shot('amp-envelope')
click('back');click('down',14);click('select');edit(40);click('down',2);edit(-10);shot('filter-envelope')
click('back',2);click('down',2);click('select');click('down',4);edit(-25);click('down');edit(1);shot('step-gate-tie')
click('down');click('select');edit(1);click('down');edit(15);click('down',3);edit(1);click('down');edit(12);shot('step-locks')
click('back',3);click('down');click('select');click('up');click('select');shot('presets');click('down',12);click('select');shot('user-preset-saved')
click('back',3);click('up',2);click('select');click('up',3);click('select');shot('arrangement');click('down');edit(1);click('down');edit(3);click('down');click('select');edit(1);click('down');edit(1);shot('chain-slot')
click('back',2);click('up');click('select');shot('phone-backup');click('select');time.sleep(4);shot('backup-complete')
click('back',2);click('select',hold=650);time.sleep(12);shot('polyphonic-playback');click('select',hold=650);shot('workflow-saved')
print('Captured for visual verification: extended chords, voicing/custom editor, ADSR/filter envelope, gate/tie/locks, user presets, arrangement and phone export UI',flush=True)

ws.close()
