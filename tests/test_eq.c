#include "storage.h"
#include "pitch_residuals.h"
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static Song song,restored;
static int32_t old_eq(EqualizerState *s,const Equalizer *e,int32_t input){static const int32_t g[]={8231,9235,10362,11627,13045,14637,16423,18427,20675,23198,26029,29205,32768,36766,41252,46286,51934,58271,65381,73358,82309,92353,103622,116265,130452};int64_t x=(int64_t)input*256;s->low=((x+s->previous)*1534+s->low*29700)/32768;s->upper=((x+s->previous)*11414+s->upper*9940)/32768;s->previous=x;return (s->low*g[e->low+12]+(s->upper-s->low)*g[e->mid+12]+(x-s->upper)*g[e->high+12])/8388608;}
static double response(Equalizer eq,int hz){EqualizerState state={0};double power=0,reference=0;for(int n=0;n<16000;++n){int x=5000*sin(6.283185307179586*hz*n/SAMPLE_RATE);int y=equalizer_process(&state,&eq,x);if(n>8000){power+=(double)y*y;reference+=(double)x*x;}}return sqrt(power/reference);}
static void setbits(uint8_t *p,int bit,int n,unsigned v){for(int i=0;i<n;++i){p[(bit+i)/8]&=~(1<<((bit+i)%8));p[(bit+i)/8]|=((v>>i)&1)<<((bit+i)%8);}}
static void frequencies(void){
 uint8_t old[SONG_V10_SIZE];FILE *f=fopen("tests/fixtures/song-v10.bin","rb");assert(f&&fread(old,1,sizeof(old),f)==sizeof(old));fclose(f);assert(song_unpack(&song,old,sizeof(old)));assert(!song.master.eq.frequencies[0]&&!song.master.eq.frequencies[1]);
 for(int b=0;b<4;++b){Equalizer eq={0};static const int field[]={0,3,1,4};((int8_t *)&eq)[field[b]]=12;unsigned before=equalizer_frequency(&eq,b);double a=response(eq,before);assert(equalizer_frequency_step(&eq,b,1));assert(equalizer_frequency(&eq,b)>before);assert(fabs(a-response(eq,before))>.01);assert(equalizer_frequency_step(&eq,b,-1));assert(equalizer_frequency(&eq,b)==before);}
 int valid=0;for(unsigned bits=0;bits<4096;++bits){Equalizer eq={.frequencies={bits,bits>>8}};if(!equalizer_frequency_valid(&eq))continue;++valid;EqualizerState state={0};for(int i=0;i<20;++i){int x=i%2?100000:-100000;assert(equalizer_process(&state,&eq,x)==x);}}assert(valid>100);
 Equalizer eq={.frequencies={0,128}};assert(!equalizer_frequency_valid(&eq));eq=(Equalizer){0};while(equalizer_frequency_step(&eq,0,1)){}assert(equalizer_frequency(&eq,0)<equalizer_frequency(&eq,1));
 assert(equalizer_frequency_step(&song.master.eq,2,1));assert(equalizer_frequency_step(&song.patterns[0].tracks[0].eq,0,-1));patch_get(&song.presets[0],&song.patterns[0].tracks[0]);song.preset_mask=1;uint8_t packed[SONG_PACKED_SIZE];assert(song_pack(&song,packed)&&song_unpack(&restored,packed,sizeof(packed)));assert(!memcmp(&song,&restored,sizeof(song)));
 f=fopen("tests/fixtures/cents-scales.bin","rb");assert(f);for(int i=0;i<801;++i){uint8_t b[4];assert(fread(b,1,4,f)==4);uint32_t expected=b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;assert(cents_scale(i)==expected);}fclose(f);
 puts("PASS: all ordered frequency combinations flat-exact, audible crossover shifts, boundaries, v10 migration/v11 preset round trips, all 801 pitch scales unchanged");
}
static void live_enable(void){
 for(int bypass=0;bypass<2;++bypass){Equalizer flat={.bypass=bypass},active={.low=8,.mid=-5,.high_mid=3};EqualizerState a={0},b={0};
  for(int n=0;n<2048;++n){int x=(n*7919)%40001-20000;assert(equalizer_process(&a,&flat,x)==x);(void)equalizer_process(&b,&active,x);}
  for(int n=0;n<1024;++n){int x=(n*6271)%40001-20000;assert(equalizer_process(&a,&active,x)==equalizer_process(&b,&active,x));}
 }
 puts("PASS: enabling flat/bypassed EQ retains exact warmed crossover history");
}
int main(void){live_enable();frequencies();
 Equalizer eq={.low=7,.mid=-4,.high=9,.low_mid=-4,.high_mid=9};EqualizerState old={0},now={0};
 for(int n=0;n<50000;++n){int x=(n*1723)%200001-100000;assert(equalizer_process(&now,&eq,x)==old_eq(&old,&eq,x));}
 static const int hz[]={100,450,1500,3500,6500},index[]={0,3,1,4,2};double values[5];
 for(int b=0;b<5;++b){eq=(Equalizer){0};((int8_t *)&eq)[index[b]]=12;values[b]=response(eq,hz[b]);assert(values[b]>1.3);printf("Band %dHz +12dB response %.3f\n",hz[b],values[b]);eq.bypass=1;assert(fabs(response(eq,hz[b])-1)<.00001);}
 eq=(Equalizer){.preamp=-6};assert(fabs(response(eq,450)-pow(10,-6.0/20))<.001);eq.preamp=6;assert(fabs(response(eq,450)-pow(10,6.0/20))<.001);
 eq=(Equalizer){.low=12,.mid=-12,.high=12,.low_mid=-12,.high_mid=12,.preamp=12};now=(EqualizerState){0};for(int n=0;n<5000;++n)(void)equalizer_process(&now,&eq,n&1?INT32_MAX:INT32_MIN);eq.bypass=1;assert(equalizer_process(&now,&eq,INT32_MIN)==INT32_MIN);
 uint8_t legacy[SONG_V9_SIZE];FILE *f=fopen("tests/fixtures/song-v9.bin","rb");assert(f&&fread(legacy,1,sizeof(legacy),f)==sizeof(legacy));fclose(f);setbits(legacy,43,5,8);setbits(legacy,48,5,19);setbits(legacy,1724+5,5,9);setbits(legacy,1724+10,5,17);assert(song_unpack(&song,legacy,sizeof(legacy)));assert(song.master.eq.low_mid==-4&&song.master.eq.high_mid==7);assert(song.patterns[0].tracks[0].eq.low_mid==-3&&song.patterns[0].tracks[0].eq.high_mid==5);
 song.master.eq=(Equalizer){.low=-7,.mid=2,.high=-5,.low_mid=9,.high_mid=4,.preamp=-3,.bypass=1};song.patterns[0].tracks[0].eq=song.master.eq;patch_get(&song.presets[0],&song.patterns[0].tracks[0]);song.preset_mask=1;uint8_t packed[SONG_PACKED_SIZE];assert(song_pack(&song,packed)&&song_unpack(&restored,packed,sizeof(packed)));assert(!memcmp(&song,&restored,sizeof(song)));song.master.eq.preamp=13;assert(!song_valid(&song));
 puts("PASS: five bands, bypass/preamp, integer extremes, exact legacy EQ audio, v9 migration and v11 song/user-preset round trips");
}
