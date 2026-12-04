"""Exercise master level/EQ/compressor and track EQ during eight-track playback."""
from pathlib import Path
import subprocess,json,time,os,shutil
from PIL import Image
root=Path(__file__).resolve().parents[1];state=json.loads((root/'build/emulator.json').read_text())
pebble=str(Path.home()/'.local/bin/pebble');connection=['--qemu',f"127.0.0.1:{state['port']}",'--pypkjs','--platform','emery']
log=open(root/'artifacts/master.log','w');logger=subprocess.Popen([pebble,'logs',*connection],cwd=root,stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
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
        assert mask(a)==mask(b),f'Values differ: {one}/{two} y={y}'
try:
    run('install','build/pebble-groove.pbw');shot('overview')
    click('up',2);click('select');click('up');shot('mixer-master');click('select')
    click('select',hold=650);click('select');click('down',15);click('select');shot('master')
    click('down');click('select');click('select');click('up',4);click('select')
    click('down');click('select');click('down',3);click('select')
    click('down');click('select');click('up',5);click('select');shot('master-eq')
    click('back');click('down');click('select');click('select');click('up',25);click('select')
    click('down');click('select');click('down',20);click('select')
    click('down');click('select');click('up',5);click('select');shot('master-compressor')
    click('back',2);shot('master-meter');click('down');click('select');click('down',4);click('select')
    click('select');click('up',6);click('select');click('down');click('select');click('down',2);click('select')
    click('down');click('select');click('up',3);click('select');shot('track-eq')
    click('select',hold=650);click('back',4)
    shutil.copyfile(root/'artifacts/qemu-audio.wav',root/'artifacts/master-audio.wav')
    run('install','build/pebble-groove.pbw');click('up',2);click('select');click('up');click('select');shot('persisted-master')
    same('master','persisted-master',[56])
    click('down');click('select');click('down',2);shot('persisted-master-eq');same('master-eq','persisted-master-eq',[56,79,102])
    click('back');click('down');click('select');click('down',2);shot('persisted-master-compressor');same('master-compressor','persisted-master-compressor',[56,79,102])
    click('back',2);click('down');click('select');click('down',4);click('select');click('down',2);shot('persisted-track-eq');same('track-eq','persisted-track-eq',[56,79,102])
    click('back',4)
    print('PASS: live master level/EQ/compressor, track EQ, return navigation and restart persistence',flush=True)
finally:
    logger.terminate()
    try:logger.wait(timeout=5)
    except subprocess.TimeoutExpired:logger.kill();logger.wait()
    log.close()
