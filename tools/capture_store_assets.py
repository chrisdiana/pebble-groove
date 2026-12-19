#!/usr/bin/env python3
"""Capture the release PBW in a fresh private emulator; never uploads anything.
Run tests/start_emulator.py --fresh first. Requires the Pebble SDK Python.
"""
from pathlib import Path
import json,subprocess,time,tempfile,os,threading,socket,math
import websocket
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
def main():
    os.chdir(ROOT);state=json.loads(Path('build/emulator.json').read_text())
    tool=str(Path.home()/'.local/bin/pebble');conn=['--qemu',f"127.0.0.1:{state['port']}",'--pypkjs','--platform','emery']
    out=ROOT/'screenshots';out.mkdir(exist_ok=True)
    log=open(ROOT/'artifacts/store-emulator.log','w')
    logger=subprocess.Popen([tool,'logs',*conn],stdout=log,stderr=subprocess.STDOUT,env={**os.environ,'PYTHONUNBUFFERED':'1'})
    ws=None;q=None;f=None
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
        q=socket.create_connection(('127.0.0.1',state['qmp']),timeout=5);f=q.makefile('rwb');json.loads(f.readline())
        def qmp(command,arguments=None):
            value={'execute':command}
            if arguments:value['arguments']=arguments
            f.write((json.dumps(value)+'\n').encode());f.flush()
            while True:
                result=json.loads(f.readline())
                if 'error' in result:raise RuntimeError(result)
                if 'return' in result:return result['return']
        qmp('qmp_capabilities')
        def touch(x,y,down=None):
            events=[{'type':'abs','data':{'axis':'x','value':math.ceil(x*32767/200)}},{'type':'abs','data':{'axis':'y','value':math.ceil(y*32767/228)}}]
            if down is not None:events.append({'type':'btn','data':{'button':'left','down':down}})
            qmp('input-send-event',{'events':events});time.sleep(.08)
        frames=[];durations=[]
        def frame(name,delay=1200):
            shot(name);frames.append(Image.open(out/name).convert('RGB'));durations.append(delay)
        click('up');click('select');click('up',2);click('select');click('down');click('select');click('down');click('select')
        click('select',hold=.9);time.sleep(1);frame('emery_overview.png',1000)
        frame('overview-live.png',600)
        time.sleep(4.7);frame('emery_song_follow.png',1200)
        click('select',2);frame('emery_steps.png');click('down');frame('steps-live.png',700)
        click('back');click('down',5);click('select');time.sleep(.7)
        for attempt in range(12):
            shot('emery_waveform.png');wave=Image.open(out/'emery_waveform.png').convert('RGB');pixels=wave.load()
            activity=sum(1 for y in range(62,202) if abs(y-132)>2 for x in range(10,190) if pixels[x,y][0]<150 and pixels[x,y][1]>180 and pixels[x,y][2]>180)
            if activity>=40:break
            time.sleep(.17)
        else:raise AssertionError('No active waveform captured')
        frames.append(wave);durations.append(1200)
        click('select',hold=.9);click('back');click('up',4);click('select');frame('emery_sound.png')
        click('down',5);click('select');frame('emery_envelope.png')
        click('back');click('down');click('select');click('down',39);click('select');frame('emery_presets.png')
        click('back',2);click('down',2);click('select');frame('emery_effects.png');click('back',2);click('select',hold=.9);time.sleep(.5);click('up');click('select');click('select');frame('emery_mixer.png')
        click('select',hold=.9);click('select');click('down',4);click('select')
        for index,gain in enumerate([5,-4,3,-2,4,-3]):
            click('select');click('up' if gain>0 else 'down',abs(gain));click('select')
            if index<5:click('down')
        frame('eq-before-touch.png',1000)
        # Enable touch, then demonstrate two-axis gain-dot and crossover gestures.
        click('back',3);click('down',18);click('select');click('up');click('select');click('back');click('down');click('select');click('down',4);click('select')
        touch(47,54,True);touch(65,46);touch(65,46,False);frame('emery_eq_dot_drag.png',1400)
        touch(104,98,True);touch(79,98);touch(79,98,False);frame('emery_eq_frequency.png',1400)
        touch(47,46,True);touch(47,46,False);frame('emery_eq.png',1600)
        click('back',2);click('up');click('select');click('down',18);click('select');click('down');click('select');click('down');click('select');click('down');frame('emery_demos.png')
        click('back');click('up',10);click('select');click('select');click('select');click('back');frame('emery_slots.png')
        click('back',2);shot('emery_session_home.png')
        click('select');click('down',16);click('select');click('up');click('select');click('back');click('down');frame('emery_expanded_home.png')
        click('select',hold=.9);time.sleep(.5);frame('emery_expanded_playing.png');click('select',hold=.9)
        click('select');frame('emery_expanded_menu.png');click('back');click('up');click('select');click('down',16);click('select');click('down');click('select');click('down');frame('emery_pattern_sounds.png');click('back',2);time.sleep(.5)
        frames[0].save(out/'emery_overview.gif',save_all=True,append_images=frames[1:],duration=durations,loop=0,disposal=2)
        for name in ['overview-live.png','steps-live.png','eq-before-touch.png']:(out/name).unlink()
        print('PASS: feature-tour GIF covers playback, steps, waveform, Sound, envelope, presets, Effects, mixer, two-axis EQ touch/frequency changes, demos, song slots and expanded views')
    finally:
        if ws:ws.close()
        if f:f.close()
        if q:q.close()
        logger.terminate();logger.wait(timeout=10);log.close()
if __name__=='__main__':main()
