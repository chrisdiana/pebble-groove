#include "eq_editor.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 Equalizer eq={0};int x=eq_band_x(&eq,0,200),split=eq_split_x(&eq,0,200);
 assert(equalizer_frequency_step(&eq,0,1));assert(eq_band_x(&eq,0,200)>x);assert(eq_split_x(&eq,0,200)>split);
 for(int b=0;b<5;++b)assert(eq_touch_target(&eq,eq_band_x(&eq,b,200),64,200)==b+1);
 for(int b=0;b<4;++b)assert(eq_touch_target(&eq,eq_split_x(&eq,b,200),98,200)==b+8);
 for(int b=0;b<4;++b)for(int px=-50;px<250;++px){eq_drag_frequency(&eq,b,px,200);assert(equalizer_frequency_valid(&eq));assert(eq_split_x(&eq,b,200)>=16&&eq_split_x(&eq,b,200)<=184);}
 puts("PASS: frequency-aware gain dots, separate split hit targets, bounded ordered touch drags");
}
