"""The actual UI selector must show the audible section, not queued render-ahead."""
from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[1];source=Path(sys.argv[1]).read_text() if len(sys.argv)>1 else (root/'src/c/main.c').read_text()
def function(name):
 start=source.index(('static bool ' if name=='playback_frame_due' else 'static int ')+name+'(');i=source.index('{',start);depth=1;j=i+1
 while depth:depth+=(source[j]=='{')-(source[j]=='}');j+=1
 return source[start:j]
clock='#include "playback_clock.h"' if (root/'src/c/playback_clock.h').exists() else 'typedef struct {unsigned char state;} PlaybackClock;'
enum=source[source.index('typedef enum { HOME'):source.index('} Screen;')+len('} Screen;')]
stubs='''#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
'''+clock+'\n'+enum+'''
static struct {uint8_t pattern,step;uint64_t samples;} s_engine;
static PlaybackClock s_playback;
static bool s_playing,s_audition,s_phone_active;
static int s_pattern,s_step;
static uint8_t s_phone_pattern,s_phone_step,s_draw_state;
static uint32_t s_draw_time,s_audio_wall_ms,s_max_draw_ms;static Screen s_screen;
'''
step=function('active_step') if 'static int active_step(' in source else 'static int active_step(void){return s_playing?s_engine.step:s_step;}'
frame=function('playback_frame_due') if 'static bool playback_frame_due(' in source else 'static bool playback_frame_due(void){return true;}'
main='''
int main(void){s_playing=true;s_engine.pattern=1;s_engine.step=3;s_playback.state=15;s_phone_pattern=3;s_phone_step=7;s_pattern=2;s_step=6;s_audition=false;
 if(active_pattern()!=0 || active_step()!=15){puts("FAIL: playhead follows rendered A2/step4 while A1/step16 is still audible");return 1;}
 s_playing=false;s_phone_active=true;
 if(active_pattern()!=3 || active_step()!=7){puts("FAIL: phone position ignored");return 1;}
 s_phone_active=false;if(active_pattern()!=2 || active_step()!=6)return 1;
 s_playing=true;s_playback.state=15;s_playback.active=1;s_draw_state=64;s_draw_time=200;s_audio_wall_ms=400;s_max_draw_ms=7;s_engine.samples=6400;s_screen=SESSION;
 if(playback_frame_due()){puts("FAIL: static menu redraws without an audible pattern change");return 1;}
 s_screen=HOME;if(!playback_frame_due())return 1;s_draw_time=400;if(playback_frame_due())return 1;
 s_playback.state=16;if(!playback_frame_due())return 1;
 puts("PASS: actual UI uses audible watch/phone position and preserves stopped selection");}
'''
out=root/'build/tests/audible_playhead.c';out.write_text(stubs+function('active_pattern')+step+frame+main)
subprocess.run(['cc','-std=c11','-O1','-Wall','-Wextra','-Isrc/c',str(out),'-o',str(out.with_suffix(''))],cwd=root,check=True)
raise SystemExit(subprocess.run([str(out.with_suffix(''))]).returncode)
