#include "groove.h"
#include <string.h>
#include "tables.h"
#define MAX_INCREMENT 1932735283u /* 0.45 cycles/sample, including pitch modulation. */
static int clamp(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
/* Exact affine residuals: all 801 original Q20 pitch ratios, using half
   the table RAM. No interpolation or pitch approximation is introduced. */
static const int16_t CENTS_DELTA[801]={
0,-130,-260,-389,-519,-648,-776,-905,-1033,-1161,-1288,-1416,-1543,-1670,-1796,-1922,
-2048,-2174,-2299,-2425,-2549,-2674,-2798,-2922,-3046,-3169,-3292,-3415,-3538,-3660,-3782,-3904,
-4025,-4146,-4267,-4388,-4508,-4628,-4748,-4867,-4987,-5106,-5224,-5342,-5460,-5578,-5696,-5813,
-5930,-6046,-6163,-6279,-6395,-6510,-6625,-6740,-6855,-6969,-7083,-7197,-7310,-7423,-7536,-7649,
-7761,-7873,-7985,-8096,-8208,-8318,-8429,-8539,-8649,-8759,-8868,-8978,-9086,-9195,-9303,-9411,
-9519,-9626,-9733,-9840,-9947,-10053,-10159,-10265,-10370,-10475,-10580,-10684,-10788,-10892,-10996,-11099,
-11202,-11305,-11407,-11509,-11611,-11713,-11814,-11915,-12016,-12116,-12216,-12316,-12415,-12514,-12613,-12712,
-12810,-12908,-13006,-13103,-13200,-13297,-13394,-13490,-13586,-13681,-13777,-13872,-13967,-14061,-14155,-14249,
-14342,-14436,-14529,-14621,-14714,-14806,-14897,-14989,-15080,-15171,-15261,-15351,-15441,-15531,-15620,-15709,
-15798,-15887,-15975,-16062,-16150,-16237,-16324,-16411,-16497,-16583,-16669,-16754,-16839,-16924,-17009,-17093,
-17177,-17260,-17343,-17426,-17509,-17591,-17673,-17755,-17837,-17918,-17999,-18079,-18159,-18239,-18319,-18398,
-18477,-18556,-18634,-18712,-18790,-18867,-18944,-19021,-19098,-19174,-19250,-19326,-19401,-19476,-19550,-19625,
-19699,-19773,-19846,-19919,-19992,-20064,-20137,-20208,-20280,-20351,-20422,-20493,-20563,-20633,-20703,-20772,
-20841,-20910,-20978,-21046,-21114,-21182,-21249,-21316,-21382,-21449,-21515,-21580,-21645,-21710,-21775,-21839,
-21903,-21967,-22030,-22094,-22156,-22219,-22281,-22343,-22404,-22465,-22526,-22587,-22647,-22707,-22766,-22826,
-22885,-22943,-23002,-23060,-23117,-23175,-23232,-23288,-23345,-23401,-23457,-23512,-23567,-23622,-23676,-23730,
-23784,-23838,-23891,-23944,-23996,-24049,-24100,-24152,-24203,-24254,-24305,-24355,-24405,-24455,-24504,-24553,
-24602,-24650,-24698,-24746,-24793,-24840,-24887,-24933,-24979,-25025,-25070,-25115,-25160,-25204,-25248,-25292,
-25336,-25379,-25421,-25464,-25506,-25548,-25589,-25630,-25671,-25712,-25752,-25792,-25831,-25870,-25909,-25948,
-25986,-26023,-26061,-26098,-26135,-26171,-26208,-26243,-26279,-26314,-26349,-26383,-26418,-26451,-26485,-26518,
-26551,-26584,-26616,-26648,-26679,-26710,-26741,-26772,-26802,-26831,-26861,-26890,-26919,-26947,-26976,-27003,
-27031,-27058,-27085,-27111,-27137,-27163,-27189,-27214,-27238,-27263,-27287,-27311,-27334,-27357,-27380,-27402,
-27424,-27446,-27467,-27488,-27509,-27530,-27550,-27569,-27589,-27607,-27626,-27644,-27662,-27680,-27697,-27714,
-27731,-27747,-27763,-27778,-27794,-27809,-27823,-27837,-27851,-27865,-27878,-27890,-27903,-27915,-27927,-27938,
-27949,-27960,-27970,-27980,-27990,-27999,-28008,-28017,-28025,-28033,-28041,-28048,-28055,-28061,-28068,-28074,
-28079,-28084,-28089,-28093,-28097,-28101,-28105,-28108,-28110,-28113,-28115,-28116,-28118,-28119,-28119,-28119,
-28119,-28119,-28118,-28117,-28115,-28113,-28111,-28108,-28105,-28102,-28098,-28094,-28090,-28085,-28080,-28075,
-28069,-28063,-28056,-28049,-28042,-28035,-28027,-28018,-28010,-28001,-27991,-27982,-27971,-27961,-27950,-27939,
-27928,-27916,-27903,-27891,-27878,-27864,-27851,-27837,-27822,-27808,-27792,-27777,-27761,-27745,-27728,-27711,
-27694,-27676,-27658,-27640,-27621,-27602,-27582,-27563,-27542,-27522,-27501,-27480,-27458,-27436,-27413,-27391,
-27368,-27344,-27320,-27296,-27271,-27246,-27221,-27195,-27169,-27143,-27116,-27089,-27061,-27033,-27005,-26976,
-26947,-26918,-26888,-26858,-26827,-26797,-26765,-26734,-26702,-26669,-26637,-26603,-26570,-26536,-26502,-26467,
-26432,-26397,-26361,-26325,-26289,-26252,-26215,-26177,-26139,-26101,-26062,-26023,-25983,-25944,-25903,-25863,
-25822,-25780,-25739,-25697,-25654,-25611,-25568,-25524,-25480,-25436,-25391,-25346,-25301,-25255,-25209,-25162,
-25115,-25067,-25020,-24972,-24923,-24874,-24825,-24775,-24725,-24675,-24624,-24572,-24521,-24469,-24417,-24364,
-24311,-24257,-24203,-24149,-24094,-24039,-23984,-23928,-23872,-23815,-23758,-23701,-23643,-23585,-23526,-23467,
-23408,-23348,-23288,-23228,-23167,-23106,-23044,-22982,-22920,-22857,-22794,-22730,-22666,-22602,-22537,-22472,
-22407,-22341,-22274,-22208,-22141,-22073,-22005,-21937,-21868,-21799,-21730,-21660,-21590,-21519,-21448,-21377,
-21305,-21233,-21160,-21087,-21014,-20940,-20866,-20791,-20716,-20641,-20565,-20489,-20412,-20335,-20258,-20180,
-20102,-20024,-19945,-19865,-19786,-19705,-19625,-19544,-19463,-19381,-19299,-19216,-19133,-19050,-18966,-18882,
-18797,-18713,-18627,-18541,-18455,-18369,-18282,-18194,-18107,-18018,-17930,-17841,-17752,-17662,-17572,-17481,
-17390,-17299,-17207,-17115,-17022,-16929,-16835,-16742,-16647,-16553,-16458,-16362,-16266,-16170,-16073,-15976,
-15879,-15781,-15682,-15584,-15484,-15385,-15285,-15184,-15084,-14982,-14881,-14779,-14676,-14573,-14470,-14367,
-14262,-14158,-14053,-13948,-13842,-13736,-13629,-13522,-13415,-13307,-13199,-13090,-12981,-12871,-12762,-12651,
-12541,-12429,-12318,-12206,-12093,-11981,-11867,-11754,-11640,-11525,-11410,-11295,-11179,-11063,-10946,-10829,
-10712,-10594,-10476,-10357,-10238,-10118,-9998,-9878,-9757,-9636,-9514,-9392,-9270,-9147,-9023,-8900,
-8775,-8651,-8526,-8400,-8274,-8148,-8021,-7894,-7766,-7638,-7510,-7381,-7252,-7122,-6992,-6861,
-6730,-6599,-6467,-6335,-6202,-6069,-5935,-5801,-5667,-5532,-5396,-5261,-5124,-4988,-4851,-4713,
-4575,-4437,-4298,-4159,-4019,-3879,-3739,-3598,-3456,-3314,-3172,-3030,-2886,-2743,-2599,-2454,
-2310,-2164,-2018,-1872,-1726,-1579,-1431,-1283,-1135,-986,-837,-687,-537,-386,-235,-84,
68
};
static uint32_t cents_scale(int index){return 832255+index*611+CENTS_DELTA[index];}
const char *fm_algorithm_name(uint8_t i){static const char *n[]={"Stack","Pairs","Branch","Mixed","Additive"};return n[i<FM_ALGORITHM_COUNT?i:0];}
const char *lfo_shape_name(uint8_t i){static const char *n[]={"Sine","Triangle","Ramp","Square","S&H"};return n[i<LFO_SHAPE_COUNT?i:0];}
const char *lfo_target_name(uint8_t i){static const char *n[]={"Off","Pitch","Cutoff","Level","Pulse","FM amt","Reson.","Osc1 lvl","Osc2 lvl","Osc3 lvl","Sub lvl","Noise lvl"};return n[i<LFO_TARGET_COUNT?i:0];}
const char *lfo_sync_name(uint8_t i){static const char *n[]={"Free","1/16","1/8","1/4","1/2","1 bar","2 bars","4 bars"};return n[i<8?i:0];}
const char *filter_name(uint8_t i){static const char *n[]={"LP 2-pole","LP 4-pole","High-pass","Band-pass"};return n[i<FILTER_COUNT?i:0];}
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
  v->increment=limit_increment((uint64_t)INCREMENT[note]*cents_scale(rem+400)/1048576);
  if(v->patch.instrument==INST_ANALOG3)for(int o=0;o<3;++o){AnalogOsc *p=&v->synth.oscillators[o];int n=clamp(note+p->octave*12,0,127);v->osc_inc[o]=limit_increment((uint64_t)INCREMENT[n]*cents_scale(rem+p->detune+400)/1048576);}
  if(v->patch.instrument==INST_FM4)for(int o=0;o<4;++o){FmOperator *p=&v->synth.operators[o];v->op_inc[o]=limit_increment(p->ratio?(uint64_t)v->increment*p->ratio:v->increment/2);}
  for(int o=0;o<v->chord_count-1;++o)v->chord_inc[o]=INCREMENT[clamp(note+v->workflow.intervals[o+1]-v->workflow.intervals[0],0,127)];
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
  switch(shape){case LFO_TRIANGLE:return (ramp<0?-ramp:ramp)*2-32768;case LFO_SAW:return ramp;case LFO_SQUARE:return s->phase&0x80000000u?-32767:32767;case LFO_HOLD:return s->held;default:return SINE[s->phase>>24];}
}
void synthesis_tick(Engine *e){
  if((e->samples&15)==0){
    for(int t=0;t<TRACKS;++t){Modulation *m=&e->modulation[t];memset(m->target,0,sizeof(m->target));
      for(int l=0;l<2;++l){const Lfo *p=&e->song->patterns[e->pattern].tracks[t].synth.lfos[l];LfoState *s=&e->lfos[t][l];int32_t wave=lfo_value(s,p->shape);
        if(p->depth && p->target!=LFO_OFF){int32_t value=p->target==LFO_LEVEL?(wave-32767)*p->depth/200:wave*p->depth/100;m->target[p->target-1]+=value;}
        uint32_t increment;
        if(p->sync){uint32_t steps=1u<<(p->sync-1);increment=(uint64_t)4294967296ull*e->song->bpm*16/(SAMPLE_RATE*15ull*steps);}
        else increment=(uint64_t)4294967296ull*p->rate/(10000); /* rate / 10 Hz, 1 kHz control tick. */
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
  else {uint32_t i=phase>>24,frac=(phase>>16)&255;value=(SINE[i]*(int32_t)(256-frac)+SINE[(i+1)&255]*(int32_t)frac)/256;}
  return clamp(value,-32767,32767);
}
int32_t analog_sample(Engine *e,Voice *v,int t){
  int32_t sum=0;uint32_t sub_increment=0;int32_t width_offset=e->modulation[t].value[LFO_PULSE-1];
  for(int o=0;o<3;++o){const AnalogOsc *p=&v->synth.oscillators[o];uint32_t inc=limit_increment(synthesis_pitch(e,t,v->osc_inc[o]));
    if(o==0)sub_increment=inc/2;
    int level=clamp(p->level+e->modulation[t].value[LFO_OSC1-1+o]*100/32767,0,100);
    if(level){
      uint32_t pulse=0;
      if(p->wave==WAVE_SQUARE){
        /* Exact floor(pulse * 2^32 / 100), without 64-bit division.
           Only pulse waves need width, and only nonzero modulation needs
           the wide signed multiply/divide. Saw/triangle/sine skip both. */
        int64_t width=(uint32_t)p->pulse*42949672u+((uint32_t)p->pulse*96u)/100;
        if(width_offset)width+=(int64_t)width_offset*1717986918/32767;
        if(width<214748364)width=214748364;
        if(width>4080218931ll)width=4080218931ll;
        pulse=width;
      }
      sum+=analog_wave(v->osc_phase[o],inc,p->wave,pulse)*level/100;
    }
    v->osc_phase[o]+=inc;
  }
  int sub=clamp(v->timbre.sub+e->modulation[t].value[LFO_SUB-1]*100/32767,0,100);
  int noise=clamp(v->timbre.noise+e->modulation[t].value[LFO_NOISE-1]*100/32767,0,100);
  if(sub)sum+=SINE[v->op_phase[0]>>24]*sub/100;
  v->op_phase[0]+=sub_increment;
  if(noise)sum+=(int16_t)(e->noise>>16)*noise/100;
  return clamp(sum/3,-32767,32767);
}
static int32_t op_sample(Voice *v,int o,int32_t modulation,int32_t index,int32_t envelope){
  const FmOperator *p=&v->synth.operators[o];int32_t own=32767;
  if(v->op_decay[o]){uint32_t age=v->age-1;if(age>=v->op_decay[o])own=0;else{own=(v->op_decay[o]-age)*32767/v->op_decay[o];own=own*own/32767;}}
  uint32_t offset=(uint32_t)((int64_t)modulation*index*envelope/100);
  return (SINE[(v->op_phase[o]+offset)>>24]*p->level/100)*own/32767;
}
int32_t fm4_sample(Engine *e,Voice *v,int t,int32_t envelope){
  int32_t index=clamp(v->patch.fm+e->modulation[t].value[LFO_FM-1]*100/32767,0,100);
  uint32_t feedback=(uint32_t)((int64_t)v->feedback_sample*v->synth.feedback*32768/100);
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
