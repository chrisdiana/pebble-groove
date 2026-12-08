#include "editor.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
int main(void){for(int n=0;n<16;++n){int x=8+n%4*47,y=58+n/4*30;assert(grid_cell(x,y)==n);assert(grid_cell(x+42,y+25)==n);assert(grid_cell(x+43,y)==-1);assert(grid_cell(x,y+26)==-1);}assert(grid_cell(0,0)==-1);assert(grid_cell(200,228)==-1);
for(int field=1;field<=4;++field)for(int v=0;v<=100;++v){int x,y;envelope_point(field,v,v,v,v,&x,&y);assert(x>=10&&x<=190&&y>=60&&y<=110);assert(abs(envelope_value(field,x,y,v)-v)<=3);}assert(envelope_value(1,-100,0,0)==0);assert(envelope_value(4,300,0,0)==100);puts("PASS: touch grid hit boundaries and reversible bounded ADSR geometry");}
