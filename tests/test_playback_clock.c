#include "groove.h"
#include "playback_clock.h"
#include <assert.h>
#include <stdio.h>
static Song song;static Engine engine,reference;static PlaybackClock clock;static int16_t pcm[512],expected[512];
int main(void){
 uint32_t heard=999;assert(!playback_cursor(512,512,2048,false,&heard));assert(!playback_cursor(1024,0,1500,false,&heard));assert(playback_cursor(4096,256,2048,true,&heard)&&heard==1792);
 assert(playback_cursor(256,0,512,true,&heard)&&heard==UINT32_MAX-255);
 song_demo(&song);song.bpm=120;song.swing=0;song.arrangement.length=2;song.arrangement.slots[0]=(ChainSlot){0,1};song.arrangement.slots[1]=(ChainSlot){1,1};
 engine_start(&engine,&song);playback_reset(&clock,0);engine.playback=&clock;engine_start(&reference,&song);
 for(int i=0;i<66;++i){engine_render(&engine,pcm,512);engine_render(&reference,expected,512);for(int j=0;j<512;++j)assert(pcm[j]==expected[j]);}
 assert(engine.pattern==1);playback_hear(&clock,31000);assert(clock.active&&clock.state==15);playback_hear(&clock,32000);assert(clock.state==16);
 playback_reset(&clock,0);playback_mark(&clock,(1u<<26)-500,0,15);playback_mark(&clock,(1u<<26)+100,1,0);
 playback_hear(&clock,(1u<<26)-600);assert(!clock.active);playback_hear(&clock,(1u<<26)+99);assert(clock.state==15);playback_hear(&clock,(1u<<26)+100);assert(clock.state==16);
 playback_reset(&clock,0);for(unsigned i=0;i<200;++i)playback_mark(&clock,i*500,i/16%4,i%16);assert(clock.count==32);playback_hear(&clock,195*500);assert(clock.state==((195/16%4)<<4 | 195%16));
 puts("PASS: audible cursor excludes pending PCM and lead-in, exact Song boundary timing, timestamp wrap and bounded marker retention");
}
