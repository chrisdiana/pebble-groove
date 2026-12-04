"""Exercise Analog3, FM4 and two per-track LFOs, including restart persistence."""
from pathlib import Path
import subprocess,json,time,os,shutil
from PIL import Image
root=Path(__file__).resolve().parents[1];state=json.loads((root/'build/emulator.json').read_text())
pebble=str(Path.home()/'.local/bin/pebble');connection=['--qemu',f"127.0.0.1:{state['port']}",'--pypkjs','--platform','emery']
log=open(root/'artifacts/synthesis.log','w');logger=subprocess.Popen([pebble,'logs',*connection],cwd=root,stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
def run(*args):
    r=subprocess.run([pebble,*args,*connection],cwd=root,capture_output=True,text=True,timeout=40)
    if r.returncode:raise RuntimeError(r.stdout+r.stderr)
    if args[0]=='install':time.sleep(1)
def click(button,count=1,hold=40):run('emu-button','click',button,'--duration',str(hold),'--repeat',str(count),'--interval','180')
def shot(name):run('screenshot','--no-open',f'artifacts/{name}.png');print('Captured',name,flush=True)
def same(one,two,rows):
    a=Image.open(root/f'artifacts/{one}.png').convert('RGB');b=Image.open(root/f'artifacts/{two}.png').convert('RGB')
    for y in rows:
        box=(109,y,190,y+22)
        def mask(image):
            p=image.crop(box);return [max(p.getpixel((x,y)))>180 for y in range(p.height) for x in range(p.width)]
        assert mask(a)==mask(b),f'Values differ: {one}/{two} row {y}'
try:
    run('install','build/pebble-groove.pbw');shot('overview')
    click('select');click('down');click('select');click('select');click('up',10);click('select');shot('fm4-sound')
    click('up',2);click('select');click('select');click('up');click('select') # Pairs -> Branch.
    click('down');click('select');click('up',8);click('select');click('down',4);click('select')
    click('select');click('up');click('select');click('down');click('select');click('up',5);click('select')
    click('down');click('select');click('up',5);click('select');shot('operator4')
    click('back');shot('fm-routing');click('back');click('down');click('select');click('select')
    click('select');click('up',5);click('select');click('down');click('select');click('up');click('select')
    click('down');click('select');click('up',20);click('select');click('down');click('select');click('up');click('select')
    click('down');click('select');click('up',3);click('select');click('down');click('select');click('up');click('select');shot('lead-lfo1')
    click('back');click('down');click('select');click('down');click('select');click('up',3);click('select')
    click('down');click('select');click('up',15);click('select');click('down');click('select');click('up',2);click('select');shot('lead-lfo2')
    click('back');shot('lfo-list');click('select',hold=650)
    click('back',3);click('down');click('select');click('down');click('select')
    click('select');click('down',10);click('up',8);click('select');shot('analog-sound')
    click('up',3);click('select');click('down');click('select')
    click('select');click('up');click('select');click('down');click('select');click('down');click('select')
    click('down');click('select');click('down',5);click('select');click('down');click('select');click('down',5);click('select')
    click('down');click('select');click('down',10);click('select');shot('oscillator2')
    click('back');click('down');click('select');click('select');click('down',2);click('select')
    click('down',3);click('select');click('up',5);click('select');click('back');shot('oscillators')
    click('back');click('down',2);click('select');click('select');click('down');click('select');click('up');click('select')
    click('down');click('select');click('up',20);click('select');click('down');click('select');click('up',4);click('select');shot('bass-lfo1')
    click('back');click('down');click('select');click('down',2);click('select');click('up',15);click('select')
    click('down');click('select');click('up',2);click('select');click('down');click('select');click('up',5);click('select');shot('bass-lfo2')
    click('select',hold=650);click('back',5);shutil.copyfile(root/'artifacts/qemu-audio.wav',root/'artifacts/synthesis-audio.wav')
    run('install','build/pebble-groove.pbw');click('select');click('down');click('select');click('up',2);click('select');click('down',5);click('select');click('down',2);shot('persisted-operator4');same('operator4','persisted-operator4',[56,79,102])
    click('back',2);click('down');click('select');click('select');click('down',5);shot('persisted-lead-lfo1');same('lead-lfo1','persisted-lead-lfo1',[56+23*n for n in range(6)])
    click('back');click('down');click('select');click('down',3);shot('persisted-lead-lfo2');same('lead-lfo2','persisted-lead-lfo2',[56+23*n for n in range(6)])
    click('back',4);click('down');click('select');click('down');click('select');click('up',3);click('select');click('down');click('select');click('down',4);shot('persisted-oscillator2');same('oscillator2','persisted-oscillator2',[56+23*n for n in range(5)])
    click('back',2);click('down',2);click('select');click('select');click('down',3);shot('persisted-bass-lfo1');same('bass-lfo1','persisted-bass-lfo1',[56+23*n for n in range(6)])
    click('back');click('down');click('select');click('down',4);shot('persisted-bass-lfo2');same('bass-lfo2','persisted-bass-lfo2',[56+23*n for n in range(6)])
    click('back',5)
    print('PASS: Analog3/FM4 editors, independent oscillators/operators, dual free/synced LFOs and restart persistence',flush=True)
finally:
    logger.terminate()
    try:logger.wait(timeout=5)
    except subprocess.TimeoutExpired:logger.kill();logger.wait()
    log.close()
