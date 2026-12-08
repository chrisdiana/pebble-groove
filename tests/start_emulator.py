"""Start a private QEMU so other projects can keep using the SDK emulator.
Uses SDK 4.44 and records its actual speaker output to artifacts/qemu-audio.wav.
Run from project root. Ports and PID are written to build/emulator.json.
"""
from pathlib import Path
import bz2, json, socket, subprocess, time, sys
root=Path(__file__).resolve().parents[1]
sdk=Path.home()/"Library/Application Support/Pebble SDK/SDKs/4.44"
work=root/"build/qemu"
work.mkdir(parents=True,exist_ok=True)
flash=work/"flash.bin"
if not flash.exists() or "--fresh" in sys.argv:
    flash.write_bytes(bz2.decompress((sdk/"sdk-core/pebble/emery/qemu/qemu_spi_flash.bin.bz2").read_bytes()))
sockets=[]
for _ in range(4):
    s=socket.socket();s.bind(('127.0.0.1',0));sockets.append(s)
ports=[s.getsockname()[1] for s in sockets]
for s in sockets:s.close()
args=[str(sdk/"toolchain/bin/qemu-pebble"),'-rtc','base=localtime',
      '-serial','null','-serial',f'tcp:127.0.0.1:{ports[0]},server=on,wait=off',
      '-serial',f'tcp:127.0.0.1:{ports[1]},server=on,wait=off',
      '-monitor',f'tcp:127.0.0.1:{ports[2]},server=on,wait=off',
      '-qmp',f'tcp:127.0.0.1:{ports[3]},server=on,wait=off',
      '-kernel',str(sdk/'sdk-core/pebble/emery/qemu/qemu_micro_flash.bin'),
      '-machine','pebble-emery','-cpu','cortex-m33',
      '-drive',f'if=mtd,format=raw,file={flash}',
      '-audio',f'driver=wav,id=audio0,path={root}/artifacts/qemu-audio.wav',
      '-display','none']
log=open(work/'qemu.log','w')
process=subprocess.Popen(args,stdout=log,stderr=subprocess.STDOUT,start_new_session=True)
time.sleep(5)
if process.poll() is not None:raise RuntimeError((work/'qemu.log').read_text())
state={'pid':process.pid,'port':ports[0],'console':ports[1],'monitor':ports[2],'qmp':ports[3]}
(root/'build/emulator.json').write_text(json.dumps(state))
print(json.dumps(state))
