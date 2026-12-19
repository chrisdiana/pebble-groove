#include "storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static Song song,copy;static Engine engine;static uint8_t packed[SONG_PACKED_SIZE];
int main(void){
 FILE *legacy=fopen("tests/fixtures/song-v12.bin","rb");assert(legacy);assert(fread(packed,1,SONG_V12_SIZE,legacy)==SONG_V12_SIZE);fclose(legacy);assert(song_unpack(&song,packed,SONG_V12_SIZE));
 for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t)assert(!song.patterns[p].tracks[t].timbre.bank);
 assert(song_pack(&song,packed));legacy=fopen("resources/data/demo-neon.bin","rb");assert(legacy);uint8_t current[SONG_PACKED_SIZE];assert(fread(current,1,sizeof(current),legacy)==sizeof(current));fclose(legacy);assert(!memcmp(current,packed,sizeof(current)));
 song_default(&song);Track *tr=&song.patterns[0].tracks[2];tr->patch.instrument=INST_CHORD;
 FILE *f=fopen("resources/data/chord-banks.bin","rb");assert(f);
 for(int bank=1;bank<=100;++bank)for(int key=0;key<12;++key){
  uint8_t record[29];assert(fread(record,1,29,f)==29);tr->timbre.bank=bank;
  int8_t intervals[7]={0};int root=60+key,n=track_chord(tr,root,intervals,&root);assert(n==record[0]);
  for(int i=0;i<n;++i)assert(root+intervals[i]==record[i+1]);
  int lower=48+key;assert(track_chord(tr,lower,intervals,&lower)==n);assert(lower==root-12);
 }
 fclose(f);
 for(int bank=0;bank<=100;++bank){tr->timbre.bank=bank;assert(song_valid(&song));assert(song_pack(&song,packed));assert(song_unpack(&copy,packed,sizeof(packed)));assert(copy.patterns[0].tracks[2].timbre.bank==bank);}
 tr->timbre.bank=101;assert(!song_valid(&song));tr->timbre.bank=1;tr->steps[3].note=60;tr->steps[3].velocity=100;
 engine_start(&engine,&song);engine_audition(&engine,2,3,0);assert(engine.pattern==0&&engine.step==3&&engine.solo==2&&engine.song_done);assert(engine.voices[2].chord_count==4);assert(engine.voices[2].pitch_target==4800);
 int16_t pcm[256];int energy=0;for(int i=0;i<125;++i){engine_render(&engine,pcm,256);for(int j=0;j<256;++j)energy|=pcm[j];}assert(energy);engine_render(&engine,pcm,1);assert(engine.finished);
 puts("PASS: all 1,200 supplied voicings, octave transpose, 101 bank round trips, validation and finite single-track audition");
}
