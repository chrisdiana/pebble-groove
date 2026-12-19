#include "storage.h"
#include "blank_song.h"
#include <assert.h>
#include <stdio.h>
static Song song;static uint8_t bytes[SONG_PACKED_SIZE];
int main(void){song.volume=65;song_blank(&song);assert(song_valid(&song));assert(song_pack(&song,bytes));FILE *f=fopen("resources/data/blank-song.bin","wb");assert(f&&fwrite(bytes,1,sizeof(bytes),f)==sizeof(bytes));fclose(f);puts("PASS: valid silent blank song resource");}
