#include "groove.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static Song song;static Engine e;static int16_t a[32000],b[32000];
static void empty(void){song_default(&song);song.bpm=40;for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t){Track *tr=&song.patterns[p].tracks[t];for(int n=0;n<STEPS;++n)tr->steps[n].velocity=0;tr->fx.chorus=tr->fx.delay=tr->fx.reverb=tr->fx.compressor=0;tr->drive.type=DRIVE_OFF;tr->eq=(Equalizer){0};}song.master.eq=(Equalizer){0};song.master.compressor.amount=0;song.master.level=100;}
static void stale_history(void){
 for(int eco=0;eco<=1;++eco){empty();engine_start(&e,&song);e.eco=eco;
  memset(e.chorus,0x55,sizeof(e.chorus));memset(e.delay,0x55,sizeof(e.delay));memset(e.reverb,0x55,sizeof(e.reverb));engine_render(&e,a,256);
  assert(e.chorus[0][100]==0x5555&&e.delay[0][100]==0x55&&e.reverb[0][100]==0x5555);
  assert(!e.fx[0].chorus_age&&!e.fx[0].delay_age&&!e.fx[0].reverb_age);
  song.patterns[0].tracks[0].fx.chorus=song.patterns[0].tracks[0].fx.delay=song.patterns[0].tracks[0].fx.reverb=100;
  engine_render(&e,a,32000);for(int n=0;n<32000;++n)assert(a[n]==0);
 }
}
static void echo_timing(void){
 for(int eco=0;eco<=1;++eco){empty();Track *tr=&song.patterns[0].tracks[0];factory_preset_apply(tr,6);tr->patch.decay=0;tr->steps[0]=(Step){.note=60,.velocity=100};tr->fx.chorus=tr->fx.delay=tr->fx.reverb=tr->fx.compressor=0;
  engine_start(&e,&song);e.eco=eco;engine_render(&e,a,6000);
  tr->fx.delay=100;tr->fx.delay_time=10;tr->fx.feedback=0;engine_start(&e,&song);e.eco=eco;engine_render(&e,b,6000);
  int first=0;while(first<6000&&a[first]==b[first])++first;assert(first>=1600&&first<1632);printf("Eco %d: 100ms echo begins at sample %d\n",eco,first);
 }
}
static void eco_blocks(void){song_demo(&song);engine_start(&e,&song);e.eco=1;engine_render(&e,a,32000);engine_start(&e,&song);e.eco=1;for(int off=0;off<32000;){int n=(off*17)%257+1;if(n>32000-off)n=32000-off;engine_render(&e,b+off,n);off+=n;}assert(!memcmp(a,b,sizeof(a)));}
static void eco_song(void){song_demo(&song);song.arrangement.loop=0;engine_start(&e,&song);e.eco=1;unsigned seen=0,frames=0;while(!e.finished){engine_render(&e,a,256);seen|=1u<<e.pattern;frames+=256;assert(frames<SAMPLE_RATE*24);for(int n=0;n<256;++n)assert(a[n]>-32767&&a[n]<32767);}assert(seen==15);}
int main(void){stale_history();echo_timing();eco_blocks();eco_song();puts("PASS: unused FX leave rings untouched, safe re-enable without stale tails, Normal/Eco delay timing and Eco block invariance and unclipped complete arrangement");}
