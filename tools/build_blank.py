#!/usr/bin/env python3
"""Build a clean song snapshot without adding constructor code to watch RAM."""
from pathlib import Path
import hashlib,json,subprocess,os
root=Path(__file__).resolve().parents[1];os.chdir(root)
core=['src/c/'+n+'.c' for n in ['groove','workflow','engines','drive','arp','synthesis','storage']]
Path('build/tools').mkdir(parents=True,exist_ok=True)
subprocess.run(['cc','-std=c11','-O2','-Isrc/c',*core,'tools/blank_song.c','-o','build/tools/blank_song'],check=True)
subprocess.run(['build/tools/blank_song'],check=True)
inputs=[*core,'src/c/chord_banks_data.h','resources/chord-banks.json','tools/build_chord_banks.py','src/c/ui_names.h','src/c/playback_clock.h','src/c/groove.h','src/c/storage.h','src/c/blank_song.h','tools/blank_song.c','tools/build_blank.py']
report={key:{name:hashlib.sha256(Path(name).read_bytes()).hexdigest() for name in names} for key,names in [('sources',inputs),('resources',['resources/data/blank-song.bin'])]}
Path('resources/data/blank.json').write_text(json.dumps(report,indent=2)+'\n')
