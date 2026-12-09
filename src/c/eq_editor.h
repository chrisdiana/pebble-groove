#pragma once
#include "groove.h"
/* Log-frequency display, 32 Hz to 8 kHz. Integer interpolation within octaves. */
static inline int eq_frequency_x(unsigned hz,int width){
 int octave=0;unsigned base=32;while(hz>=base*2&&octave<7){base*=2;++octave;}
 int fraction=((int)hz-(int)base)*256/(int)base;
 int position=octave*256+fraction;if(position<0)position=0;if(position>2048)position=2048;
 return 16+position*(width-32)/2048;
}
static inline int eq_split_x(const Equalizer *eq,int split,int width){return eq_frequency_x(equalizer_frequency(eq,split),width);}
static inline int eq_band_x(const Equalizer *eq,int band,int width){
 int left=band?eq_split_x(eq,band-1,width):16;
 int right=band<4?eq_split_x(eq,band,width):width-16;
 return (left+right)/2;
}
static inline int eq_touch_target(const Equalizer *eq,int x,int y,int width){
 int split=y>=90,count=split?4:5,best=0,distance=10000;
 for(int i=0;i<count;++i){int dx=(split?eq_split_x(eq,i,width):eq_band_x(eq,i,width))-x;if(dx<0)dx=-dx;if(dx<distance){distance=dx;best=i;}}
 return split?best+8:best+1;
}
static inline void eq_drag_frequency(Equalizer *eq,int split,int x,int width){
 Equalizer candidate=*eq,best=*eq;
 while(equalizer_frequency_step(&candidate,split,-1)){}
 int distance=10000;
 do{int dx=eq_split_x(&candidate,split,width)-x;if(dx<0)dx=-dx;if(dx<distance){distance=dx;best=candidate;}}while(equalizer_frequency_step(&candidate,split,1));
 *eq=best;
}

/* Move a band's range by choosing the nearest valid pair of split frequencies.
   Prefer its original width when several choices have the same center. */
static inline void eq_drag_band(Equalizer *eq,const Equalizer *origin,int band,int x,int width){
 int first=band?band-1:0,last=band<4?band:3;
 int original_width=(band<4?eq_split_x(origin,band,width):width-16)-(band?eq_split_x(origin,band-1,width):16);
 Equalizer best=*origin;int best_score=1000000;
 unsigned original=origin->frequencies[0]|(unsigned)origin->frequencies[1]<<8;
 for(int a=0;a<8;++a)for(int b=0;b<(first==last?1:8);++b){
  Equalizer candidate=*origin;unsigned bits=(original&~(7u<<(first*3)))|((unsigned)a<<(first*3));
  if(first!=last)bits=(bits&~(7u<<(last*3)))|((unsigned)b<<(last*3));
  candidate.frequencies[0]=bits;candidate.frequencies[1]=bits>>8;
  if(!equalizer_frequency_valid(&candidate))continue;
  int dx=eq_band_x(&candidate,band,width)-x;if(dx<0)dx=-dx;
  int span=(band<4?eq_split_x(&candidate,band,width):width-16)-(band?eq_split_x(&candidate,band-1,width):16);
  int dw=span-original_width;if(dw<0)dw=-dw;
  int score=dx*512+dw;
  if(score<best_score){best=candidate;best_score=score;}
 }
 eq->frequencies[0]=best.frequencies[0];eq->frequencies[1]=best.frequencies[1];
}
