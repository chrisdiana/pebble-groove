#include "groove.h"
void configure(Song *s,int mode){for(int p=0;p<PATTERNS;++p)for(int t=0;t<TRACKS;++t)for(int l=0;l<2;++l)s->patterns[p].tracks[t].synth.lfos[l]=(Lfo){(t+l)%LFO_SHAPE_COUNT,1+t*11,(mode==1?0:35+t*7),(mode==2?LFO_OFF:1+(t+l)%LFO_ROUTES),(t+l)%8,0};}
