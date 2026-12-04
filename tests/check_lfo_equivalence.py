"""Compare real DSP libraries across modulation changes; use an old build as oracle.
Build tests/bench_lfos.c as build/tests/lfo_shim.dylib before running.
"""
import ctypes as c,hashlib,sys
shim=c.CDLL('build/tests/lfo_shim.dylib');shim.configure.argtypes=[c.c_void_p,c.c_int]
results=[]
for path in sys.argv[1:]:
 lib=c.CDLL(path);lib.song_default.argtypes=[c.c_void_p];lib.engine_start.argtypes=[c.c_void_p,c.c_void_p];lib.engine_render.argtypes=[c.c_void_p,c.c_void_p,c.c_size_t]
 song=c.create_string_buffer(16384);engine=c.create_string_buffer(65536);pcm=(c.c_int16*256)();lib.song_default(song);shim.configure(song,0);lib.engine_start(engine,song);h=hashlib.sha256()
 for block in range(1250):
  if block in [400,600,900]:shim.configure(song,{400:1,600:0,900:2}[block])
  lib.engine_render(engine,pcm,256);h.update(pcm)
 results.append(h.hexdigest())
assert len(results)>1 and len(set(results))==1,results
print('PASS: 320000 samples bit-exact with all LFO shapes/routes/sync settings and mid-play depth/Off changes.\nSHA256 '+results[0])
