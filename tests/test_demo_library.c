#include "storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
static Song song,copy;static Engine engine;static uint8_t bytes[SONG_PACKED_SIZE],packed[SONG_PACKED_SIZE];static int16_t pcm[256],wet[32000],dry[32000];
static void load(const char *name){char path[160];snprintf(path,sizeof(path),"resources/data/demo-%s.bin",name);FILE *f=fopen(path,"rb");assert(f&&fread(bytes,1,sizeof(bytes),f)==sizeof(bytes));fclose(f);assert(song_unpack(&song,bytes,sizeof(bytes)));}
int main(void){FILE *presets=fopen("resources/data/factory-patches.bin","rb");assert(presets);for(int i=0;i<factory_preset_count();++i){PatchData expected,actual;Track t={0};factory_preset_apply(&t,i);patch_get(&expected,&t);assert(fread(&actual,1,sizeof(actual),presets)==sizeof(actual));assert(!memcmp(&actual,&expected,sizeof(actual)));}fclose(presets);load("neon");song_default(&copy);assert(song_pack(&copy,packed)&&!memcmp(bytes,packed,sizeof(bytes)));
 const char *names[]={"synthwave","ambient"};
 for(int d=0;d<2;++d){load(names[d]);assert(song_valid(&song)&&song.bpm==(d?72:110));assert(song.arrangement.mode&&song.arrangement.length==4);for(int p=0;p<4;++p){assert(song.arrangement.slots[p].pattern==p&&song.arrangement.slots[p].repeats==2);for(int t=0;t<8;++t){int hits=0;for(int n=0;n<16;++n)hits+=song.patterns[p].tracks[t].steps[n].velocity!=0;assert(hits);}}
  if(!d){assert(song.patterns[0].tracks[0].patch.instrument==INST_ANALOG3);assert(song.patterns[0].tracks[0].synth.oscillators[0].wave==WAVE_SQUARE);assert(song.patterns[0].tracks[2].workflow.chord_enabled);}
  else{assert(song.patterns[0].tracks[0].patch.instrument==INST_PLUCK);assert(song.patterns[0].tracks[0].fx.delay>=40&&song.patterns[0].tracks[2].fx.reverb>=50);}
  assert(song_pack(&song,packed)&&song_unpack(&copy,packed,sizeof(packed)));assert(!memcmp(&song,&copy,sizeof(song)));
  for(int eco=0;eco<=1;++eco){song.arrangement.loop=0;engine_start(&engine,&song);engine.eco=eco;unsigned frames=0,mask=0;int peak=0;double power=0;char path[160];snprintf(path,sizeof(path),"artifacts/%s%s.pcm",names[d],eco?"-eco":"");FILE *f=fopen(path,"wb");assert(f);
   while(!engine.finished){engine_render(&engine,pcm,256);assert(frames<SAMPLE_RATE*60);frames+=256;mask|=1u<<engine.pattern;fwrite(pcm,2,256,f);for(int n=0;n<256;++n){int x=pcm[n]<0?-pcm[n]:pcm[n];assert(x<32767);if(x>peak)peak=x;power+=(double)x*x;}}
   fclose(f);assert(mask==15&&sqrt(power/frames)>100);printf("%s Eco %d: %.2f seconds, peak %d, RMS %.1f\n",names[d],eco,frames/(double)SAMPLE_RATE,peak,sqrt(power/frames));
  }
 }
 load("ambient");engine_start(&engine,&song);engine_render(&engine,wet,32000);for(int p=0;p<4;++p)for(int t=0;t<8;++t){Effects *fx=&song.patterns[p].tracks[t].fx;fx->chorus=fx->delay=fx->reverb=0;}engine_start(&engine,&song);engine_render(&engine,dry,32000);double difference=0;for(int n=0;n<32000;++n){double x=wet[n]-dry[n];difference+=x*x;}assert(sqrt(difference/32000)>20);
 puts("PASS: canonical Neon resource, distinct Analog/Juno and ambient demos, full eight-track chains, file round trips, audible wet effects and unclipped Normal/Eco output");
}
