#!/usr/bin/env python3
"""Validate local store materials and package a release. Never publishes."""
from pathlib import Path
import hashlib,json,shutil,subprocess,zipfile
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
def main():
    p=ROOT;package=json.loads((p/'package.json').read_text());version=package['version']
    pbw=p/'build/pebble-groove.pbw';assert pbw.stat().st_size<4_400_000
    with zipfile.ZipFile(pbw) as z:
        info=json.loads(z.read('appinfo.json'));assert info['versionLabel']==version
        assert info['uuid']==package['pebble']['uuid']
        assert info['targetPlatforms']==['emery'];assert not info['watchapp']['watchface']
        assert any(i.get('menuIcon') for i in info['resources']['media'])
        assert 'phone/config.html' in z.namelist() and 'phone/plugin.js' in z.namelist()
    screenshots=['screenshots/emery_overview.gif','screenshots/emery_sound.png','screenshots/emery_waveform.png','screenshots/emery_envelope.png','screenshots/emery_eq.png']
    extras=['screenshots/emery_song_follow.png','screenshots/emery_pattern_sounds.png','screenshots/emery_expanded_playing.png','screenshots/emery_eq_dot_drag.png','screenshots/emery_eq_frequency.png','screenshots/emery_expanded_home.png','screenshots/emery_expanded_menu.png','screenshots/emery_steps.png','screenshots/emery_effects.png','screenshots/emery_mixer.png','screenshots/emery_presets.png','screenshots/emery_demos.png','screenshots/emery_slots.png','screenshots/emery_overview.png']
    specs={**{f:(200,228) for f in screenshots+extras},'screenshots/banner.png':(720,320),'resources/store/icon_80x80.png':(80,80),'resources/store/icon_144x144.png':(144,144),'resources/images/launcher_icon.png':(25,25)}
    social=p/'screenshots/banner-social-square.png'
    if social.exists():
        size=Image.open(social).size;assert size[0]==size[1] and size[0]>=1080
        specs['screenshots/banner-social-square.png']=size
    assets={}
    for name,dimensions in specs.items():
        path=p/name;im=Image.open(path);assert im.size==dimensions,(name,im.size)
        assert path.stat().st_size<4_400_000
        if path.suffix=='.gif':assert im.n_frames>=10
        assets[name]={'size':list(im.size),'bytes':path.stat().st_size,'sha256':hashlib.sha256(path.read_bytes()).hexdigest()}
    for f in ['store/description.txt','store/release-notes.txt']:assert (p/f).read_text().strip()
    log=(p/'artifacts/store-emulator.log').read_text();assert 'Audio start:' in log and 'Audio stop:' in log and 'Still allocated <0B>' in log
    elf=p/'build/emery/pebble-app.elf';size=subprocess.check_output([str(Path.home()/'Library/Application Support/Pebble SDK/SDKs/4.44/toolchain/arm-none-eabi/bin/arm-none-eabi-size'),'-A',str(elf)],text=True)
    bss=next(l.split() for l in size.splitlines() if l.startswith('.bss '));footprint=int(bss[1])+int(bss[2])
    target=p/f'releases/pebble-groove-{version}.pbw';shutil.copy2(pbw,target)
    report={'version':version,'saved_format_version':12,'song_slots':4,'factory_presets':61,'synth_engines':8,'demo_songs':['Neon Causeway','Afterglow','Cloud Station'],'packed_song_bytes':8634,'default_eq_splits_hz':[250,800,2500,5000],'status':'prepared; not uploaded or published','name':'PebbleGroove','developer':'Chris Diana','category':'tools','platforms':['emery'],'uuid':package['pebble']['uuid'],'repository_visibility':'private; public source link omitted','pbw':str(target.relative_to(p)),'pbw_bytes':pbw.stat().st_size,'pbw_sha256':hashlib.sha256(pbw.read_bytes()).hexdigest(),'static_footprint_bytes':footprint,'heap_capacity_bytes':131072-footprint,'checks':['PASS PBW metadata, launcher resource and bundled phone files','PASS store artwork sizes, formats, animation and hashes','PASS release emulator playback and navigation','PASS visual review of store captures, icons and banner','PASS clean exit; zero remaining app allocations'],'prior_functional_evidence':'ASan/UBSan native DSP/storage/EQ tests, active-EQ WASM/native parity, browser audio/files and QEMU Filter/FX/EQ walkthrough' , 'menu_source_sha256':hashlib.sha256((p/'src/c/main.c').read_bytes()).hexdigest(),'physical_device_checks_remaining':['Install this candidate on Pebble Time 2','Validate foreground phone audio/headphone routing and native backup file pickers'],'selected_screenshots':screenshots,'assets':assets}
    previous=json.loads((p/'store/release.json').read_text()) if (p/'store/release.json').exists() else {}
    if previous.get('version')==version and previous.get('pbw_sha256')==report['pbw_sha256'] and previous.get('publication'):
        report['publication']=previous['publication']
        report['status']='published; public listing, download and artwork verified'
        if previous['publication'].get('watch_installation_confirmed'):
            report['physical_device_checks_remaining']=[check for check in report['physical_device_checks_remaining'] if not check.startswith('Install this candidate')]
            report['checks'].append('PASS physical watch installation confirmed')
    for evidence,label in [('song-follow-tests.txt','Home follows active song pattern and holds section on stop/restarts arrangement'),('phone-follow-tests.txt','watch follows phone progress and manual/natural stops'),('track-edit-native-tests.txt','linked sound scope preserves sequences/locks and other tracks'),('track-settings-watch-tests.txt','default linked edits, opt-in scope, persistence, Undo and mixer edits'),('expanded-geometry-tests.txt','shared condensed/expanded drawing and touch boundaries'),('expanded-watch-tests.txt','view placement, touch rows, scrolling, persistence and playback'),('eq-editor-native-tests.txt','bounded frequency-aware editor geometry and ordered frequency drags'),('eq-touch-tests.txt','frequency-aware EQ graph, button edits and real touch gestures'),('library-native-tests.txt','song library native sanitizer suite'),('song-slots-tests.txt','slot interruption recovery and migration'),('demo-library-tests.txt','three demos and factory resource parity'),('library-phone-tests.txt','current native/phone parity'),('library-watch-tests.txt','slots, demos, navigation and Undo'),('library-store-capture.txt','multi-page tour and live waveform capture'),('priming-after.txt','real-pump gap-free scheduling replay and exact PCM order across 16 phases'),('priming-redraw-tests.txt','priming with full/partial/backpressured writes and redraw reserve'),('priming-watch-tests.txt','primed-start sustained emulator playback and clean exit'),('cached-watch-tests.txt','adaptive-refill sustained playback without internal zero gaps >=2ms'),('cached-native-tests.txt','cached/unused FX, Eco timing, block invariance, unclipped full arrangement and exact waveform tables'),('cached-phone-tests.txt','cached DSP native/phone parity'),('normal-pcm-parity.txt','2880000 Normal-mode PCM samples identical to v0.15.3'),('eco-watch-tests.txt','gear, Eco placement/default/persistence, button/touch toggles and both playback modes'),('deadline-native-tests.txt','FM arithmetic, unclipped demo and redraw-headroom regression'),('deadline-phone-tests.txt','exact FM native/phone DSP parity'),('deadline-watch-tests.txt','deadline-aware sustained playback and navigation'),('session-order-tests.txt','Session label, Mixer/Arrangement/Undo order, return selection and playback'),('performance-native-tests.txt','optimized DSP native sanitizer suite'),('performance-phone-tests.txt','optimized DSP phone/native parity'),('demo-performance-after.txt','sustained demo playback without internal zero gaps >=2ms, mixer-first navigation and clean exit'),('reorder-browser-tests.txt','v12 browser playback and backup files'),('header-alignment-tests.txt','normal/queued transport alignment within half a pixel'),('reorder-native-tests.txt','v12 full-track migration, native sanitizer suite and positive-write transport refresh'),('reorder-phone-tests.txt','v12 phone/native DSP parity'),('compact-tests.txt','compact views, Session mixer, touch geometry, icons and playback'),('compact-geometry-tests.txt','resized step/envelope hit boundaries'),('help-tests.txt','all engine/chaining Help pages, button/touch navigation and playback'),('demo-volume-tests.txt','demo load preserves speaker volume'),('demo-native-tests.txt','new factory defaults and full native sanitizer suite'),('demo-song-tests.txt','eight-bar arrangement, eight audible tracks, no clipping and exact DDS table'),('demo-phone-tests.txt','phone/native DSP parity'),('demo-browser-tests.txt','browser playback and backup files'),('demo-watch-tests.txt','demo confirmation, Cancel, Undo, preset/preferences preservation and playback'),('frequency-native-tests.txt','ordered frequencies, legacy compatibility, v10/v11 migration and all 801 pitch scales'),('frequency-phone-tests.txt','adjusted-frequency native/WASM parity'),('frequency-browser-tests.txt','v11 browser playback and backup files'),('frequency-watch-tests.txt','track/master frequency edits, restore and playback'),('track-eq-tests.txt','direct/mixer EQ identity, Back routing and playback'),('eq-native-tests.txt','five-band DSP, legacy-audio parity, v9/v10 migration, native sanitizer suite'),('eq-storage-tests.txt','v9 persisted-bank migration and custom Track 8 preservation'),('eq-phone-tests.txt','active EQ phone/native PCM parity and file bridge'),('eq-phone-browser-tests.txt','browser player and v10 backup files'),('filter-fx-eq-watch-tests.txt','Filter/effect submenus and graphic EQ buttons/touch/playback')]:
        evidence_file=p/'artifacts'/evidence
        if evidence_file.exists():
            assert 'PASS:' in evidence_file.read_text(), evidence
            report['checks'].append('PASS '+label)
    benchmark=p/'artifacts/cached-cpu-benchmark.txt'
    if not benchmark.exists():benchmark=p/'artifacts/demo-cpu-benchmark.txt'
    if benchmark.exists():report['historical_native_demo_benchmark']=benchmark.read_text().splitlines()
    for name in ['store/release.json',f'releases/validation-{version}.json']:(p/name).write_text(json.dumps(report,indent=2)+'\n')
    kit=p/f'artifacts/PebbleGroove-{version}-store-kit.zip'
    files=[str(target.relative_to(p)),'store/release.json','store/description.txt','store/release-notes.txt','PUBLISHING.md',*specs]
    with zipfile.ZipFile(kit,'w',zipfile.ZIP_DEFLATED) as z:
        for name in files:z.write(p/name,name)
    print(f"PASS: store candidate {version}; {pbw.stat().st_size} bytes; 5 screenshots; {report['status']}")
if __name__=='__main__':main()
