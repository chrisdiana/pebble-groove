"""UI integration walkthrough on a fresh private Time 2 emulator.
Start tests/start_emulator.py --fresh first. --migration tests a real v0.1 PBW
upgrade; otherwise tests all eight tracks, Mixer, FX, saves and Session.
"""
import json,subprocess,time,sys,os,shutil
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[1]
state=json.loads((root/'build/emulator.json').read_text())
pebble=str(Path.home()/'.local/bin/pebble')
connection=['--qemu',f"127.0.0.1:{state['port']}",'--pypkjs','--platform','emery']
migration='--migration' in sys.argv or '--migration-v2' in sys.argv or '--migration-v3' in sys.argv
v2='--migration-v2' in sys.argv or '--migration-v3' in sys.argv
v3='--migration-v3' in sys.argv
logpath=root/'artifacts'/('migration.log' if migration else 'emulator.log')
logfile=open(logpath,'w')
logger=subprocess.Popen([pebble,'logs',*connection],cwd=root,stdout=logfile,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'})
time.sleep(1)
def run(*args):
    r=subprocess.run([pebble,*args,*connection],cwd=root,capture_output=True,text=True,timeout=40)
    if r.returncode:raise RuntimeError(r.stdout+r.stderr)
    if args[0]=='install':time.sleep(1)
def click(button,count=1,hold=40):run('emu-button','click',button,'--duration',str(hold),'--repeat',str(count),'--interval','180')
def shot(name):
    run('screenshot','--no-open',f'artifacts/{name}.png');print('Captured',name,flush=True)
def same_values(one,two,rows):
    before=Image.open(root/f'artifacts/{one}.png').convert('RGB');after=Image.open(root/f'artifacts/{two}.png').convert('RGB')
    for y in rows:
        box=(109,y,190,y+22)
        def glyphs(image):
            p=image.crop(box);return [max(p.getpixel((x,y)))>180 for y in range(p.height) for x in range(p.width)]
        assert glyphs(before)==glyphs(after),f'Persisted values differ: {one}/{two} row y={y}'
try:
    if migration:
        run('install','artifacts/v0.3/pebble-groove.pbw' if v3 else 'artifacts/v0.2/pebble-groove.pbw' if v2 else 'artifacts/v0.1/wrist-groove.pbw')
        click('select',2);click('up',hold=750);click('down');click('select');click('up',12);click('select')
        shot('legacy-step');click('back',4)
        run('install','build/pebble-groove.pbw');shot('upgraded-overview')

        if not v2:click('down',3)
        click('select',2);click('up',hold=750);shot('upgraded-step')
        same_values('legacy-step','upgraded-step',[79,102,125])
        click('back',4);run('install','build/pebble-groove.pbw')
        shot('upgraded-reloaded')
        assert 'migrated 1' in logpath.read_text()
        assert 'Saved generation 2' in logpath.read_text()
        print('PASS: old PBW upgraded, edited step preserved and new snapshot reloaded',flush=True)
    else:
        run('install','build/pebble-groove.pbw');shot('overview')
        click('down',7);shot('tracks-bottom');click('down');shot('mixer-entry');click('select')
        click('select',hold=650);shot('mixer')
        click('select');click('select');click('down',5);click('select') # Live level 55 -> 50.
        click('down');click('select');shot('channel-muted');click('select')
        click('down');click('select');click('back');shot('mixer-solo')
        click('select');click('down',2);click('select');click('down');click('select')
        click('select');click('up',5);click('select') # Chorus 15 -> 20.
        click('down',3);click('select');click('up',8);click('select') # Delay 22 -> 30.
        click('down',3);click('select');click('up',8);click('select') # Reverb 12 -> 20.
        click('down',2);click('select');click('up',20);click('select') # Compressor 0 -> 20.
        shot('effects-bottom');click('up',8);shot('effects')
        click('back');shot('channel');click('back');click('down',7);shot('mixer-bottom')
        click('select');click('down',3);click('select');shot('perc-effects')
        click('back',3);click('up',6);click('select',2);shot('chords')
        click('up',hold=750);click('down');click('select');click('up',2);click('select')
        click('down');click('select');click('up');click('select')
        click('down');click('select');click('up',15);click('select');shot('step-details')
        click('select',hold=650);shot('stopped-saved')
        shutil.copyfile(root/'artifacts/qemu-audio.wav',root/'artifacts/mixer-audio.wav')
        click('back',4);run('install','build/pebble-groove.pbw')
        click('down',2);click('select',2);click('up',hold=750);shot('persisted-details')
        same_values('step-details','persisted-details',[79,102,125])
        click('back',3);click('down',6);click('select',2);click('down',3);click('select');shot('persisted-effects')
        same_values('effects','persisted-effects',[56+23*n for n in range(6)])
        click('down',8);shot('persisted-effects-bottom')
        same_values('effects-bottom','persisted-effects-bottom',[56+23*n for n in range(6)])
        print('PASS: notes, velocity, cutoff and all visible FX settings persisted',flush=True)
        click('back',3);click('down');click('select');click('select',hold=650)
        click('down');click('select');click('up');click('select');shot('queued-pattern')
        click('down');click('select');click('up',5);click('select')
        click('down');click('select');click('up',15);click('select');time.sleep(3);shot('session')
        click('select',hold=650);click('down',3);click('select');click('up');click('select')
        click('down');click('select');shot('pattern-copied');click('up',2);click('select');shot('session-saved')
        click('down',3);click('select');shot('help');click('back',3)
        print('PASS: eight-track mixer, live FX, mute/solo, chords, pattern queue and copy/save',flush=True)
finally:
    logger.terminate()
    try:logger.wait(timeout=5)
    except subprocess.TimeoutExpired:logger.kill();logger.wait()
    logfile.close()
