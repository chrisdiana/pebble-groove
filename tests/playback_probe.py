"""Capture final playback on a prepared private eight-engine song."""
from pathlib import Path
import subprocess,json,time,os,wave,array,shutil,sys
root=Path(__file__).resolve().parents[1];s=json.loads((root/'build/emulator.json').read_text());tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{s['port']}",'--pypkjs','--platform','emery']
log=open(root/'artifacts/playback.log','w');logger=subprocess.Popen([tool,'logs',*conn],cwd=root,stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'});time.sleep(1)
def run(*args):
    r=subprocess.run([tool,*args,*conn],cwd=root,capture_output=True,text=True,timeout=40)
    if r.returncode:raise RuntimeError(r.stdout+r.stderr)
    if args[0]=='install':time.sleep(1)
def click(button,hold=40):run('emu-button','click',button,'--duration',str(hold))
try:
    run('install','build/pebble-groove.pbw');click('select',650)
    solo='--solo' in sys.argv
    if solo:
        click('up');click('up');click('select');click('select')
        click('down');click('down');click('select');click('back')
    time.sleep(20)
    if not solo:click('up');click('up');click('select')
    run('screenshot','--no-open','artifacts/stress-mixer.png');click('select',650);time.sleep(.3) # Let QEMU finalize the RIFF header.
    shutil.copyfile(root/'artifacts/qemu-audio.wav',root/'artifacts/stress-audio.wav')
    with wave.open(str(root/'artifacts/stress-audio.wav'),'rb') as f:rate=f.getframerate();data=array.array('h',f.readframes(f.getnframes()))[::f.getnchannels()]
    first=next(i for i,v in enumerate(data) if v);last=next(i for i in range(len(data)-1,-1,-1) if data[i]);longest=run_length=0
    for v in data[first:last+1]:run_length=0 if v else run_length+1;longest=max(longest,run_length)
    assert longest/rate<.005,f'Internal zero run {1000*longest/rate:.2f} ms'
    print(f'PASS: captured playback (solo={solo}), startup priming, no internal silence gaps >5ms (max {1000*longest/rate:.3f}ms)',flush=True)
    click('back');click('back')
finally:
    logger.terminate()
    try:logger.wait(timeout=5)
    except subprocess.TimeoutExpired:logger.kill();logger.wait()
    log.close()
