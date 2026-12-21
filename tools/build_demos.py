#!/usr/bin/env python3
"""Build original demos as lossless resources; record inputs to prevent stale assets."""
from pathlib import Path
import hashlib,json,subprocess,os
root=Path(__file__).resolve().parents[1];os.chdir(root)
core=['src/c/'+n+'.c' for n in ['groove','workflow','engines','drive','arp','synthesis','storage']]
Path('build/tools').mkdir(parents=True,exist_ok=True)
subprocess.run(['cc','-std=c11','-O2','-Isrc/c',*core,'tools/demo_songs.c','-o','build/tools/demo_songs'],check=True)
subprocess.run(['build/tools/demo_songs'],check=True)
inputs=[*core,'src/c/chord_banks_data.h','resources/chord-banks.json','tools/build_chord_banks.py','src/c/ui_names.h','src/c/playback_clock.h','src/c/groove.h','src/c/storage.h','tools/demo_songs.c','tools/build_demos.py']
resources=['resources/data/chord-banks.bin','resources/data/factory-patches.bin']+['resources/data/demo-'+n+'.bin' for n in ['neon','synthwave','ambient']]
report={key:{name:hashlib.sha256(Path(name).read_bytes()).hexdigest() for name in names} for key,names in [('sources',inputs),('resources',resources)]}
Path('resources/data/demos.json').write_text(json.dumps(report,indent=2)+'\n')
