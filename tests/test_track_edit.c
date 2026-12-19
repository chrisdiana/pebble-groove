#include "track_edit.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static Song song,before;
int main(void){
 song_demo(&song);
 for(int p=0;p<PATTERNS;++p){Track *t=&song.patterns[p].tracks[2];t->patch.tune=p;t->muted=p&1;for(int n=0;n<STEPS;++n){t->steps[n].note=40+p+n;t->steps[n].lock_mask=1<<LOCK_LEVEL;t->steps[n].locks[LOCK_LEVEL]=p+n;}}
 Track *source=&song.patterns[2].tracks[2];factory_preset_apply(source,39);source->patch.level=67;source->synth.lfos[0].depth=71;source->synth.oscillators[0].detune=-13;source->workflow.sustain=53;source->eq.mid=5;source->fx.delay=30;source->timbre.bank=73;
 before=song;PatchData expected={0};patch_get(&expected,source);
 track_sound_edit(&song,2,2,false,&expected);assert(!memcmp(&song,&before,sizeof(song)));
 track_sound_edit(&song,2,2,false,NULL);
 for(int p=0;p<PATTERNS;++p){Track *t=&song.patterns[p].tracks[2];PatchData actual={0};patch_get(&actual,t);assert(!memcmp(&actual,&expected,sizeof(actual)));assert(!memcmp(t->steps,before.patterns[p].tracks[2].steps,sizeof(t->steps)));assert(t->muted==before.patterns[p].tracks[2].muted);for(int other=0;other<TRACKS;++other)if(other!=2)assert(!memcmp(&song.patterns[p].tracks[other],&before.patterns[p].tracks[other],sizeof(Track)));}
 assert(!memcmp(&song.master,&before.master,sizeof(Master)));assert(!memcmp(&song.arrangement,&before.arrangement,sizeof(Arrangement)));
 source->muted=1;track_mute_edit(&song,2,2,false);for(int p=0;p<PATTERNS;++p)assert(song.patterns[p].tracks[2].muted);
 song=before;source=&song.patterns[2].tracks[2];source->patch.tune=19;source->timbre.bank=21;before=song;track_sound_edit(&song,2,2,true,NULL);assert(!memcmp(&song,&before,sizeof(song)));track_mute_edit(&song,2,2,true);assert(!memcmp(&song,&before,sizeof(song)));
 puts("PASS: linked instrument/oscillator/LFO/envelope/FX/EQ/level edits, independent opt-in, mute scope, untouched sequences/locks/other tracks/master/arrangement");
}
