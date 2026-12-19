#pragma once
#include "groove.h"
#define SONG_V2_SIZE 1892
#define SONG_V3_SIZE 1958
#define SONG_V4_SIZE 2806
#define SONG_V5_SIZE 7900
#define SONG_V6_SIZE 8044
#define SONG_V7_SIZE 8260
#define SONG_V8_SIZE 8376
#define SONG_V9_SIZE 8412
#define SONG_V10_SIZE 8560
#define SONG_V12_SIZE 8634
#define SONG_PACKED_SIZE 8670
typedef struct {
  int (*read)(uint32_t key,void *bytes,size_t size,void *ctx);
  int (*write)(uint32_t key,const void *bytes,size_t size,void *ctx);
  void (*remove)(uint32_t key,void *ctx);
  void *ctx;
} StorageIO;
typedef struct { int bank; uint32_t generation; bool migrated,upgrade_roles; } SaveState;
/* A canonical, lossless format; explicit byte fields and packed bits, independent of padding. */
bool song_pack(const Song *song,uint8_t bytes[SONG_PACKED_SIZE]);
bool song_unpack(Song *song,const uint8_t *bytes,size_t size);
bool song_import_v1(Song *song,const void *bytes,size_t size);
bool storage_load(SaveState *state,Song *song,const StorageIO *io);
bool storage_save(SaveState *state,const Song *song,const StorageIO *io);

bool storage_checkpoint(const Song *song,const StorageIO *io);
bool storage_undo(Song *song,const StorageIO *io);
/* Shared app-task scratch; callers must serialize transfers and saves. */
uint8_t *storage_buffer(void);
/* Stopped-only pack/import buffer; never used by streaming live checkpoints. */
void storage_set_buffer(uint8_t *buffer);

/* Optional app-task workspace. The watch lends its stopped audio engine's
   union storage, so loading/import/Undo never needs a second heap Song. */
void storage_set_workspace(Song *workspace);
Song *storage_candidate_acquire(void);
void storage_candidate_release(Song *candidate);

#define SONG_SLOTS 4
/* Named slot snapshots are separate from autosave and Undo; stopped-only. */
bool storage_slot_exists(unsigned slot,const StorageIO *io);
bool storage_slot_save(unsigned slot,const Song *song,const StorageIO *io);
bool storage_slot_load(unsigned slot,Song *song,const StorageIO *io);
