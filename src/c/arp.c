#include "ui_names.h"
#include "groove.h"
void arp_default(Arpeggiator *a){*a=(Arpeggiator){.rate=2,.octaves=2,.gate=65,.latch=1};}
bool arp_valid(const Arpeggiator *a){return a->source<ARP_SOURCE_COUNT && a->rate<ARP_RATE_COUNT && a->direction<ARP_DIRECTION_COUNT && a->octaves>=1 && a->octaves<=3 && a->gate>=1 && a->gate<=100 && a->latch<=1;}
uint8_t arp_source_instrument(uint8_t i){static const uint8_t source[]={INST_SYNTH,INST_ANALOG3,INST_FM,INST_FM4,INST_WAVETABLE,INST_PLUCK};return source[i<ARP_SOURCE_COUNT?i:0];}
const char *arp_source_name(uint8_t i){
#ifdef GROOVE_WATCH_UI
 return ui_name(28,i<ARP_SOURCE_COUNT?i:0);
#else
static const char *n[]={"Synth","Analog","FM2","FM4","Wave","Pluck"};return n[i<ARP_SOURCE_COUNT?i:0];
#endif
}
const char *arp_rate_name(uint8_t i){
#ifdef GROOVE_WATCH_UI
 return ui_name(29,i<ARP_RATE_COUNT?i:0);
#else
static const char *n[]={"1/4","1/8","1/16","1/32","1/8 T","1/16 T"};return n[i<ARP_RATE_COUNT?i:0];
#endif
}
const char *arp_direction_name(uint8_t i){
#ifdef GROOVE_WATCH_UI
 return ui_name(30,i<ARP_DIRECTION_COUNT?i:0);
#else
static const char *n[]={"Up","Down","Up/down","Random"};return n[i<ARP_DIRECTION_COUNT?i:0];
#endif
}
void song_upgrade_roles(Song *s){for(int p=0;p<PATTERNS;++p){Track *t=&s->patterns[p].tracks[3];if(t->patch.instrument==INST_ARP)continue;uint8_t old=t->patch.instrument;arp_default(&t->arp);for(int i=0;i<ARP_SOURCE_COUNT;++i)if(arp_source_instrument(i)==old)t->arp.source=i;t->patch.instrument=INST_ARP;}}
void arp_start(Engine *e){for(int t=0;t<TRACKS;++t)e->arps[t].seed=0x51a7d39bu+7919*t;}
static void locks(Engine *e,int t,const Step *s){e->step_level[t]=s->lock_mask&(1<<LOCK_LEVEL)?s->locks[LOCK_LEVEL]:-1;e->step_delay[t]=s->lock_mask&(1<<LOCK_DELAY)?s->locks[LOCK_DELAY]:-1;}
void arp_step(Engine *e,int t,const Track *tr,const Step *st,bool next_tied){ArpState *a=&e->arps[t];uint32_t tick=(e->steps_played-1)*24;
  if(st->velocity){if(!a->held){a->next=tick;a->cursor=0;}if(!a->held || !st->tie)a->root=*st;a->held=1;a->window=0;if(!tr->arp.latch && st->gate && st->gate<100 && !next_tied){a->window=e->remaining*st->gate/100;if(!a->window)a->window=1;}}
  else if(!tr->arp.latch){a->held=0;a->window=0;engine_release_track(e,t);}
  if(a->held){if(a->rate!=tr->arp.rate){a->rate=tr->arp.rate;a->next=tick;}locks(e,t,&a->root);}
}
static uint32_t random_next(uint32_t *seed){uint32_t x=*seed;x^=x<<13;x^=x>>17;x^=x<<5;*seed=x;return x;}
/* Compute the next event through the exact same swung sixteenth spans as
   the sequencer. Arp ticks are integers at96 PPQN; rates cross step/bar
   boundaries without resetting phase or accumulating a second sample clock. */
static uint32_t duration(const Engine *e,uint32_t ticks,uint32_t elapsed){uint32_t offset=0,span=e->step_span,fraction=e->fraction;uint8_t step=e->step;while(ticks>=24){offset+=span;ticks-=24;step=(step+1)%STEPS;span=engine_step_duration(e->song,step,&fraction);}offset+=(ticks*span+23)/24;return offset>elapsed?offset-elapsed:1;}
void arp_process(Engine *e){static const uint8_t periods[]={96,48,24,12,32,16};uint32_t start=(e->steps_played-1)*24,elapsed=e->step_span-e->remaining;
  for(int t=0;t<TRACKS;++t){const Track *tr=&e->song->patterns[e->pattern].tracks[t];ArpState *a=&e->arps[t];if(tr->patch.instrument!=INST_ARP || !a->held)continue;
    int32_t delta=(int32_t)(a->next-start);
    if(delta<=0 || (delta<24 && elapsed*24>=(uint32_t)delta*e->step_span)){
      int8_t intervals[MAX_CHORD_NOTES];int base=a->root.note,tones=track_chord(tr,a->root.note,intervals,&base),count=0;int16_t notes[21];int root=base+tr->patch.tune+((a->root.lock_mask&(1<<LOCK_PITCH))?a->root.locks[LOCK_PITCH]:0);
      for(int o=0;o<tr->arp.octaves;++o)for(int k=0;k<tones;++k){int note=root+intervals[k]+o*12;if(note>=0 && note<=108)notes[count++]=note;}
      for(int i=1;i<count;++i){int16_t n=notes[i];int j=i;while(j>0 && notes[j-1]>n){notes[j]=notes[j-1];--j;}notes[j]=n;}
      int unique=0;for(int i=0;i<count;++i)if(!unique || notes[i]!=notes[unique-1])notes[unique++]=notes[i];count=unique;
      uint32_t period=periods[a->rate];uint32_t gate=duration(e,(delta>0?(uint32_t)delta:0)+period,elapsed)*tr->arp.gate/100;if(!gate)gate=1;
      if(count){int index=a->cursor%count;if(tr->arp.direction==ARP_DOWN)index=count-1-index;else if(tr->arp.direction==ARP_BOUNCE && count>1){int n=a->cursor%(2*count-2);index=n<count?n:2*count-2-n;}else if(tr->arp.direction==ARP_RANDOM)index=random_next(&a->seed)%count;
        if(!(e->solo>=0?e->solo!=t:tr->muted))engine_trigger_arp(e,t,tr,&a->root,notes[index],gate);
      }
      ++a->cursor;a->next+=period;
    }
    if(a->window && !--a->window){a->held=0;engine_release_track(e,t);}
  }
}
