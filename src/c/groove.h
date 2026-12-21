#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#define TRACKS 8
#define STEPS 16
#define PATTERNS 4
#define SAMPLE_RATE 16000
#define GROOVE_VERSION 13
#define DELAY_SAMPLES 2048
#define CHORUS_SAMPLES 512
#define REVERB_SAMPLES (149+211+263+293+71)
enum { INST_KICK, INST_SNARE, INST_HAT, INST_SYNTH, INST_FM, INST_CHORD, INST_TOM, INST_PERC, INST_ANALOG3, INST_FM4, INST_WAVETABLE, INST_PLUCK, INST_ARP, INST_COUNT };
enum { WAVE_SINE, WAVE_TRIANGLE, WAVE_SAW, WAVE_SQUARE, WAVE_COUNT };
enum { CHORD_MINOR,CHORD_MAJOR,CHORD_SUS2,CHORD_SUS4,CHORD_DIM,CHORD_AUG,CHORD_POWER,CHORD_MAJ6,CHORD_MIN6,CHORD_DOM7,CHORD_MAJ7,CHORD_MIN7,CHORD_MINMAJ7,CHORD_HALF_DIM,CHORD_DIM7,CHORD_DOM9,CHORD_MAJ9,CHORD_MIN9,CHORD_ADD9,CHORD_MINADD9,CHORD_DOM11,CHORD_MIN11,CHORD_MAJ11,CHORD_DOM13,CHORD_MAJ13,CHORD_MIN13,CHORD_7SUS4,CHORD_QUARTAL,CHORD_CLUSTER,CHORD_CUSTOM,CHORD_COUNT };
#define MAX_CHORD_NOTES 7
#define EXTRA_VOICES 12
#define CHAIN_SLOTS 16
#define USER_PRESETS 4
enum { LOCK_RESONANCE,LOCK_LEVEL,LOCK_PITCH,LOCK_FM,LOCK_PULSE,LOCK_DELAY,LOCK_COUNT };
typedef struct { uint8_t note,velocity,cutoff,gate,tie,lock_mask;int8_t locks[LOCK_COUNT]; } Step;
typedef struct {
  uint8_t instrument, wave, attack, decay, cutoff, resonance, fm, ratio, level;
  int8_t tune;
  uint8_t chord;
} Patch;
/* Amounts 0..100. Delay time is in 10 ms units (1..50). */
typedef struct {
  uint8_t chorus, chorus_rate, chorus_depth;
  uint8_t delay, delay_time, feedback;
  uint8_t reverb, room;
  uint8_t compressor, threshold, makeup;
} Effects;
enum { DRIVE_OFF,DRIVE_SOFT,DRIVE_HARD,DRIVE_FUZZ,DRIVE_FOLD,DRIVE_TYPE_COUNT };
typedef struct { uint8_t type,amount,tone,mix; } Drive;
typedef struct { int32_t history[7],low,dc_previous,dc,previous_input,older_input;uint8_t position,type,active,fade; } DriveState;
typedef struct { int8_t low,mid,high,low_mid,high_mid,preamp;uint8_t bypass,frequencies[2]; } Equalizer;
typedef struct { uint8_t amount,threshold,makeup; } Compressor;
typedef struct { uint8_t level;Equalizer eq;Compressor compressor; } Master;
typedef struct { int64_t low,upper,previous,middle,top; } EqualizerState;
typedef struct { int32_t envelope,gain; } CompressorState;
enum { FM_STACK,FM_PAIRS,FM_BRANCH,FM_MIXED,FM_ADDITIVE,FM_ALGORITHM_COUNT };
enum { LFO_SINE,LFO_TRIANGLE,LFO_SAW,LFO_SQUARE,LFO_HOLD,LFO_SHAPE_COUNT };
enum { LFO_OFF,LFO_PITCH,LFO_CUTOFF,LFO_LEVEL,LFO_PULSE,LFO_FM,LFO_RESONANCE,LFO_OSC1,LFO_OSC2,LFO_OSC3,LFO_SUB,LFO_NOISE,LFO_TARGET_COUNT };
#define LFO_ROUTES (LFO_TARGET_COUNT-1)
typedef struct { uint8_t wave;int8_t octave,detune;uint8_t level,pulse; } AnalogOsc;
/* Ratio 0 = 0.5, 1..8 = integer ratios. Decay 100 follows the amp envelope. */
typedef struct { uint8_t ratio,level,decay; } FmOperator;
typedef struct { uint8_t shape,rate,depth,target,sync,retrigger; } Lfo;
typedef struct {
  AnalogOsc oscillators[3];FmOperator operators[4];uint8_t algorithm,feedback;
  Lfo lfos[2];
} Synthesis;
enum { VOICE_MONO,VOICE_LEGATO,VOICE_POLY };
typedef struct {
  uint8_t amp_mode,sustain,release,filter_attack,filter_decay,filter_sustain,filter_release;
  int8_t filter_amount;
  uint8_t glide,glide_mode,polyphony,chord_enabled,inversion,spread,custom_count,voice_mode;
  int8_t intervals[MAX_CHORD_NOTES];
} Workflow;
enum { ARP_UP,ARP_DOWN,ARP_BOUNCE,ARP_RANDOM,ARP_DIRECTION_COUNT };
#define ARP_SOURCE_COUNT 6
#define ARP_RATE_COUNT 6
typedef struct { uint8_t source,rate,direction,octaves,gate,latch; } Arpeggiator;
typedef struct { Step root;uint32_t next,seed,cursor,window;uint8_t held,rate; } ArpState;
enum { FILTER_LP2,FILTER_LP4,FILTER_HP,FILTER_BP,FILTER_COUNT };
typedef struct { uint8_t sub,noise,filter,perc,bank; } Timbre;
typedef struct { Patch patch;Effects fx;Equalizer eq;Synthesis synth;Workflow workflow;Drive drive;Arpeggiator arp;Timbre timbre; } PatchData;
typedef struct { Step steps[STEPS]; Patch patch; Effects fx; uint8_t muted; Equalizer eq; Synthesis synth;Workflow workflow;Drive drive;Arpeggiator arp;Timbre timbre; } Track;
typedef struct { uint8_t pattern,repeats; } ChainSlot;
typedef struct { uint8_t mode,loop,length;ChainSlot slots[CHAIN_SLOTS]; } Arrangement;
typedef struct { Track tracks[TRACKS]; } Pattern;
typedef struct {
  uint16_t version, bpm;
  uint8_t swing, volume, current;
  Pattern patterns[PATTERNS];
  Master master;
  Arrangement arrangement;uint8_t preset_mask;PatchData presets[USER_PRESETS];
} Song;
enum { ENV_IDLE,ENV_ATTACK,ENV_DECAY,ENV_SUSTAIN,ENV_RELEASE };
/* Valid patch durations <=32000 samples; envelope levels are 0..32767. */
typedef struct { int16_t level,start,sustain;uint16_t position,attack,decay,release;uint8_t stage; } EnvelopeState;
typedef struct {
  uint32_t phase, mod_phase, increment, age, attack_samples, decay_samples;
  int32_t low1, low2, noise_low;
  uint8_t velocity, cutoff;
  Patch patch;
  Synthesis synth;Timbre timbre;int32_t low3,low4;
  /* Only the active engine owns this state. Chords, Analog/FM and the
     physical string never need each other's phase/ring storage. */
  union {
    struct { uint32_t chord_phase[MAX_CHORD_NOTES-1],chord_inc[MAX_CHORD_NOTES-1]; };
    struct { uint32_t osc_phase[3],osc_inc[3],op_phase[4],op_inc[4],op_decay[4];int32_t feedback_sample; };
    struct { int16_t ring[64];uint32_t clock;int32_t previous,output,last;uint8_t length,position; } plucked;
  };
  Workflow workflow;EnvelopeState amp_env,filter_env;
  uint32_t gate_remaining,glide_age,glide_samples,serial;
  int32_t pitch_cents,pitch_target,pitch_start,mix_gain;
  uint8_t arp_note,chord_count;

} Voice;
typedef struct {
  uint32_t lfo;
  int32_t sum, echo, verb, echo_smooth, verb_smooth,chorus_hold;
  int32_t damp[4];
  CompressorState compressor;
  uint16_t chorus_age,delay_age,reverb_age;uint8_t chorus_fade;
} EffectState;
typedef struct { uint32_t phase,seed;int32_t held; } LfoState;
typedef struct { int32_t value[LFO_ROUTES],target[LFO_ROUTES];uint32_t pitch_scale;uint16_t moving; } Modulation;
typedef struct { Voice voice;uint8_t track; } ExtraVoice;
typedef struct {
  Song *song;
  Voice voices[TRACKS];ExtraVoice extra[EXTRA_VOICES];
  ArpState arps[TRACKS];uint32_t step_span;
  uint32_t serial;int32_t last_pitch[TRACKS];int16_t step_level[TRACKS],step_delay[TRACKS];
  uint8_t chain_pos,chain_repeat,finished,song_done;struct PlaybackClock *playback;
  LfoState lfos[TRACKS][2];Modulation modulation[TRACKS];
  EffectState fx[TRACKS];DriveState drive[TRACKS];
  EqualizerState eq[TRACKS], master_eq;
  CompressorState master_compressor;
  uint16_t master_meter;
  uint8_t eco; /* Runtime quality preference; never serialized into songs. */
  uint8_t suspended_fx; /* One bit per muted/excluded channel. */
  uint8_t delay[TRACKS][DELAY_SAMPLES];
  int16_t chorus[TRACKS][CHORUS_SAMPLES];
  int16_t reverb[TRACKS][REVERB_SAMPLES];
  int8_t scope_track,scope[64];uint8_t scope_pos;
  uint16_t meters[TRACKS];
  uint32_t noise, remaining, fraction;
  uint64_t samples;
  uint32_t steps_played;
  uint8_t pattern, step, next_step;
  int8_t queued, solo;
} Engine;
void song_migrate_track_order(Song *song);
void song_default(Song *song);
void song_demo(Song *song);
bool song_valid(const Song *song);
void engine_start(Engine *engine, Song *song);
void engine_render(Engine *engine, int16_t *out, size_t count);
void engine_queue(Engine *engine, uint8_t pattern);
uint32_t engine_step_duration(const Song *song, uint8_t step, uint32_t *fraction);
const char *instrument_name(uint8_t instrument);
uint8_t instrument_next(uint8_t instrument,int delta);
const char *wave_name(uint8_t wave);
const char *track_name(uint8_t track);
const char *chord_name(uint8_t chord);

/* Wide-headroom processing, shared by tracks, master bus and host validation. */
unsigned equalizer_frequency(const Equalizer *eq,int split);
bool equalizer_frequency_step(Equalizer *eq,int split,int delta);
bool equalizer_frequency_valid(const Equalizer *eq);
int32_t equalizer_process(EqualizerState *state,const Equalizer *eq,int32_t input);
int32_t compressor_process(CompressorState *state,const Compressor *settings,int32_t input);

const char *filter_name(uint8_t filter);
void track_synthesis_default(Track *track);
bool synthesis_valid(const Synthesis *settings);
void synthesis_start(Engine *engine);
void synthesis_trigger(Engine *engine,int track,int note);
void synthesis_tick(Engine *engine);
uint32_t synthesis_pitch(const Engine *engine,int track,uint32_t increment);
int32_t analog_sample(Engine *engine,Voice *voice,int track);
int32_t fm4_sample(Engine *engine,Voice *voice,int track,int32_t envelope);
int32_t analog_wave(uint32_t phase,uint32_t increment,uint8_t wave,uint32_t pulse);
const char *fm_algorithm_name(uint8_t algorithm);
const char *lfo_shape_name(uint8_t shape);
const char *lfo_target_name(uint8_t target);
const char *lfo_sync_name(uint8_t sync);

void workflow_default(Workflow *settings);
bool workflow_valid(const Workflow *settings);
int chord_intervals(uint8_t chord,const Workflow *settings,int8_t out[MAX_CHORD_NOTES]);
const char *voicing_name(uint8_t spread);
void envelope_start(EnvelopeState *state,uint32_t attack,uint32_t decay,uint8_t sustain,uint32_t release);
void envelope_release(EnvelopeState *state);
int32_t envelope_next(EnvelopeState *state);
void patch_get(PatchData *out,const Track *track);
void patch_set(Track *track,const PatchData *data);
int factory_preset_count(void);
const char *factory_preset_name(int preset);
void factory_preset_apply(Track *track,int preset);
void synthesis_prepare_voice(Voice *voice,const Track *track,int32_t cents);
void synthesis_retune_voice(Voice *voice,int32_t cents);
void synthesis_retrigger(Engine *engine,int track);
uint8_t delay_encode(int32_t input);
int32_t delay_decode(uint8_t input);

/* New engine controls alias existing, validated synthesis bytes. The v5
   codec and user presets therefore retain their exact existing layout. */
int engine_parameter_count(uint8_t instrument);
const char *engine_parameter_name(uint8_t instrument,int row);
uint8_t engine_parameter_get(const Synthesis *settings,uint8_t instrument,int row);
void engine_parameter_set(Synthesis *settings,uint8_t instrument,int row,uint8_t value);
const char *wavetable_bank_name(uint8_t bank);
void new_engine_default(Track *track);
void new_engine_prepare(Voice *voice,uint32_t seed);
int32_t wavetable_sample(Engine *engine,Voice *voice,int track);
int32_t pluck_sample(Engine *engine,Voice *voice,int track);
void new_engine_legato(Voice *voice,const Voice *previous);

void drive_default(Drive *settings);
const char *drive_type_name(uint8_t type);
int32_t drive_process(DriveState *state,const Drive *settings,int32_t input);

void arp_default(Arpeggiator *settings);
bool arp_valid(const Arpeggiator *settings);
uint8_t arp_source_instrument(uint8_t source);
const char *arp_source_name(uint8_t source);
const char *arp_rate_name(uint8_t rate);
const char *arp_direction_name(uint8_t direction);
void song_upgrade_roles(Song *song);
void arp_start(Engine *engine);
void arp_step(Engine *engine,int track,const Track *settings,const Step *step,bool next_tied);
void arp_process(Engine *engine);
void engine_release_track(Engine *engine,int track);
void engine_trigger_arp(Engine *engine,int track,const Track *settings,const Step *step,int note,uint32_t gate);

/* Bank 0 uses the free chord settings; notes 60..71 select neutral bank pads. */
int track_chord(const Track *tr,int step_note,int8_t out[MAX_CHORD_NOTES],int *root);

void engine_audition(Engine *e,int track,int step,int pattern);
