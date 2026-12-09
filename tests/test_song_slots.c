#include "storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static struct {uint8_t data[256];int length;} cells[2100];
static Song song,loaded,workspace;static uint8_t scratch[SONG_PACKED_SIZE],packed[SONG_PACKED_SIZE],reference[SONG_PACKED_SIZE];
static int used,limit=1048576,writes,fail;
static int read_value(uint32_t key,void *out,size_t n,void *ctx){(void)ctx;assert(key<2100);if(!cells[key].length)return -1;if(n>(size_t)cells[key].length)n=cells[key].length;memcpy(out,cells[key].data,n);return n;}
static int write_value(uint32_t key,const void *in,size_t n,void *ctx){(void)ctx;assert(key<2100&&n<=256);if(++writes==fail||used-cells[key].length+(int)n>limit)return -1;used+=n-cells[key].length;cells[key].length=n;memcpy(cells[key].data,in,n);return n;}
static void remove_value(uint32_t key,void *ctx){(void)ctx;used-=cells[key].length;cells[key].length=0;}
static const StorageIO io={read_value,write_value,remove_value,0};
static void reset(void){memset(cells,0,sizeof(cells));used=writes=fail=0;limit=1048576;}
static void equal(const Song *a,const Song *b){assert(song_pack(a,packed)&&song_pack(b,reference));assert(!memcmp(packed,reference,sizeof(packed)));}
static void populate(void){for(unsigned slot=0;slot<SONG_SLOTS;++slot){song_default(&song);song.bpm=90+slot;assert(storage_slot_save(slot,&song,&io));song.bpm=110+slot;song.patterns[2].tracks[3].steps[7].note=70+slot;song.patterns[1].tracks[0].eq.low=slot;assert(storage_slot_save(slot,&song,&io));}}
int main(void){storage_set_workspace(&workspace);storage_set_buffer(scratch);
 reset();song_demo(&song);loaded=song;assert(!storage_slot_load(0,&loaded,&io));equal(&song,&loaded);assert(!storage_slot_exists(0,&io));assert(!storage_slot_save(SONG_SLOTS,&song,&io));
 for(int failure=0;failure<=37;++failure){reset();populate();song_demo(&song);song.bpm=183;SaveState active={.bank=-1};assert(storage_save(&active,&song,&io));assert(storage_checkpoint(&song,&io));
  writes=0;fail=failure;song.bpm=201;bool ok=storage_slot_save(2,&song,&io);assert(ok==!failure);fail=0;
  assert(storage_slot_load(2,&loaded,&io));assert(loaded.bpm==(failure?112:201));
  for(unsigned slot=0;slot<SONG_SLOTS;++slot){assert(storage_slot_exists(slot,&io));if(slot==2)continue;assert(storage_slot_load(slot,&loaded,&io));assert(loaded.bpm==110+slot);assert(loaded.patterns[2].tracks[3].steps[7].note==70+slot);}
  assert(storage_load(&active,&loaded,&io));assert(loaded.bpm==183);assert(storage_undo(&loaded,&io)&&loaded.bpm==183);assert(used<100000);
 }
 reset();populate();cells[1000+2*128+64+1].data[90]^=1;assert(storage_slot_load(2,&loaded,&io));assert(loaded.bpm==92);
 reset();song_default(&song);song.bpm=121;assert(storage_slot_save(0,&song,&io));limit=used+1024;assert(!storage_slot_save(1,&song,&io));assert(!storage_slot_exists(1,&io));assert(storage_slot_load(0,&loaded,&io));equal(&song,&loaded);
 reset();FILE *fixture=fopen("tests/fixtures/song-v11.bin","rb");assert(fixture&&fread(packed,1,sizeof(packed),fixture)==sizeof(packed));fclose(fixture);assert(song_unpack(&song,packed,sizeof(packed)));uint32_t checksum=2166136261u;for(size_t i=0;i<sizeof(packed);++i)checksum=(checksum^packed[i])*16777619u;
 for(size_t off=0;off<sizeof(packed);off+=240){size_t n=sizeof(packed)-off;if(n>240)n=240;assert(write_value(1001+off/240,packed+off,n,0)==(int)n);}uint32_t header[]={0x5047523b,10,checksum,sizeof(packed)};assert(write_value(1000,header,sizeof(header),0)==sizeof(header));assert(storage_slot_exists(0,&io));assert(storage_slot_load(0,&loaded,&io));equal(&song,&loaded);assert(storage_slot_save(0,&loaded,&io));assert(storage_slot_load(0,&loaded,&io));equal(&song,&loaded);
 puts("PASS: four isolated slots, full snapshot round trips, every interrupted overwrite, corruption fallback, quota failure, version migration and autosave/Undo independence");
}
