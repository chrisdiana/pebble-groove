#!/usr/bin/env python3
"""Capture the release PBW in a fresh private emulator; never uploads anything.
Run tests/start_emulator.py --fresh first. Requires the Pebble SDK Python.
"""
from pathlib import Path
import json,subprocess,time,tempfile,os,threading
import websocket
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
def main():
    os.chdir(ROOT);state=json.loads(Path('build/emulator.json').read_text())
    tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{state['port']}",'--pypkjs','--platform','emery']
    out=ROOT/'screenshots';out.mkdir(exist_ok=True)
    log=open(ROOT/'artifacts/store-emulator.log','w')
    logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'})
    ws=None
    def run(*a):subprocess.run([tool,*a,*conn],check=True,stdout=subprocess.DEVNULL,timeout=45)
    def shot(name):run('screenshot','--no-open',str(out/name))
    try:
        time.sleep(1);run('install','build/pebble-groove.pbw');time.sleep(1)
        info=json.loads((Path(tempfile.gettempdir())/f"pb-qemu-pypkjs-{state['port']}.json").read_text())
        ws=websocket.create_connection(f"ws://127.0.0.1:{info['pypkjs_port']}",timeout=5);ws.settimeout(None)
        def drain():
            try:
                while ws.recv():pass
            except Exception:pass
        threading.Thread(target=drain,daemon=True).start()
        def click(b,n=1,hold=.04):
            for _ in range(n):
                ws.send_binary(bytes([11,8,{'back':1,'up':2,'select':4,'down':8}[b]]));time.sleep(hold)
                ws.send_binary(bytes([11,8,0]));time.sleep(.13)
        click('select',hold=.9);time.sleep(1);shot('emery_overview.png')
        frames=[]
        for i in range(4):
            shot(f'overview-frame-{i}.png');frames.append(Image.open(out/f'overview-frame-{i}.png').convert('RGB'));time.sleep(.2)
        frames[0].save(out/'emery_overview.gif',save_all=True,append_images=frames[1:],duration=500,loop=0)
        for i in range(4):(out/f'overview-frame-{i}.png').unlink()
        click('select',2);shot('emery_steps.png');click('back');click('down',6);click('select');time.sleep(1);shot('emery_waveform.png')
        click('select',hold=.9);click('back');click('down');click('select');click('down',6);click('select');click('down',39);click('select');time.sleep(2);shot('emery_presets.png')
        click('back');click('up');click('select');shot('emery_envelope.png')
        click('back',3);click('up');click('select');click('up');click('select');shot('emery_mixer.png')
        click('select');click('down',4);click('select');shot('emery_eq.png');click('back',5)
        print('Captured release overview animation, steps, waveform, presets, envelope and mixer')
    finally:
        if ws:ws.close()
        logger.terminate();logger.wait(timeout=10);log.close()
if __name__=='__main__':main()
