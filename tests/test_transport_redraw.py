"""Exercise the real audio_pump with positive-only and backpressured speakers."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
source=(root/'src/c/main.c').read_text();a=source.index('static void audio_pump(');brace=source.index('{',a);depth=1;i=brace+1
while depth:
 depth+=(source[i]=='{')-(source[i]=='}');i+=1
pump=source[a:i]
stubs=r'''
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <assert.h>
#define APP_LOG(...) ((void)0)
#define SAMPLE_RATE 16000
static uint32_t s_render_total_ms,s_render_blocks,s_render_late,s_audio_starves;
#define ARRAY_LENGTH(a) (sizeof(a)/sizeof(*(a)))
enum {PCM_BLOCK_SAMPLES=256,AUDIO_PRIME_BYTES=12288};
static struct {uint64_t samples;bool finished;} s_engine;
static uint32_t s_draw_time;static uint8_t s_draw_state;
#define s_draw_samples s_draw_time
static struct {uint8_t state,active;} s_playback={0,1};
static uint32_t s_max_draw_ms;
static void playback_sync(void){}

static int active_pattern(void){return 0;}
static uint32_t s_audio_queued,s_queue_clock,s_audio_wall_ms,s_prime_pending;
static uint32_t s_pending,s_offset,s_pump_count,s_zero_writes,s_max_pump_ms,s_last_pump_end,s_max_gap_ms,s_max_render_ms;
static int16_t s_pcm[512];static bool s_playing,s_audio_ready,s_audition;static void *s_audio_timer;
static int writes,mode,draws,active_draws,render_calls,unsafe_draws;static uint32_t clock_ms;
static bool playback_frame_due(void){uint32_t interval=s_max_draw_ms*10;if(interval<100)interval=100;if(interval>300)interval=300;return !s_draw_time||s_audio_wall_ms-s_draw_time>=interval;}
static uint32_t audio_clock_ms(void){return clock_ms;}
static uint32_t audio_elapsed(uint32_t start){return clock_ms-start;}
static void engine_render(void *engine,int16_t *pcm,int n){(void)engine;(void)pcm;assert(n>0&&n<=512);++render_calls;s_engine.samples+=n;if(mode==3)clock_ms+=18;}
static uint32_t speaker_stream_write(uint8_t *bytes,uint32_t n){(void)bytes;++writes;if(mode==2&&writes%2==0)return 0;return mode==1&&n>128?128:n;}
static void redraw(void){s_max_draw_ms=38;++draws;if(s_prime_pending||(active_draws&&s_audio_queued<1024))++unsafe_draws;if(s_playing)++active_draws;if(mode==3)clock_ms+=26;}
static void stop_audio(void){s_playing=false;}
static void notice(const char *s){(void)s;}
static void *app_timer_register(int ms,void (*fn)(void *),void *data){(void)ms;(void)fn;(void)data;return (void *)1;}
'''
main=r'''
int main(void){int failures=0;for(mode=0;mode<4;++mode){s_engine.samples=512;s_engine.finished=false;s_draw_time=0;s_pending=sizeof(s_pcm);s_offset=0;s_playing=true;s_audio_queued=0;s_queue_clock=clock_ms;s_prime_pending=AUDIO_PRIME_BYTES;s_audio_ready=false;writes=draws=active_draws=render_calls=unsafe_draws=0;s_pump_count=0;for(int n=0;n<120;++n){++clock_ms;audio_pump(NULL);}printf("speaker mode %d: %d active redraws, %llu samples\n",mode,active_draws,(unsigned long long)s_engine.samples);if(!active_draws || (mode==3 && (!render_calls || unsafe_draws)))++failures;}if(failures){fprintf(stderr,"FAIL: playback icon stale or automatic redraws run without audio headroom\n");return 1;}puts("PASS: real audio pump refreshes playback state for full, partial and zero-return speakers; defers repeated redraws under load");}
'''
# s_audio_ready may be removed by the fix; omit the test reset in that case.
if 's_audio_queued' not in source:
 stubs=stubs.replace('static uint32_t s_audio_queued,s_queue_clock,s_audio_wall_ms,s_prime_pending;','');main=main.replace('s_audio_queued=0;s_queue_clock=clock_ms;','')
if 's_audio_ready' not in source:
 stubs=stubs.replace('s_playing,s_audio_ready','s_playing');main=main.replace('s_audio_ready=false;','')
out=root/'build/tests';out.mkdir(parents=True,exist_ok=True);(out/'transport_redraw.c').write_text(stubs+pump+main)
subprocess.run(['cc','-std=c11','-O1','-Wall','-Wextra','-Wno-unused-function','-Wno-unused-variable','-Wno-unused-parameter','-Werror',str(out/'transport_redraw.c'),'-o',str(out/'transport_redraw')],check=True)
raise SystemExit(subprocess.run([str(out/'transport_redraw')]).returncode)
