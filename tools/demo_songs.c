/* Original factory arrangements; generated once into lossless song resources. */
#include "storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static Song song;static uint8_t bytes[SONG_PACKED_SIZE];
static void note(Track *t,int step,int pitch,int velocity,int gate){t->steps[step]=(Step){.note=pitch,.velocity=velocity,.gate=gate};}
static void pad(Track *t,int root,int velocity){note(t,0,root,velocity,100);for(int n=1;n<=10;++n){note(t,n,root,velocity,100);t->steps[n].tie=1;}}
static void arrangement(int bpm){song.bpm=bpm;song.swing=0;song.current=0;song.arrangement.mode=1;song.arrangement.length=4;for(int p=0;p<4;++p)song.arrangement.slots[p]=(ChainSlot){p,2};song.master.level=90;song.master.compressor=(Compressor){20,30,0};}
static void synthwave(void){
 song_default(&song);arrangement(110);
 static const uint8_t roots[]={50,46,53,48},presets[]={40,37,39,20,23,10,25,27},levels[]={58,61,48,29,76,63,34,27};
 static const uint8_t melody[4][16]={{74,0,0,77,0,79,81,0,84,0,81,0,79,0,77,72},{77,0,0,74,0,72,0,70,0,72,74,0,77,0,81,0},{81,0,84,0,0,81,0,79,0,77,0,76,0,77,79,0},{79,0,0,76,0,74,0,72,0,74,76,0,79,0,81,72}};
 for(int p=0;p<4;++p)for(int t=0;t<8;++t){Track *tr=&song.patterns[p].tracks[t];factory_preset_apply(tr,presets[t]);tr->patch.level=levels[t];for(int n=0;n<16;++n)tr->steps[n]=(Step){.note=60,.gate=75};
  if(t==0){tr->patch.attack=2;tr->workflow.release=2;tr->workflow.sustain=72;tr->fx.chorus=28;tr->fx.delay=14;tr->fx.reverb=8;tr->fx.feedback=25;for(int n=0;n<16;++n)if(melody[p][n])note(tr,n,melody[p][n],n%4?91:105,65);}
  if(t==1){tr->synth.oscillators[1].level=30;tr->synth.oscillators[2].level=0;tr->workflow.release=5;for(int n=0;n<16;n+=2)note(tr,n,roots[p]-12+(n%8==6?7:0),n%4?86:105,58);}
  if(t==2){tr->patch.attack=30;tr->workflow.release=18;tr->workflow.chord_enabled=1;tr->workflow.voice_mode=VOICE_MONO;tr->patch.chord=CHORD_CUSTOM;tr->workflow.custom_count=3;tr->workflow.intervals[0]=0;tr->workflow.intervals[1]=p==0?3:p==3?7:4;tr->workflow.intervals[2]=p==0?10:p==3?14:11;pad(tr,roots[p],76);}
  if(t==3){tr->arp.rate=1;tr->arp.octaves=2;tr->arp.gate=40;tr->patch.chord=p==0?CHORD_MIN7:p==3?CHORD_ADD9:CHORD_MAJ7;tr->fx.delay=20;tr->fx.feedback=28;tr->fx.reverb=8;note(tr,0,roots[p]+12,62,100);note(tr,8,roots[p]+12,54,100);}
  if(t==4)for(int n=0;n<16;n+=4)note(tr,n,36,110,75);
  if(t==5){note(tr,4,50,103,75);note(tr,12,50,109,75);tr->fx.reverb=18;}
  if(t==6)for(int n=0;n<16;n+=2)note(tr,n,78,n%4?72:42,50);
  if(t==7){tr->fx.reverb=24;if(p==1||p==3)note(tr,15,65,52,50);else note(tr,10,65,35,50);}
 }
}
static void ambient(void){
 song_default(&song);arrangement(72);song.master.level=92;song.master.compressor.amount=10;
 static const uint8_t roots[]={40,36,43,38},quality[]={CHORD_MIN9,CHORD_MAJ9,CHORD_MAJ9,CHORD_ADD9},presets[]={57,6,53,18,22,27,25,28},levels[]={48,43,52,26,27,18,16,19};
 for(int p=0;p<4;++p)for(int t=0;t<8;++t){Track *tr=&song.patterns[p].tracks[t];factory_preset_apply(tr,presets[t]);tr->patch.level=levels[t];for(int n=0;n<16;++n)tr->steps[n]=(Step){.note=60,.gate=75};
  if(t==0){tr->fx.delay=48;tr->fx.delay_time=31;tr->fx.feedback=52;tr->fx.reverb=45;tr->fx.room=70;tr->workflow.release=48;tr->workflow.voice_mode=VOICE_POLY;tr->workflow.polyphony=2;note(tr,1,roots[p]+36,82,75);note(tr,7,roots[p]+43,66,75);note(tr,13,roots[p]+(p==0?46:47),72,75);}
  if(t==1){tr->workflow.amp_mode=1;tr->patch.attack=12;tr->workflow.sustain=65;tr->workflow.release=35;pad(tr,roots[p],75);}
  if(t==2){tr->patch.instrument=INST_CHORD;tr->patch.chord=quality[p];tr->patch.wave=WAVE_TRIANGLE;tr->patch.cutoff=48;tr->patch.attack=40;tr->workflow.release=50;tr->workflow.sustain=75;tr->workflow.voice_mode=VOICE_MONO;tr->workflow.chord_enabled=0;tr->fx.chorus=14;tr->fx.delay=18;tr->fx.delay_time=42;tr->fx.feedback=38;tr->fx.reverb=55;tr->fx.room=82;pad(tr,roots[p]+24,80);}
  if(t==3){tr->arp.source=0;tr->patch.wave=WAVE_SINE;tr->arp.rate=0;tr->arp.octaves=2;tr->arp.direction=ARP_BOUNCE;tr->arp.gate=35;tr->arp.latch=1;tr->patch.chord=quality[p];tr->fx.chorus=0;tr->fx.delay=38;tr->fx.delay_time=42;tr->fx.feedback=50;tr->fx.reverb=42;tr->fx.room=75;note(tr,0,roots[p]+24,61,100);}
  if(t==4){note(tr,0,36,72,75);if(p==3)note(tr,10,36,45,75);}
  if(t==5){note(tr,12,65,56,50);tr->fx.reverb=46;tr->fx.room=75;}
  if(t==6){note(tr,6,78,45,50);note(tr,14,78,32,50);}
  if(t==7){note(tr,p%2?9:3,65,50,50);tr->fx.delay=30;tr->fx.delay_time=31;tr->fx.feedback=42;tr->fx.reverb=38;}
 }
}
static void write_song(const char *name){assert(song_valid(&song));assert(song_pack(&song,bytes));char path[160];snprintf(path,sizeof(path),"resources/data/%s.bin",name);FILE *f=fopen(path,"wb");assert(f&&fwrite(bytes,1,sizeof(bytes),f)==sizeof(bytes));fclose(f);}
int main(void){_Static_assert(sizeof(PatchData)==109,"Factory patch format");FILE *presets=fopen("resources/data/factory-patches.bin","wb");assert(presets);for(int i=0;i<factory_preset_count();++i){Track track={0};PatchData data;factory_preset_apply(&track,i);patch_get(&data,&track);assert(fwrite(&data,1,sizeof(data),presets)==sizeof(data));}fclose(presets);song_default(&song);write_song("demo-neon");synthwave();write_song("demo-synthwave");ambient();write_song("demo-ambient");puts("PASS: three valid packed demo resources generated");}
