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
