"""Legacy pre-0.10 settings helper; current configPage tests use phone_page_browser.js."""
from pathlib import Path
import websocket,json,tempfile,struct,sys,time
root=Path(__file__).resolve().parents[1];s=json.loads((root/'build/emulator.json').read_text());info=json.loads((Path(tempfile.gettempdir())/f"pb-qemu-pypkjs-{s['port']}.json").read_text());ws=websocket.create_connection('ws://127.0.0.1:'+str(info['pypkjs_port']),timeout=6)
if len(sys.argv)>1:
 response=Path(sys.argv[1]).read_text().encode();ws.send_binary(b'\x0a\x02'+struct.pack('>I',len(response))+response);time.sleep(.2)
else:
 ws.send_binary(b'\x0a\x01')
 for _ in range(200):
  m=ws.recv()
  if isinstance(m,bytes) and m[:2]==b'\x0a\x01':url=m[6:].decode();(root/'build/config-url.txt').write_text(url);print(url);break
ws.close()
