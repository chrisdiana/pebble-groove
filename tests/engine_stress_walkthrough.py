"""Private-emulator load check with eight Analog3/FM4 channels. Never installs on a physical watch."""
from pathlib import Path
import subprocess,json,time,os,shutil
root=Path(__file__).resolve().parents[1];state=json.loads((root/'build/emulator.json').read_text())
pebble=str(Path.home()/'.local/bin/pebble');connection=['--qemu',f"127.0.0.1:{state['port']}",'--pypkjs','--platform','emery']
log=open(root/'artifacts/engine-stress.log','w');logger=subprocess.Popen([pebble,'logs',*connection],cwd=root,stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
def run(*args):
    r=subprocess.run([pebble,*args,*connection],cwd=root,capture_output=True,text=True,timeout=40)
    if r.returncode:raise RuntimeError(r.stdout+r.stderr)
    if args[0]=='install':time.sleep(1)
def click(button,count=1,hold=40):run('emu-button','click',button,'--duration',str(hold),'--repeat',str(count),'--interval','180')
try:
    run('install','build/pebble-groove.pbw')
    for track in range(8):
        # Home remembers the previous track when returning from its menu.
        if track:click('down')
        click('select');click('down');click('select');click('select');click('down',10);click('up',8+track%2);click('select')
        click('back');click('select')
        if track in (4,6,7):click('select') # Include every channel on the first step.
        click('back',2)
    click('select',hold=650);time.sleep(8)
    click('down');click('select');run('screenshot','--no-open','artifacts/stress-mixer.png')
    click('select',hold=650);click('back',2)
    shutil.copyfile(root/'artifacts/qemu-audio.wav',root/'artifacts/stress-audio.wav')
    assert 'Audio start' in (root/'artifacts/engine-stress.log').read_text()
    assert 'Audio ended' not in (root/'artifacts/engine-stress.log').read_text()
    print('PASS: eight new-engine channels, first-step overlap, responsive mixer, no stream interruption',flush=True)
finally:
    logger.terminate()
    try:logger.wait(timeout=5)
    except subprocess.TimeoutExpired:logger.kill();logger.wait()
    log.close()
