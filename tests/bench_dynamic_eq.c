#include "groove.h"
static Equalizer settings(int seed){
 Equalizer eq={0};int8_t *p=(int8_t *)&eq;
 for(int i=0;i<6;++i)p[i]=(seed+i*7)%25-12;
 eq.bypass=seed%7==0;if(seed%2){eq.frequencies[0]=0xd1;eq.frequencies[1]=8;}
 return eq;
}
void configure_eq(Song *song,int mode){
 for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t)song->patterns[p].tracks[t].eq=settings(mode+p*3+t);
 song->master.eq=settings(13+mode);
}
