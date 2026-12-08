#include "storage.h"
#include <stdio.h>
#include <assert.h>
int pg_load(const uint8_t *,int);void pg_start(int);int16_t *pg_render(void);
int main(void){uint8_t bytes[SONG_V8_SIZE];FILE *f=fopen("tests/fixtures/song-v8.bin","rb");assert(f);assert(fread(bytes,1,sizeof(bytes),f)==sizeof(bytes));fclose(f);static Song song;static uint8_t packed[SONG_PACKED_SIZE];assert(song_unpack(&song,bytes,sizeof(bytes)));factory_preset_apply(&song.patterns[0].tracks[6],21);assert(song_pack(&song,packed));f=fopen("build/phone/song-v9.bin","wb");assert(f);assert(fwrite(packed,1,sizeof(packed),f)==sizeof(packed));assert(!fclose(f));assert(pg_load(packed,sizeof(packed)));pg_start(-1);f=fopen("build/phone/reference.pcm","wb");assert(f);for(int i=0;i<125;++i)assert(fwrite(pg_render(),2,256,f)==256);assert(!fclose(f));puts("PASS: native phone DSP reference generated");}
