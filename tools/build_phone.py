from pathlib import Path
root=Path(__file__).resolve().parents[1]
html=(root/'phone/config.template.html').read_text()
protocol=(root/'src/pkjs/protocol.js').read_text().replace('module.exports=','window.GrooveProtocol=')
for token,path in [('DSP','build/phone/dsp.js'),('PLAYER','phone/player.js'),('PAGE','phone/page.js')]:
 html=html.replace('<!--'+token+'-->','<script>'+ (root/path).read_text().replace('</script','<\\/script')+'</script>')
html=html.replace('<!--PROTOCOL-->','<script>'+protocol+'</script>')
(root/'phone/config.html').write_text(html)
print('Built bundled phone player and file settings page.')

import hashlib,json
files=['phone/dsp.c','phone/config.template.html','phone/player.js','phone/page.js','src/pkjs/protocol.js','tools/build_phone.sh','tools/build_phone.py']
files += ['src/c/'+name for name in ['ui_names.h','playback_clock.h','chord_banks_data.h','groove.c','groove.h','workflow.c','engines.c','drive.c','arp.c','synthesis.c','storage.c','storage.h','tables.h','wavetables.h','pitch_residuals.h']]
manifest={'sources':{name:hashlib.sha256((root/name).read_bytes()).hexdigest() for name in files},'config_sha256':hashlib.sha256((root/'phone/config.html').read_bytes()).hexdigest()}
(root/'phone/build.json').write_text(json.dumps(manifest,indent=2)+'\n')
