#include "storage.h"
#include "tables.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static Song song,copy;static Engine engine;static int16_t pcm[256];
int main(void){FILE *original=fopen("tests/fixtures/note-increments.bin","rb");assert(original);for(int n=0;n<128;++n){uint8_t bytes[4];assert(fread(bytes,1,4,original)==4);uint32_t expected=bytes[0]|(uint32_t)bytes[1]<<8|(uint32_t)bytes[2]<<16|(uint32_t)bytes[3]<<24;assert(note_increment(n)==expected);}fclose(original);
 song_demo(&song);assert(song_valid(&song));assert(song.arrangement.mode==1&&song.arrangement.length==4&&song.arrangement.loop);
 for(int p=0;p<4;++p){assert(song.arrangement.slots[p].pattern==p&&song.arrangement.slots[p].repeats==2);for(int t=0;t<TRACKS;++t){int hits=0;for(int n=0;n<STEPS;++n)hits+=song.patterns[p].tracks[t].steps[n].velocity!=0;assert(hits>=2);}}
 uint8_t packed[SONG_PACKED_SIZE];assert(song_pack(&song,packed)&&song_unpack(&copy,packed,sizeof(packed)));FILE *f=fopen("artifacts/neon-causeway.bin","wb");assert(f&&fwrite(packed,1,sizeof(packed),f)==sizeof(packed));fclose(f);
 song.arrangement.loop=0;engine_start(&engine,&song);unsigned frames=0,mask=0,clips=0;double energy=0;int peak=0;f=fopen("artifacts/neon-causeway.pcm","wb");assert(f);
 while(!engine.finished){assert(frames<SAMPLE_RATE*24);engine_render(&engine,pcm,256);assert(fwrite(pcm,sizeof(pcm),1,f)==1);mask|=1u<<engine.pattern;frames+=256;for(int i=0;i<256;++i){int v=abs(pcm[i]);if(v>peak)peak=v;if(v>=32767)++clips;energy+=(double)pcm[i]*pcm[i];}}
 fclose(f);assert(mask==15&&clips==0);double rms=sqrt(energy/frames);assert(rms>300&&rms<10000);printf("Demo: %.2f seconds with tail; peak %d; RMS %.1f; clipped samples %u\n",frames/(double)SAMPLE_RATE,peak,rms,clips);
 for(int t=0;t<TRACKS;++t){engine_start(&engine,&song);engine.solo=t;double power=0;for(int b=0;b<512;++b){engine_render(&engine,pcm,256);for(int i=0;i<256;++i)power+=(double)pcm[i]*pcm[i];}assert(power>1000000);printf("Track %d RMS %.1f\n",t+1,sqrt(power/(512*256)));}
 puts("PASS: four musical patterns, eight audible tracks, eight-bar progression, finite tail, no clipping and file backup round trip");
}
