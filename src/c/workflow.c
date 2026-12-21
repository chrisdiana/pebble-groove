#include "ui_names.h"
#include "groove.h"
#include <string.h>
void workflow_default(Workflow *s){*s=(Workflow){.sustain=65,.release=15,.filter_decay=30,.filter_release=10,.polyphony=3,.custom_count=3,.intervals={0,4,7,10,14,17,21}};}
bool workflow_valid(const Workflow *s){if(s->amp_mode>1 || s->voice_mode>VOICE_POLY || s->sustain>100 || s->release>100 || s->filter_attack>100 || s->filter_decay>100 || s->filter_sustain>100 || s->filter_release>100 || s->filter_amount<-100 || s->filter_amount>100 || s->glide>100 || s->glide_mode>1 || s->polyphony<1 || s->polyphony>7 || s->chord_enabled>1 || s->inversion>6 || s->spread>3 || s->custom_count<1 || s->custom_count>7)return false;for(int i=0;i<7;++i)if(s->intervals[i]<-24 || s->intervals[i]>36)return false;return true;}
const char *chord_name(uint8_t i){
#ifdef GROOVE_WATCH_UI
 return ui_name(21,i<CHORD_COUNT?i:0);
#else
static const char *names[]={"Minor","Major","Sus2","Sus4","Dim","Aug","Power","Major 6","Minor 6","Dom 7","Maj 7","Min 7","MinMaj7","HalfDim7","Dim 7","Dom 9","Maj 9","Min 9","Add 9","MinAdd9","Dom 11","Min 11","Maj 11","Dom 13","Maj 13","Min 13","7 Sus4","Quartal","Cluster","Custom"};return names[i<CHORD_COUNT?i:0];
#endif
}
const char *voicing_name(uint8_t i){
#ifdef GROOVE_WATCH_UI
 return ui_name(22,i<4?i:0);
#else
static const char *names[]={"Close","Open","Drop 2","Wide"};return names[i<4?i:0];
#endif
}
static void sort(int8_t *v,int n){for(int i=1;i<n;++i){int8_t x=v[i];int j=i;while(j>0 && v[j-1]>x){v[j]=v[j-1];--j;}v[j]=x;}}
int chord_intervals(uint8_t c,const Workflow *s,int8_t out[7]){
  static const int8_t notes[][7]={{0,3,7},{0,4,7},{0,2,7},{0,5,7},{0,3,6},{0,4,8},{0,7},{0,4,7,9},{0,3,7,9},{0,4,7,10},{0,4,7,11},{0,3,7,10},{0,3,7,11},{0,3,6,10},{0,3,6,9},{0,4,7,10,14},{0,4,7,11,14},{0,3,7,10,14},{0,4,7,14},{0,3,7,14},{0,4,7,10,14,17},{0,3,7,10,14,17},{0,4,7,11,14,17},{0,4,7,10,14,17,21},{0,4,7,11,14,17,21},{0,3,7,10,14,17,21},{0,5,7,10},{0,5,10,15},{0,1,2,7}};
  static const uint8_t count[]={3,3,3,3,3,3,2,4,4,4,4,4,4,4,4,5,5,5,4,4,6,6,6,7,7,7,4,4,4};
  int n;if(c==CHORD_CUSTOM){n=s->custom_count;memcpy(out,s->intervals,n);}else{if(c>=CHORD_CUSTOM)c=0;n=count[c];memcpy(out,notes[c],n);}sort(out,n);
  for(int i=0;i<s->inversion;++i){out[0]+=12;sort(out,n);}
  if(s->spread==1){for(int i=1;i<n;i+=2)out[i]+=12;}
  else if(s->spread==2 && n>1)out[n-2]-=12;
  else if(s->spread==3){for(int i=0;i<n;++i)out[i]+=12*(i/2);}
  sort(out,n);return n;
}
void envelope_start(EnvelopeState *e,uint32_t a,uint32_t d,uint8_t s,uint32_t r){*e=(EnvelopeState){.attack=a?a:1,.decay=d?d:1,.release=r,.sustain=s*32767/100,.stage=ENV_ATTACK};}
void envelope_release(EnvelopeState *e){if(e->stage==ENV_IDLE || e->stage==ENV_RELEASE)return;e->start=e->level;e->position=0;e->stage=e->release?ENV_RELEASE:ENV_IDLE;if(!e->release)e->level=0;}
/* Durations are at most32000 samples and levels at most32767: every
   stage product fits signed32, avoiding software64-bit division per sample. */
int32_t envelope_next(EnvelopeState *e){switch(e->stage){case ENV_ATTACK:e->level=(int32_t)e->position*32767/(int32_t)e->attack;if(++e->position>=e->attack){e->level=32767;e->position=0;e->stage=ENV_DECAY;}break;case ENV_DECAY:e->level=32767-(32767-e->sustain)*(int32_t)e->position/(int32_t)e->decay;if(++e->position>=e->decay){e->level=e->sustain;e->stage=ENV_SUSTAIN;}break;case ENV_SUSTAIN:e->level=e->sustain;break;case ENV_RELEASE:e->level=e->start-e->start*(int32_t)e->position/(int32_t)e->release;if(++e->position>=e->release){e->level=0;e->stage=ENV_IDLE;}break;default:e->level=0;break;}return e->level;}
void patch_get(PatchData *p,const Track *t){p->patch=t->patch;p->fx=t->fx;p->eq=t->eq;p->synth=t->synth;p->workflow=t->workflow;p->drive=t->drive;p->arp=t->arp;p->timbre=t->timbre;}
void patch_set(Track *t,const PatchData *p){t->patch=p->patch;t->fx=p->fx;t->eq=p->eq;t->synth=p->synth;t->workflow=p->workflow;t->drive=p->drive;t->arp=p->arp;t->timbre=p->timbre;}
#ifdef GROOVE_WATCH_UI
#include <pebble.h>
int factory_preset_count(void){return resource_size(resource_get_handle(RESOURCE_ID_PRESET_NAMES))/17;}
const char *factory_preset_name(int i){static char name[17];if(i<0||i>=factory_preset_count())i=0;size_t n=resource_load_byte_range(resource_get_handle(RESOURCE_ID_PRESET_NAMES),i*17,(uint8_t *)name,16);name[n]=0;return name;}
#else
static const char *const factory_names[]={"Analog bass","Warm pad","FM keys","FM bell","Major ninth","Minor 11th","Sub bass","Acid lead","Soft lead","Solid kick","Noise snare","Air hat","Glass scan","Vocal sweep","Digital pad","Soft pluck","Bright string","Metal pluck","Up arp","FM arp","Plucked arp","Toms","Deep kick","Punch kick","Brush snare","Closed hat","Open hat","Rim shot","Shaker","Sub foundation","Noise bass","LP4 velvet","Bandpass keys","Pulse motion","Dust arp","Glass bells","Warm string","Mini bass","Mini lead","Juno chorus","Juno PWM","Acid 303","Reese bass","Jump brass","String machine","DX tine EP","DX solid bass","DX marimba","DX glass pad","FM2 rubber","FM2 chime","Chip pulse","Pure organ","Dream ninth","House minor7","Hollow motion","Vocal cloud","Harp pluck","Muted guitar","Berlin arp","Neon arp"};
int factory_preset_count(void){return sizeof(factory_names)/sizeof(factory_names[0]);}
const char *factory_preset_name(int i){return factory_names[i>=0&&i<factory_preset_count()?i:0];}
#endif
void factory_preset_apply(Track *t,int i){
#ifdef GROOVE_WATCH_UI
  PatchData patch;if(i<0||i>=factory_preset_count())i=0;
  if(resource_load_byte_range(resource_get_handle(RESOURCE_ID_FACTORY_PATCHES),i*sizeof(patch),(uint8_t *)&patch,sizeof(patch))==sizeof(patch))patch_set(t,&patch);
  else APP_LOG(APP_LOG_LEVEL_ERROR,"Factory patch unavailable");
#else
track_synthesis_default(t);workflow_default(&t->workflow);drive_default(&t->drive);arp_default(&t->arp);t->eq=(Equalizer){0};t->fx=(Effects){.chorus_rate=35,.chorus_depth=35,.delay_time=22,.feedback=35,.room=45,.threshold=25};t->patch=(Patch){.instrument=INST_ANALOG3,.wave=WAVE_SAW,.decay=40,.cutoff=65,.resonance=20,.ratio=2,.fm=40,.level=65};t->workflow.amp_mode=1;
  switch(i){case 0:t->patch.cutoff=35;t->workflow.glide=8;break;case 1:t->patch.attack=25;t->workflow.release=50;t->workflow.sustain=80;t->fx.chorus=35;t->fx.reverb=25;break;case 2:t->patch.instrument=INST_FM4;t->workflow.sustain=40;break;case 3:t->patch.instrument=INST_FM4;t->synth.algorithm=FM_STACK;t->patch.fm=75;t->workflow.sustain=0;t->workflow.release=35;t->fx.delay=25;break;case 4:case 5:t->patch.instrument=INST_CHORD;t->patch.chord=i==4?CHORD_MAJ9:CHORD_MIN11;t->patch.wave=WAVE_TRIANGLE;t->workflow.release=40;t->fx.chorus=20;t->fx.reverb=20;break;case 6:t->patch.wave=WAVE_SINE;t->patch.instrument=INST_SYNTH;t->patch.cutoff=100;break;case 7:t->patch.resonance=75;t->workflow.filter_amount=60;t->workflow.filter_decay=20;t->workflow.sustain=50;t->workflow.glide=12;break;case 8:t->synth.oscillators[0].wave=WAVE_TRIANGLE;t->patch.attack=8;t->fx.delay=15;break;case 9:t->patch.instrument=INST_PERC;t->timbre.perc=2;t->patch.decay=35;t->patch.cutoff=100;t->workflow.amp_mode=0;break;case 10:t->patch.instrument=INST_PERC;t->timbre.perc=3;t->patch.decay=18;t->workflow.amp_mode=0;break;case 11:t->patch.instrument=INST_PERC;t->timbre.perc=4;t->patch.decay=6;t->patch.cutoff=100;t->workflow.amp_mode=0;break;
  case 18:case 19:case 20:
    if(i==20){t->patch.instrument=INST_PLUCK;new_engine_default(t);}
    t->patch.instrument=INST_ARP;t->arp.source=i==18?0:i==19?3:5;t->patch.wave=WAVE_TRIANGLE;t->patch.cutoff=85;t->patch.decay=30;t->workflow.release=12;t->fx.delay=20;t->fx.reverb=10;
    if(i==19)t->arp.direction=ARP_BOUNCE;
    if(i==20){t->arp.rate=4;t->arp.octaves=1;}
    break;
  case 21:case 22:case 23:case 24:case 25:case 26:case 27:case 28:
    t->patch.instrument=INST_PERC;t->workflow.amp_mode=0;t->patch.cutoff=100;
    t->timbre.perc=i==21?1:i<24?2:i==24?3:i<27||i==28?4:0;
    t->patch.decay=i==21?45:i==22?65:i==26?32:i==28?14:12;
    if(i==23)t->patch.resonance=30;
    if(i==24){t->patch.cutoff=55;t->fx.reverb=18;}
    if(i==27){t->patch.decay=3;t->patch.tune=12;t->patch.cutoff=65;}
    if(i==28){t->patch.cutoff=100;t->patch.resonance=0;}
    break;
  case 29:case 30:case 31:case 32:case 33:case 34:case 35:case 36:
    t->patch.cutoff=65;t->workflow.sustain=80;t->workflow.release=35;
    if(i==29){t->timbre.sub=90;t->synth.oscillators[0].level=35;t->synth.oscillators[1].level=t->synth.oscillators[2].level=0;t->patch.cutoff=30;}
    if(i==30){t->timbre.sub=45;t->timbre.noise=25;t->timbre.filter=FILTER_LP4;t->patch.resonance=45;}
    if(i==31){t->timbre.filter=FILTER_LP4;t->patch.attack=30;t->workflow.release=80;t->fx.chorus=30;t->fx.reverb=30;}
    if(i==32){t->timbre.filter=FILTER_BP;t->patch.cutoff=50;t->patch.decay=30;t->fx.delay=25;}
    if(i==33){t->synth.oscillators[0].wave=WAVE_SQUARE;t->synth.lfos[0]=(Lfo){LFO_TRIANGLE,8,30,LFO_PULSE,0,0};t->synth.lfos[1]=(Lfo){LFO_SINE,5,20,LFO_OSC2,0,0};}
    if(i==34){t->patch.instrument=INST_ARP;t->arp.source=1;t->timbre.noise=20;t->timbre.filter=FILTER_BP;t->fx.delay=25;}
    if(i==35){t->patch.instrument=INST_FM4;t->synth.algorithm=FM_BRANCH;t->patch.fm=65;t->workflow.sustain=0;t->workflow.release=45;t->fx.reverb=25;}
    if(i==36){t->patch.instrument=INST_PLUCK;new_engine_default(t);t->workflow.release=55;t->fx.chorus=20;t->fx.reverb=20;}
    break;
  /* Classic-inspired approximations; existing factory indices remain stable. */
  case 37:case 38:case 39:case 40:case 41:case 42:case 43:case 44:
    t->timbre.filter=FILTER_LP4;t->patch.level=55;
    if(i==37 || i==38){t->workflow.voice_mode=VOICE_LEGATO;t->workflow.glide=9;t->patch.cutoff=i==37?32:70;t->workflow.sustain=75;t->timbre.sub=i==37?35:0;t->workflow.filter_amount=35;t->synth.oscillators[1].detune=7;t->synth.oscillators[2].octave=i==37?-1:1;t->synth.oscillators[2].level=35;t->fx.delay=i==38?18:0;}
    if(i==39 || i==40){t->synth.oscillators[1].level=t->synth.oscillators[2].level=0;t->synth.oscillators[0].wave=i==39?WAVE_SAW:WAVE_SQUARE;t->patch.attack=22;t->workflow.release=55;t->workflow.sustain=85;t->fx.chorus=48;t->fx.reverb=16;t->patch.cutoff=58;if(i==40)t->synth.lfos[0]=(Lfo){LFO_TRIANGLE,5,45,LFO_PULSE,0,0};}
    if(i==41){t->workflow.voice_mode=VOICE_LEGATO;t->workflow.glide=14;t->synth.oscillators[1].level=t->synth.oscillators[2].level=0;t->patch.cutoff=25;t->patch.resonance=78;t->workflow.filter_amount=65;t->workflow.filter_decay=18;t->workflow.sustain=35;t->workflow.release=5;}
    if(i==42){t->synth.oscillators[0].detune=-18;t->synth.oscillators[1].detune=18;t->synth.oscillators[2].level=0;t->patch.cutoff=40;t->workflow.sustain=100;t->workflow.release=12;t->workflow.voice_mode=VOICE_MONO;}
    if(i==43){t->patch.attack=4;t->patch.cutoff=48;t->workflow.filter_amount=40;t->workflow.filter_decay=35;t->workflow.sustain=70;t->workflow.release=18;t->fx.chorus=15;}
    if(i==44){t->patch.attack=38;t->workflow.release=80;t->workflow.sustain=90;t->patch.cutoff=65;t->fx.chorus=55;t->fx.reverb=25;t->synth.lfos[0]=(Lfo){LFO_SINE,6,2,LFO_PITCH,0,0};}
    break;
  case 45:case 46:case 47:case 48:
    t->patch.instrument=INST_FM4;t->patch.cutoff=100;t->patch.level=60;t->workflow.sustain=0;t->workflow.release=30;
    t->synth.algorithm=FM_PAIRS;t->synth.operators[0]=(FmOperator){1,100,100};t->synth.operators[1]=(FmOperator){1,55,25};t->synth.operators[2]=(FmOperator){1,65,75};t->synth.operators[3]=(FmOperator){7,30,12};
    if(i==45){t->patch.fm=48;t->patch.decay=70;t->workflow.sustain=25;t->fx.chorus=22;t->fx.reverb=15;}
    if(i==46){t->patch.fm=65;t->patch.decay=35;t->workflow.release=5;t->synth.operators[1]=(FmOperator){1,85,12};t->synth.operators[2].level=35;t->synth.operators[3]=(FmOperator){2,50,8};}
    if(i==47){t->patch.fm=75;t->patch.decay=28;t->synth.operators[1]=(FmOperator){4,65,15};t->synth.operators[3]=(FmOperator){7,40,8};t->fx.reverb=18;}
    if(i==48){t->synth.algorithm=FM_BRANCH;t->patch.attack=30;t->patch.fm=45;t->workflow.sustain=75;t->workflow.release=75;t->synth.operators[1].decay=100;t->fx.chorus=25;t->fx.reverb=30;}
    break;
  case 49:case 50:
    t->patch.instrument=INST_FM;t->patch.cutoff=100;t->patch.ratio=i==49?1:7;t->patch.fm=i==49?65:80;t->patch.decay=i==49?30:65;t->workflow.sustain=0;t->workflow.release=i==49?10:45;t->fx.delay=i==50?20:0;break;
  case 51:case 52:
    t->patch.instrument=INST_SYNTH;t->patch.wave=i==51?WAVE_SQUARE:WAVE_SINE;t->patch.cutoff=100;t->workflow.sustain=100;t->workflow.release=6;t->patch.level=55;if(i==52){t->workflow.chord_enabled=1;t->patch.chord=CHORD_POWER;t->fx.chorus=18;}break;
  case 53:case 54:
    t->patch.instrument=INST_CHORD;t->patch.wave=i==53?WAVE_TRIANGLE:WAVE_SAW;t->patch.chord=i==53?CHORD_MAJ9:CHORD_MIN7;t->patch.level=48;t->patch.cutoff=i==53?70:45;t->patch.attack=i==53?18:0;t->patch.decay=35;t->workflow.sustain=i==53?70:15;t->workflow.release=i==53?65:18;t->fx.chorus=20;t->fx.reverb=22;break;
  case 55:case 56:
    t->patch.instrument=INST_WAVETABLE;new_engine_default(t);t->patch.cutoff=90;t->patch.attack=i==55?8:40;t->workflow.sustain=85;t->workflow.release=70;t->fx.chorus=25;t->fx.reverb=28;engine_parameter_set(&t->synth,INST_WAVETABLE,0,i==55?1:2);engine_parameter_set(&t->synth,INST_WAVETABLE,1,45);engine_parameter_set(&t->synth,INST_WAVETABLE,2,65);engine_parameter_set(&t->synth,INST_WAVETABLE,3,i==55?12:3);break;
  case 57:case 58:
    t->patch.instrument=INST_PLUCK;new_engine_default(t);t->patch.cutoff=100;t->patch.decay=100;t->workflow.sustain=100;t->workflow.release=i==57?65:12;engine_parameter_set(&t->synth,INST_PLUCK,0,i==57?30:65);engine_parameter_set(&t->synth,INST_PLUCK,1,i==57?94:45);engine_parameter_set(&t->synth,INST_PLUCK,2,i==57?65:45);engine_parameter_set(&t->synth,INST_PLUCK,3,i==57?18:12);t->fx.reverb=i==57?22:8;break;
  case 59:case 60:
    t->patch.instrument=INST_ARP;t->arp.source=i==59?1:3;t->arp.direction=i==59?ARP_BOUNCE:ARP_UP;t->arp.octaves=2;t->arp.gate=45;t->patch.cutoff=55;t->patch.decay=25;t->workflow.sustain=30;t->workflow.release=12;t->workflow.filter_amount=35;t->fx.delay=28;t->fx.feedback=38;t->fx.reverb=12;if(i==60){t->patch.fm=50;t->synth.algorithm=FM_PAIRS;}break;
  default:
    t->patch.instrument=i<15?INST_WAVETABLE:INST_PLUCK;new_engine_default(t);t->patch.cutoff=100;t->patch.decay=100;t->workflow.sustain=100;t->workflow.release=60;t->fx.reverb=18;
    if(i==12){t->fx.delay=25;engine_parameter_set(&t->synth,INST_WAVETABLE,0,3);}
    if(i==13){engine_parameter_set(&t->synth,INST_WAVETABLE,0,2);engine_parameter_set(&t->synth,INST_WAVETABLE,2,60);}
    if(i==14){t->patch.attack=25;t->workflow.release=90;t->fx.chorus=30;engine_parameter_set(&t->synth,INST_WAVETABLE,0,1);engine_parameter_set(&t->synth,INST_WAVETABLE,3,3);}
    if(i==15){engine_parameter_set(&t->synth,INST_PLUCK,2,25);engine_parameter_set(&t->synth,INST_PLUCK,0,65);}
    if(i==16){engine_parameter_set(&t->synth,INST_PLUCK,0,10);engine_parameter_set(&t->synth,INST_PLUCK,2,100);}
    if(i==17){engine_parameter_set(&t->synth,INST_PLUCK,3,8);engine_parameter_set(&t->synth,INST_PLUCK,4,30);t->fx.delay=20;}
    break;}
#endif
}
uint8_t delay_encode(int32_t input){int sign=input<0?0x80:0;if(input<0)input=-input;if(input>32635)input=32635;input+=132;int exponent=7;for(int mask=0x4000;exponent>0 && !(input&mask);mask>>=1)--exponent;return (uint8_t)~(sign|(exponent<<4)|((input>>(exponent+3))&15));}
int32_t delay_decode(uint8_t input){int c=(uint8_t)~input;int value=(((c&15)<<3)+132)<<((c>>4)&7);return c&128?132-value:value-132;}
