#include "storage.h"
#include <string.h>
#include <stdlib.h>
#define CHUNK 240
#define V12_MAGIC (0x50475230u+12)
#define MAGIC (0x50475230u+GROOVE_VERSION)
#define V11_MAGIC 0x5047523bu
#define V10_MAGIC 0x5047523au
#define V9_MAGIC 0x50475239u
#define V8_MAGIC 0x50475238u
#define V7_MAGIC 0x50475237u
#define V6_MAGIC 0x50475236u
#define V5_MAGIC 0x50475235u
#define V4_MAGIC 0x50475234u
#define V3_MAGIC 0x50475233u
#define V2_MAGIC 0x50475232u
#define LEGACY_MAGIC 0x57475231u
typedef struct { uint32_t magic,generation,checksum,bytes; } Header;
/* App-task-only scratch: avoid multi-kilobyte snapshots on the watch stack. */
#ifdef GROOVE_WATCH
static uint8_t *scratch;
#else
static uint8_t fallback[SONG_PACKED_SIZE];
static uint8_t *scratch=fallback;
#endif
void storage_set_buffer(uint8_t *buffer){
#ifdef GROOVE_WATCH
 scratch=buffer;
#else
 scratch=buffer?buffer:fallback;
#endif
}
/* Live Undo checkpoints stream in one chunk, never borrowing audio memory. */
static struct {const StorageIO *io;uint32_t offset,checksum;bool active,ok;uint8_t bytes[CHUNK];} stream;
static void stream_flush(size_t n){
 for(size_t i=0;i<n;++i)stream.checksum=(stream.checksum^stream.bytes[i])*16777619u;
 if(stream.ok && stream.io->write(2001+stream.offset/CHUNK,stream.bytes,n,stream.io->ctx)!=(int)n)stream.ok=false;
 stream.offset+=n;memset(stream.bytes,0,sizeof(stream.bytes));
}
static Song *workspace;
void storage_set_workspace(Song *s){workspace=s;}
Song *storage_candidate_acquire(void){return workspace?workspace:malloc(sizeof(Song));}
void storage_candidate_release(Song *s){if(s!=workspace)free(s);}

static uint32_t hash(const void *data,size_t n) {
  const uint8_t *p=data;uint32_t h=2166136261u;
  for(size_t i=0;i<n;++i)h=(h^p[i])*16777619u;
  return h;
}
static void put(uint8_t *out,size_t *bit,uint32_t value,int count) {
  for(int n=0;n<count;++n,++*bit){
    if(!out && *bit/8>=stream.offset+CHUNK)stream_flush(CHUNK);
    uint8_t *byte=out?out+*bit/8:stream.bytes+(*bit/8-stream.offset);
    if(value&(1u<<n))*byte|=1u<<(*bit%8);
  }
}
static uint32_t get(const uint8_t *in,size_t *bit,int count) {
  uint32_t value=0;
  for(int n=0;n<count;++n,++*bit)if(in[*bit/8]&(1u<<(*bit%8)))value|=1u<<n;
  return value;
}
_Static_assert(sizeof(Effects)==11,"Effect fields must remain byte-sized");
bool song_pack(const Song *s,uint8_t out[SONG_PACKED_SIZE]) {
  if(!song_valid(s) || (!out && !stream.active))return false;
  if(out)memset(out,0,SONG_PACKED_SIZE);
  size_t bit=0;
  put(out,&bit,GROOVE_VERSION,8);put(out,&bit,s->bpm-40,8);
  put(out,&bit,s->swing,6);put(out,&bit,s->volume,7);put(out,&bit,s->current,2);
  put(out,&bit,s->master.level,7);
  put(out,&bit,s->master.eq.low+12,5);put(out,&bit,s->master.eq.mid+12,5);put(out,&bit,s->master.eq.high+12,5);
  put(out,&bit,s->master.compressor.amount,7);put(out,&bit,s->master.compressor.threshold,7);put(out,&bit,s->master.compressor.makeup,7);
  put(out,&bit,s->arrangement.mode,1);put(out,&bit,s->arrangement.loop,1);put(out,&bit,s->arrangement.length-1,4);
  for(int i=0;i<CHAIN_SLOTS;++i){put(out,&bit,s->arrangement.slots[i].pattern,2);put(out,&bit,s->arrangement.slots[i].repeats-1,4);}
  put(out,&bit,s->preset_mask,4);bit=256;
  for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t) {
    const Track *tr=&s->patterns[p].tracks[t];const Patch *v=&tr->patch;
    for(int n=0;n<STEPS;++n) {
      put(out,&bit,tr->steps[n].note,7);put(out,&bit,tr->steps[n].velocity,7);put(out,&bit,tr->steps[n].cutoff,7);put(out,&bit,tr->steps[n].gate,7);put(out,&bit,tr->steps[n].tie,1);put(out,&bit,tr->steps[n].lock_mask,6);for(int l=0;l<LOCK_COUNT;++l)put(out,&bit,(uint8_t)tr->steps[n].locks[l],8);
    }
    put(out,&bit,v->instrument,4);put(out,&bit,v->wave,2);
    put(out,&bit,v->attack,7);put(out,&bit,v->decay,7);put(out,&bit,v->cutoff,7);
    put(out,&bit,v->resonance,7);put(out,&bit,v->fm,7);put(out,&bit,v->ratio-1,3);
    put(out,&bit,v->level,7);put(out,&bit,v->tune+24,6);put(out,&bit,v->chord,5);
    const uint8_t *fx=(const uint8_t *)&tr->fx;
    for(size_t n=0;n<sizeof(tr->fx);++n)put(out,&bit,fx[n],7);
    put(out,&bit,tr->muted,1);
    put(out,&bit,tr->eq.low+12,5);put(out,&bit,tr->eq.mid+12,5);put(out,&bit,tr->eq.high+12,5);
    for(int o=0;o<3;++o){const AnalogOsc *a=&tr->synth.oscillators[o];put(out,&bit,a->wave,3);put(out,&bit,a->octave+2,3);put(out,&bit,a->detune+50,7);put(out,&bit,a->level,7);put(out,&bit,a->pulse,7);}
    for(int o=0;o<4;++o){const FmOperator *a=&tr->synth.operators[o];put(out,&bit,a->ratio,4);put(out,&bit,a->level,7);put(out,&bit,a->decay,7);}
    put(out,&bit,tr->synth.algorithm,3);put(out,&bit,tr->synth.feedback,7);
    for(int l=0;l<2;++l){const Lfo *a=&tr->synth.lfos[l];put(out,&bit,a->shape,3);put(out,&bit,a->rate,7);put(out,&bit,a->depth,7);put(out,&bit,a->target,4);put(out,&bit,a->sync,3);put(out,&bit,a->retrigger,1);}
    const uint8_t *wf=(const uint8_t *)&tr->workflow;for(size_t i=0;i<sizeof(Workflow);++i)put(out,&bit,wf[i],8);
    const uint8_t *drive=(const uint8_t *)&tr->drive;for(size_t i=0;i<sizeof(Drive);++i)put(out,&bit,drive[i],8);
    const uint8_t *arp=(const uint8_t *)&tr->arp;for(size_t i=0;i<sizeof(Arpeggiator);++i)put(out,&bit,arp[i],8);
    put(out,&bit,tr->timbre.sub,8);put(out,&bit,tr->timbre.noise,8);put(out,&bit,tr->timbre.filter,8);put(out,&bit,tr->timbre.perc,8);put(out,&bit,tr->timbre.bank,8);
  }
  _Static_assert(sizeof(PatchData)==110,"Preset ABI");
  for(int i=0;i<USER_PRESETS;++i){const uint8_t *v=(const uint8_t *)&s->presets[i];for(size_t j=0;j<sizeof(PatchData);++j)put(out,&bit,v[j],8);}
  const int8_t *master=(const int8_t *)&s->master.eq;for(int j=3;j<9;++j)put(out,&bit,(uint8_t)master[j],8);
  for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t){const int8_t *eq=(const int8_t *)&s->patterns[p].tracks[t].eq;for(int j=3;j<9;++j)put(out,&bit,(uint8_t)eq[j],8);}
  return bit==SONG_PACKED_SIZE*8;
}
bool song_unpack(Song *s,const uint8_t *in,size_t size) {
  if(size!=SONG_V12_SIZE && size!=SONG_V10_SIZE && size!=SONG_V9_SIZE && size!=SONG_PACKED_SIZE && size!=SONG_V2_SIZE && size!=SONG_V3_SIZE && size!=SONG_V4_SIZE && size!=SONG_V5_SIZE && size!=SONG_V6_SIZE && size!=SONG_V7_SIZE && size!=SONG_V8_SIZE)return false;
  memset(s,0,sizeof(*s));size_t bit=0;
  uint32_t version=get(in,&bit,8);
  if((version!=2 || size!=SONG_V2_SIZE) && (version!=3 || size!=SONG_V3_SIZE) && (version!=4 || size!=SONG_V4_SIZE) && (version!=5 || size!=SONG_V5_SIZE) && (version!=6 || size!=SONG_V6_SIZE) && (version!=7 || size!=SONG_V7_SIZE) && (version!=8 || size!=SONG_V8_SIZE) && (version!=9 || size!=SONG_V9_SIZE) && (version!=10 || size!=SONG_V10_SIZE) && (version!=11 || size!=SONG_V12_SIZE) && (version!=12 || size!=SONG_V12_SIZE) && (version!=GROOVE_VERSION || size!=SONG_PACKED_SIZE))return false;
  s->version=GROOVE_VERSION;s->bpm=get(in,&bit,8)+40;
  s->swing=get(in,&bit,6);s->volume=get(in,&bit,7);s->current=get(in,&bit,2);
  s->master.level=100;s->master.compressor.threshold=25;
  if(version>=3) {
    s->master.level=get(in,&bit,7);
    s->master.eq.low=(int)get(in,&bit,5)-12;s->master.eq.mid=(int)get(in,&bit,5)-12;s->master.eq.high=(int)get(in,&bit,5)-12;
    s->master.compressor.amount=get(in,&bit,7);s->master.compressor.threshold=get(in,&bit,7);s->master.compressor.makeup=get(in,&bit,7);if(version<5)bit=80;
  } else bit=32;
  s->arrangement.loop=1;s->arrangement.length=1;for(int i=0;i<CHAIN_SLOTS;++i)s->arrangement.slots[i].repeats=1;
  if(version>=5){s->arrangement.mode=get(in,&bit,1);s->arrangement.loop=get(in,&bit,1);s->arrangement.length=get(in,&bit,4)+1;for(int i=0;i<CHAIN_SLOTS;++i){s->arrangement.slots[i].pattern=get(in,&bit,2);s->arrangement.slots[i].repeats=get(in,&bit,4)+1;}s->preset_mask=get(in,&bit,4);bit=256;}
  for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t) {
    Track *tr=&s->patterns[p].tracks[t];Patch *v=&tr->patch;track_synthesis_default(tr);workflow_default(&tr->workflow);drive_default(&tr->drive);arp_default(&tr->arp);
    for(int n=0;n<STEPS;++n) {
      tr->steps[n].note=get(in,&bit,7);tr->steps[n].velocity=get(in,&bit,7);tr->steps[n].cutoff=get(in,&bit,7);if(version>=5){tr->steps[n].gate=get(in,&bit,7);tr->steps[n].tie=get(in,&bit,1);tr->steps[n].lock_mask=get(in,&bit,6);for(int l=0;l<LOCK_COUNT;++l)tr->steps[n].locks[l]=(int8_t)get(in,&bit,8);}
    }
    v->instrument=get(in,&bit,version>=4?4:3);v->wave=get(in,&bit,2);
    v->attack=get(in,&bit,7);v->decay=get(in,&bit,7);v->cutoff=get(in,&bit,7);
    v->resonance=get(in,&bit,7);v->fm=get(in,&bit,7);v->ratio=get(in,&bit,3)+1;
    v->level=get(in,&bit,7);v->tune=(int)get(in,&bit,6)-24;v->chord=get(in,&bit,version>=5?5:2);
    uint8_t *fx=(uint8_t *)&tr->fx;
    for(size_t n=0;n<sizeof(tr->fx);++n)fx[n]=get(in,&bit,7);
    tr->muted=get(in,&bit,1);
    if(version>=3){tr->eq.low=(int)get(in,&bit,5)-12;tr->eq.mid=(int)get(in,&bit,5)-12;tr->eq.high=(int)get(in,&bit,5)-12;}
    if(version>=4){
      for(int o=0;o<3;++o){AnalogOsc *a=&tr->synth.oscillators[o];a->wave=get(in,&bit,3);a->octave=(int)get(in,&bit,3)-2;a->detune=(int)get(in,&bit,7)-50;a->level=get(in,&bit,7);a->pulse=get(in,&bit,7);}
      for(int o=0;o<4;++o){FmOperator *a=&tr->synth.operators[o];a->ratio=get(in,&bit,4);a->level=get(in,&bit,7);a->decay=get(in,&bit,7);}
      tr->synth.algorithm=get(in,&bit,3);tr->synth.feedback=get(in,&bit,7);
      for(int l=0;l<2;++l){Lfo *a=&tr->synth.lfos[l];a->shape=get(in,&bit,3);a->rate=get(in,&bit,7);a->depth=get(in,&bit,7);a->target=get(in,&bit,version>=8?4:3);a->sync=get(in,&bit,3);a->retrigger=get(in,&bit,1);}
    }
    if(version>=5){uint8_t *wf=(uint8_t *)&tr->workflow;for(size_t i=0;i<sizeof(Workflow);++i)wf[i]=get(in,&bit,8);}
    if(version>=6){uint8_t *drive=(uint8_t *)&tr->drive;for(size_t i=0;i<sizeof(Drive);++i)drive[i]=get(in,&bit,8);}
    if(version>=7){uint8_t *arp=(uint8_t *)&tr->arp;for(size_t i=0;i<sizeof(Arpeggiator);++i)arp[i]=get(in,&bit,8);}
    if(version>=8){tr->timbre.sub=get(in,&bit,8);tr->timbre.noise=get(in,&bit,8);tr->timbre.filter=get(in,&bit,8);}
    if(version>=9)tr->timbre.perc=get(in,&bit,8);
    if(version>=13)tr->timbre.bank=get(in,&bit,8);
  }
  if(version>=5)for(int i=0;i<USER_PRESETS;++i){uint8_t *v=(uint8_t *)&s->presets[i];drive_default(&s->presets[i].drive);arp_default(&s->presets[i].arp);for(size_t j=0;j<(version>=13?sizeof(PatchData):version>=11?109:version>=10?107:version>=9?103:version>=8?102:version>=7?99:version>=6?93:89);++j)v[j+(version<10 && j>=offsetof(PatchData,eq)+3?4:0)+(version<11 && j>=offsetof(PatchData,eq)+(version<10?3:7)?2:0)]=get(in,&bit,8);}
  if(version>=10){int8_t *eq=(int8_t *)&s->master.eq;for(int j=3;j<(version>=11?9:7);++j)eq[j]=get(in,&bit,8);for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t){eq=(int8_t *)&s->patterns[p].tracks[t].eq;for(int j=3;j<(version>=11?9:7);++j)eq[j]=get(in,&bit,8);}}
  else{ s->master.eq.low_mid=s->master.eq.mid;s->master.eq.high_mid=s->master.eq.high;
    for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t){Equalizer *eq=&s->patterns[p].tracks[t].eq;eq->low_mid=eq->mid;eq->high_mid=eq->high;}
    for(int i=0;i<USER_PRESETS;++i){Equalizer *eq=&s->presets[i].eq;eq->low_mid=eq->mid;eq->high_mid=eq->high;}}
  if(version<12)song_migrate_track_order(s);
  return song_valid(s);
}
/* Exact legacy layout: 7-byte global header, 16 x 59-byte tracks, 1 padding byte. */
typedef struct { uint8_t instrument,wave,attack,decay,cutoff,resonance,fm,ratio,level;int8_t tune; } PatchV1;
typedef struct { uint8_t note,velocity,cutoff; } StepV1;
typedef struct { StepV1 steps[16];PatchV1 patch;uint8_t muted; } TrackV1;
typedef struct { TrackV1 tracks[4]; } PatternV1;
typedef struct { uint16_t version,bpm;uint8_t swing,volume,current;PatternV1 patterns[4]; } SongV1;
_Static_assert(sizeof(SongV1)==952,"Legacy save ABI changed");
bool song_import_v1(Song *s,const void *data,size_t size) {
  if(size!=sizeof(SongV1))return false;
  SongV1 old;memcpy(&old,data,sizeof(old));
  if(old.version!=1 || old.bpm<40 || old.bpm>240 || old.swing>50 || old.volume>100 || old.current>=PATTERNS)return false;
  song_default(s);s->bpm=old.bpm;s->swing=old.swing;s->volume=old.volume;s->current=old.current;
  for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t) {
    Track *tr=&s->patterns[p].tracks[t];
    memset(&tr->fx,0,sizeof(tr->fx));tr->fx.delay_time=22;tr->fx.chorus_rate=35;tr->fx.chorus_depth=35;tr->fx.room=45;tr->fx.threshold=25;
    for(int n=0;n<STEPS;++n)tr->steps[n].velocity=0;
  }
  static const uint8_t mapping[]={4,5,6,1};
  for(int p=0;p<PATTERNS;++p)for(int t=0;t<4;++t) {
    const TrackV1 *src=&old.patterns[p].tracks[t];Track *dst=&s->patterns[p].tracks[mapping[t]];
    if(src->patch.instrument>INST_FM)return false;
    for(int n=0;n<STEPS;++n){dst->steps[n].note=src->steps[n].note;dst->steps[n].velocity=src->steps[n].velocity;dst->steps[n].cutoff=src->steps[n].cutoff;}
    memcpy(&dst->patch,&src->patch,sizeof(src->patch));dst->muted=src->muted;
  }
  return song_valid(s);
}
static bool read_blob(const StorageIO *io,uint32_t base,Header *h,void *data,size_t size,uint32_t magic) {
  if(io->read(base,h,sizeof(*h),io->ctx)!=sizeof(*h) || h->magic!=magic || h->bytes!=size)return false;
  for(size_t off=0;off<size;off+=CHUNK) {
    size_t n=size-off;if(n>CHUNK)n=CHUNK;
    if(io->read(base+1+off/CHUNK,(uint8_t *)data+off,n,io->ctx)!=(int)n)return false;
  }
  return h->checksum==hash(data,size);
}
bool storage_load(SaveState *state,Song *s,const StorageIO *io) {
  *state=(SaveState){.bank=-1};song_default(s);Song *candidate=storage_candidate_acquire();if(!candidate)return false;
  Header h;bool found=false;
  for(int pass=0;pass<3;++pass)for(int bank=0;bank<2;++bank){bool read=false;uint32_t base=pass==0?400+bank*64:pass==1?200+bank*20:100+bank*20;
    if(pass==0)read=read_blob(io,base,&h,scratch,SONG_PACKED_SIZE,MAGIC)||read_blob(io,base,&h,scratch,SONG_V12_SIZE,V12_MAGIC)||read_blob(io,base,&h,scratch,SONG_V12_SIZE,V11_MAGIC)||read_blob(io,base,&h,scratch,SONG_V10_SIZE,V10_MAGIC)||read_blob(io,base,&h,scratch,SONG_V9_SIZE,V9_MAGIC)||read_blob(io,base,&h,scratch,SONG_V8_SIZE,V8_MAGIC)||read_blob(io,base,&h,scratch,SONG_V7_SIZE,V7_MAGIC)||read_blob(io,base,&h,scratch,SONG_V6_SIZE,V6_MAGIC)||read_blob(io,base,&h,scratch,SONG_V5_SIZE,V5_MAGIC);
    else if(pass==1)read=read_blob(io,base,&h,scratch,SONG_V4_SIZE,V4_MAGIC)||read_blob(io,base,&h,scratch,SONG_V3_SIZE,V3_MAGIC)||read_blob(io,base,&h,scratch,SONG_V2_SIZE,V2_MAGIC);
    else read=read_blob(io,base,&h,scratch,sizeof(SongV1),LEGACY_MAGIC);
    if(read && (pass==2?song_import_v1(candidate,scratch,h.bytes):song_unpack(candidate,scratch,h.bytes)) && (!found || (int32_t)(h.generation-state->generation)>0)){
      *s=*candidate;state->generation=h.generation;state->bank=pass==0?bank:-1;state->migrated=pass!=0 || h.magic!=MAGIC;state->upgrade_roles=pass!=0 || (h.magic!=MAGIC && h.magic!=V7_MAGIC && h.magic!=V8_MAGIC && h.magic!=V9_MAGIC && h.magic!=V10_MAGIC && h.magic!=V11_MAGIC);found=true;
    }
  }
  storage_candidate_release(candidate);return found;
}
bool storage_save(SaveState *state,const Song *s,const StorageIO *io) {
  uint8_t *bytes=scratch;if(!song_pack(s,bytes))return false;
  int bank=state->bank==0?1:0;uint32_t base=400+bank*64;
  io->remove(base,io->ctx);
  for(size_t off=0;off<SONG_PACKED_SIZE;off+=CHUNK) {
    size_t n=SONG_PACKED_SIZE-off;if(n>CHUNK)n=CHUNK;
    if(io->write(base+1+off/CHUNK,bytes+off,n,io->ctx)!=(int)n)return false;
  }
  Header h={MAGIC,state->generation+1,hash(bytes,SONG_PACKED_SIZE),SONG_PACKED_SIZE};
  if(io->write(base,&h,sizeof(h),io->ctx)!=sizeof(h))return false;
  state->bank=bank;state->generation=h.generation;
  /* Only discard legacy data after the new snapshot has committed. */
  if(state->migrated) {
    for(int b=0;b<2;++b)for(int key=0;key<=4;++key)io->remove(100+b*20+key,io->ctx);
    state->migrated=false;
  }
  return true;
}

bool storage_checkpoint(const Song *s,const StorageIO *io){
 if(!song_valid(s))return false;
 io->remove(2000,io->ctx);stream.io=io;stream.offset=0;stream.checksum=2166136261u;stream.ok=stream.active=true;memset(stream.bytes,0,sizeof(stream.bytes));
 bool ok=song_pack(s,NULL);stream_flush(SONG_PACKED_SIZE-stream.offset);stream.active=false;
 if(!ok || !stream.ok)return false;
 Header h={MAGIC,0,stream.checksum,SONG_PACKED_SIZE};return io->write(2000,&h,sizeof(h),io->ctx)==sizeof(h);
}
bool storage_undo(Song *s,const StorageIO *io){Header h;if(!read_blob(io,2000,&h,scratch,SONG_PACKED_SIZE,MAGIC))return false;Song *candidate=storage_candidate_acquire();if(!candidate)return false;bool ok=song_unpack(candidate,scratch,SONG_PACKED_SIZE);if(ok)*s=*candidate;storage_candidate_release(candidate);if(ok)io->remove(2000,io->ctx);return ok;}
uint8_t *storage_buffer(void){return scratch;}

/* Two banks per slot; commit records are last, as for the active song. */
static bool read_slot_blob(const StorageIO *io,uint32_t base,Header *h){
 Header probe;
 return io->read(base,&probe,sizeof(probe),io->ctx)==sizeof(probe)&&probe.bytes>0&&probe.bytes<=SONG_PACKED_SIZE&&read_blob(io,base,h,scratch,probe.bytes,probe.magic)&&h->magic==0x50475230u+scratch[0];
}
static int slot_read(unsigned slot,Song *out,Header *best,const StorageIO *io){
 if(slot>=SONG_SLOTS)return -2;
 Song *candidate=storage_candidate_acquire();if(!candidate)return -2;
 int found=-1;Header h;
 for(int bank=0;bank<2;++bank)if(read_slot_blob(io,1000+slot*128+bank*64,&h)&&song_unpack(candidate,scratch,h.bytes)&&(found<0||(int32_t)(h.generation-best->generation)>0)){
  *best=h;found=bank;if(out)*out=*candidate;
 }
 storage_candidate_release(candidate);return found;
}
bool storage_slot_exists(unsigned slot,const StorageIO *io){
 if(slot>=SONG_SLOTS)return false;
 Header h;
 for(int bank=0;bank<2;++bank)if(io->read(1000+slot*128+bank*64,&h,sizeof(h),io->ctx)==sizeof(h)&&h.magic>=V2_MAGIC&&h.magic<=MAGIC&&h.bytes>0&&h.bytes<=SONG_PACKED_SIZE)return true;
 return false;
}
bool storage_slot_load(unsigned slot,Song *song,const StorageIO *io){Header h={0};return slot_read(slot,song,&h,io)>=0;}
bool storage_slot_save(unsigned slot,const Song *song,const StorageIO *io){
 Header previous={0};int bank=slot_read(slot,NULL,&previous,io);if(bank==-2||!song_pack(song,scratch))return false;
 uint32_t base=1000+slot*128+(bank==0?64:0);io->remove(base,io->ctx);
 for(size_t off=0;off<SONG_PACKED_SIZE;off+=CHUNK){size_t n=SONG_PACKED_SIZE-off;if(n>CHUNK)n=CHUNK;if(io->write(base+1+off/CHUNK,scratch+off,n,io->ctx)!=(int)n)return false;}
 Header h={MAGIC,previous.generation+1,hash(scratch,SONG_PACKED_SIZE),SONG_PACKED_SIZE};return io->write(base,&h,sizeof(h),io->ctx)==sizeof(h);
}
