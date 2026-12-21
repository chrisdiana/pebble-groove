#pragma once
#include <stdint.h>
#include <stdbool.h>
/* 32 steps cover at least one second at the fastest tempo/swing. Store a
   sample timestamp modulo 2^26 plus the 6-bit pattern/step in one word. */
typedef struct PlaybackClock {uint32_t marks[32];uint8_t first,count,state,active;} PlaybackClock;
static inline void playback_reset(PlaybackClock *c,uint8_t pattern){c->first=c->count=c->active=0;c->state=pattern<<4;}
static inline void playback_mark(PlaybackClock *c,uint32_t sample,uint8_t pattern,uint8_t step){
 if(c->count==32){c->first=(c->first+1)&31;--c->count;}
 c->marks[(c->first+c->count)&31]=((uint32_t)sample<<6)|(pattern<<4)|step;++c->count;
}
static inline void playback_hear(PlaybackClock *c,uint32_t sample){
 while(c->count){uint32_t mark=c->marks[c->first];if((int32_t)((sample<<6)-(mark&~63u))<0)break;
  c->state=mark&63;c->active=1;c->first=(c->first+1)&31;--c->count;
 }
}
static inline bool playback_cursor(uint32_t rendered,uint32_t pending,uint32_t queued,bool active,uint32_t *heard){
 if(!active && (rendered<=pending || rendered-pending<queued))return false;
 *heard=(uint32_t)(rendered-pending-queued);return true;
}
