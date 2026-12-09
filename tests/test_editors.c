#include "editor.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
int main(void){for(int n=0;n<16;++n){int x=8+n%4*47,y=34+n/4*43;assert(grid_cell(x,y)==n);assert(grid_cell(x+42,y+38)==n);assert(grid_cell(x+43,y)==-1);assert(grid_cell(x,y+39)==-1);}assert(grid_cell(0,0)==-1);assert(grid_cell(200,228)==-1);
for(int field=1;field<=4;++field)for(int v=0;v<=100;++v){int x,y;envelope_point(field,v,v,v,v,&x,&y);assert(x>=10&&x<=190&&y>=38&&y<=122);assert(abs(envelope_value(field,x,y,v)-v)<=3);}assert(envelope_value(1,-100,0,0)==0);assert(envelope_value(4,300,0,0)==100);for(int expanded=0;expanded<2;++expanded)for(int selected=0;selected<19;++selected){EditorList list=editor_list(selected,32,expanded?36:22,212);assert(selected>=list.first&&selected<list.first+list.visible);for(int i=0;i<list.visible;++i){int row=list.first+i;assert(editor_list_hit(list,32+i*list.height,19)==(row<19?row:-1));assert(editor_list_hit(list,32+(i+1)*list.height-1,19)==(row<19?row:-1));}assert(editor_list_hit(list,31,19)==-1);assert(editor_list_hit(list,212,19)==-1);assert(editor_list_swipe(list,selected,19,-72)>=selected||selected==18);}
puts("PASS: touch grid hit boundaries and reversible bounded ADSR geometry");}
