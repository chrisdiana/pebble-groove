"""Assert uninterrupted PCM and a bounded playhead refresh under recorded slow draws."""
from pathlib import Path
import subprocess,sys,os
root=Path(__file__).resolve().parents[1];source=(Path(sys.argv[1]) if len(sys.argv)>1 else root/'src/c/main.c').read_text();a=source.index('static void audio_pump(');i=source.index('{',a);depth=1;j=i+1
while depth:depth+=(source[j]=='{')-(source[j]=='}');j+=1
pump=source[a:j]
stubs=r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#define APP_LOG(...) ((void)0)
#define SAMPLE_RATE 16000
static uint32_t s_render_total_ms,s_render_blocks,s_render_late,s_audio_starves;
#define ARRAY_LENGTH(a) (sizeof(a)/sizeof(*(a)))
enum {PCM_BLOCK_SAMPLES=256,AUDIO_PRIME_BYTES=12288};
static struct {uint64_t samples;bool finished;} s_engine;
static int16_t s_pcm[512],fifo[4096];static int head,tail,used;
static uint32_t s_draw_time;static uint8_t s_draw_state;
#define s_draw_samples s_draw_time
static struct {uint8_t state,active;} s_playback={0,1};
static uint32_t s_max_draw_ms;
static void playback_sync(void){}

static int active_pattern(void){return 0;}
static uint32_t s_pending,s_offset,s_audio_queued,s_queue_clock,s_audio_wall_ms,s_pump_count,s_zero_writes,s_max_pump_ms,s_last_pump_end,s_max_gap_ms,s_max_render_ms;
static uint32_t clock_ms,next_delay,draw_cost=38;
static bool s_playing,started,s_audition;static void *s_audio_timer;
/* 300 ms UI budget plus one late render/scheduling interval is bounded at 400 ms. */
static unsigned gaps,heard,expected=1,render_calls,last_draw,max_draw_gap,draw_count;
static void elapse(unsigned ms){for(unsigned k=0;k<ms*16;++k){int16_t v=0;if(used){v=fifo[head];head=(head+1)%4096;--used;}if(v){started=true;assert(v==(int)expected);expected=expected%30000+1;++heard;}else if(started)++gaps;}clock_ms+=ms;}
static bool playback_frame_due(void){uint32_t interval=s_max_draw_ms*10;if(interval<100)interval=100;if(interval>300)interval=300;return !s_draw_time||s_audio_wall_ms-s_draw_time>=interval;}
static uint32_t audio_clock_ms(void){return clock_ms%1000;}
static uint32_t audio_elapsed(uint32_t start){return (audio_clock_ms()+1000-start)%1000;}
static void engine_render(void *e,int16_t *out,int n){(void)e;elapse(n*6/128+(++render_calls%16==0?9:0));for(int i=0;i<n;++i)out[i]=(s_engine.samples+i)%30000+1;s_engine.samples+=n;}
static uint32_t speaker_stream_write(const void *ptr,uint32_t bytes){const int16_t *p=ptr;unsigned n=bytes/2;if(n>(unsigned)(4096-used))n=4096-used;for(unsigned i=0;i<n;++i){fifo[tail]=p[i];tail=(tail+1)%4096;++used;}return n*2;}
static void redraw(void){s_max_draw_ms=38;if(last_draw && clock_ms-last_draw>max_draw_gap)max_draw_gap=clock_ms-last_draw;last_draw=clock_ms;++draw_count;elapse(draw_cost);}
static void stop_audio(void){s_playing=false;}
static void notice(const char *p){(void)p;}
static void *app_timer_register(int ms,void (*fn)(void *),void *ctx){(void)fn;(void)ctx;next_delay=ms;return (void *)1;}
'''
main=r'''
int main(int argc,char **argv){render_calls=argc>1?atoi(argv[1]):0;for(int i=0;i<512;++i)s_pcm[i]=i+1;s_engine.samples=512;s_pending=sizeof(s_pcm);s_playing=true;PRIME_RESET
for(int n=0;clock_ms<12000;++n){audio_pump(NULL);elapse(next_delay);if(n&&n%64==0)elapse(39);}
if(clock_ms-last_draw>max_draw_gap)max_draw_gap=clock_ms-last_draw;printf("playhead: %u redraws, longest freeze %u ms\n",draw_count,max_draw_gap);printf("replayed queue: %u music samples, %u unintended silent samples (%.2f ms)\n",heard,gaps,gaps/16.0);assert(heard>60000);if(max_draw_gap>400){puts("FAIL: playhead freezes for over 400 ms during playback");return 1;}if(gaps){puts("FAIL: speaker starves after music begins under measured-size stalls");return 1;}puts("PASS: real pump maintains PCM order and no post-start gaps under render/draw/scheduler stalls");}
'''
if 's_prime_pending' in source:
 stubs+='static uint32_t s_prime_pending;\n';main=main.replace('PRIME_RESET','s_prime_pending='+('AUDIO_PRIME_BYTES' if 'AUDIO_PRIME_BYTES' in source else '4096')+';')
else:main=main.replace('PRIME_RESET','')
if 's_audio_wall_ms' not in source:stubs=stubs.replace(',s_audio_wall_ms','')
out=root/'build/tests';out.mkdir(parents=True,exist_ok=True)
stubs=stubs.replace('4096',os.environ.get('PG_FIFO_SAMPLES','2048'))
stubs=stubs.replace('draw_cost=38','draw_cost='+os.environ.get('PG_DRAW_MS','38')).replace('==0?9:0','==0?'+os.environ.get('PG_SPIKE_MS','9')+':0')
main=main.replace('clock_ms<12000','clock_ms<'+os.environ.get('PG_DURATION_MS','60000')).replace('elapse(39);','elapse('+os.environ.get('PG_SCHED_MS','39')+');')
(out/'playback_stalls.c').write_text(stubs+pump+main)
subprocess.run(['cc','-std=c11','-O1','-Wall','-Wextra','-Wno-unused-function','-Wno-unused-variable','-Wno-unused-parameter','-Werror',str(out/'playback_stalls.c'),'-o',str(out/'playback_stalls')],check=True)
for phase in range(16):
 result=subprocess.run([str(out/'playback_stalls'),str(phase)],capture_output=True,text=True)
 if phase==0 or result.returncode:print(result.stdout,end='')
 if result.returncode:raise SystemExit(result.returncode)
print('PASS: all 16 render-spike phases have uninterrupted PCM and playhead refresh gaps <=400 ms')
