#pragma once
#include "groove.h"
#include <string.h>
/* Scope controls edits, never decoding/playback: older songs retain their
   pattern sounds until a track is edited. Sequencer data is never copied. */
static inline void track_sound_edit(Song *song,int pattern,int track,bool independent,const PatchData *previous){
 if(independent)return;
 PatchData sound;patch_get(&sound,&song->patterns[pattern].tracks[track]);
 if(previous&&!memcmp(previous,&sound,sizeof(sound)))return;
 for(int p=0;p<PATTERNS;++p)if(p!=pattern)patch_set(&song->patterns[p].tracks[track],&sound);
}
static inline void track_mute_edit(Song *song,int pattern,int track,bool independent){
 if(independent)return;
 for(int p=0;p<PATTERNS;++p)song->patterns[p].tracks[track].muted=song->patterns[pattern].tracks[track].muted;
}
