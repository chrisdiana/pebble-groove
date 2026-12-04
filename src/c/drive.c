#include "groove.h"
#include <string.h>
static int32_t bound(int64_t x,int32_t limit){return x>limit?limit:x<-limit?-limit:(int32_t)x;}
void drive_default(Drive *s){*s=(Drive){.amount=35,.tone=70,.mix=100};}
const char *drive_type_name(uint8_t t){static const char *n[]={"Off","Soft clip","Hard clip","Fuzz","Wavefold"};return n[t<DRIVE_TYPE_COUNT?t:0];}
static int32_t shape(int32_t input,const Drive *p){
  int32_t x=bound((int64_t)input*(100+p->amount*15)/100,16777216);
  switch(p->type){
    case DRIVE_SOFT:{int32_t mag=x<0?-x:x,denominator=32767+mag;
      /* Exact rational curve with a 32-bit division, saving the watch a
         64-bit divide at each oversampled tick. Ceil preserves truncation. */
      int32_t value=32767-(1073676289+denominator-1)/denominator;return x<0?-value:value;}
    case DRIVE_HARD:return bound(x,32767);
    case DRIVE_FUZZ:return x<0?bound((int64_t)x,12000):bound((int64_t)x*2,32767);
    case DRIVE_FOLD:{int32_t z=(x+32767)%131068;if(z<0)z+=131068;return z<=65534?z-32767:98301-z;}
    default:return input;
  }
}
/* Two scalar samples at 32 kHz, with a seven-tap half-band decimator.
   This reduces aliasing; it does not make strong distortion alias-free.
   The active dry path follows the FIR's 1.5-sample latency. Bypass is exact. */
int32_t drive_process(DriveState *s,const Drive *p,int32_t input){
  if(p->type==DRIVE_OFF || !p->mix || !p->amount){s->active=0;s->older_input=s->previous_input;s->previous_input=input;return input;}
  if(!s->active || s->type!=p->type){int32_t previous=s->previous_input,older=s->older_input;memset(s,0,sizeof(*s));s->previous_input=previous;s->older_input=older;s->active=1;s->type=p->type;}
  int32_t dry=((int64_t)s->previous_input+s->older_input)/2;
  int32_t up[2]={((int64_t)s->previous_input+input)/2,input};
  /* Tone: log-spaced lowpass coefficients at 32 kHz; the final value is
     unfiltered. Q8 state preserves low-level tails without stuck DC. */
  static const int32_t coefficients[]={315,469,696,1030,1514,2202,3149,4379,5863,7507,32768};
  int index=p->tone/10,frac=p->tone%10;
  int coefficient=index==10?32768:(coefficients[index]*(10-frac)+coefficients[index+1]*frac)/10;
  for(int i=0;i<2;++i){int32_t sample=shape(up[i],p);s->low+=((int64_t)sample*256-s->low)*coefficient/32768;s->history[s->position]=s->low/256;s->position=(s->position+1)%7;}
  static const int8_t taps[]={-1,0,9,16,9,0,-1};int64_t sum=0;
  for(int i=0;i<7;++i)sum+=(int64_t)s->history[(s->position+6-i)%7]*taps[i];
  int32_t wet=sum/32;int32_t x=wet*256;
  s->dc=bound((int64_t)x-s->dc_previous+(int64_t)s->dc*32640/32768,33554432);s->dc_previous=x;wet=s->dc/256;
  s->older_input=s->previous_input;s->previous_input=input;
  int32_t processed=dry+((int64_t)wet-dry)*p->mix/100;
  int32_t output=input+((int64_t)processed-input)*s->fade/32;
  if(s->fade<32)++s->fade;
  return output;
}
