#include "ui_names.h"
#include "groove.h"
#include <string.h>
#include "tables.h"
#include "playback_clock.h"
#ifdef GROOVE_WATCH_UI
#include <pebble.h>
#include "storage.h"
#endif
static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
const char *instrument_name(uint8_t i) {
#ifdef GROOVE_WATCH_UI
 return ui_name(18,i < INST_COUNT ? i : 0);
#else

  static const char *names[] = {"Perc", "Perc", "Perc", "Synth", "FM 2", "Chords", "Perc", "Perc", "Analog", "FM 4", "Wavetable", "Pluck", "Arp"};
  return names[i < INST_COUNT ? i : 0];

#endif
}
uint8_t instrument_next(uint8_t i,int delta){
 int n=i<3||i==INST_TOM?INST_PERC:i;do{n+=delta>0?1:-1;if(n<INST_SYNTH)return INST_SYNTH;if(n>=INST_COUNT)return INST_ARP;}while(n==INST_TOM);return n;
}
const char *wave_name(uint8_t i) {
#ifdef GROOVE_WATCH_UI
 return ui_name(19,i < WAVE_COUNT ? i : 0);
#else

  static const char *names[] = {"Sine", "Triangle", "Saw", "Square"};
  return names[i < WAVE_COUNT ? i : 0];

#endif
}
const char *track_name(uint8_t t) {
#ifdef GROOVE_WATCH_UI
 return ui_name(20,t < TRACKS ? t : 0);
#else

  static const char *names[] = {"Lead", "Bass", "Chords", "Arp", "Kick", "Snare", "Hat", "Perc"};
  return names[t < TRACKS ? t : 0];

#endif
}
/* v1-v11 stored Arp last. Rotate complete tracks without a second Track
   buffer; sequencer data, patch, FX, EQ and mute travel together. */
void song_migrate_track_order(Song *s){for(int p=0;p<PATTERNS;++p){uint8_t *bytes=(uint8_t *)s->patterns[p].tracks;for(size_t i=0;i<sizeof(Track);++i){uint8_t last=bytes[7*sizeof(Track)+i];for(int t=7;t>3;--t)bytes[t*sizeof(Track)+i]=bytes[(t-1)*sizeof(Track)+i];bytes[3*sizeof(Track)+i]=last;}}}
/* Original factory groove: A minor 9 / F major 7 / C major 9 / G add 9.
   Keep the plain initializer in Pattern mode for callers building new songs. */
void song_default(Song *s) {
#ifdef GROOVE_WATCH_UI
  if(resource_load(resource_get_handle(RESOURCE_ID_DEMO_NEON),storage_buffer(),SONG_PACKED_SIZE)==SONG_PACKED_SIZE&&song_unpack(s,storage_buffer(),SONG_PACKED_SIZE))return;
  APP_LOG(APP_LOG_LEVEL_ERROR,"Factory demo unavailable");
  memset(s,0,sizeof(*s));s->version=GROOVE_VERSION;s->bpm=118;s->volume=65;s->master.level=100;s->master.compressor.threshold=25;s->arrangement.loop=1;s->arrangement.length=1;
  for(int i=0;i<CHAIN_SLOTS;++i)s->arrangement.slots[i].repeats=1;
  for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t)factory_preset_apply(&s->patterns[p].tracks[t],6);
#else
  memset(s,0,sizeof(*s));s->version=GROOVE_VERSION;s->bpm=118;s->volume=65;
  s->arrangement.loop=1;s->arrangement.length=1;s->master.level=100;s->master.compressor.threshold=25;
  for(int i=0;i<CHAIN_SLOTS;++i)s->arrangement.slots[i].repeats=1;
  static const uint8_t presets[]={45,37,53,23,10,25,27,20},levels[]={50,64,55,82,82,48,48,48};
  static const uint8_t root[]={45,41,36,43},quality[]={CHORD_MIN9,CHORD_MAJ7,CHORD_MAJ9,CHORD_ADD9};
  static const uint8_t lead[4][16]={
    {76,0,0,0,72,0,71,0,69,0,0,72,0,0,76,0},
    {69,0,0,72,0,0,76,0,74,0,0,72,0,0,69,0},
    {67,0,71,0,0,74,0,0,76,0,74,0,0,72,0,67},
    {71,0,0,69,0,0,67,0,74,0,0,71,0,0,69,67}};
  for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t){
    Track *tr=&s->patterns[p].tracks[t];factory_preset_apply(tr,p==3&&t==6?21:presets[t]);tr->patch.level=levels[t];
    if(t==0){tr->fx.chorus=12;tr->fx.delay=16;tr->fx.feedback=25;tr->fx.reverb=12;tr->workflow.release=16;}
    if(t==1){tr->patch.cutoff=36;tr->patch.resonance=22;tr->workflow.release=8;tr->workflow.glide=4;tr->fx.compressor=20;}
    if(t==2){tr->patch.chord=quality[p];tr->patch.attack=15;tr->workflow.release=60;tr->fx.chorus=20;tr->fx.reverb=18;}
    if(t==3){tr->patch.decay=38;tr->fx.compressor=25;}
    if(t==4){tr->patch.decay=17;tr->fx.reverb=12;}
    if(t==5){tr->patch.decay=p==1?18:7;tr->patch.cutoff=95;}
    if(t==6){tr->fx.reverb=15;tr->patch.decay=p==3?30:10;tr->patch.tune=0;}
    if(t==7){tr->patch.chord=quality[p];tr->arp.rate=1;tr->arp.octaves=2;tr->arp.direction=ARP_BOUNCE;tr->arp.gate=45;tr->fx.delay=16;tr->fx.feedback=25;tr->fx.reverb=10;}
    for(int n=0;n<STEPS;++n){Step *st=&tr->steps[n];*st=(Step){.note=60,.gate=75};
      if(t==0&&lead[p][n]){st->note=lead[p][n];st->velocity=n==0?105:92;st->gate=n==0||n==8?95:70;}
      if(t==1){st->note=root[p]+(n==6||n==14?7:n==10?12:0);if(n==0||n==3||n==6||n==8||n==10||n==14){st->velocity=n%4?88:108;st->gate=55;}}
      if(t==2){st->note=root[p]+12;if(n==0||n==8){st->velocity=n?66:82;st->gate=100;}}
      if(t==3){st->note=36;if(n%4==0)st->velocity=112;if(p==3&&n==15)st->velocity=65;}
      if(t==4){st->note=50;if(n==4||n==12)st->velocity=108;if(p==3&&(n==11||n==15))st->velocity=n==11?35:60;}
      if(t==5){st->note=78;if(n%4==2)st->velocity=80;if((p>=2)&&(n==1||n==7||n==9||n==15))st->velocity=42;}
      if(t==6){st->note=65;if(p<3&&(n==3||n==11||(p==2&&(n==7||n==15))))st->velocity=48;if(p==3&&(n==10||n==13||n==15)){st->note=n==10?52:n==13?48:43;st->velocity=n==15?80:58;}}
      if(t==7){st->note=root[p]+12;if(n==0||n==8)st->velocity=n?58:72;}
    }
  }
  song_migrate_track_order(s);
#endif
}
void song_demo(Song *s){song_default(s);s->swing=6;s->master.level=94;s->master.compressor.amount=20;s->master.compressor.threshold=35;s->arrangement.mode=1;s->arrangement.length=4;for(int p=0;p<4;++p)s->arrangement.slots[p]=(ChainSlot){p,2};}
static bool eq_valid(const Equalizer *eq) {
  return eq->low>=-12 && eq->low<=12 && eq->mid>=-12 && eq->mid<=12 && eq->high>=-12 && eq->high<=12 && eq->low_mid>=-12 && eq->low_mid<=12 && eq->high_mid>=-12 && eq->high_mid<=12 && eq->preamp>=-12 && eq->preamp<=12 && eq->bypass<=1 && equalizer_frequency_valid(eq);
}
static bool track_patch_valid(const Track *tr){
  const Patch *v=&tr->patch;
    if (tr->muted > 1 || v->instrument >= INST_COUNT || v->wave >= WAVE_COUNT ||
        v->attack > 100 || v->decay > 100 || v->cutoff < 1 || v->cutoff > 100 ||
        v->resonance > 100 || v->fm > 100 || v->ratio < 1 || v->ratio > 8 ||
        v->level > 100 || v->tune < -24 || v->tune > 24 || v->chord >= CHORD_COUNT) return false;
    if(tr->drive.type>=DRIVE_TYPE_COUNT || tr->drive.amount>100 || tr->drive.tone>100 || tr->drive.mix>100)return false;
    if(tr->timbre.sub>100 || tr->timbre.noise>100 || tr->timbre.filter>=FILTER_COUNT || tr->timbre.perc>4 || tr->timbre.bank>100)return false;
    if(!eq_valid(&tr->eq) || !synthesis_valid(&tr->synth) || !workflow_valid(&tr->workflow) || !arp_valid(&tr->arp))return false;
    const uint8_t *fx=(const uint8_t *)&tr->fx;
    for(size_t i=0;i<sizeof(tr->fx);++i) if(fx[i]>100) return false;
    if(tr->fx.delay_time<1 || tr->fx.delay_time>50 || tr->fx.feedback>90) return false;
  return true;
}
bool song_valid(const Song *s) {
  if (s->version != GROOVE_VERSION || s->bpm < 40 || s->bpm > 240 ||
      s->swing > 50 || s->volume > 100 || s->current >= PATTERNS) return false;
  if(s->master.level>100 || !eq_valid(&s->master.eq) || s->master.compressor.amount>100 ||
      s->master.compressor.threshold>100 || s->master.compressor.makeup>100)return false;
  for (int p = 0; p < PATTERNS; ++p) for (int t = 0; t < TRACKS; ++t) {
    const Track *tr = &s->patterns[p].tracks[t];if(!track_patch_valid(tr))return false;
    for (int n = 0; n < STEPS; ++n) if (tr->steps[n].note > 96 || tr->steps[n].note < 12 ||
        tr->steps[n].velocity > 127 || tr->steps[n].cutoff > 100 || tr->steps[n].gate>100 || tr->steps[n].tie>1 || tr->steps[n].lock_mask>=64) return false;
  }
  for(int i=0;i<USER_PRESETS;++i)if(s->preset_mask&(1<<i)){Track tr={0};patch_set(&tr,&s->presets[i]);if(!track_patch_valid(&tr))return false;}
  if(s->arrangement.mode>1 || s->arrangement.loop>1 || s->arrangement.length<1 || s->arrangement.length>CHAIN_SLOTS || s->preset_mask>15)return false;
  for(int i=0;i<CHAIN_SLOTS;++i)if(s->arrangement.slots[i].pattern>=PATTERNS || s->arrangement.slots[i].repeats<1 || s->arrangement.slots[i].repeats>16)return false;
  for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t)for(int n=0;n<STEPS;++n){const Step *st=&s->patterns[p].tracks[t].steps[n];for(int l=0;l<LOCK_COUNT;++l)if(st->locks[l]<(l==LOCK_PITCH?-24:0) || st->locks[l]>(l==LOCK_PITCH?24:100))return false;}
  return true;
}
/* Carry fractional samples; each swung pair retains its exact tempo duration. */
uint32_t engine_step_duration(const Song *s, uint8_t step, uint32_t *fraction) {
  uint32_t weight = step % 2 ? 100 - s->swing : 100 + s->swing;
  uint64_t fixed = ((uint64_t)SAMPLE_RATE * 15 * weight << 16) / (s->bpm * 100);
  fixed += *fraction; *fraction = fixed & 65535; return fixed >> 16;
}
void engine_start(Engine *e, Song *song) {
  memset(e, 0, sizeof(*e)); e->song = song; e->pattern = song->current;
  e->queued = -1; e->solo = -1;e->scope_track=-1; e->noise = 0x31415926;
  for(int t=0;t<TRACKS;++t){e->fx[t].compressor.gain=32768;e->fx[t].chorus_fade=32;}
  memset(e->delay,255,sizeof(e->delay));
  for(int t=0;t<TRACKS;++t){e->step_level[t]=e->step_delay[t]=-1;e->last_pitch[t]=-1;}
  if(song->arrangement.mode)e->pattern=song->arrangement.slots[0].pattern;
  e->master_compressor.gain=32768;
  synthesis_start(e);arp_start(e);
}
void engine_queue(Engine *e, uint8_t pattern) {
  if (pattern < PATTERNS) e->queued = pattern == e->pattern ? -1 : pattern;
}
static void release_voice(Voice *v){if(v->arp_note && !v->workflow.amp_mode)v->workflow.amp_mode=1;envelope_release(&v->amp_env);envelope_release(&v->filter_env);}
static Voice *allocate_voice(Engine *e,int t,int cap){
  if(!e->voices[t].velocity)return &e->voices[t];
  int count=1;Voice *old=&e->voices[t];
  for(int i=0;i<EXTRA_VOICES;++i)if(e->extra[i].voice.velocity && e->extra[i].track==t){++count;if(e->extra[i].voice.serial<old->serial)old=&e->extra[i].voice;}
  if(count>=cap)return old;
  for(int i=0;i<EXTRA_VOICES;++i)if(!e->extra[i].voice.velocity){e->extra[i].track=t;return &e->extra[i].voice;}
  int best=0;for(int i=1;i<EXTRA_VOICES;++i)if(e->extra[i].voice.serial<e->extra[best].voice.serial)best=i;
  e->extra[best].track=t;return &e->extra[best].voice;
}
void engine_release_track(Engine *e,int t){release_voice(&e->voices[t]);for(int i=0;i<EXTRA_VOICES;++i)if(e->extra[i].track==t)release_voice(&e->extra[i].voice);}
/* Peek across a bar without changing transport state, so a tie in the next
   pattern keeps the outgoing gate open even when its original gate is short. */
static int following_pattern(const Engine *e){
  int pattern=e->pattern;
  if(e->step!=STEPS-1)return pattern;
  const Arrangement *a=&e->song->arrangement;
  if(a->mode){int pos=e->chain_pos;if(e->chain_repeat+1>=a->slots[pos].repeats){if(++pos>=a->length){if(!a->loop)return -1;pos=0;}}pattern=a->slots[pos].pattern;}
  if(e->queued>=0)pattern=e->queued;
  return pattern;
}
static void trigger_notes(Engine *e,int t,const Track *tr,const Step *st,int note,uint32_t gate,bool arpeggiated){
    int8_t intervals[7]={0};int tones=1;if(!arpeggiated && (tr->patch.instrument==INST_CHORD || tr->workflow.chord_enabled)){int root=st->note;tones=track_chord(tr,st->note,intervals,&root);note+=root-st->note;}
    bool internal=!arpeggiated && tr->patch.instrument==INST_CHORD;int cap=tr->workflow.voice_mode==VOICE_POLY?tr->workflow.polyphony:1;
    if(!internal && tones>cap)cap=tones;
    if(tr->workflow.voice_mode!=VOICE_POLY)for(int i=0;i<EXTRA_VOICES;++i)if(e->extra[i].track==t)e->extra[i].voice.velocity=0;
    for(int k=0;k<(internal?1:tones);++k){Voice *v=k==0 && tr->workflow.voice_mode!=VOICE_POLY?&e->voices[t]:allocate_voice(e,t,cap);
      bool legato=tr->workflow.voice_mode==VOICE_LEGATO && v->velocity && k==0 && (!arpeggiated || (v->patch.instrument==arp_source_instrument(tr->arp.source) && v->amp_env.stage!=ENV_RELEASE && v->amp_env.stage!=ENV_IDLE));
      Voice previous;if(legato)previous=*v;
      memset(v,0,sizeof(*v));v->patch=tr->patch;v->timbre=tr->timbre;if(arpeggiated)v->patch.instrument=arp_source_instrument(tr->arp.source);v->arp_note=arpeggiated;v->workflow=tr->workflow;v->velocity=st->velocity;v->serial=++e->serial;v->gate_remaining=gate;v->mix_gain=internal?32767:32767/tones;
      if(st->lock_mask&(1<<LOCK_RESONANCE))v->patch.resonance=st->locks[LOCK_RESONANCE];
      if(st->lock_mask&(1<<LOCK_FM))v->patch.fm=st->locks[LOCK_FM];
      v->cutoff=st->cutoff?st->cutoff:tr->patch.cutoff;v->attack_samples=16+tr->patch.attack*64;v->decay_samples=160+tr->patch.decay*160;
      v->chord_count=internal?tones:1;memcpy(v->workflow.intervals,intervals,7);
      v->pitch_target=(note+intervals[k])*100;v->pitch_start=e->last_pitch[t]>=0?e->last_pitch[t]+intervals[k]*100:v->pitch_target;
      v->glide_samples=tr->workflow.glide && (!tr->workflow.glide_mode || legato)?tr->workflow.glide*320:0;v->pitch_cents=v->glide_samples?v->pitch_start:v->pitch_target;
      synthesis_prepare_voice(v,tr,v->pitch_cents);
      if(st->lock_mask&(1<<LOCK_PULSE))for(int o=0;o<3;++o)v->synth.oscillators[o].pulse=clamp(st->locks[LOCK_PULSE],5,95);
      new_engine_prepare(v,e->noise^v->serial);
      envelope_start(&v->amp_env,v->attack_samples,v->decay_samples,v->workflow.sustain,v->workflow.release*320);
      envelope_start(&v->filter_env,16+v->workflow.filter_attack*64,160+v->workflow.filter_decay*160,v->workflow.filter_sustain,v->workflow.filter_release*320);
      if(legato){v->amp_env=previous.amp_env;v->filter_env=previous.filter_env;v->phase=previous.phase;if(v->patch.instrument==INST_PLUCK && previous.patch.instrument==INST_PLUCK)new_engine_legato(v,&previous);
        else if(v->patch.instrument==INST_CHORD)memcpy(v->chord_phase,previous.chord_phase,sizeof(v->chord_phase));
        else if(v->patch.instrument==INST_ANALOG3 || v->patch.instrument==INST_FM4){memcpy(v->osc_phase,previous.osc_phase,sizeof(v->osc_phase));memcpy(v->op_phase,previous.op_phase,sizeof(v->op_phase));}}
    }
    e->last_pitch[t]=note*100;synthesis_retrigger(e,t);
}
void engine_audition(Engine *e,int t,int step,int pattern){
 e->pattern=pattern;e->step=step;e->song_done=1;e->remaining=SAMPLE_RATE*2;e->step_span=e->remaining;e->solo=t;
 const Track *tr=&e->song->patterns[pattern].tracks[t];const Step *st=&tr->steps[step];
 int note=st->note;
 if(tr->patch.instrument==INST_ARP){int8_t intervals[7];track_chord(tr,st->note,intervals,&note);}
 trigger_notes(e,t,tr,st,note+tr->patch.tune+((st->lock_mask&(1<<LOCK_PITCH))?st->locks[LOCK_PITCH]:0),SAMPLE_RATE/2,tr->patch.instrument==INST_ARP);
}
void engine_trigger_arp(Engine *e,int t,const Track *tr,const Step *st,int note,uint32_t gate){trigger_notes(e,t,tr,st,note,gate,true);}
static void advance(Engine *e) {
  e->step=e->next_step;
  if(e->step==0 && e->steps_played && e->song->arrangement.mode){
    Arrangement *a=&e->song->arrangement;
    if(++e->chain_repeat>=a->slots[e->chain_pos].repeats){e->chain_repeat=0;if(++e->chain_pos>=a->length){if(a->loop)e->chain_pos=0;else{e->song_done=1;e->remaining=SAMPLE_RATE*2;for(int t=0;t<TRACKS;++t){e->arps[t].held=0;e->arps[t].window=0;release_voice(&e->voices[t]);}for(int i=0;i<EXTRA_VOICES;++i)release_voice(&e->extra[i].voice);return;}}}
    e->pattern=a->slots[e->chain_pos].pattern;
  }
  if(e->step==0 && e->queued>=0){e->pattern=e->queued;e->song->current=e->pattern;e->queued=-1;}
  e->next_step=(e->step+1)%STEPS;e->remaining=engine_step_duration(e->song,e->step,&e->fraction);e->step_span=e->remaining;++e->steps_played;
  if(e->playback)playback_mark(e->playback,e->samples,e->pattern,e->step);
  for(int t=0;t<TRACKS;++t){Track *tr=&e->song->patterns[e->pattern].tracks[t];Step *st=&tr->steps[e->step];
    e->step_level[t]=st->lock_mask&(1<<LOCK_LEVEL)?st->locks[LOCK_LEVEL]:-1;e->step_delay[t]=st->lock_mask&(1<<LOCK_DELAY)?st->locks[LOCK_DELAY]:-1;
    uint32_t gate=e->remaining*(st->gate?st->gate:100)/100;
    int following=following_pattern(e);const Track *next_track=following>=0?&e->song->patterns[following].tracks[t]:NULL;
    const Step *next=next_track?&next_track->steps[e->next_step]:NULL;
    if(next && next->velocity && (next->tie || next_track->workflow.voice_mode==VOICE_LEGATO))gate=e->remaining+1;
    if(tr->patch.instrument==INST_ARP){arp_step(e,t,tr,st,next && next->velocity && next->tie);continue;}
    e->arps[t].held=0;
    if(st->tie && st->velocity && e->voices[t].velocity){e->voices[t].gate_remaining=gate;for(int i=0;i<EXTRA_VOICES;++i)if(e->extra[i].track==t && e->extra[i].voice.velocity)e->extra[i].voice.gate_remaining=gate;continue;}
    if(!st->velocity){release_voice(&e->voices[t]);for(int i=0;i<EXTRA_VOICES;++i)if(e->extra[i].track==t)release_voice(&e->extra[i].voice);continue;}
    if(e->solo>=0?e->solo!=t:tr->muted)continue;
    int note=clamp(st->note+tr->patch.tune+((st->lock_mask&(1<<LOCK_PITCH))?st->locks[LOCK_PITCH]:0),0,108);
    trigger_notes(e,t,tr,st,note,gate,false);
  }
}
static int32_t osc(uint32_t phase, uint8_t wave) {
  int32_t ramp = (int32_t)(phase >> 16) - 32768;
  switch (wave) {
    case WAVE_TRIANGLE: return (ramp < 0 ? -ramp : ramp) * 2 - 32768;
    case WAVE_SAW: return ramp;
    case WAVE_SQUARE: return phase & 0x80000000u ? 23000 : -23000;
    default: return sine_sample(phase >> 24);
  }
}
static int32_t voice_sample(Engine *e, Voice *v, int t) {
  if (!v->velocity) return 0;
  Track *tr = &e->song->patterns[e->pattern].tracks[t];
  const Patch *p = &v->patch; uint32_t age = v->age++; int32_t env;
  if(v->glide_samples && v->glide_age<v->glide_samples){if((v->glide_age&15)==0){v->pitch_cents=v->pitch_start+(v->pitch_target-v->pitch_start)*(int32_t)v->glide_age/(int32_t)v->glide_samples;synthesis_retune_voice(v,v->pitch_cents);}if(++v->glide_age==v->glide_samples){v->pitch_cents=v->pitch_target;synthesis_retune_voice(v,v->pitch_target);}}
  if(v->gate_remaining && !--v->gate_remaining)release_voice(v);
  int32_t filter_env=envelope_next(&v->filter_env);
  if(v->workflow.amp_mode){env=envelope_next(&v->amp_env);if(v->amp_env.stage==ENV_IDLE){v->velocity=0;return 0;}}
  else if (age < v->attack_samples) env = age * 32767 / v->attack_samples;
  else {
    uint32_t d = age - v->attack_samples;
    if (d >= v->decay_samples) { v->velocity = 0; return 0; }
    env = (v->decay_samples - d) * 32767 / v->decay_samples; env = env * env >> 15;
  }
  if (e->solo >= 0 ? e->solo != t : tr->muted) return 0;
  uint32_t inc = synthesis_pitch(e,t,v->increment); int32_t value;
  if(p->instrument==INST_WAVETABLE && inc>1932735283u)inc=1932735283u;
  e->noise ^= e->noise << 13; e->noise ^= e->noise >> 17; e->noise ^= e->noise << 5;
  int32_t noise = (int16_t)(e->noise >> 16);
  int instrument=p->instrument;
  if(instrument==INST_PERC){static const uint8_t model[]={INST_PERC,INST_TOM,INST_KICK,INST_SNARE,INST_HAT};if(v->timbre.perc<5)instrument=model[v->timbre.perc];}
  switch (instrument) {
    case INST_ANALOG3:value=analog_sample(e,v,t);break;
    case INST_FM4:value=fm4_sample(e,v,t,env);break;
    case INST_WAVETABLE:value=wavetable_sample(e,v,t);break;
    case INST_PLUCK:value=pluck_sample(e,v,t);break;
    case INST_KICK: {
      if(age<1200){uint32_t sweep=1200-age;
        inc+=(uint32_t)((uint64_t)inc*sweep*sweep/720000);
      }
      value = sine_sample(v->phase >> 24); break;
    }
    case INST_TOM: {
      if(age<640)inc+=(uint32_t)((uint64_t)inc*(640-age)/1280);
      value=(sine_sample(v->phase>>24)*3+osc(v->phase,WAVE_TRIANGLE))/4;
      if(age<80)value+=noise/8;
      break;
    }
    case INST_PERC:
      v->mod_phase+=inc*7;
      value=(sine_sample(v->phase>>24)+sine_sample(v->mod_phase>>24)+noise/3)/3;break;
    case INST_CHORD:
      value=osc(v->phase,p->wave);
      for(int i=0;i<v->chord_count-1;++i){value+=osc(v->chord_phase[i],p->wave);v->chord_phase[i]+=synthesis_pitch(e,t,v->chord_inc[i]);}
      value/=v->chord_count?v->chord_count:1;break;
    case INST_SNARE: value = (noise * 3 + sine_sample(v->phase >> 24)) / 4; break;
    case INST_HAT:
      v->noise_low += (noise - v->noise_low) / 4; value = (noise - v->noise_low) / 2; break;
    case INST_FM: {
      v->mod_phase += inc * p->ratio;
      int32_t index=clamp(p->fm+e->modulation[t].value[LFO_FM-1]*100/32767,0,100);
      int32_t mod = sine_sample(v->mod_phase >> 24) * index / 100; mod = mod * env >> 15;
      value = sine_sample((v->phase + (uint32_t)(mod * 32768)) >> 24); break;
    }
    default: value = osc(v->phase, p->wave); break;
  }
  if(v->arp_note && !v->workflow.amp_mode)v->amp_env.level=env;
  v->phase += inc;
  /* Two bounded low-pass poles with feedback. Coefficient remains below one. */
  int32_t coefficient=256+v->cutoff*v->cutoff*3;
  int32_t cutoff_mod=e->modulation[t].value[LFO_CUTOFF-1]+filter_env*v->workflow.filter_amount/100;
  if(cutoff_mod){int32_t cutoff=clamp(v->cutoff*256+cutoff_mod*12800/32767,256,25600);coefficient=256+cutoff*cutoff*3/65536;}
  int32_t resonance=clamp(p->resonance+e->modulation[t].value[LFO_RESONANCE-1]*50/32767,0,100);
  int32_t feedback=v->low2;
  int32_t input = clamp(value - feedback * resonance / 120, -32767, 32767);
  v->low1 += (input - v->low1) * coefficient / 32768;
  v->low2 += (v->low1 - v->low2) * coefficient / 32768;
  int32_t filtered=v->low2;
  if(v->timbre.filter==FILTER_LP4){
    v->low3+=(v->low2-v->low3)*coefficient/32768;
    v->low4+=(v->low3-v->low4)*coefficient/32768;filtered=v->low4;
  }else if(v->timbre.filter==FILTER_HP)filtered=input-2*v->low1+v->low2;
  else if(v->timbre.filter==FILTER_BP)filtered=2*(v->low1-v->low2);
  value = clamp(filtered,-32767,32767) * env / 32768;
  value=value*v->velocity/127;
  int32_t gain=clamp(32767+e->modulation[t].value[LFO_LEVEL-1],0,32767);
  /* Filter/envelope/velocity output is within +/-32767 and both gains are
     bounded by 32767, so these products fit signed 32-bit exactly. */
  if(v->mix_gain && v->mix_gain!=32767)value=value*v->mix_gain/32767;
  return gain==32767?value:value*gain/32767;
}
static const uint16_t EQ_HZ[4][8]={{250,63,100,160,400,630,1000,1600},{800,250,400,630,1000,1600,2500,3500},{2500,800,1200,1800,3200,4000,5000,6300},{5000,1600,2500,4000,5500,6300,7000,7500}};
static const int16_t EQ_COEFFICIENT[4][8]={{1534,400,631,998,2391,3624,5437,8036},{4480,1534,2391,3624,5437,8036,11414,14770},{11414,4480,6344,8831,13789,16384,19643,24331},{19643,8036,11414,16384,21354,24331,27331,29830}};
static int eq_index(const Equalizer *eq,int split){return ((eq->frequencies[0]|(unsigned)eq->frequencies[1]<<8)>>(split*3))&7;}
unsigned equalizer_frequency(const Equalizer *eq,int split){return EQ_HZ[split][eq_index(eq,split)];}
bool equalizer_frequency_valid(const Equalizer *eq){if(eq->frequencies[1]&240)return false;for(int i=1;i<4;++i)if(equalizer_frequency(eq,i)<=equalizer_frequency(eq,i-1))return false;return true;}
bool equalizer_frequency_step(Equalizer *eq,int split,int delta){static const uint8_t order[]={1,2,3,0,4,5,6,7};int index=eq_index(eq,split),position=0;while(order[position]!=index)++position;position+=delta>0?1:-1;if(position<0||position>7)return false;unsigned hz=EQ_HZ[split][order[position]];if((split&&hz<=equalizer_frequency(eq,split-1))||(split<3&&hz>=equalizer_frequency(eq,split+1)))return false;unsigned bits=eq->frequencies[0]|(unsigned)eq->frequencies[1]<<8;bits=(bits&~(7u<<(split*3)))|((unsigned)order[position]<<(split*3));eq->frequencies[0]=bits;eq->frequencies[1]=bits>>8;return true;}
/* Five complementary bands; legacy mid/high are split without changing
   their summed response when adjacent gains agree. Flat is bit-exact.
   Adjustable complementary EQ. Q8 filter states preserve quiet tails;
   one final Q23 division makes flat settings bit-exact, including startup.
   Bilinear one-pole crossovers default to 250, 800, 2500 and 5000 Hz,
   zero response at Nyquist and complementary low/mid/high bands. */
typedef struct {int16_t coefficients[4];int32_t gain[6];uint8_t flat,bypass;} EqualizerConfig;
static const int32_t EQ_GAIN[]={8231,9235,10362,11627,13045,14637,16423,18427,
    20675,23198,26029,29205,32768,36766,41252,46286,51934,58271,65381,73358,
    82309,92353,103622,116265,130452};
static void equalizer_config(const Equalizer *eq,EqualizerConfig *config){
 for(int i=0;i<4;++i)config->coefficients[i]=EQ_COEFFICIENT[i][eq_index(eq,i)];
 static const uint8_t fields[]={0,3,1,4,2,5};const int8_t *values=(const int8_t *)eq;
 for(int i=0;i<6;++i)config->gain[i]=EQ_GAIN[values[fields[i]]+12];
 config->flat=!(eq->low|eq->low_mid|eq->mid|eq->high_mid|eq->high);config->bypass=eq->bypass;
}
static int32_t equalizer_sample(EqualizerState *state,const EqualizerConfig *config,int32_t input) {
  int64_t x=(int64_t)input*256;
  int a=config->coefficients[0],b=config->coefficients[1],c=config->coefficients[2],d=config->coefficients[3];
  /* Algebraically identical recurrence: one wide multiply per crossover.
     Keep the complete numerator before division to preserve signed rounding. */
  int64_t sum=x+state->previous;
  state->low=(state->low*32768+(sum-2*state->low)*a)/32768;
  state->middle=(state->middle*32768+(sum-2*state->middle)*b)/32768;
  state->upper=(state->upper*32768+(sum-2*state->upper)*c)/32768;
  state->top=(state->top*32768+(sum-2*state->top)*d)/32768;
  state->previous=x;
  /* Keep crossover history warm for live edits, but flat bands telescope to
     the input exactly. Avoid five 64-bit multiplies per channel/sample. */
  if(config->bypass)return input;
  if(config->flat){
    if(config->gain[5]==32768)return input;
    int64_t result=(int64_t)input*config->gain[5]/32768;
    return result>INT32_MAX?INT32_MAX:result<INT32_MIN?INT32_MIN:(int32_t)result;
  }
  int64_t result=state->low*config->gain[0]+(state->middle-state->low)*config->gain[1]+(state->upper-state->middle)*config->gain[2]+(state->top-state->upper)*config->gain[3]+(x-state->top)*config->gain[4];
  result/=8388608;
  result=result*config->gain[5]/32768;
  return result>INT32_MAX?INT32_MAX:result<INT32_MIN?INT32_MIN:(int32_t)result;
}
int32_t equalizer_process(EqualizerState *state,const Equalizer *eq,int32_t input){
 EqualizerConfig config;equalizer_config(eq,&config);return equalizer_sample(state,&config,input);
}

/* Exact signed percentage scaling without a software 64-bit divide. Valid
   DSP signals (including master EQ/makeup headroom) keep the result in int32. */
static int32_t percent(int32_t value,int32_t amount){
  return (value/100)*amount+(value%100)*amount/100;
}
static int32_t compress(CompressorState *state,const Compressor *p,int32_t mixed,bool limit_makeup) {
  int32_t magnitude=mixed<0?-mixed:mixed;
  int32_t delta=magnitude-state->envelope;
  state->envelope+=delta>0?(delta+15)/16:-((-delta+2047)/2048);
  int32_t threshold=128+p->threshold*326,desired=32768;
  if(state->envelope>threshold){
    uint32_t reduced=threshold+(state->envelope-threshold)/4;
    desired=reduced<=65535?(reduced*32768u)/(uint32_t)state->envelope:
      (int64_t)reduced*32768/state->envelope;
  }
  delta=desired-state->gain;
  state->gain+=delta<0?-((-delta+15)/16):(delta+511)/512;
  if(!p->amount)return mixed; /* Detector/gain still track automation. */
  int32_t compressed=(int64_t)mixed*state->gain/32768;
  compressed=percent(compressed,100+p->makeup*3);
  if(limit_makeup)compressed=clamp(compressed,-32767,32767);
  return mixed+percent(compressed-mixed,p->amount);
}
int32_t compressor_process(CompressorState *state,const Compressor *p,int32_t input) {
  return compress(state,p,input,false);
}
/* Chorus runs at 16 kHz. The delay and reverberator run at 4 kHz, using
   averaged input and smoothed reconstruction to keep eight independent FX
   chains inside watch RAM. All rings are per track, never shared audio. */
typedef struct {uint32_t chorus_step;uint16_t delay_length,feedback,room_feedback;} EffectConfig;
static void render_config(Engine *e,EffectConfig *config,EqualizerConfig *eq){
 for(int t=0;t<TRACKS;++t){const Effects *p=&e->song->patterns[e->pattern].tracks[t].fx;config[t]=(EffectConfig){(10u+p->chorus_rate)*2684u,p->delay_time*(e->eco?20:40),p->feedback*327,18000+p->room*100};equalizer_config(&e->song->patterns[e->pattern].tracks[t].eq,&eq[t]);}
 equalizer_config(&e->song->master.eq,&eq[TRACKS]);
}
static int32_t effects_sample(Engine *e,int t,int32_t dry,const Effects *p,const EffectConfig *config,const uint16_t *positions) {
  EffectState *f=&e->fx[t];uint32_t pos=(uint32_t)e->samples&(CHORUS_SAMPLES-1);
  f->lfo+=config->chorus_step;
  int32_t signal=dry;
  if(p->chorus){
    e->chorus[t][pos]=clamp(dry,-32767,32767);
    if(!e->eco || !(e->samples&1)){
    int32_t delay_q8=200*256+sine_sample(f->lfo>>24)*p->chorus_depth/128;
    uint32_t offset=delay_q8/256;int32_t frac=delay_q8%256;
    int32_t a=f->chorus_age>=offset?e->chorus[t][(pos-offset)&(CHORUS_SAMPLES-1)]:0;
    int32_t b=f->chorus_age>offset?e->chorus[t][(pos-offset-1)&(CHORUS_SAMPLES-1)]:0;
    f->chorus_hold=(a*(256-frac)+b*frac)/256;
    }
    int amount=p->chorus*f->chorus_fade/32;
    signal=(dry*(200-amount)+f->chorus_hold*amount)/200;
    if(f->chorus_fade<32)++f->chorus_fade;
    if(f->chorus_age<CHORUS_SAMPLES)++f->chorus_age;
  }else{f->chorus_age=0;f->chorus_fade=0;f->chorus_hold=0;}
  int delay=e->step_delay[t]>=0?e->step_delay[t]:p->delay;
  f->sum+=signal;
  unsigned mask=e->eco?7:3;
  if((e->samples&mask)==mask){
    int32_t input=f->sum/(int32_t)(mask+1);f->sum=0;
    uint32_t tick=(uint32_t)(e->samples>>(e->eco?3:2));
    if(delay){
      uint32_t dpos=tick&(DELAY_SAMPLES-1),length=config->delay_length;
      f->echo=f->delay_age>=length?delay_decode(e->delay[t][(dpos-length)&(DELAY_SAMPLES-1)]):0;
      e->delay[t][dpos]=delay_encode(clamp(input+f->echo*config->feedback/32768,-32767,32767));
      if(f->delay_age<DELAY_SAMPLES)++f->delay_age;
    }
    if(p->reverb){
      static const uint16_t lengths[]={149,211,263,293};int32_t sum=0;int base=0;
      for(int c=0;c<4;++c){int length=e->eco?(lengths[c]+1)/2:lengths[c];int index=base+positions[c];
        int32_t old=f->reverb_age>=length?e->reverb[t][index]:0;
        f->damp[c]+=(old-f->damp[c])/2;
        e->reverb[t][index]=clamp(input/2+f->damp[c]*config->room_feedback/32768,-32767,32767);
        sum+=old;base+=lengths[c];
      }
      int32_t previous=f->reverb_age>=(e->eco?36:71)?e->reverb[t][base+positions[4]]:0;
      int32_t diffuse=sum/4;f->verb=previous-diffuse/2;
      e->reverb[t][base+positions[4]]=clamp(diffuse+f->verb/2,-32767,32767);
      if(f->reverb_age<293)++f->reverb_age;
    }
  }
  if(delay)f->echo_smooth+=(f->echo-f->echo_smooth)/2;
  else{f->delay_age=0;f->echo=f->echo_smooth=0;}
  if(p->reverb)f->verb_smooth+=(f->verb-f->verb_smooth)/2;
  else if(f->reverb_age){f->reverb_age=0;f->verb=f->verb_smooth=0;memset(f->damp,0,sizeof(f->damp));}
  int32_t mixed=clamp(signal+f->echo_smooth*delay/100+f->verb_smooth*p->reverb/100,-32767,32767);
  Compressor settings={p->compressor,p->threshold,p->makeup};
  return compress(&f->compressor,&settings,mixed,true);
}
void engine_render(Engine *e, int16_t *out, size_t count) {
  EffectConfig config[TRACKS];EqualizerConfig eq[TRACKS+1];render_config(e,config,eq);int configured_pattern=e->pattern;
  for(int t=0;t<TRACKS;++t)e->meters[t]-=e->meters[t]/8;
  e->master_meter-=e->master_meter/8;
  for (size_t n = 0; n < count; ++n) {
    if(e->finished){out[n]=0;continue;}
    if (!e->remaining){if(e->song_done){e->finished=1;out[n]=0;continue;}advance(e);}
    if(configured_pattern!=e->pattern){render_config(e,config,eq);configured_pattern=e->pattern;}
    uint16_t positions[5]={0};unsigned fx_mask=e->eco?7:3;
    if((e->samples&fx_mask)==fx_mask){static const uint16_t lengths[]={149,211,263,293,71};uint32_t tick=(uint32_t)(e->samples>>(e->eco?3:2));for(int c=0;c<5;++c)positions[c]=tick%(e->eco?(lengths[c]+1)/2:lengths[c]);}
    if(!e->song_done)arp_process(e);
    synthesis_tick(e);
    /* Index the shared pool once, retaining ascending voice order so noise
       RNG and accumulation stay bit-exact across tracks and stolen voices. */
    uint16_t extra_mask[TRACKS]={0};
    for(int i=0;i<EXTRA_VOICES;++i)if(e->extra[i].voice.velocity)
      extra_mask[e->extra[i].track]|=1u<<i;
    int32_t mix = 0;
    for (int t = 0; t < TRACKS; ++t) {
      Track *tr=&e->song->patterns[e->pattern].tracks[t];
      int32_t dry=voice_sample(e,&e->voices[t],t);
      for(uint32_t mask=extra_mask[t];mask;mask&=mask-1){
        int i=__builtin_ctz(mask);dry+=voice_sample(e,&e->extra[i].voice,t);
      }
      /* Voice envelopes still advance while muted, and LFOs keep musical time.
         Do not run seven inaudible FX chains during solo playback. */
      if(e->solo>=0?e->solo!=t:tr->muted){
        e->suspended_fx|=1u<<t;e->meters[t]=0;continue;
      }
      if(e->suspended_fx&(1u<<t)){
        memset(&e->fx[t],0,sizeof(e->fx[t]));e->fx[t].compressor.gain=32768;
        memset(&e->drive[t],0,sizeof(e->drive[t]));
        memset(&e->eq[t],0,sizeof(e->eq[t]));
        e->suspended_fx&=~(1u<<t);
      }
      dry=drive_process(&e->drive[t],&tr->drive,dry);
      int32_t value=effects_sample(e,t,dry,&tr->fx,&config[t],positions);
      value=equalizer_sample(&e->eq[t],&eq[t],value);
      value=value*(e->step_level[t]>=0?e->step_level[t]:tr->patch.level)/100;
      int32_t peak=value<0?-value:value;
      if(peak>e->meters[t])e->meters[t]=clamp(peak,0,32767);
      if(e->scope_track==t && !(e->samples&7))e->scope[e->scope_pos++&63]=clamp(value/256,-127,127);
      mix+=value;
    }
    int32_t bus=equalizer_sample(&e->master_eq,&eq[TRACKS],mix/4);
    bus=compressor_process(&e->master_compressor,&e->song->master.compressor,bus);
    bus=percent(bus,e->song->master.level);
    int32_t peak=bus<0?-bus:bus;
    if(peak>e->master_meter)e->master_meter=clamp(peak,0,32767);
    out[n]=clamp(bus,-32767,32767);--e->remaining;++e->samples;
  }
}
