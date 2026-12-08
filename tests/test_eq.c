#include "storage.h"
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static Song song,restored;
static int32_t old_eq(EqualizerState *s,const Equalizer *e,int32_t input){static const int32_t g[]={8231,9235,10362,11627,13045,14637,16423,18427,20675,23198,26029,29205,32768,36766,41252,46286,51934,58271,65381,73358,82309,92353,103622,116265,130452};int64_t x=(int64_t)input*256;s->low=((x+s->previous)*1534+s->low*29700)/32768;s->upper=((x+s->previous)*11414+s->upper*9940)/32768;s->previous=x;return (s->low*g[e->low+12]+(s->upper-s->low)*g[e->mid+12]+(x-s->upper)*g[e->high+12])/8388608;}
static double response(Equalizer eq,int hz){EqualizerState state={0};double power=0,reference=0;for(int n=0;n<16000;++n){int x=5000*sin(6.283185307179586*hz*n/SAMPLE_RATE);int y=equalizer_process(&state,&eq,x);if(n>8000){power+=(double)y*y;reference+=(double)x*x;}}return sqrt(power/reference);}
static void setbits(uint8_t *p,int bit,int n,unsigned v){for(int i=0;i<n;++i){p[(bit+i)/8]&=~(1<<((bit+i)%8));p[(bit+i)/8]|=((v>>i)&1)<<((bit+i)%8);}}
int main(void){
 Equalizer eq={.low=7,.mid=-4,.high=9,.low_mid=-4,.high_mid=9};EqualizerState old={0},now={0};
 for(int n=0;n<50000;++n){int x=(n*1723)%200001-100000;assert(equalizer_process(&now,&eq,x)==old_eq(&old,&eq,x));}
 static const int hz[]={100,450,1500,3500,6500},index[]={0,3,1,4,2};double values[5];
 for(int b=0;b<5;++b){eq=(Equalizer){0};((int8_t *)&eq)[index[b]]=12;values[b]=response(eq,hz[b]);assert(values[b]>1.3);printf("Band %dHz +12dB response %.3f\n",hz[b],values[b]);eq.bypass=1;assert(fabs(response(eq,hz[b])-1)<.00001);}
 eq=(Equalizer){.preamp=-6};assert(fabs(response(eq,450)-pow(10,-6.0/20))<.001);eq.preamp=6;assert(fabs(response(eq,450)-pow(10,6.0/20))<.001);
 eq=(Equalizer){.low=12,.mid=-12,.high=12,.low_mid=-12,.high_mid=12,.preamp=12};now=(EqualizerState){0};for(int n=0;n<5000;++n)(void)equalizer_process(&now,&eq,n&1?INT32_MAX:INT32_MIN);eq.bypass=1;assert(equalizer_process(&now,&eq,INT32_MIN)==INT32_MIN);
 uint8_t legacy[SONG_V9_SIZE];FILE *f=fopen("tests/fixtures/song-v9.bin","rb");assert(f&&fread(legacy,1,sizeof(legacy),f)==sizeof(legacy));fclose(f);setbits(legacy,43,5,8);setbits(legacy,48,5,19);setbits(legacy,1724+5,5,9);setbits(legacy,1724+10,5,17);assert(song_unpack(&song,legacy,sizeof(legacy)));assert(song.master.eq.low_mid==-4&&song.master.eq.high_mid==7);assert(song.patterns[0].tracks[0].eq.low_mid==-3&&song.patterns[0].tracks[0].eq.high_mid==5);
 song.master.eq=(Equalizer){.low=-7,.mid=2,.high=-5,.low_mid=9,.high_mid=4,.preamp=-3,.bypass=1};song.patterns[0].tracks[0].eq=song.master.eq;patch_get(&song.presets[0],&song.patterns[0].tracks[0]);song.preset_mask=1;uint8_t packed[SONG_PACKED_SIZE];assert(song_pack(&song,packed)&&song_unpack(&restored,packed,sizeof(packed)));assert(!memcmp(&song,&restored,sizeof(song)));song.master.eq.preamp=13;assert(!song_valid(&song));
 puts("PASS: five bands, bypass/preamp, integer extremes, exact legacy EQ audio, v9 migration and v10 song/user-preset round trips");
}
