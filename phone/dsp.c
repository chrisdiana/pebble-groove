#include "storage.h"
#include <string.h>
static Song song,candidate;static Engine engine;static int16_t pcm[256];
int pg_load(const uint8_t *bytes,int size){if(size<0||!song_unpack(&candidate,bytes,size))return 0;song=candidate;return 1;}
void pg_start(int solo){engine_start(&engine,&song);engine.solo=solo;engine.scope_track=0;}
int16_t *pg_render(void){engine_render(&engine,pcm,256);return pcm;}
void pg_queue(int pattern){if(pattern>=0&&pattern<PATTERNS)engine_queue(&engine,pattern);}
void pg_solo(int solo){engine.solo=solo>=0&&solo<TRACKS?solo:-1;}
void pg_scope_track(int track){engine.scope_track=track>=0&&track<TRACKS?track:-1;}
int8_t *pg_scope(void){return engine.scope;}
int pg_scope_pos(void){return engine.scope_pos;}
int pg_pattern(void){return engine.pattern;}
int pg_step(void){return engine.step;}
int pg_finished(void){return engine.finished;}
int pg_volume(void){return song.volume;}
