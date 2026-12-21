#include "ui_names.h"
#include "groove.h"
#include <string.h>
#include "tables.h"
#define MAX_INCREMENT 1932735283u /* 0.45 cycles/sample, including pitch modulation. */
static int clamp(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
/* Exact affine residuals: all 801 original Q20 pitch ratios, using half
   the table RAM. No interpolation or pitch approximation is introduced. */
#include "pitch_residuals.h"
const char *fm_algorithm_name(uint8_t i){
#ifdef GROOVE_WATCH_UI
 return ui_name(23,i<FM_ALGORITHM_COUNT?i:0);
#else
static const char *n[]={"Stack","Pairs","Branch","Mixed","Additive"};return n[i<FM_ALGORITHM_COUNT?i:0];
#endif
}
const char *lfo_shape_name(uint8_t i){
#ifdef GROOVE_WATCH_UI
 return ui_name(24,i<LFO_SHAPE_COUNT?i:0);
#else
static const char *n[]={"Sine","Triangle","Ramp","Square","S&H"};return n[i<LFO_SHAPE_COUNT?i:0];
#endif
}
const char *lfo_target_name(uint8_t i){
#ifdef GROOVE_WATCH_UI
 return ui_name(25,i<LFO_TARGET_COUNT?i:0);
#else
static const char *n[]={"Off","Pitch","Cutoff","Level","Pulse","FM amt","Reson.","Osc1 lvl","Osc2 lvl","Osc3 lvl","Sub lvl","Noise lvl"};return n[i<LFO_TARGET_COUNT?i:0];
#endif
}
const char *lfo_sync_name(uint8_t i){
#ifdef GROOVE_WATCH_UI
 return ui_name(26,i<8?i:0);
#else
static const char *n[]={"Free","1/16","1/8","1/4","1/2","1 bar","2 bars","4 bars"};return n[i<8?i:0];
#endif
}
const char *filter_name(uint8_t i){
#ifdef GROOVE_WATCH_UI
 return ui_name(27,i<FILTER_COUNT?i:0);
#else
static const char *n[]={"LP 2-pole","LP 4-pole","High-pass","Band-pass"};return n[i<FILTER_COUNT?i:0];
#endif
}
void track_synthesis_default(Track *t){
  t->timbre=(Timbre){0};
  t->synth=(Synthesis){.oscillators={{WAVE_SAW,0,0,100,50},{WAVE_SAW,0,-7,70,50},{WAVE_SQUARE,0,7,50,50}},
    .operators={{1,100,100},{2,50,55},{1,75,100},{3,35,25}},.algorithm=FM_PAIRS,
    .lfos={{LFO_SINE,10,0,LFO_OFF,0,0},{LFO_TRIANGLE,5,0,LFO_OFF,0,0}}};
}
bool synthesis_valid(const Synthesis *s){
  if(s->algorithm>=FM_ALGORITHM_COUNT || s->feedback>100)return false;
  for(int o=0;o<3;++o){const AnalogOsc *v=&s->oscillators[o];if(v->wave>=WAVE_COUNT || v->octave<-2 || v->octave>2 || v->detune<-50 || v->detune>50 || v->level>100 || v->pulse<5 || v->pulse>95)return false;}
  for(int o=0;o<4;++o){const FmOperator *v=&s->operators[o];if(v->ratio>8 || v->level>100 || v->decay>100)return false;}
  for(int l=0;l<2;++l){const Lfo *v=&s->lfos[l];if(v->shape>=LFO_SHAPE_COUNT || v->rate<1 || v->rate>100 || v->depth>100 || v->target>=LFO_TARGET_COUNT || v->sync>7 || v->retrigger>1)return false;}
  return true;
}
static uint32_t random_next(uint32_t *seed){uint32_t x=*seed;x^=x<<13;x^=x>>17;x^=x<<5;*seed=x;return x;}
void synthesis_start(Engine *e){
  for(int t=0;t<TRACKS;++t){e->modulation[t].pitch_scale=1048576;
    for(int l=0;l<2;++l){LfoState *s=&e->lfos[t][l];s->seed=0x1f123bb5u+7919*t+137*l;s->held=(int16_t)(random_next(&s->seed)>>16);}
  }
}
static uint32_t limit_increment(uint64_t increment){return increment>MAX_INCREMENT?MAX_INCREMENT:increment;}
void synthesis_retune_voice(Voice *v,int32_t cents){
  cents=clamp(cents,0,12700);int note=cents/100,rem=cents%100;
  v->increment=limit_increment((uint64_t)note_increment(note)*cents_scale(rem+400)/1048576);
  if(v->patch.instrument==INST_ANALOG3)for(int o=0;o<3;++o){AnalogOsc *p=&v->synth.oscillators[o];int n=clamp(note+p->octave*12,0,127);v->osc_inc[o]=limit_increment((uint64_t)note_increment(n)*cents_scale(rem+p->detune+400)/1048576);}
  if(v->patch.instrument==INST_FM4)for(int o=0;o<4;++o){FmOperator *p=&v->synth.operators[o];v->op_inc[o]=limit_increment(p->ratio?(uint64_t)v->increment*p->ratio:v->increment/2);}
  for(int o=0;o<v->chord_count-1;++o)v->chord_inc[o]=note_increment(clamp(note+v->workflow.intervals[o+1]-v->workflow.intervals[0],0,127));
}
void synthesis_prepare_voice(Voice *v,const Track *tr,int32_t cents){v->synth=tr->synth;
  if(v->patch.instrument==INST_FM4)for(int o=0;o<4;++o){FmOperator *p=&v->synth.operators[o];v->op_decay[o]=p->decay==100?0:160+p->decay*160;}
  synthesis_retune_voice(v,cents);
}
void synthesis_retrigger(Engine *e,int t){Track *tr=&e->song->patterns[e->pattern].tracks[t];
  for(int l=0;l<2;++l)if(tr->synth.lfos[l].retrigger){LfoState *s=&e->lfos[t][l];s->phase=0;s->held=(int16_t)(random_next(&s->seed)>>16);}
}
void synthesis_trigger(Engine *e,int t,int note){synthesis_prepare_voice(&e->voices[t],&e->song->patterns[e->pattern].tracks[t],note*100);synthesis_retrigger(e,t);}
static int32_t lfo_value(const LfoState *s,uint8_t shape){
  int32_t ramp=(int32_t)(s->phase>>16)-32768;
  switch(shape){case LFO_TRIANGLE:return (ramp<0?-ramp:ramp)*2-32768;case LFO_SAW:return ramp;case LFO_SQUARE:return s->phase&0x80000000u?-32767:32767;case LFO_HOLD:return s->held;default:return sine_sample(s->phase>>24);}
}
void synthesis_tick(Engine *e){
  if((e->samples&15)==0){
    for(int t=0;t<TRACKS;++t){Modulation *m=&e->modulation[t];memset(m->target,0,sizeof(m->target));
      for(int l=0;l<2;++l){const Lfo *p=&e->song->patterns[e->pattern].tracks[t].synth.lfos[l];LfoState *s=&e->lfos[t][l];int32_t wave=lfo_value(s,p->shape);
        if(p->depth && p->target!=LFO_OFF){int32_t value=p->target==LFO_LEVEL?(wave-32767)*p->depth/200:wave*p->depth/100;m->target[p->target-1]+=value;}
        uint32_t increment;
        /* 2^32 = 286331*15000+2296 = 429496*10000+7296.
           Quotient/remainder scaling stays exact using bounded 32-bit products.
           Dividing by a power of two after truncation gives the same synced tick. */
        _Static_assert(SAMPLE_RATE==16000,"LFO clock assumes a 1kHz control rate");
        if(p->sync){uint32_t base=286331u*e->song->bpm+2296u*e->song->bpm/15000u;increment=base>>(p->sync-1);}
        else increment=429496u*p->rate+7296u*p->rate/10000u; /* rate / 10 Hz. */
        uint32_t old=s->phase;s->phase+=increment;if(s->phase<old)s->held=(int16_t)(random_next(&s->seed)>>16);
      }
      m->moving=0;
      for(int d=0;d<LFO_ROUTES;++d)if(m->value[d]!=m->target[d])m->moving|=1u<<d;
    }
  }
  int remaining=16-(e->samples&15);
  for(int t=0;t<TRACKS;++t){
    Modulation *m=&e->modulation[t];uint32_t moving=m->moving;
    if(!moving)continue;
    for(uint32_t mask=moving;mask;mask&=mask-1){
      int d=__builtin_ctz(mask);m->value[d]+=(m->target[d]-m->value[d])/remaining;
      if(m->value[d]==m->target[d])m->moving&=~(1u<<d);
    }
    if(moving&(1u<<(LFO_PITCH-1))){
      int cents=clamp(m->value[LFO_PITCH-1]*200/32767,-400,400);
      m->pitch_scale=cents?cents_scale(cents+400):1048576;
    }
  }
}
uint32_t synthesis_pitch(const Engine *e,int t,uint32_t increment){
  if(e->modulation[t].pitch_scale==1048576)return increment;
  return (uint64_t)increment*e->modulation[t].pitch_scale/1048576;
}
/* PolyBLEP corrects saw and pulse discontinuities. Triangle remains a simple
   continuous waveform; strong FM can still alias at this 16 kHz sample rate. */
static int32_t blep(uint32_t phase,uint32_t increment){
  if(!increment)return 0;
  if(phase<increment){int64_t x=(uint64_t)phase*32768/increment;return 2*x-x*x/32768-32768;}
  if(phase>UINT32_MAX-increment){int64_t x=-(int64_t)(((uint64_t)UINT32_MAX-phase+1)*32768/increment);return x*x/32768+2*x+32768;}
  return 0;
}
int32_t analog_wave(uint32_t phase,uint32_t increment,uint8_t wave,uint32_t pulse){
  int32_t value;
  if(wave==WAVE_SAW)value=(int32_t)(phase>>16)-32768-blep(phase,increment);
  else if(wave==WAVE_SQUARE){if(pulse<increment)pulse=increment;if(pulse>UINT32_MAX-increment)pulse=UINT32_MAX-increment;value=(phase<pulse?32767:-32767)+blep(phase,increment)-blep(phase-pulse,increment);}
  else if(wave==WAVE_TRIANGLE){int32_t ramp=(int32_t)(phase>>16)-32768;value=(ramp<0?-ramp:ramp)*2-32768;}
  else {uint32_t i=phase>>24,frac=(phase>>16)&255;value=(sine_sample(i)*(int32_t)(256-frac)+sine_sample((i+1)&255)*(int32_t)frac)/256;}
  return clamp(value,-32767,32767);
}
/* Valid modulation is the sum of two bounded LFOs (+/-65534).
   1717986918 = 52430*32767 + 13108: same signed truncation,
   with a bounded 32-bit remainder product instead of wide division. */
static uint32_t pulse_width(uint8_t pulse,int32_t offset){
 int64_t width=(uint32_t)pulse*42949672u+((uint32_t)pulse*96u)/100;
 if(offset)width+=(int64_t)offset*52430+offset*13108/32767;
 if(width<214748364)width=214748364;
 if(width>4080218931ll)width=4080218931ll;
 return width;
}
int32_t analog_sample(Engine *e,Voice *v,int t){
  int32_t sum=0;uint32_t sub_increment=0;int32_t width_offset=e->modulation[t].value[LFO_PULSE-1];
  for(int o=0;o<3;++o){const AnalogOsc *p=&v->synth.oscillators[o];uint32_t inc=limit_increment(synthesis_pitch(e,t,v->osc_inc[o]));
    if(o==0)sub_increment=inc/2;
    int level=clamp(p->level+e->modulation[t].value[LFO_OSC1-1+o]*100/32767,0,100);
    if(level){
      uint32_t pulse=0;
      if(p->wave==WAVE_SQUARE)pulse=pulse_width(p->pulse,width_offset);
      sum+=analog_wave(v->osc_phase[o],inc,p->wave,pulse)*level/100;
    }
    v->osc_phase[o]+=inc;
  }
  int sub=clamp(v->timbre.sub+e->modulation[t].value[LFO_SUB-1]*100/32767,0,100);
  int noise=clamp(v->timbre.noise+e->modulation[t].value[LFO_NOISE-1]*100/32767,0,100);
  if(sub)sum+=sine_sample(v->op_phase[0]>>24)*sub/100;
  v->op_phase[0]+=sub_increment;
  if(noise)sum+=(int16_t)(e->noise>>16)*noise/100;
  return clamp(sum/3,-32767,32767);
}
/* Exact signed percentage scaling. Audio products below fit int32_t;
   split before multiplying to avoid a software 64-bit divide per operator. */
static int32_t scale_percent(int32_t value,int amount){return (value/100)*amount+(value%100)*amount/100;}
static int32_t op_sample(Voice *v,int o,int32_t modulation,int32_t index,int32_t envelope){
  const FmOperator *p=&v->synth.operators[o];int32_t own=32767;
  if(v->op_decay[o]){uint32_t age=v->age-1;if(age>=v->op_decay[o])own=0;else{own=(v->op_decay[o]-age)*32767/v->op_decay[o];own=own*own/32767;}}
  uint32_t offset=(uint32_t)scale_percent(modulation*envelope,index);
  return (sine_sample((v->op_phase[o]+offset)>>24)*p->level/100)*own/32767;
}
int32_t fm4_sample(Engine *e,Voice *v,int t,int32_t envelope){
  int32_t index=clamp(v->patch.fm+e->modulation[t].value[LFO_FM-1]*100/32767,0,100);
  uint32_t feedback=(uint32_t)scale_percent(v->feedback_sample*32768,v->synth.feedback);
  uint32_t phase=v->op_phase[3];v->op_phase[3]+=feedback;
  int32_t d=op_sample(v,3,0,index,envelope);v->op_phase[3]=phase;v->feedback_sample=d;
  int32_t a,b,c;
  switch(v->synth.algorithm){
    case FM_STACK:c=op_sample(v,2,d,index,envelope);b=op_sample(v,1,c,index,envelope);a=op_sample(v,0,b,index,envelope);break;
    case FM_PAIRS:c=op_sample(v,2,d,index,envelope);b=op_sample(v,1,0,index,envelope);a=(op_sample(v,0,b,index,envelope)+c)/2;break;
    case FM_BRANCH:c=op_sample(v,2,0,index,envelope);b=op_sample(v,1,0,index,envelope);a=op_sample(v,0,(b+c+d)/3,index,envelope);break;
    case FM_MIXED:c=op_sample(v,2,d,index,envelope);b=op_sample(v,1,0,index,envelope);a=(op_sample(v,0,c,index,envelope)+b)/2;break;
    default:c=op_sample(v,2,0,index,envelope);b=op_sample(v,1,0,index,envelope);a=(op_sample(v,0,0,index,envelope)+b+c+d)/4;break;
  }
  for(int o=0;o<4;++o)v->op_phase[o]+=limit_increment(synthesis_pitch(e,t,v->op_inc[o]));
  return a;
}
