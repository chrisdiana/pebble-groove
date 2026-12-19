#include "groove.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static const int16_t EQ_COEFFICIENT[4][8]={{1534,400,631,998,2391,3624,5437,8036},{4480,1534,2391,3624,5437,8036,11414,14770},{11414,4480,6344,8831,13789,16384,19643,24331},{19643,8036,11414,16384,21354,24331,27331,29830}};
static int eq_index(const Equalizer *eq,int split){return ((eq->frequencies[0]|(unsigned)eq->frequencies[1]<<8)>>(split*3))&7;}
static int32_t reference(EqualizerState *state,const Equalizer *eq,int32_t input) {
  static const int32_t gain[]={8231,9235,10362,11627,13045,14637,16423,18427,
    20675,23198,26029,29205,32768,36766,41252,46286,51934,58271,65381,73358,
    82309,92353,103622,116265,130452};
  int64_t x=(int64_t)input*256;
  int a=EQ_COEFFICIENT[0][eq_index(eq,0)],b=EQ_COEFFICIENT[1][eq_index(eq,1)],c=EQ_COEFFICIENT[2][eq_index(eq,2)],d=EQ_COEFFICIENT[3][eq_index(eq,3)];
  state->low=((x+state->previous)*a+state->low*(32768-2*a))/32768;
  state->middle=((x+state->previous)*b+state->middle*(32768-2*b))/32768;
  state->upper=((x+state->previous)*c+state->upper*(32768-2*c))/32768;
  state->top=((x+state->previous)*d+state->top*(32768-2*d))/32768;
  state->previous=x;
  /* Keep crossover history warm for live edits, but flat bands telescope to
     the input exactly. Avoid five 64-bit multiplies per channel/sample. */
  if(eq->bypass)return input;
  if(!(eq->low|eq->low_mid|eq->mid|eq->high_mid|eq->high)){
    if(!eq->preamp)return input;
    int64_t result=(int64_t)input*gain[eq->preamp+12]/32768;
    return result>INT32_MAX?INT32_MAX:result<INT32_MIN?INT32_MIN:(int32_t)result;
  }
  int64_t result=state->low*gain[eq->low+12]+(state->middle-state->low)*gain[eq->low_mid+12]+(state->upper-state->middle)*gain[eq->mid+12]+(state->top-state->upper)*gain[eq->high_mid+12]+(x-state->top)*gain[eq->high+12];
  result/=8388608;
  result=result*gain[eq->preamp+12]/32768;
  return result>INT32_MAX?INT32_MAX:result<INT32_MIN?INT32_MIN:(int32_t)result;
}
static uint32_t seed=0x71932745u;
static uint32_t random_next(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
int main(void){
 unsigned cases=0,settings=0;
 for(unsigned bits=0;bits<4096;++bits){
  Equalizer eq={.frequencies={bits,bits>>8}};if(!equalizer_frequency_valid(&eq))continue;++settings;
  EqualizerState a={0},b={0};
  for(int n=0;n<192;++n){
   int8_t *bands=(int8_t *)&eq;for(int f=0;f<6;++f)bands[f]=(int)(random_next()%25)-12;
   if(n%4==0)memset(bands,0,6);eq.bypass=n%7==0;
   int32_t input=(int32_t)random_next();if(n%3==0)input/=65536;if(n%11==0)input=0;
   int32_t expected=reference(&a,&eq,input),actual=equalizer_process(&b,&eq,input);
   assert(expected==actual);assert(!memcmp(&a,&b,sizeof(a)));++cases;
  }
 }
 printf("PASS: %u EQ samples across %u valid frequency combinations, full-range inputs, gain/preamp changes, flat/bypass transitions and exact filter state\n",cases,settings);
}
