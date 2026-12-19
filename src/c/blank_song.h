#pragma once
#include "groove.h"
#include <stddef.h>
#include <string.h>
/* Constructor used by the native resource generator. Preserve the user's
   patch bank and speaker volume; the watch loads this snapshot while stopped. */
static inline void song_blank(Song *song){
 uint8_t volume=song->volume;
 memset(song,0,offsetof(Song,preset_mask));
 song->version=GROOVE_VERSION;song->bpm=120;song->volume=volume;
 song->master.level=100;song->master.compressor.threshold=25;
 song->arrangement.loop=1;song->arrangement.length=1;
 for(int i=0;i<CHAIN_SLOTS;++i)song->arrangement.slots[i].repeats=1;
 static const uint8_t presets[]={2,0,4,18,9,10,25,27},notes[]={60,36,60,60,36,50,78,65};
 for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t){
  Track *track=&song->patterns[p].tracks[t];factory_preset_apply(track,presets[t]);
  track->patch.chord=CHORD_MAJOR;track->fx.chorus=track->fx.delay=track->fx.reverb=track->fx.compressor=0;
  for(int n=0;n<STEPS;++n)track->steps[n]=(Step){.note=notes[t],.gate=75};
 }
}
