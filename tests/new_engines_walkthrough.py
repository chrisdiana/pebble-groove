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
click('select');click('down');click('select');click('down',16);click('select') # Lead presets
click('down',12);shot('new-factory-presets');click('select') # Glass scan
click('back');click('up');click('select');shot('wavetable-editor') # Sound last row: Engine settings
click('down');edit(10);click('down');edit(10);shot('wavetable-edited')
click('back',3);click('down');click('select');click('down');click('select');click('up',2);click('select') # Bass presets
click('down',16);click('select');click('back');click('up');click('select');shot('pluck-editor')
click('down',3);edit(10);click('down');edit(-10);shot('pluck-edited')
click('back');click('up');click('select');click('down',18);click('select');shot('new-engine-user-preset')
click('select',hold=650);time.sleep(10);shot('new-engines-playing');click('select',hold=650)
click('back',3);click('up',2);click('select');click('up');click('select');click('select');time.sleep(4);shot('new-engine-backup')
ws.close()
print('Captured Wavetable/Pluck settings, presets, playback and backup for visual verification',flush=True)
