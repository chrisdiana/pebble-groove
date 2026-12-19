#include "storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define QUOTA 32768
static struct { uint8_t bytes[256];int length; } cells[2100];
static int used,write_count,fail_at;
static Song a,b,workspace;
static uint8_t packed[SONG_PACKED_SIZE],again[SONG_PACKED_SIZE],io_scratch[SONG_PACKED_SIZE];
static int read_value(uint32_t key,void *out,size_t n,void *ctx) {
  (void)ctx;assert(key<2100);if(!cells[key].length)return -1;
  if(n>(size_t)cells[key].length)n=cells[key].length;
  memcpy(out,cells[key].bytes,n);return n;
}
static int write_value(uint32_t key,const void *in,size_t n,void *ctx) {
  (void)ctx;assert(key<2100 && n<=256);
  if(++write_count==fail_at)return -1;
  if(used-cells[key].length+(int)n>QUOTA)return -1;
  used+=n-cells[key].length;cells[key].length=n;memcpy(cells[key].bytes,in,n);return n;
}
static void remove_value(uint32_t key,void *ctx) {(void)ctx;used-=cells[key].length;cells[key].length=0;}
static const StorageIO io={read_value,write_value,remove_value,NULL};
static void reset(void) {memset(cells,0,sizeof(cells));used=write_count=fail_at=0;}
static uint32_t hash(const void *bytes,size_t count) {
  const uint8_t *in=bytes;uint32_t h=2166136261u;
  for(size_t i=0;i<count;++i)h=(h^in[i])*16777619u;
  return h;
}
static void assert_same(const Song *one,const Song *two) {
  assert(song_pack(one,packed));assert(song_pack(two,again));assert(!memcmp(packed,again,sizeof(packed)));
}
static void roundtrip(void) {
  for(int iteration=0;iteration<40;++iteration) {
    song_default(&a);
    a.master.level=rand()%101;a.master.eq=(Equalizer){.low=rand()%25-12,.mid=rand()%25-12,.high=rand()%25-12,.low_mid=rand()%25-12,.high_mid=rand()%25-12};
    a.master.compressor=(Compressor){rand()%101,rand()%101,rand()%101};a.bpm=40+rand()%201;a.swing=rand()%51;a.volume=rand()%101;a.current=rand()%4;
    for(int p=0;p<4;++p)for(int t=0;t<8;++t) {
      Track *tr=&a.patterns[p].tracks[t];Patch *v=&tr->patch;
      tr->timbre=(Timbre){rand()%101,rand()%101,rand()%FILTER_COUNT,rand()%5,rand()%101};
      tr->eq=(Equalizer){.low=rand()%25-12,.mid=rand()%25-12,.high=rand()%25-12,.low_mid=rand()%25-12,.high_mid=rand()%25-12};
      for(int o=0;o<3;++o)tr->synth.oscillators[o]=(AnalogOsc){rand()%WAVE_COUNT,rand()%5-2,rand()%101-50,rand()%101,5+rand()%91};
      for(int o=0;o<4;++o)tr->synth.operators[o]=(FmOperator){rand()%9,rand()%101,rand()%101};
      tr->synth.algorithm=rand()%FM_ALGORITHM_COUNT;tr->synth.feedback=rand()%101;
      for(int l=0;l<2;++l)tr->synth.lfos[l]=(Lfo){rand()%LFO_SHAPE_COUNT,1+rand()%100,rand()%101,rand()%LFO_TARGET_COUNT,rand()%8,rand()%2};
      v->instrument=rand()%INST_COUNT;v->wave=rand()%WAVE_COUNT;v->chord=rand()%CHORD_COUNT;
      v->attack=rand()%101;v->decay=rand()%101;v->cutoff=1+rand()%100;v->resonance=rand()%101;
      v->fm=rand()%101;v->ratio=1+rand()%8;v->level=rand()%101;v->tune=rand()%49-24;tr->muted=rand()%2;
      uint8_t *fx=(uint8_t *)&tr->fx;for(size_t n=0;n<sizeof(tr->fx);++n)fx[n]=rand()%101;
      tr->fx.delay_time=1+rand()%50;tr->fx.feedback=rand()%91;
      for(int n=0;n<16;++n)tr->steps[n]=(Step){.note=12+rand()%85,.velocity=rand()%128,.cutoff=rand()%101};
    }
    assert(song_pack(&a,packed));assert(song_unpack(&b,packed,sizeof(packed)));assert_same(&a,&b);
  }
  assert(!song_unpack(&b,packed,sizeof(packed)-1));packed[0]=99;assert(!song_unpack(&b,packed,sizeof(packed)));
}
static void atomic_saves(void) {
  for(int fail=1;fail<=(SONG_PACKED_SIZE+239)/240+1;++fail) {
    reset();SaveState state;
    assert(!storage_load(&state,&a,&io));a.bpm=123;assert(storage_save(&state,&a,&io));
    a.bpm=166;write_count=0;fail_at=fail;assert(!storage_save(&state,&a,&io));
    SaveState recovered;assert(storage_load(&recovered,&b,&io));assert(b.bpm==123);
  }
  reset();SaveState state;storage_load(&state,&a,&io);assert(storage_save(&state,&a,&io));
  a.bpm=177;a.patterns[3].tracks[7].fx.reverb=99;assert(storage_save(&state,&a,&io));
  assert(used<QUOTA);assert(storage_load(&state,&b,&io));assert_same(&a,&b);
  /* Corrupt the newest bank: the other committed copy must still load. */
  cells[400+state.bank*64+1].bytes[25]^=0x80;
  assert(storage_load(&state,&b,&io));assert(b.bpm==118);
}
static void legacy(void) {
  uint8_t raw[952];FILE *f=fopen("tests/fixtures/song-v1.bin","rb");assert(f);
  assert(fread(raw,1,sizeof(raw),f)==sizeof(raw));fclose(f);
  assert(song_import_v1(&a,raw,sizeof(raw)));assert(a.version==GROOVE_VERSION && a.bpm==137 && a.swing==23 && a.current==2);
  Step st=a.patterns[1].tracks[1].steps[5];assert(st.note==61 && st.velocity==119 && st.cutoff==77);
  assert(a.patterns[2].tracks[5].muted==1);
  for(int p=0;p<4;++p)for(int t=0;t<8;++t) {
    Effects *fx=&a.patterns[p].tracks[t].fx;assert(!fx->chorus && !fx->delay && !fx->reverb && !fx->compressor);
    if(t==0||t==2||t==3||t==7)for(int n=0;n<16;++n)assert(!a.patterns[p].tracks[t].steps[n].velocity);
  }
  for(int fail=0;fail<=(SONG_PACKED_SIZE+239)/240+1;++fail) {
    reset();
    for(int bank=0;bank<2;++bank) {
      uint32_t base=100+bank*20;
      for(size_t off=0;off<sizeof(raw);off+=240) {
        size_t n=sizeof(raw)-off;if(n>240)n=240;
        assert(write_value(base+1+off/240,raw+off,n,NULL)==(int)n);
      }
      uint32_t header[]={0x57475231,4u+bank,hash(raw,sizeof(raw)),sizeof(raw)};
      assert(write_value(base,header,sizeof(header),NULL)==sizeof(header));
    }
    SaveState state;assert(storage_load(&state,&b,&io));assert(state.migrated && state.generation==5);assert_same(&a,&b);
    write_count=0;fail_at=fail;
    if(fail) {
      assert(!storage_save(&state,&b,&io));assert(storage_load(&state,&b,&io));assert_same(&a,&b);
    } else {
      assert(storage_save(&state,&b,&io));assert(!cells[100].length && !cells[120].length);
      assert(storage_save(&state,&b,&io));assert(used<QUOTA);assert(storage_load(&state,&b,&io));assert(!state.migrated);assert_same(&a,&b);
    }
  }
}
static void version_two(void) {
  uint8_t raw[SONG_V2_SIZE];FILE *f=fopen("tests/fixtures/song-v2.bin","rb");assert(f);
  assert(fread(raw,1,sizeof(raw),f)==sizeof(raw));fclose(f);
  assert(song_unpack(&a,raw,sizeof(raw)));assert(a.version==GROOVE_VERSION);
  assert(a.bpm==133 && a.swing==17 && a.current==3);
  assert(a.patterns[2].tracks[3].steps[5].note==63);
  assert(a.patterns[2].tracks[3].steps[5].velocity==121);
  assert(a.patterns[2].tracks[3].steps[5].cutoff==79);
  assert(a.patterns[3].tracks[7].fx.makeup==73 && a.patterns[1].tracks[0].muted);
  assert(a.master.level==100 && a.master.compressor.amount==0);
  assert(a.master.eq.low==0 && a.master.eq.mid==0 && a.master.eq.high==0);
  for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t)
    assert(a.patterns[p].tracks[t].eq.low==0 && a.patterns[p].tracks[t].eq.mid==0 && a.patterns[p].tracks[t].eq.high==0);
  for(int fail=0;fail<=(SONG_PACKED_SIZE+239)/240+1;++fail) {
    reset();
    for(int bank=0;bank<2;++bank) {
      uint32_t base=200+bank*20;
      for(size_t off=0;off<sizeof(raw);off+=240) {
        size_t n=sizeof(raw)-off;if(n>240)n=240;
        assert(write_value(base+1+off/240,raw+off,n,NULL)==(int)n);
      }
      uint32_t header[]={0x50475232,10u+bank,hash(raw,sizeof(raw)),sizeof(raw)};
      assert(write_value(base,header,sizeof(header),NULL)==sizeof(header));
    }
    SaveState state;assert(storage_load(&state,&b,&io));assert(state.migrated && state.generation==11);assert_same(&a,&b);
    write_count=0;fail_at=fail;
    if(fail) {
      assert(!storage_save(&state,&b,&io));assert(storage_load(&state,&b,&io));assert_same(&a,&b);
    } else {
      assert(storage_save(&state,&b,&io));assert(storage_save(&state,&b,&io));
      assert(used<QUOTA);assert(storage_load(&state,&b,&io));assert(!state.migrated);assert_same(&a,&b);
    }
  }
}
static void version_three(void) {
  uint8_t raw[SONG_V3_SIZE];FILE *f=fopen("tests/fixtures/song-v3.bin","rb");assert(f);assert(fread(raw,1,sizeof(raw),f)==sizeof(raw));fclose(f);
  assert(song_unpack(&a,raw,sizeof(raw)));assert(a.version==GROOVE_VERSION && a.bpm==121 && a.swing==13);
  assert(a.master.level==83 && a.master.eq.low==2 && a.master.compressor.amount==20);
  for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t)for(int l=0;l<2;++l)assert(a.patterns[p].tracks[t].synth.lfos[l].depth==0);
  for(int fail=0;fail<=(SONG_PACKED_SIZE+239)/240+1;++fail){reset();
    for(int bank=0;bank<2;++bank){uint32_t base=200+bank*20;
      for(size_t off=0;off<sizeof(raw);off+=240){size_t n=sizeof(raw)-off;if(n>240)n=240;assert(write_value(base+1+off/240,raw+off,n,NULL)==(int)n);}
      uint32_t header[]={0x50475233,20u+bank,hash(raw,sizeof(raw)),sizeof(raw)};assert(write_value(base,header,sizeof(header),NULL)==sizeof(header));
    }
    SaveState state;assert(storage_load(&state,&b,&io));assert(state.migrated && state.generation==21);assert_same(&a,&b);
    write_count=0;fail_at=fail;
    if(fail){assert(!storage_save(&state,&b,&io));assert(storage_load(&state,&b,&io));assert_same(&a,&b);}
    else{assert(storage_save(&state,&b,&io));assert(storage_save(&state,&b,&io));assert(used<QUOTA);assert(storage_load(&state,&b,&io));assert_same(&a,&b);}
  }
}
static void undo(void){reset();song_default(&a);assert(storage_checkpoint(&a,&io));a.bpm=190;assert(storage_undo(&a,&io));assert(a.bpm==118);assert(!storage_undo(&a,&io));}
static void version_five(void){uint8_t raw[SONG_V5_SIZE];FILE *f=fopen("tests/fixtures/song-v5.bin","rb");assert(f);assert(fread(raw,1,sizeof(raw),f)==sizeof(raw));fclose(f);
 for(int fail=0;fail<=(SONG_PACKED_SIZE+239)/240+1;++fail){reset();for(int bank=0;bank<2;++bank){uint32_t base=400+bank*64;for(size_t off=0;off<sizeof(raw);off+=240){size_t n=sizeof(raw)-off;if(n>240)n=240;assert(write_value(base+1+off/240,raw+off,n,NULL)==(int)n);}uint32_t header[]={0x50475235,30u+bank,hash(raw,sizeof(raw)),sizeof(raw)};assert(write_value(base,header,sizeof(header),NULL)==sizeof(header));}
 SaveState state;assert(storage_load(&state,&a,&io));assert(state.migrated && state.generation==31);int old_bpm=a.bpm;a.patterns[0].tracks[0].drive=(Drive){DRIVE_FUZZ,75,80,100};a.bpm=199;write_count=0;fail_at=fail;if(fail){assert(!storage_save(&state,&a,&io));assert(storage_load(&state,&b,&io));assert(b.bpm==old_bpm && b.patterns[0].tracks[0].drive.type==DRIVE_OFF);}else{assert(storage_save(&state,&a,&io));assert(storage_load(&state,&b,&io));assert(!state.migrated);assert_same(&a,&b);}}
}
static void version_seven(void){
 uint8_t raw[SONG_V7_SIZE];FILE *f=fopen("tests/fixtures/song-v7.bin","rb");assert(f);assert(fread(raw,1,sizeof(raw),f)==sizeof(raw));fclose(f);
 /* A deliberate non-Arp instrument in old v7 Track8 must remain selected. */
 size_t bit=256+7*((SONG_V7_SIZE-32-4*99)*8/32)+16*83;
 for(int i=0;i<4;++i){raw[(bit+i)/8]&=~(1u<<((bit+i)%8));raw[(bit+i)/8]|=((INST_FM4>>i)&1u)<<((bit+i)%8);}
 for(int fail=0;fail<=(SONG_PACKED_SIZE+239)/240+1;++fail){
  reset();for(size_t off=0;off<sizeof(raw);off+=240){size_t n=sizeof(raw)-off;if(n>240)n=240;assert(write_value(401+off/240,raw+off,n,NULL)==(int)n);}
  uint32_t header[]={0x50475237,40,hash(raw,sizeof(raw)),sizeof(raw)};assert(write_value(400,header,sizeof(header),NULL)==sizeof(header));
  SaveState state;assert(storage_load(&state,&a,&io));assert(state.migrated&&!state.upgrade_roles);assert(a.patterns[0].tracks[3].patch.instrument==INST_FM4);a.patterns[0].tracks[0].timbre=(Timbre){80,40,FILTER_HP,0,0};write_count=0;fail_at=fail;
  if(fail){assert(!storage_save(&state,&a,&io));assert(storage_load(&state,&b,&io));assert(b.patterns[0].tracks[0].timbre.sub==0);}
  else{assert(storage_save(&state,&a,&io));assert(storage_load(&state,&b,&io));assert(!state.migrated&&!state.upgrade_roles);assert_same(&a,&b);}
  assert(b.patterns[0].tracks[3].patch.instrument==INST_FM4);
 }
}
static void streamed_undo(void){
 reset();song_default(&a);memset(io_scratch,0xa5,sizeof(io_scratch));assert(storage_checkpoint(&a,&io));
 for(size_t i=0;i<sizeof(io_scratch);++i)assert(io_scratch[i]==0xa5);
 assert(song_pack(&a,packed));for(size_t off=0;off<sizeof(packed);off+=240){size_t n=sizeof(packed)-off;if(n>240)n=240;assert(!memcmp(cells[2001+off/240].bytes,packed+off,n));}
 a.bpm=180;assert(storage_undo(&a,&io));assert(a.bpm==118);
 for(int failure=1;failure<=(SONG_PACKED_SIZE+239)/240+1;++failure){reset();song_default(&a);assert(storage_checkpoint(&a,&io));write_count=0;fail_at=failure;assert(!storage_checkpoint(&a,&io));assert(!storage_undo(&a,&io));}
}
static void version_eight(void){
 uint8_t raw[SONG_V8_SIZE];FILE *f=fopen("tests/fixtures/song-v8.bin","rb");assert(f);assert(fread(raw,1,sizeof(raw),f)==sizeof(raw));fclose(f);
 size_t bit=256+7*((SONG_V8_SIZE-32-4*102)*8/32)+16*83;
 for(int i=0;i<4;++i){raw[(bit+i)/8]&=~(1u<<((bit+i)%8));raw[(bit+i)/8]|=((INST_PLUCK>>i)&1u)<<((bit+i)%8);}
 reset();for(size_t off=0;off<sizeof(raw);off+=240){size_t n=sizeof(raw)-off;if(n>240)n=240;assert(write_value(401+off/240,raw+off,n,NULL)==(int)n);}
 uint32_t header[]={0x50475238,45,hash(raw,sizeof(raw)),sizeof(raw)};assert(write_value(400,header,sizeof(header),NULL)==sizeof(header));SaveState state;assert(storage_load(&state,&a,&io));assert(state.migrated&&!state.upgrade_roles);assert(a.patterns[0].tracks[3].patch.instrument==INST_PLUCK);assert(storage_save(&state,&a,&io));assert(storage_load(&state,&b,&io));assert_same(&a,&b);
}
static void version_nine(void){
 uint8_t raw[SONG_V9_SIZE];FILE *f=fopen("tests/fixtures/song-v9.bin","rb");assert(f);assert(fread(raw,1,sizeof(raw),f)==sizeof(raw));fclose(f);
 size_t bit=256+7*((SONG_V9_SIZE-32-4*103)*8/32)+16*83;
 for(int i=0;i<4;++i){raw[(bit+i)/8]&=~(1u<<((bit+i)%8));raw[(bit+i)/8]|=((INST_PLUCK>>i)&1u)<<((bit+i)%8);}
 reset();for(size_t off=0;off<sizeof(raw);off+=240){size_t n=sizeof(raw)-off;if(n>240)n=240;assert(write_value(401+off/240,raw+off,n,NULL)==(int)n);}
 uint32_t header[]={0x50475239,45,hash(raw,sizeof(raw)),sizeof(raw)};assert(write_value(400,header,sizeof(header),NULL)==sizeof(header));SaveState state;assert(storage_load(&state,&a,&io));assert(state.migrated&&!state.upgrade_roles);assert(a.patterns[0].tracks[3].patch.instrument==INST_PLUCK);assert(storage_save(&state,&a,&io));assert(storage_load(&state,&b,&io));assert_same(&a,&b);
}
static void version_ten(void){
 uint8_t raw[SONG_V10_SIZE];FILE *f=fopen("tests/fixtures/song-v10.bin","rb");assert(f);assert(fread(raw,1,sizeof(raw),f)==sizeof(raw));fclose(f);
 size_t bit=256+7*((SONG_V9_SIZE-32-4*103)*8/32)+16*83;
 for(int i=0;i<4;++i){raw[(bit+i)/8]&=~(1u<<((bit+i)%8));raw[(bit+i)/8]|=((INST_PLUCK>>i)&1u)<<((bit+i)%8);}
 reset();for(size_t off=0;off<sizeof(raw);off+=240){size_t n=sizeof(raw)-off;if(n>240)n=240;assert(write_value(401+off/240,raw+off,n,NULL)==(int)n);}
 uint32_t header[]={0x5047523a,45,hash(raw,sizeof(raw)),sizeof(raw)};assert(write_value(400,header,sizeof(header),NULL)==sizeof(header));SaveState state;assert(storage_load(&state,&a,&io));assert(state.migrated&&!state.upgrade_roles);assert(a.patterns[0].tracks[3].patch.instrument==INST_PLUCK);assert(storage_save(&state,&a,&io));assert(storage_load(&state,&b,&io));assert_same(&a,&b);
}
static void version_eleven(void){
 uint8_t raw[SONG_PACKED_SIZE];FILE *f=fopen("tests/fixtures/song-v11.bin","rb");assert(f);assert(fread(raw,1,SONG_V12_SIZE,f)==SONG_V12_SIZE);fclose(f);
 assert(raw[0]==11);assert(song_unpack(&a,raw,SONG_V12_SIZE));
 /* Re-encode the migrated song, then treat its tagged channels as old-order data. */
 for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t){Track *tr=&a.patterns[p].tracks[t];tr->steps[0].note=40+t;tr->patch.level=50+t;tr->fx.makeup=60+t;tr->eq.low=t;tr->muted=t%2;}
 assert(song_pack(&a,raw));raw[0]=11;
 /* Strip the v13 bank byte from each track/preset to construct an actual v11 record. */
 for(int i=0;i<32;++i)memmove(raw+32+i*249,raw+32+i*250,249);
 for(int i=0;i<4;++i)memmove(raw+32+32*249+i*109,raw+32+32*250+i*110,109);
 memmove(raw+SONG_V12_SIZE-198,raw+SONG_PACKED_SIZE-198,198);
 assert(song_unpack(&b,raw,SONG_V12_SIZE));const int old[]={0,1,2,7,3,4,5,6};
 for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t)assert(!memcmp(&b.patterns[p].tracks[t],&a.patterns[p].tracks[old[t]],sizeof(Track)));
 reset();for(size_t off=0;off<SONG_V12_SIZE;off+=240){size_t n=SONG_V12_SIZE-off;if(n>240)n=240;assert(write_value(401+off/240,raw+off,n,NULL)==(int)n);}
 uint32_t header[]={0x5047523b,45,hash(raw,SONG_V12_SIZE),SONG_V12_SIZE};assert(write_value(400,header,sizeof(header),NULL)==sizeof(header));SaveState state;assert(storage_load(&state,&a,&io));assert(state.migrated&&!state.upgrade_roles);assert_same(&a,&b);assert(storage_save(&state,&a,&io));assert(storage_load(&state,&b,&io));assert(!state.migrated);assert_same(&a,&b);
}
int main(void) {storage_set_buffer(io_scratch);streamed_undo();version_eleven();version_eight();version_nine();version_ten();storage_set_workspace(&workspace);version_seven();version_five();storage_set_workspace(NULL);undo();roundtrip();atomic_saves();legacy();version_two();version_three();puts("PASS: synthesis/LFO snapshots, 32 KiB quota, interrupted writes, corruption recovery, v1/v2/v3 migrations");}
