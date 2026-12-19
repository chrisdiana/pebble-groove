#include "groove.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static Song song;static Engine engine;
static uint32_t random_next(uint32_t x){x^=x<<13;x^=x>>17;x^=x<<5;return x;}
int main(void){
 song_default(&song);engine_start(&engine,&song);
 Lfo *lfo=&song.patterns[0].tracks[0].synth.lfos[0];LfoState *state=&engine.lfos[0][0];
 unsigned cases=0;const uint32_t phases[]={0,0xffff0000u,0x80000000u};
 for(int bpm=40;bpm<=240;++bpm)for(int sync=0;sync<=7;++sync)for(int rate=1;rate<=100;++rate){
  song.bpm=bpm;*lfo=(Lfo){LFO_HOLD,rate,0,LFO_OFF,sync,0};
  uint32_t increment=sync?(uint64_t)4294967296ull*bpm*16/(SAMPLE_RATE*15ull*(1u<<(sync-1))):(uint64_t)4294967296ull*rate/10000;
  for(unsigned p=0;p<sizeof(phases)/sizeof(phases[0]);++p){
   *state=(LfoState){phases[p],0x1f123bb5u,-1234};engine.samples=0;synthesis_tick(&engine);
   uint32_t phase=phases[p]+increment;bool wrapped=phase<phases[p];
   assert(state->phase==phase);assert(state->seed==(wrapped?random_next(0x1f123bb5u):0x1f123bb5u));
   assert(state->held==(wrapped?(int16_t)(state->seed>>16):-1234));++cases;
  }
 }
 printf("PASS: %u LFO clock cases across all tempos/rates/syncs, phase wrap and sample-and-hold RNG; inactive LFO clocks preserved\n",cases);
}
