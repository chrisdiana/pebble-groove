#include "storage.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static Song s,restored;static Engine e;static int16_t pcm[4096],reference[4096];static uint8_t packed[SONG_PACKED_SIZE];
static Track *tone(void){song_default(&s);s.bpm=40;s.master.compressor.amount=0;for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t){Track *tr=&s.patterns[p].tracks[t];for(int n=0;n<STEPS;++n)tr->steps[n]=(Step){.note=60};tr->fx.chorus=tr->fx.delay=tr->fx.reverb=tr->fx.compressor=0;}Track *tr=&s.patterns[0].tracks[0];tr->patch=(Patch){.instrument=INST_ANALOG3,.wave=WAVE_SINE,.ratio=2,.level=100,.decay=100,.cutoff=100};for(int o=0;o<3;++o)tr->synth.oscillators[o]=(AnalogOsc){WAVE_SINE,0,0,0,50};tr->steps[0]=(Step){.note=69,.velocity=127};return tr;}
static void render(void){engine_start(&e,&s);e.solo=0;engine_render(&e,pcm,4096);}
static double energy(void){double sum=0;for(int i=512;i<4096;++i)sum+=(double)pcm[i]*pcm[i];return sqrt(sum/3584);}
static double component(double hz){double re=0,im=0;for(int i=512;i<4096;++i){double a=6.283185307179586*hz*i/SAMPLE_RATE;re+=pcm[i]*cos(a);im+=pcm[i]*sin(a);}return re*re+im*im;}
static void sub_noise(void){Track *tr=tone();render();for(int i=0;i<4096;++i)assert(pcm[i]==0);tr->timbre.sub=100;render();assert(energy()>300);assert(component(220)>component(440)*100);memcpy(reference,pcm,sizeof(pcm));tr->timbre.sub=0;tr->timbre.noise=100;render();assert(energy()>300);assert(memcmp(reference,pcm,sizeof(pcm)));memcpy(reference,pcm,sizeof(pcm));render();assert(!memcmp(reference,pcm,sizeof(pcm)));}
static double filtered(int filter,int note){Track *tr=tone();tr->synth.oscillators[0].level=100;tr->steps[0].note=note;tr->patch.cutoff=40;tr->timbre.filter=filter;render();return energy();}
static void filters(void){double lp2=filtered(FILTER_LP2,96),lp4=filtered(FILTER_LP4,96);assert(lp4<lp2*.4);double hp_low=filtered(FILTER_HP,36),hp_high=filtered(FILTER_HP,96);assert(hp_high>hp_low*3);double bp_low=filtered(FILTER_BP,36),bp_mid=filtered(FILTER_BP,69),bp_high=filtered(FILTER_BP,96);assert(bp_mid>bp_low*2 && bp_mid>bp_high*1.1);printf("Filters: LP2/LP4 high %.1f/%.1f; HP low/high %.1f/%.1f; BP low/mid/high %.1f/%.1f/%.1f\n",lp2,lp4,hp_low,hp_high,bp_low,bp_mid,bp_high);}
static void routing(void){for(int target=LFO_OSC1;target<LFO_TARGET_COUNT;++target){Track *tr=tone();for(int o=0;o<3;++o)tr->synth.oscillators[o].level=30;tr->timbre.sub=tr->timbre.noise=30;render();memcpy(reference,pcm,sizeof(pcm));tr->synth.lfos[0]=(Lfo){LFO_SQUARE,10,100,target,0,0};render();assert(memcmp(reference,pcm,sizeof(pcm)));assert(e.modulation[0].value[target-1]!=0);}}
static void codec(void){Track *tr=tone();tr->timbre=(Timbre){87,63,FILTER_BP,0,0};tr->synth.lfos[1].target=LFO_NOISE;patch_get(&s.presets[2],tr);s.preset_mask=4;assert(song_pack(&s,packed));assert(song_unpack(&restored,packed,sizeof(packed)));assert(!memcmp(&s,&restored,sizeof(s)));factory_preset_apply(tr,0);assert(!tr->timbre.sub&&!tr->timbre.noise&&tr->timbre.filter==FILTER_LP2);patch_set(tr,&restored.presets[2]);assert(tr->timbre.sub==87&&tr->timbre.noise==63&&tr->timbre.filter==FILTER_BP);FILE *f=fopen("tests/fixtures/song-v7.bin","rb");assert(f);uint8_t old[SONG_V7_SIZE];assert(fread(old,1,sizeof(old),f)==sizeof(old));fclose(f);assert(song_unpack(&restored,old,sizeof(old)));for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t){Timbre *v=&restored.patterns[p].tracks[t].timbre;assert(!v->sub&&!v->noise&&v->filter==FILTER_LP2);}}
static void extremes(void){for(int mode=0;mode<FILTER_COUNT;++mode)for(int cutoff=1;cutoff<=100;cutoff+=99){Track *tr=tone();tr->timbre=(Timbre){100,100,mode,0,0};tr->patch.cutoff=cutoff;tr->patch.resonance=100;tr->workflow.amp_mode=1;tr->workflow.release=100;tr->workflow.voice_mode=VOICE_POLY;tr->workflow.chord_enabled=1;tr->patch.chord=CHORD_DOM13;for(int n=0;n<STEPS;++n)tr->steps[n]=(Step){.note=48,.velocity=127};for(int o=0;o<3;++o)tr->synth.oscillators[o]=(AnalogOsc){WAVE_SQUARE,2,50,100,5};tr->synth.lfos[0]=(Lfo){LFO_SQUARE,100,100,LFO_NOISE,0,1};tr->synth.lfos[1]=(Lfo){LFO_HOLD,100,100,LFO_OSC3,0,1};for(int t=1;t<TRACKS;++t)s.patterns[0].tracks[t]=*tr;engine_start(&e,&s);for(int b=0;b<24;++b)engine_render(&e,pcm,4096);}}
static void percussion_presets(void){
 static const int instruments[]={INST_TOM,INST_KICK,INST_SNARE,INST_HAT};
 for(int i=0;i<4;++i){Track *tr=tone();tr->patch.instrument=instruments[i];render();memcpy(reference,pcm,sizeof(pcm));tr->patch.instrument=INST_PERC;tr->timbre.perc=i+1;render();assert(!memcmp(reference,pcm,sizeof(pcm)));}
 Track *tr=tone();tr->patch.instrument=INST_PERC;tr->synth.operators[0].ratio=0;render();memcpy(reference,pcm,sizeof(pcm));tr->synth.operators[0].ratio=8;render();assert(!memcmp(reference,pcm,sizeof(pcm)));
 for(int i=0;i<INST_COUNT;++i){uint8_t n=instrument_next(i,1);assert(n!=INST_KICK&&n!=INST_SNARE&&n!=INST_HAT&&n!=INST_TOM);}
 for(int i=0;i<factory_preset_count();++i){factory_preset_apply(tr,i);assert(song_valid(&s));}
 FILE *f=fopen("tests/fixtures/song-v8.bin","rb");assert(f);uint8_t old[SONG_V8_SIZE];assert(fread(old,1,sizeof(old),f)==sizeof(old));fclose(f);assert(song_unpack(&restored,old,sizeof(old)));for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t)assert(restored.patterns[p].tracks[t].timbre.perc==0);
}
static void melodic_presets(void){
 assert(factory_preset_count()==61);uint32_t hashes[24];FILE *demo=fopen("artifacts/melodic-presets.pcm","wb");assert(demo);
 for(int i=37;i<factory_preset_count();++i){Track *tr=tone();Step original=tr->steps[0];tr->muted=1;factory_preset_apply(tr,i);assert(tr->muted==1 && !memcmp(&original,&tr->steps[0],sizeof(Step)));tr->muted=0;assert(song_valid(&s));
  assert(strlen(factory_preset_name(i))<=16);uint32_t hash=2166136261u;int64_t sum=0;
  engine_start(&e,&s);e.solo=0;
  for(int b=0;b<4;++b){engine_render(&e,pcm,4096);assert(fwrite(pcm,sizeof(pcm),1,demo)==1);for(int n=0;n<4096;++n){sum+=(int64_t)pcm[n]*pcm[n];hash=(hash^(uint16_t)pcm[n])*16777619u;}}
  assert(sum>1000000);for(int j=0;j<i-37;++j)assert(hashes[j]!=hash);hashes[i-37]=hash;
  PatchData patch;patch_get(&patch,tr);assert(song_pack(&s,packed));assert(song_unpack(&restored,packed,sizeof(packed)));PatchData copy;patch_get(&copy,&restored.patterns[0].tracks[0]);assert(!memcmp(&patch,&copy,sizeof(patch)));
 }
 fclose(demo);puts("PASS: 24 distinct audible melodic presets, sequencer/mute preservation, v9 patch round trips");
}
int main(void){_Static_assert(sizeof(EnvelopeState)==16,"Compact envelope bound");percussion_presets();melodic_presets();sub_noise();filters();routing();codec();extremes();puts("PASS: sub octave/noise, four filter responses/extremes, five new LFO targets, v9/preset round trips and v7/v8 defaults");}
