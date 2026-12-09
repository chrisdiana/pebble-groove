#include "storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
static Engine e;
static Song s;
static int16_t a[64000],b[64000];
static void render(size_t n){int16_t buf[256];while(n){size_t count=n>256?256:n;engine_render(&e,buf,count);n-=count;}}
static void empty(void){song_default(&s);s.bpm=40;for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t){Track *tr=&s.patterns[p].tracks[t];tr->fx.chorus=tr->fx.delay=tr->fx.reverb=tr->fx.compressor=0;tr->eq=(Equalizer){0};for(int n=0;n<STEPS;++n)tr->steps[n].velocity=0;}s.master.eq=(Equalizer){0};s.master.compressor.amount=0;s.master.level=100;}
static Track *tone(int instrument){empty();Track *tr=&s.patterns[0].tracks[0];tr->patch=(Patch){.instrument=instrument,.wave=WAVE_SINE,.ratio=2,.level=100,.decay=100,.cutoff=40,.fm=50};tr->steps[0]=(Step){.note=60,.velocity=127,.cutoff=0};return tr;}
static void regression(void){
  uint8_t saved[SONG_V3_SIZE];FILE *f=fopen("tests/fixtures/song-v3.bin","rb");assert(f);assert(fread(saved,1,sizeof(saved),f)==sizeof(saved));fclose(f);assert(song_unpack(&s,saved,sizeof(saved)));
  /* Keep historical channel order for the bit-level DSP reference: noise seeds
     and shared effect summation depend on channel position. Migration is tested separately. */
  for(int p=0;p<PATTERNS;++p){Track arp=s.patterns[p].tracks[3];for(int t=3;t<7;++t)s.patterns[p].tracks[t]=s.patterns[p].tracks[t+1];s.patterns[p].tracks[7]=arp;}
  f=fopen("tests/fixtures/audio-v3.pcm","rb");assert(f);assert(fread(a,2,64000,f)==64000);fclose(f);
  engine_start(&e,&s);engine_render(&e,b,64000);double err=0,power=0;for(int i=0;i<64000;++i){double d=a[i]-b[i];err+=d*d;power+=(double)a[i]*a[i];}printf("Legacy echo RMS difference %.5f%%\n",100*sqrt(err/power));assert(sqrt(err/power)<0.01);
  for(int t=0;t<TRACKS;++t)for(int l=0;l<2;++l){s.patterns[0].tracks[t].synth.lfos[l].target=LFO_PITCH;s.patterns[0].tracks[t].synth.lfos[l].sync=3;s.patterns[0].tracks[t].synth.lfos[l].retrigger=1;}
  memcpy(a,b,sizeof(a));engine_start(&e,&s);engine_render(&e,b,64000);assert(!memcmp(a,b,sizeof(a)));
}
static void tuning_and_silence(void){
  Track *tr=tone(INST_ANALOG3);for(int o=0;o<3;++o)tr->synth.oscillators[o]=(AnalogOsc){WAVE_SINE,o,0,0,50};
  engine_start(&e,&s);engine_render(&e,a,4000);for(int n=0;n<4000;++n)assert(a[n]==0);
  uint32_t root=e.voices[0].osc_inc[0];assert(abs((int)(e.voices[0].osc_inc[1]-root*2))<=1);assert(abs((int)(e.voices[0].osc_inc[2]-root*4))<=3);
  tr->synth.oscillators[1].octave=0;tr->synth.oscillators[1].detune=12;
  engine_start(&e,&s);render(1);assert(fabs((double)e.voices[0].osc_inc[1]/e.voices[0].osc_inc[0]-pow(2,12.0/1200))<0.000002);
  for(int o=0;o<3;++o)tr->synth.oscillators[o]=(AnalogOsc){WAVE_SINE,0,0,0,50};
  tr->synth.oscillators[0].level=100;engine_start(&e,&s);engine_render(&e,a,4000);
  tr->synth.oscillators[1].level=100;engine_start(&e,&s);engine_render(&e,b,4000);
  double ea=0,eb=0;for(int n=0;n<4000;++n){ea+=(double)a[n]*a[n];eb+=(double)b[n]*b[n];}assert(sqrt(eb/ea)>1.99 && sqrt(eb/ea)<2.01);
}
static uint32_t hash(const int16_t *pcm,size_t n){uint32_t h=2166136261u;for(size_t i=0;i<n;++i)h=(h^(uint16_t)pcm[i])*16777619u;return h;}
static void fm_algorithms(void){
  Track *tr=tone(INST_FM4);uint32_t hashes[FM_ALGORITHM_COUNT];
  for(int algorithm=0;algorithm<FM_ALGORITHM_COUNT;++algorithm){tr->synth.algorithm=algorithm;engine_start(&e,&s);engine_render(&e,a,8000);hashes[algorithm]=hash(a,8000);for(int old=0;old<algorithm;++old)assert(hashes[old]!=hashes[algorithm]);}
  tr->synth.algorithm=FM_STACK;tr->patch.fm=0;engine_start(&e,&s);engine_render(&e,a,8000);
  tr->synth.operators[1].level=0;tr->synth.operators[2].level=0;tr->synth.operators[3].level=0;engine_start(&e,&s);engine_render(&e,b,8000);assert(!memcmp(a,b,16000));
  for(int o=0;o<4;++o)tr->synth.operators[o].level=0;engine_start(&e,&s);engine_render(&e,a,8000);for(int n=0;n<8000;++n)assert(a[n]==0);
  tr=tone(INST_FM4);tr->synth.feedback=0;engine_start(&e,&s);engine_render(&e,a,8000);tr->synth.feedback=75;engine_start(&e,&s);engine_render(&e,b,8000);assert(memcmp(a,b,16000));
}
static void lfos(void){
  Track *tr=tone(INST_ANALOG3);tr->synth.lfos[0]=(Lfo){LFO_SINE,10,0,LFO_OFF,0,0};engine_start(&e,&s);render(1600);uint32_t phase=e.lfos[0][0].phase;
  s.bpm=200;engine_start(&e,&s);render(1600);assert(e.lfos[0][0].phase==phase);
  tr->synth.lfos[0].sync=3;s.bpm=120;engine_start(&e,&s);render(8000);uint32_t fast=e.lfos[0][0].phase;
  s.bpm=60;engine_start(&e,&s);render(8000);uint32_t slow=e.lfos[0][0].phase;
  assert(fast>0xffff0000u && slow>0x7fff0000u && slow<0x80010000u);
  s.bpm=120;tr->synth.lfos[0]=(Lfo){LFO_SINE,10,0,LFO_OFF,0,0};tr->steps[1].velocity=100;
  engine_start(&e,&s);render(2000);phase=e.lfos[0][0].phase;render(1);assert(e.lfos[0][0].phase>phase);
  tr->synth.lfos[0].retrigger=1;engine_start(&e,&s);render(2000);render(1);assert(e.lfos[0][0].phase==4294967u);
  for(int target=1;target<LFO_TARGET_COUNT;++target){
    tr=tone(target==LFO_FM?INST_FM4:INST_ANALOG3);tr->synth.oscillators[0].wave=WAVE_SQUARE;tr->synth.oscillators[1].level=tr->synth.oscillators[2].level=0;
    engine_start(&e,&s);engine_render(&e,a,16000);tr->synth.lfos[0]=(Lfo){LFO_SQUARE,100,90,target,0,0};Song before=s;
    engine_start(&e,&s);engine_render(&e,b,16000);assert(memcmp(a,b,32000));assert(!memcmp(&before,&s,sizeof(s)));
  }
  tr=tone(INST_ANALOG3);tr->synth.lfos[0]=(Lfo){LFO_SINE,27,60,LFO_PITCH,0,0};tr->synth.lfos[1]=(Lfo){LFO_TRIANGLE,5,80,LFO_PULSE,2,1};
  engine_start(&e,&s);engine_render(&e,a,32000);engine_start(&e,&s);
  for(int off=0;off<32000;){int n=off%401+1;if(off+n>32000)n=32000-off;engine_render(&e,b+off,n);off+=n;}assert(!memcmp(a,b,64000));
}
static double alias_energy(const int32_t *wave,int fundamental,int type){double total=0;for(int k=1;k<128;++k){bool valid=false;for(int h=1;h*fundamental<128;++h)if(k==h*fundamental && (type==WAVE_SAW || h%2))valid=true;if(valid)continue;double re=0,im=0;for(int n=0;n<256;++n){double angle=6.283185307179586*k*n/256;re+=wave[n]*cos(angle);im+=wave[n]*sin(angle);}total+=re*re+im*im;}return total;}
static void bandlimiting(void){
  int32_t naive[256],corrected[256];for(int wave=WAVE_SAW;wave<=WAVE_SQUARE;++wave)for(int bin=40;bin<=48;bin+=8){uint32_t inc=(uint64_t)bin*4294967296ull/256,phase=0;
    for(int n=0;n<256;++n){naive[n]=wave==WAVE_SAW?(int32_t)(phase>>16)-32768:(phase<0x80000000u?32767:-32767);corrected[n]=analog_wave(phase,inc,wave,0x80000000u);phase+=inc;}
    double old=alias_energy(naive,bin,wave),now=alias_energy(corrected,bin,wave);assert(now<old*.6);
  }
}
static void stress(void){song_default(&s);for(int t=0;t<TRACKS;++t){Track *tr=&s.patterns[0].tracks[t];tr->patch.instrument=t%2?INST_FM4:INST_ANALOG3;tr->patch.decay=100;tr->patch.fm=100;tr->patch.level=100;tr->synth.feedback=100;tr->synth.algorithm=t%FM_ALGORITHM_COUNT;
    for(int o=0;o<3;++o)tr->synth.oscillators[o]=(AnalogOsc){o%2?WAVE_SAW:WAVE_SQUARE,2,50,100,o%2?95:5};
    for(int o=0;o<4;++o)tr->synth.operators[o]=(FmOperator){8,100,99};
    tr->synth.lfos[0]=(Lfo){LFO_SQUARE,100,100,LFO_PITCH,1,1};tr->synth.lfos[1]=(Lfo){LFO_HOLD,100,100,LFO_PULSE,0,0};
    tr->fx=(Effects){100,100,100,100,1,90,100,100,100,0,100};tr->eq=(Equalizer){.low=12,.mid=12,.high=12,.low_mid=12,.high_mid=12};
    for(int n=0;n<STEPS;++n)tr->steps[n]=(Step){.note=96,.velocity=127,.cutoff=100};
  }s.master.eq=(Equalizer){.low=12,.mid=12,.high=12,.low_mid=12,.high_mid=12};s.master.compressor=(Compressor){100,0,100};assert(song_valid(&s));engine_start(&e,&s);render(128000);
}
int main(void){regression();tuning_and_silence();fm_algorithms();lfos();bandlimiting();stress();puts("PASS: v3 audio within 1% RMS with compressed echo; exact disabled-LFO regression, 3-osc tuning/mix, 4-op algorithms/feedback, LFO timing/routing/retrigger, block invariance, PolyBLEP alias reduction, eight-engine stress");}
