#pragma once
/* Shared geometry for 200x228 touch and button editors; no SDK dependencies. */
static inline int editor_clamp(int n,int lo,int hi){return n<lo?lo:n>hi?hi:n;}
static inline int grid_cell(int x,int y){
 x-=8;y-=34;if(x<0||y<0||x>=188||y>=172||x%47>=43||y%43>=39)return -1;return (y/43)*4+x/47;
}
static inline void envelope_point(int field,int attack,int decay,int sustain,int release,int *x,int *y){
 int a=12+attack*60/100,d=a+8+decay*45/100,s=122-sustain*84/100;
 *x=field==1?a:field==2?d:field==3?145:147+release*40/100;
 *y=field==1?38:field==4?122:s;
}
static inline int envelope_value(int field,int x,int y,int attack){
 int n=field==1?(x-12)*100/60:field==2?(x-(12+attack*60/100)-8)*100/45:field==3?(122-y)*100/84:(x-147)*100/40;
 return editor_clamp(n,0,100);
}
/* Drawing and touch share exactly the same visible rows and boundaries. */
typedef struct {int start,height,visible,first;} EditorList;
static __attribute__((noinline,unused)) EditorList editor_list(int selected,int start,int height,int bottom){
 int visible=(bottom-start)/height;
 return (EditorList){start,height,visible,selected>=visible?selected-visible+1:0};
}
static __attribute__((noinline,unused)) int editor_list_hit(EditorList list,int y,int total){
 if(y<list.start||y>=list.start+list.visible*list.height)return -1;
 int row=list.first+(y-list.start)/list.height;return row<total?row:-1;
}
static __attribute__((noinline,unused)) int editor_list_swipe(EditorList list,int selected,int total,int dy){
 int steps=(dy<0?-dy:dy)/list.height;if(steps<1)steps=1;
 int row=dy<0?list.first+list.visible-1+steps:list.first+list.visible-1-steps;
 if(total<=list.visible)return selected;
 return editor_clamp(row,0,total-1);
}
