#define _POSIX_C_SOURCE 200809L
#include "groove.h"
#include <stdio.h>
#include <time.h>
static Song s;static Engine e;static int16_t pcm[256];
int main(void){song_demo(&s);struct timespec a,b;clock_gettime(CLOCK_MONOTONIC,&a);uint32_t hash=2166136261u;for(int r=0;r<12;++r){engine_start(&e,&s);for(int n=0;n<1250;++n){engine_render(&e,pcm,256);for(int k=0;k<256;++k)hash=(hash^(uint16_t)pcm[k])*16777619u;}}clock_gettime(CLOCK_MONOTONIC,&b);printf("240 seconds full demo: %.3f s CPU wall, PCM hash %08x\n",b.tv_sec-a.tv_sec+(b.tv_nsec-a.tv_nsec)/1e9,hash);}
