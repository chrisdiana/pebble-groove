#include "storage.h"
#include "blank_song.h"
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
static Song original;static Engine engine;static int16_t pcm[1024];
int main(void){storage_set_workspace(&workspace);storage_set_buffer(scratch);reset();populate();
 song_demo(&song);song.volume=23;song.preset_mask=1;patch_get(&song.presets[0],&song.patterns[0].tracks[1]);original=song;
 assert(storage_checkpoint(&song,&io));song_blank(&song);assert(song_valid(&song));assert(song.volume==23&&song.preset_mask==1&&!memcmp(song.presets,original.presets,sizeof(song.presets)));
 assert(song.bpm==120&&!song.swing&&!song.current&&!song.arrangement.mode&&song.arrangement.length==1);assert(song.master.level==100&&!song.master.compressor.amount);
 for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t){Track *tr=&song.patterns[p].tracks[t];assert(!tr->muted&&!tr->fx.chorus&&!tr->fx.delay&&!tr->fx.reverb&&!tr->fx.compressor);for(int n=0;n<STEPS;++n)assert(!tr->steps[n].velocity&&!tr->steps[n].lock_mask&&!tr->steps[n].tie&&tr->steps[n].gate==75);}
 engine_start(&engine,&song);engine_render(&engine,pcm,1024);for(int i=0;i<1024;++i)assert(!pcm[i]);
 assert(storage_undo(&song,&io));equal(&song,&original);
 for(unsigned slot=0;slot<SONG_SLOTS;++slot){assert(storage_slot_load(slot,&loaded,&io));assert(loaded.bpm==110+slot);}
 puts("PASS: clean/silent four-pattern song, default mix and arrangement, preserved user presets/volume, exact Undo and untouched save slots");
}
