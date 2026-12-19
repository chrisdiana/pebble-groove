"""Compare before/after DSP through Song boundaries and live track/master EQ edits."""
import ctypes as c,hashlib,sys
shim=c.CDLL('build/tests/eq_shim.dylib');shim.configure_eq.argtypes=[c.c_void_p,c.c_int]
results=[]
for path in sys.argv[1:]:
 lib=c.CDLL(path)
 for name,types in [('song_demo',[c.c_void_p]),('engine_start',[c.c_void_p,c.c_void_p]),('engine_render',[c.c_void_p,c.c_void_p,c.c_size_t])]:getattr(lib,name).argtypes=types
 lib.song_valid.argtypes=[c.c_void_p];lib.song_valid.restype=c.c_bool
 song=c.create_string_buffer(16384);engine=c.create_string_buffer(65536);pcm=(c.c_int16*256)();lib.song_demo(song);shim.configure_eq(song,0);assert lib.song_valid(song);lib.engine_start(engine,song);h=hashlib.sha256()
 for block in range(1250):
  if block in [200,500,800]:shim.configure_eq(song,block//100);assert lib.song_valid(song)
  lib.engine_render(engine,pcm,256);h.update(pcm)
 results.append(h.hexdigest())
assert len(results)>1 and len(set(results))==1,results
print('PASS: 320000 samples bit-exact across Song patterns and live track/master EQ frequency/gain/preamp/bypass edits.\nSHA256 '+results[0])
