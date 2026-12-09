#include "groove.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static Song song;
static Engine engine;
static void render(size_t samples) {
  int16_t buffer[257];
  while(samples) {size_t n=samples>257?257:samples;engine_render(&engine,buffer,n);samples-=n;}
}
static void empty_song(void) {
  song_default(&song);
  for(int p=0;p<PATTERNS;++p) for(int t=0;t<TRACKS;++t)
    for(int n=0;n<STEPS;++n) song.patterns[p].tracks[t].steps[n].velocity=0;
}
static void validation(void) {
  song_default(&song);assert(song_valid(&song));
  song.bpm=0;assert(!song_valid(&song));song_default(&song);
  song.patterns[3].tracks[3].patch.ratio=0;assert(!song_valid(&song));song_default(&song);
  song.patterns[2].tracks[1].steps[15].note=127;assert(!song_valid(&song));
}
static void tempo_and_swing(void) {
  for(int bpm=40;bpm<=240;++bpm) for(int swing=0;swing<=50;swing+=5) {
    song_default(&song);song.bpm=bpm;song.swing=swing;
    uint32_t frac=0;uint64_t total=0;
    for(int n=0;n<1600;++n) total+=engine_step_duration(&song,n%16,&frac);
    double expected=1600.0*SAMPLE_RATE*15/bpm;
    assert(fabs(total-expected)<1.1);
    frac=0;
    uint32_t a=engine_step_duration(&song,0,&frac),b=engine_step_duration(&song,1,&frac);
    assert(a+1>=b);
    assert(fabs(a-(double)SAMPLE_RATE*15/bpm*(100+swing)/100)<1.1);
    assert(fabs(b-(double)SAMPLE_RATE*15/bpm*(100-swing)/100)<1.1);
  }
  song_default(&song);song.bpm=120;engine_start(&engine,&song);
  render(32000);assert(engine.steps_played==16);assert(engine.step==15);
  render(1);assert(engine.steps_played==17);assert(engine.step==0);
}
static void pattern_queue(void) {
  song_default(&song);song.bpm=120;engine_start(&engine,&song);
  render(100);engine_queue(&engine,2);render(31900);
  assert(engine.pattern==0 && engine.queued==2);
  render(1);assert(engine.pattern==2 && engine.step==0 && song.current==2 && engine.queued==-1);
  engine_queue(&engine,3);engine_queue(&engine,2);assert(engine.queued==-1);
}
static void block_independence(void) {
  enum { COUNT=40000 };int16_t *a=malloc(COUNT*2),*b=malloc(COUNT*2);assert(a&&b);
  song_default(&song);song.bpm=137;song.swing=33;
  engine_start(&engine,&song);engine_render(&engine,a,COUNT);
  engine_start(&engine,&song);
  for(size_t off=0;off<COUNT;) {size_t n=(off*17)%511+1;if(off+n>COUNT)n=COUNT-off;engine_render(&engine,b+off,n);off+=n;}
  assert(!memcmp(a,b,COUNT*2));free(a);free(b);
}
static void solo_skips_inaudible_effects(void) {
  song_default(&song);engine_start(&engine,&song);engine.solo=0;
  EffectState before=engine.fx[1];render(4096);
  /* Silent channels must not consume chorus/delay/reverb/compressor work. */
  assert(!memcmp(&before,&engine.fx[1],sizeof(before)));
  /* Rejoining invalidates old delay history rather than replaying a frozen tail. */
  engine.delay[1][100]=123;engine.solo=-1;render(1);
  assert(engine.fx[1].delay_age==0); /* Invalidated without a blocking ring clear. */
}
static void silence_mute_solo(void) {
  int16_t pcm[4096];empty_song();engine_start(&engine,&song);engine_render(&engine,pcm,4096);
  for(int n=0;n<4096;++n) assert(pcm[n]==0);
  song_default(&song);for(int t=0;t<TRACKS;++t)song.patterns[0].tracks[t].muted=1;
  engine_start(&engine,&song);engine_render(&engine,pcm,4096);
  for(int n=0;n<4096;++n) assert(pcm[n]==0);
  engine_start(&engine,&song);engine.solo=0;engine_render(&engine,pcm,4096);
  int peak=0;for(int n=0;n<4096;++n)if(abs(pcm[n])>peak)peak=abs(pcm[n]);assert(peak>1000);
  /* Muting a sounding voice must silence its tail on the next rendered sample. */
  engine.solo=-1;engine_render(&engine,pcm,100);
  for(int n=0;n<100;++n)assert(pcm[n]==0);
}
static void notes_locks_and_sound(void) {
  empty_song();Track *tr=&song.patterns[0].tracks[3];
  tr->steps[0]=(Step){.note=60,.velocity=100,.cutoff=81};tr->patch.tune=12;
  engine_start(&engine,&song);render(1);
  assert(engine.voices[3].cutoff==81);
  uint32_t high=engine.voices[3].increment;
  tr->patch.tune=0;tr->steps[0].cutoff=0;tr->patch.cutoff=19;
  engine_start(&engine,&song);render(1);
  assert(engine.voices[3].cutoff==19);
  assert(abs((int)(high-2*engine.voices[3].increment))<=1);
  /* Patch changes take effect on the next trigger, including instrument choice. */
  tr->steps[1]=(Step){.note=64,.velocity=110,.cutoff=0};tr->patch.instrument=INST_FM;
  render(2200);assert(engine.voices[3].patch.instrument==INST_FM);
}
static void instrument_extremes(void) {
  int16_t pcm[4096];
  for(int inst=0;inst<INST_COUNT;++inst)for(int wave=0;wave<WAVE_COUNT;++wave)for(int extreme=0;extreme<2;++extreme) {
    empty_song();
    for(int t=0;t<TRACKS;++t) {
      Track *tr=&song.patterns[0].tracks[t];
      tr->patch=(Patch){.instrument=inst,.wave=wave,.attack=extreme?100:0,.decay=100,
        .cutoff=extreme?100:1,.resonance=100,.fm=100,.ratio=8,.level=100,.tune=extreme?24:-24};
      for(int n=0;n<STEPS;++n) tr->steps[n]=(Step){.note=extreme?96:12,.velocity=127,.cutoff=0};
    }
    assert(song_valid(&song));engine_start(&engine,&song);
    for(int block=0;block<16;++block) {
      engine_render(&engine,pcm,4096);
      for(int n=0;n<4096;++n)assert(pcm[n]>=-32767);
    }
  }
  /* Every instrument produces actual audio, not merely a successful API call. */
  for(int inst=0;inst<INST_COUNT;++inst) {
    empty_song();Track *tr=&song.patterns[0].tracks[0];tr->patch.instrument=inst;
    tr->steps[0]=(Step){.note=60,.velocity=127,.cutoff=0};engine_start(&engine,&song);engine_render(&engine,pcm,4096);
    int peak=0;for(int n=0;n<4096;++n)if(abs(pcm[n])>peak)peak=abs(pcm[n]);assert(peak>500);
  }
}
static void effects_and_chords(void) {
  enum {COUNT=24000};static int16_t dry[COUNT],wet[COUNT],isolated[COUNT];
  empty_song();song.bpm=40;
  for(int t=0;t<TRACKS;++t) {
    Effects *fx=&song.patterns[0].tracks[t].fx;
    fx->chorus=fx->delay=fx->reverb=fx->compressor=0;
  }
  Track *tr=&song.patterns[0].tracks[7];
  tr->patch=(Patch){.instrument=INST_SYNTH,.wave=WAVE_SINE,.decay=8,.cutoff=100,.ratio=2,.level=100};
  tr->steps[0]=(Step){.note=60,.velocity=127,.cutoff=0};
  engine_start(&engine,&song);engine_render(&engine,dry,COUNT);
  for(int effect=0;effect<4;++effect) {
    Effects base=tr->fx;
    if(effect==0){tr->fx.chorus=100;tr->fx.chorus_depth=100;}
    if(effect==1){tr->fx.delay=80;tr->fx.delay_time=10;tr->fx.feedback=60;}
    if(effect==2){tr->fx.reverb=100;tr->fx.room=90;}
    if(effect==3){tr->fx.compressor=100;tr->fx.threshold=1;}
    engine_start(&engine,&song);engine_render(&engine,wet,COUNT);
    assert(memcmp(dry,wet,sizeof(dry)));
    long long dry_energy=0,wet_energy=0,tail=0;
    for(int n=0;n<COUNT;++n) {
      dry_energy+=(long long)dry[n]*dry[n];wet_energy+=(long long)wet[n]*wet[n];
      if(n>3000)tail+=(long long)wet[n]*wet[n];
    }
    if(effect==1||effect==2)assert(tail>10000); /* Actual echoes / reverb after the note ends. */
    if(effect==3)assert(wet_energy<dry_energy/2); /* A compressor, not just a label. */
    tr->fx=base;
  }
  /* Wet controls on a silent channel cannot process another channel's sound. */
  Effects *other=&song.patterns[0].tracks[0].fx;
  other->chorus=other->delay=other->reverb=other->compressor=100;
  engine_start(&engine,&song);engine_render(&engine,isolated,COUNT);assert(!memcmp(dry,isolated,sizeof(dry)));
  tr->fx.reverb=100;engine_start(&engine,&song);render(4000);tr->muted=1;
  engine_render(&engine,wet,COUNT);for(int n=0;n<COUNT;++n)assert(wet[n]==0); /* Mute includes tails. */
  tr->muted=0;tr->fx.reverb=0;tr->patch.instrument=INST_CHORD;
  engine_start(&engine,&song);engine_render(&engine,wet,COUNT);
  assert(engine.voices[7].chord_inc[0]>engine.voices[7].increment);
  assert(engine.voices[7].chord_inc[1]>engine.voices[7].chord_inc[0]);assert(memcmp(dry,wet,sizeof(dry)));
  song_default(&song);
  for(int t=0;t<TRACKS;++t) {
    assert(track_name(t)[0]);
    engine_start(&engine,&song);engine.solo=t;engine_render(&engine,wet,COUNT);
    engine_render(&engine,wet,COUNT); /* Includes the late tom hit in the bar. */
    int peak=0;for(int n=0;n<COUNT;++n)if(abs(wet[n])>peak)peak=abs(wet[n]);assert(peak>50);
  }
  /* All eight chains at maximum settings, including delay feedback and makeup. */
  for(int t=0;t<TRACKS;++t) {
    Track *v=&song.patterns[0].tracks[t];
    v->fx=(Effects){100,100,100,100,1,90,100,100,100,0,100};
    v->patch.level=100;v->patch.decay=100;
    for(int n=0;n<STEPS;++n)v->steps[n].velocity=127;
  }
  assert(song_valid(&song));engine_start(&engine,&song);
  for(int n=0;n<8;++n)engine_render(&engine,wet,COUNT);
}
static double eq_response(Equalizer settings,double frequency) {
  EqualizerState state={0};double input_energy=0,output_energy=0;
  for(int n=0;n<32000;++n) {
    int input=(int)(5000*sin(6.283185307179586*frequency*n/SAMPLE_RATE));
    int output=equalizer_process(&state,&settings,input);
    if(n>16000){input_energy+=(double)input*input;output_energy+=(double)output*output;}
  }
  return sqrt(output_energy/input_energy);
}
/* Original wide arithmetic is the oracle for the watch's fast path. */
static int32_t compressor_reference(CompressorState *s,const Compressor *p,int32_t x){
  int32_t mag=x<0?-x:x,d=mag-s->envelope;
  s->envelope+=d>0?(d+15)/16:-((-d+2047)/2048);
  int32_t threshold=128+p->threshold*326,g=32768;
  if(s->envelope>threshold)g=(int64_t)(threshold+(s->envelope-threshold)/4)*32768/s->envelope;
  d=g-s->gain;s->gain+=d<0?-((-d+15)/16):(d+511)/512;
  int32_t y=(int64_t)x*s->gain/32768;
  y=(int64_t)y*(100+p->makeup*3)/100;
  return x+(int64_t)(y-x)*p->amount/100;
}
static void compressor_exact_fast_path(void){
  CompressorState actual={.gain=32768},expected=actual;uint32_t rng=17;
  for(int i=0;i<100000;++i){
    rng=rng*1664525u+1013904223u;
    int32_t x=(int32_t)(rng%2000001)-1000000;
    if(i&1)x/=32; /* Cover track range and master headroom. */
    Compressor p={(rng>>24)%101,(rng>>16)%101,(rng>>8)%101};
    assert(compressor_process(&actual,&p,x)==compressor_reference(&expected,&p,x));
    assert(!memcmp(&actual,&expected,sizeof(actual)));
  }
}
static void master_and_eq(void) {
  EqualizerState state={0};Equalizer flat={0};
  for(int n=0;n<40000;++n) {
    int32_t value=(n*1723)%200001-100000;assert(equalizer_process(&state,&flat,value)==value);
  }
  for(int db=-12;db<=12;++db) {
    state=(EqualizerState){0};Equalizer all={.low=db,.mid=db,.high=db,.low_mid=db,.high_mid=db};
    double gain=pow(10,db/20.0);
    for(int n=0;n<1000;++n) {
      int32_t value=(n*5731)%100001-50000;
      assert(fabs(equalizer_process(&state,&all,value)-value*gain)<2.0);
    }
  }
  double lo=eq_response((Equalizer){.low=12,.mid=0,.high=0,.low_mid=0,.high_mid=0},30),hi=eq_response((Equalizer){.low=0,.mid=0,.high=12,.low_mid=0,.high_mid=12},6000);
  assert(lo>3.7 && lo<4.1);assert(hi>3.7 && hi<4.1);
  assert(eq_response((Equalizer){.low=-12,.mid=0,.high=0,.low_mid=0,.high_mid=0},30)<0.32);
  assert(eq_response((Equalizer){.low=0,.mid=0,.high=-12,.low_mid=0,.high_mid=-12},6000)<0.35);
  assert(eq_response((Equalizer){.low=0,.mid=12,.high=0,.low_mid=12,.high_mid=0},800)>2.8);
  assert(eq_response((Equalizer){.low=0,.mid=-12,.high=0,.low_mid=-12,.high_mid=0},800)<0.6);
  CompressorState comp={.gain=32768};Compressor settings={100,10,0};
  int result=0;for(int n=0;n<16000;++n)result=compressor_process(&comp,&settings,100000);
  assert(result>20000 && result<30000); /* Master compression sees headroom above 16-bit. */
  settings.amount=0;assert(compressor_process(&comp,&settings,100000)==100000);
  enum {N=8000};static int16_t full[N],half[N],wet[N];
  song_default(&song);engine_start(&engine,&song);engine_render(&engine,full,N);
  song.master.level=50;engine_start(&engine,&song);engine_render(&engine,half,N);
  for(int n=0;n<N;++n)assert(abs(half[n]-full[n]/2)<=1);
  song.master.level=0;engine_start(&engine,&song);engine_render(&engine,wet,N);
  for(int n=0;n<N;++n)assert(wet[n]==0);
  song.master.level=100;song.master.eq=(Equalizer){.low=6,.mid=-4,.high=8,.low_mid=-4,.high_mid=8};song.master.compressor=(Compressor){75,10,20};
  song.patterns[0].tracks[0].eq=(Equalizer){.low=-8,.mid=6,.high=2,.low_mid=6,.high_mid=2};
  engine_start(&engine,&song);engine_render(&engine,full,N);engine_start(&engine,&song);
  for(int off=0;off<N;) {int length=off%333+1;if(off+length>N)length=N-off;engine_render(&engine,wet+off,length);off+=length;}
  assert(!memcmp(full,wet,sizeof(full)));
  for(int t=0;t<TRACKS;++t) {
    Track *tr=&song.patterns[0].tracks[t];tr->eq=(Equalizer){.low=12,.mid=12,.high=12,.low_mid=12,.high_mid=12};tr->patch.level=100;
    tr->fx.compressor=100;tr->fx.threshold=0;tr->fx.makeup=100;
    for(int n=0;n<STEPS;++n)tr->steps[n].velocity=127;
  }
  song.master.eq=(Equalizer){.low=12,.mid=12,.high=12,.low_mid=12,.high_mid=12};song.master.compressor=(Compressor){100,0,100};
  assert(song_valid(&song));engine_start(&engine,&song);for(int n=0;n<8;++n)engine_render(&engine,wet,N);
  song.master.eq.low=13;assert(!song_valid(&song));song.master.eq.low=12;
  song.patterns[0].tracks[7].eq.high=-13;assert(!song_valid(&song));
}
static void write_u32(FILE *f,uint32_t x) {for(int n=0;n<4;++n)fputc((x>>(8*n))&255,f);}
static void write_u16(FILE *f,uint16_t x) {fputc(x&255,f);fputc(x>>8,f);}
static void demo(const char *path) {
  FILE *f=fopen(path,"wb");assert(f);uint32_t samples=16*SAMPLE_RATE;
  fwrite("RIFF",1,4,f);write_u32(f,36+samples*2);fwrite("WAVEfmt ",1,8,f);write_u32(f,16);
  write_u16(f,1);write_u16(f,1);write_u32(f,SAMPLE_RATE);write_u32(f,SAMPLE_RATE*2);write_u16(f,2);write_u16(f,16);
  fwrite("data",1,4,f);write_u32(f,samples*2);
  song_default(&song);song.bpm=120;engine_start(&engine,&song);
  int16_t pcm[256];
  for(uint32_t off=0;off<samples;off+=256) {
    if(off==64000)engine_queue(&engine,1);
    if(off==128000)engine_queue(&engine,2);
    if(off==192000)engine_queue(&engine,3);
    engine_render(&engine,pcm,256);for(int n=0;n<256;++n)write_u16(f,(uint16_t)pcm[n]);
  }
  fclose(f);
}
int main(int argc,char **argv) {
  compressor_exact_fast_path();solo_skips_inaudible_effects();validation();tempo_and_swing();pattern_queue();block_independence();silence_mute_solo();notes_locks_and_sound();instrument_extremes();effects_and_chords();master_and_eq();
  puts("PASS: validation, tempo/swing, bar queue, block invariance, mute/solo, pitch/locks, synth extremes, chorus/delay/reverb/compressor, FX isolation, chords, master level/compressor/EQ, track EQ response, eight-track stress");
  if(argc>1){demo(argv[1]);printf("Wrote %s\n",argv[1]);}
  return 0;
}
