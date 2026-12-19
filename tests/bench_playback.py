"""Repeatable host CPU comparison; not a measurement of watch deadlines."""
import ctypes as c,time,statistics,hashlib,argparse
from pathlib import Path
parser=argparse.ArgumentParser();parser.add_argument('--song');parser.add_argument('--demo',action='store_true');parser.add_argument('libraries',nargs='+');args=parser.parse_args()
fixture=Path(args.song).read_bytes() if args.song else None
for path in args.libraries:
 lib=c.CDLL(path)
 for name,argtypes in [('song_demo',[c.c_void_p]),('song_default',[c.c_void_p]),('engine_start',[c.c_void_p,c.c_void_p]),('engine_render',[c.c_void_p,c.c_void_p,c.c_size_t])]:getattr(lib,name).argtypes=argtypes
 lib.song_unpack.argtypes=[c.c_void_p,c.c_void_p,c.c_size_t];lib.song_unpack.restype=c.c_bool
 lib.engine_set_bench_solo.argtypes=[c.c_void_p,c.c_int]
 for solo in [-1,0]:
  times=[];digest=None
  for repeat in range(5):
   song=c.create_string_buffer(16384);engine=c.create_string_buffer(65536);pcm=(c.c_int16*256)();(lib.song_demo if args.demo else lib.song_default)(song)
   if fixture:assert lib.song_unpack(song,fixture,len(fixture))
   lib.engine_start(engine,song);lib.engine_set_bench_solo(engine,solo)
   h=hashlib.sha256();start=time.perf_counter()
   for block in range(1250):lib.engine_render(engine,pcm,256);h.update(pcm)
   times.append(time.perf_counter()-start);digest=h.hexdigest()
  print(path,'solo',solo,'median_ms',round(statistics.median(times)*1000,2),'pcm_sha256',digest,flush=True)
