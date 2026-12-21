#include "ui_names.h"
#include "groove.h"
#include "tables.h"
#include "wavetables.h"
static int clamp(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
const char *wavetable_bank_name(uint8_t bank){
#ifdef GROOVE_WATCH_UI
 return ui_name(31,bank<4?bank:0);
#else
static const char *n[]={"Shapes","Hollow","Vocal","Metal"};return n[bank<4?bank:0];
#endif
}
int engine_parameter_count(uint8_t i){return i==INST_WAVETABLE?5:i==INST_PLUCK?5:0;}
const char *engine_parameter_name(uint8_t i,int r){
#ifdef GROOVE_WATCH_UI
 return ui_name(i==INST_WAVETABLE?32:33,r);
#else
static const char *wt[]={"Bank","Position","Scan depth","Scan rate","Brightness"};static const char *pl[]={"Damping","String decay","Brightness","Pick position","Noise mix"};return (i==INST_WAVETABLE?wt:pl)[r];
#endif
}
uint8_t engine_parameter_get(const Synthesis *s,uint8_t i,int r){
  if(i==INST_WAVETABLE){switch(r){case 0:return s->oscillators[0].wave;case 1:return s->oscillators[0].level;case 2:return s->operators[0].level;case 3:return s->operators[1].level;default:return s->operators[2].level;}}
  switch(r){case 0:return s->operators[0].level;case 1:return s->operators[3].level;case 2:return s->operators[1].level;case 3:return s->oscillators[0].pulse;default:return s->operators[2].level;}
}
void engine_parameter_set(Synthesis *s,uint8_t i,int r,uint8_t v){
  if(i==INST_WAVETABLE){switch(r){case 0:s->oscillators[0].wave=v;break;case 1:s->oscillators[0].level=v;break;case 2:s->operators[0].level=v;break;case 3:s->operators[1].level=v;break;default:s->operators[2].level=v;break;}}
  else{switch(r){case 0:s->operators[0].level=v;break;case 1:s->operators[3].level=v;break;case 2:s->operators[1].level=v;break;case 3:s->oscillators[0].pulse=v;break;default:s->operators[2].level=v;break;}}
}
void new_engine_default(Track *t){if(!engine_parameter_count(t->patch.instrument))return;static const uint8_t wt[]={0,35,35,8,85},pl[]={35,80,80,30,95};const uint8_t *v=t->patch.instrument==INST_WAVETABLE?wt:pl;for(int r=0;r<5;++r)engine_parameter_set(&t->synth,t->patch.instrument,r,v[r]);}
static uint32_t random_next(uint32_t *s){uint32_t x=*s;x^=x<<13;x^=x>>17;x^=x<<5;*s=x;return x;}
void new_engine_prepare(Voice *v,uint32_t seed){
  if(v->patch.instrument!=INST_PLUCK)return;
  /* Fix the ring length for this note, allowing headroom for both pitch LFOs
     and the highest point of a glide. Retuning changes only the clock. */
  int highest=v->pitch_target;
  if(v->glide_samples && v->pitch_start>highest)highest=v->pitch_start;
  for(int l=0;l<2;++l)if(v->synth.lfos[l].target==LFO_PITCH)highest+=v->synth.lfos[l].depth*2;
  uint32_t inc=note_increment(clamp((highest+99)/100,0,127));
  int length=clamp((int)((8589934592ull/inc-1)/2),2,64);v->plucked.length=length;
  int noise_mix=engine_parameter_get(&v->synth,INST_PLUCK,4),bright=engine_parameter_get(&v->synth,INST_PLUCK,2);
  int16_t excitation[64];int32_t smooth=0,sum=0;seed=seed?seed:1;
  for(int i=0;i<length;++i){int32_t noise=(int16_t)(random_next(&seed)>>16);smooth+=(noise-smooth)*(8+bright*2)/256;int32_t tone=sine_sample(i*256/length);excitation[i]=(smooth*noise_mix+tone*(100-noise_mix))/100;}
  int pick=engine_parameter_get(&v->synth,INST_PLUCK,3)*length/100;pick=clamp(pick,1,length-1);
  for(int i=0;i<length;++i){v->plucked.ring[i]=(excitation[i]-excitation[(i+pick)%length])/2;sum+=v->plucked.ring[i];}
  int mean=sum/length;for(int i=0;i<length;++i)v->plucked.ring[i]-=mean;
  v->plucked.previous=v->plucked.ring[length-1];v->plucked.output=v->plucked.last=v->plucked.ring[0];
}
void new_engine_legato(Voice *v,const Voice *old){
  int length=v->plucked.length,old_length=old->plucked.length;
  for(int i=0;i<length;++i){int q=i*old_length*256/length,index=q/256,frac=q%256;int a=old->plucked.ring[(old->plucked.position+index)%old_length],b=old->plucked.ring[(old->plucked.position+index+1)%old_length];v->plucked.ring[i]=(a*(256-frac)+b*frac)/256;}
  v->plucked.position=0;v->plucked.clock=old->plucked.clock;v->plucked.previous=old->plucked.previous;v->plucked.output=old->plucked.output;v->plucked.last=old->plucked.last;v->noise_low=old->noise_low;
}
static int32_t table_sample(int level,int bank,int frame,uint32_t phase){uint32_t index=phase>>27,frac=(phase>>11)&65535;return (wavetable_point(level,bank,frame,index)*(int32_t)(65536-frac)+wavetable_point(level,bank,frame,(index+1)&31)*(int32_t)frac)/256;}
static int32_t morph(int level,int bank,int position,uint32_t phase){int scaled=position*4,frame=scaled/256,frac=scaled%256;if(frame>=4)return table_sample(level,bank,4,phase);return (table_sample(level,bank,frame,phase)*(256-frac)+table_sample(level,bank,frame+1,phase)*frac)/256;}
int32_t wavetable_sample(Engine *e,Voice *v,int t){
  int bank=engine_parameter_get(&v->synth,INST_WAVETABLE,0),position=engine_parameter_get(&v->synth,INST_WAVETABLE,1)*256/100;
  int depth=engine_parameter_get(&v->synth,INST_WAVETABLE,2),rate=engine_parameter_get(&v->synth,INST_WAVETABLE,3);
  if(rate){v->mod_phase+=(uint64_t)4294967296ull*rate/(SAMPLE_RATE*10);position+=sine_sample(v->mod_phase>>24)*depth*256/(32767*100);}
  position=clamp(position+e->modulation[t].value[LFO_PULSE-1]*128/32767,0,256);
  uint32_t inc=synthesis_pitch(e,t,v->increment);if(inc>1932735283u)inc=1932735283u;int32_t bright=engine_parameter_get(&v->synth,INST_WAVETABLE,4);
  int32_t sine=analog_wave(v->phase,inc,WAVE_SINE,0),value;
  /* Crossfade to reduced-harmonic frames before any retained partial reaches
     0.45 cycles/sample, then to sine for the highest notes. */
  const uint32_t rich=241591910u,thin=966367641u;
  if(inc<rich){int blend=clamp((int)((uint64_t)inc*512/rich)-256,0,256);value=(morph(0,bank,position,v->phase)*(256-blend)+morph(1,bank,position,v->phase)*blend)/256;}
  else{int blend=clamp((int)((uint64_t)inc*512/thin)-256,0,256);value=(morph(1,bank,position,v->phase)*(256-blend)+sine*blend)/256;}
  return sine+(value-sine)*bright/100;
}
int32_t pluck_sample(Engine *e,Voice *v,int t){
  uint32_t inc=synthesis_pitch(e,t,v->increment);if(inc>1932735283u)inc=1932735283u;
  uint64_t clock=(uint64_t)v->plucked.clock+(uint64_t)inc*(2*v->plucked.length+1)/2;
  int damping=engine_parameter_get(&v->synth,INST_PLUCK,0),decay=engine_parameter_get(&v->synth,INST_PLUCK,1);
  int loss=32760-(100-decay)*20;
  /* The fixed 1/2 averaging filter has a known half-sample delay. Damping
     controls a second, external output smoother, preserving string tuning. */
  while(clock>=4294967296ull){clock-=4294967296ull;int pos=v->plucked.position;int32_t old=v->plucked.ring[pos];v->plucked.ring[pos]=(old+v->plucked.previous)*loss/65536;v->plucked.previous=old;v->plucked.last=v->plucked.output;v->plucked.output=old;if(++pos>=v->plucked.length)pos=0;v->plucked.position=pos;}
  v->plucked.clock=(uint32_t)clock;int32_t value=v->plucked.last+(int64_t)(v->plucked.output-v->plucked.last)*(clock>>16)/65536;
  v->noise_low+=(value-v->noise_low)*(256-damping*2)/256;
  return v->noise_low;
}

#include "chord_banks_data.h"
int track_chord(const Track *tr,int step_note,int8_t out[MAX_CHORD_NOTES],int *root){
 if(!tr->timbre.bank || tr->timbre.bank>CHORD_BANK_COUNT)return chord_intervals(tr->patch.chord,&tr->workflow,out);
 uint8_t raw[5];bank_read(tr->timbre.bank,step_note%12,raw);
 *root=raw[1]+(step_note/12-5)*12;
 for(int i=0;i<raw[0];++i)out[i]=raw[i+1]-raw[1];
 return raw[0];
}
