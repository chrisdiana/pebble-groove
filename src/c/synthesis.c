#include "groove.h"
#include <string.h>
#include "tables.h"
#define MAX_INCREMENT 1932735283u /* 0.45 cycles/sample, including pitch modulation. */
static int clamp(int v,int lo,int hi){return v<lo?lo:v>hi?hi:v;}
static const uint32_t CENTS[801]={
832255u,832736u,833217u,833699u,834180u,834662u,835145u,835627u,836110u,836593u,837077u,837560u,838044u,838528u,839013u,839498u,839983u,840468u,840954u,841439u,841926u,842412u,842899u,843386u,843873u,844361u,844849u,845337u,845825u,846314u,846803u,847292u,847782u,848272u,848762u,849252u,849743u,850234u,850725u,851217u,851708u,852200u,852693u,853186u,853679u,854172u,854665u,855159u,855653u,856148u,856642u,857137u,857632u,858128u,858624u,859120u,859616u,860113u,860610u,861107u,861605u,862103u,862601u,863099u,863598u,864097u,864596u,865096u,865595u,866096u,866596u,867097u,867598u,868099u,868601u,869102u,869605u,870107u,870610u,871113u,871616u,872120u,872624u,873128u,873632u,874137u,874642u,875147u,875653u,876159u,876665u,877172u,877679u,878186u,878693u,879201u,879709u,880217u,880726u,881235u,881744u,882253u,882763u,883273u,883783u,884294u,884805u,885316u,885828u,886340u,886852u,887364u,887877u,888390u,888903u,889417u,889931u,890445u,890959u,891474u,891989u,892505u,893020u,893536u,894052u,894569u,895086u,895603u,896121u,896638u,897156u,897675u,898193u,898712u,899232u,899751u,900271u,900791u,901312u,901833u,902354u,902875u,903397u,903919u,904441u,904963u,905486u,906010u,906533u,907057u,907581u,908105u,908630u,909155u,909680u,910206u,910732u,911258u,911784u,912311u,912838u,913366u,913894u,914422u,914950u,915479u,916008u,916537u,917066u,917596u,918126u,918657u,919188u,919719u,920250u,920782u,921314u,921846u,922379u,922912u,923445u,923979u,924513u,925047u,925581u,926116u,926651u,927186u,927722u,928258u,928795u,929331u,929868u,930405u,930943u,931481u,932019u,932558u,933096u,933636u,934175u,934715u,935255u,935795u,936336u,936877u,937418u,937960u,938502u,939044u,939587u,940130u,940673u,941216u,941760u,942304u,942849u,943393u,943938u,944484u,945030u,945576u,946122u,946669u,947216u,947763u,948311u,948858u,949407u,949955u,950504u,951053u,951603u,952153u,952703u,953253u,953804u,954355u,954907u,955458u,956010u,956563u,957115u,957668u,958222u,958775u,959329u,959884u,960438u,960993u,961548u,962104u,962660u,963216u,963773u,964330u,964887u,965444u,966002u,966560u,967119u,967677u,968237u,968796u,969356u,969916u,970476u,971037u,971598u,972159u,972721u,973283u,973845u,974408u,974971u,975534u,976098u,976662u,977226u,977791u,978356u,978921u,979487u,980053u,980619u,981186u,981753u,982320u,982887u,983455u,984024u,984592u,985161u,985730u,986300u,986870u,987440u,988010u,988581u,989152u,989724u,990296u,990868u,991440u,992013u,992587u,993160u,993734u,994308u,994883u,995457u,996033u,996608u,997184u,997760u,998337u,998913u,999491u,1000068u,1000646u,1001224u,1001802u,1002381u,1002960u,1003540u,1004120u,1004700u,1005280u,1005861u,1006443u,1007024u,1007606u,1008188u,1008771u,1009353u,1009937u,1010520u,1011104u,1011688u,1012273u,1012858u,1013443u,1014028u,1014614u,1015201u,1015787u,1016374u,1016961u,1017549u,1018137u,1018725u,1019314u,1019903u,1020492u,1021082u,1021672u,1022262u,1022852u,1023443u,1024035u,1024626u,1025219u,1025811u,1026404u,1026997u,1027590u,1028184u,1028778u,1029372u,1029967u,1030562u,1031158u,1031753u,1032349u,1032946u,1033543u,1034140u,1034737u,1035335u,1035934u,1036532u,1037131u,1037730u,1038330u,1038930u,1039530u,1040131u,1040732u,1041333u,1041935u,1042537u,1043139u,1043742u,1044345u,1044948u,1045552u,1046156u,1046761u,1047365u,1047970u,1048576u,1049182u,1049788u,1050395u,1051002u,1051609u,1052216u,1052824u,1053433u,1054041u,1054650u,1055260u,1055869u,1056479u,1057090u,1057701u,1058312u,1058923u,1059535u,1060147u,1060760u,1061373u,1061986u,1062600u,1063214u,1063828u,1064443u,1065058u,1065673u,1066289u,1066905u,1067521u,1068138u,1068755u,1069373u,1069991u,1070609u,1071227u,1071846u,1072466u,1073085u,1073705u,1074326u,1074946u,1075568u,1076189u,1076811u,1077433u,1078055u,1078678u,1079302u,1079925u,1080549u,1081174u,1081798u,1082423u,1083049u,1083674u,1084301u,1084927u,1085554u,1086181u,1086809u,1087437u,1088065u,1088694u,1089323u,1089952u,1090582u,1091212u,1091843u,1092473u,1093105u,1093736u,1094368u,1095000u,1095633u,1096266u,1096900u,1097533u,1098167u,1098802u,1099437u,1100072u,1100708u,1101344u,1101980u,1102617u,1103254u,1103891u,1104529u,1105167u,1105806u,1106445u,1107084u,1107724u,1108364u,1109004u,1109645u,1110286u,1110928u,1111569u,1112212u,1112854u,1113497u,1114141u,1114784u,1115429u,1116073u,1116718u,1117363u,1118009u,1118655u,1119301u,1119948u,1120595u,1121242u,1121890u,1122538u,1123187u,1123836u,1124485u,1125135u,1125785u,1126436u,1127086u,1127738u,1128389u,1129041u,1129694u,1130346u,1130999u,1131653u,1132307u,1132961u,1133616u,1134271u,1134926u,1135582u,1136238u,1136894u,1137551u,1138208u,1138866u,1139524u,1140183u,1140841u,1141500u,1142160u,1142820u,1143480u,1144141u,1144802u,1145463u,1146125u,1146788u,1147450u,1148113u,1148776u,1149440u,1150104u,1150769u,1151434u,1152099u,1152765u,1153431u,1154097u,1154764u,1155431u,1156099u,1156767u,1157435u,1158104u,1158773u,1159443u,1160113u,1160783u,1161454u,1162125u,1162796u,1163468u,1164140u,1164813u,1165486u,1166159u,1166833u,1167507u,1168182u,1168857u,1169532u,1170208u,1170884u,1171560u,1172237u,1172915u,1173592u,1174270u,1174949u,1175628u,1176307u,1176987u,1177667u,1178347u,1179028u,1179709u,1180391u,1181073u,1181755u,1182438u,1183121u,1183805u,1184489u,1185173u,1185858u,1186543u,1187229u,1187915u,1188601u,1189288u,1189975u,1190663u,1191351u,1192039u,1192728u,1193417u,1194106u,1194796u,1195487u,1196177u,1196869u,1197560u,1198252u,1198944u,1199637u,1200330u,1201024u,1201718u,1202412u,1203107u,1203802u,1204498u,1205193u,1205890u,1206587u,1207284u,1207981u,1208679u,1209378u,1210076u,1210776u,1211475u,1212175u,1212875u,1213576u,1214277u,1214979u,1215681u,1216383u,1217086u,1217789u,1218493u,1219197u,1219902u,1220606u,1221312u,1222017u,1222723u,1223430u,1224137u,1224844u,1225552u,1226260u,1226968u,1227677u,1228387u,1229096u,1229807u,1230517u,1231228u,1231940u,1232651u,1233364u,1234076u,1234789u,1235503u,1236217u,1236931u,1237645u,1238361u,1239076u,1239792u,1240508u,1241225u,1241942u,1242660u,1243378u,1244096u,1244815u,1245534u,1246254u,1246974u,1247695u,1248415u,1249137u,1249858u,1250581u,1251303u,1252026u,1252750u,1253473u,1254198u,1254922u,1255647u,1256373u,1257099u,1257825u,1258552u,1259279u,1260007u,1260735u,1261463u,1262192u,1262921u,1263651u,1264381u,1265112u,1265843u,1266574u,1267306u,1268038u,1268771u,1269504u,1270237u,1270971u,1271706u,1272440u,1273176u,1273911u,1274647u,1275384u,1276121u,1276858u,1277596u,1278334u,1279073u,1279812u,1280551u,1281291u,1282031u,1282772u,1283513u,1284255u,1284997u,1285739u,1286482u,1287225u,1287969u,1288713u,1289458u,1290203u,1290948u,1291694u,1292441u,1293187u,1293935u,1294682u,1295430u,1296179u,1296928u,1297677u,1298427u,1299177u,1299928u,1300679u,1301430u,1302182u,1302935u,1303688u,1304441u,1305194u,1305949u,1306703u,1307458u,1308214u,1308969u,1309726u,1310483u,1311240u,1311997u,1312755u,1313514u,1314273u,1315032u,1315792u,1316552u,1317313u,1318074u,1318836u,1319598u,1320360u,1321123u
};
const char *fm_algorithm_name(uint8_t i){static const char *n[]={"Stack","Pairs","Branch","Mixed","Additive"};return n[i<FM_ALGORITHM_COUNT?i:0];}
const char *lfo_shape_name(uint8_t i){static const char *n[]={"Sine","Triangle","Ramp","Square","S&H"};return n[i<LFO_SHAPE_COUNT?i:0];}
const char *lfo_target_name(uint8_t i){static const char *n[]={"Off","Pitch","Cutoff","Level","Pulse","FM amt","Reson."};return n[i<LFO_TARGET_COUNT?i:0];}
const char *lfo_sync_name(uint8_t i){static const char *n[]={"Free","1/16","1/8","1/4","1/2","1 bar","2 bars","4 bars"};return n[i<8?i:0];}
void track_synthesis_default(Track *t){
  t->synth=(Synthesis){.oscillators={{WAVE_SAW,0,0,100,50},{WAVE_SAW,0,-7,70,50},{WAVE_SQUARE,0,7,50,50}},
    .operators={{1,100,100},{2,50,55},{1,75,100},{3,35,25}},.algorithm=FM_PAIRS,
    .lfos={{LFO_SINE,10,0,LFO_OFF,0,0},{LFO_TRIANGLE,5,0,LFO_OFF,0,0}}};
}
bool synthesis_valid(const Synthesis *s){
  if(s->algorithm>=FM_ALGORITHM_COUNT || s->feedback>100)return false;
  for(int o=0;o<3;++o){const AnalogOsc *v=&s->oscillators[o];if(v->wave>=WAVE_COUNT || v->octave<-2 || v->octave>2 || v->detune<-50 || v->detune>50 || v->level>100 || v->pulse<5 || v->pulse>95)return false;}
  for(int o=0;o<4;++o){const FmOperator *v=&s->operators[o];if(v->ratio>8 || v->level>100 || v->decay>100)return false;}
  for(int l=0;l<2;++l){const Lfo *v=&s->lfos[l];if(v->shape>=LFO_SHAPE_COUNT || v->rate<1 || v->rate>100 || v->depth>100 || v->target>=LFO_TARGET_COUNT || v->sync>7 || v->retrigger>1)return false;}
  return true;
}
static uint32_t random_next(uint32_t *seed){uint32_t x=*seed;x^=x<<13;x^=x>>17;x^=x<<5;*seed=x;return x;}
void synthesis_start(Engine *e){
  for(int t=0;t<TRACKS;++t){e->modulation[t].pitch_scale=1048576;
    for(int l=0;l<2;++l){LfoState *s=&e->lfos[t][l];s->seed=0x1f123bb5u+7919*t+137*l;s->held=(int16_t)(random_next(&s->seed)>>16);}
  }
}
static uint32_t limit_increment(uint64_t increment){return increment>MAX_INCREMENT?MAX_INCREMENT:increment;}
void synthesis_retune_voice(Voice *v,int32_t cents){
  cents=clamp(cents,0,12700);int note=cents/100,rem=cents%100;
  v->increment=limit_increment((uint64_t)INCREMENT[note]*CENTS[rem+400]/1048576);
  if(v->patch.instrument==INST_ANALOG3)for(int o=0;o<3;++o){AnalogOsc *p=&v->synth.oscillators[o];int n=clamp(note+p->octave*12,0,127);v->osc_inc[o]=limit_increment((uint64_t)INCREMENT[n]*CENTS[rem+p->detune+400]/1048576);}
  if(v->patch.instrument==INST_FM4)for(int o=0;o<4;++o){FmOperator *p=&v->synth.operators[o];v->op_inc[o]=limit_increment(p->ratio?(uint64_t)v->increment*p->ratio:v->increment/2);}
  for(int o=0;o<v->chord_count-1;++o)v->chord_inc[o]=INCREMENT[clamp(note+v->workflow.intervals[o+1]-v->workflow.intervals[0],0,127)];
}
void synthesis_prepare_voice(Voice *v,const Track *tr,int32_t cents){v->synth=tr->synth;
  if(v->patch.instrument==INST_FM4)for(int o=0;o<4;++o){FmOperator *p=&v->synth.operators[o];v->op_decay[o]=p->decay==100?0:160+p->decay*160;}
  synthesis_retune_voice(v,cents);
}
void synthesis_retrigger(Engine *e,int t){Track *tr=&e->song->patterns[e->pattern].tracks[t];
  for(int l=0;l<2;++l)if(tr->synth.lfos[l].retrigger){LfoState *s=&e->lfos[t][l];s->phase=0;s->held=(int16_t)(random_next(&s->seed)>>16);}
}
void synthesis_trigger(Engine *e,int t,int note){synthesis_prepare_voice(&e->voices[t],&e->song->patterns[e->pattern].tracks[t],note*100);synthesis_retrigger(e,t);}
static int32_t lfo_value(const LfoState *s,uint8_t shape){
  int32_t ramp=(int32_t)(s->phase>>16)-32768;
  switch(shape){case LFO_TRIANGLE:return (ramp<0?-ramp:ramp)*2-32768;case LFO_SAW:return ramp;case LFO_SQUARE:return s->phase&0x80000000u?-32767:32767;case LFO_HOLD:return s->held;default:return SINE[s->phase>>24];}
}
void synthesis_tick(Engine *e){
  if((e->samples&15)==0){
    for(int t=0;t<TRACKS;++t){Modulation *m=&e->modulation[t];memset(m->target,0,sizeof(m->target));
      for(int l=0;l<2;++l){const Lfo *p=&e->song->patterns[e->pattern].tracks[t].synth.lfos[l];LfoState *s=&e->lfos[t][l];int32_t wave=lfo_value(s,p->shape);
        if(p->depth && p->target!=LFO_OFF){int32_t value=p->target==LFO_LEVEL?(wave-32767)*p->depth/200:wave*p->depth/100;m->target[p->target-1]+=value;}
        uint32_t increment;
        if(p->sync){uint32_t steps=1u<<(p->sync-1);increment=(uint64_t)4294967296ull*e->song->bpm*16/(SAMPLE_RATE*15ull*steps);}
        else increment=(uint64_t)4294967296ull*p->rate/(10000); /* rate / 10 Hz, 1 kHz control tick. */
        uint32_t old=s->phase;s->phase+=increment;if(s->phase<old)s->held=(int16_t)(random_next(&s->seed)>>16);
      }
      m->moving=0;
      for(int d=0;d<LFO_ROUTES;++d)if(m->value[d]!=m->target[d])m->moving|=1u<<d;
    }
  }
  int remaining=16-(e->samples&15);
  for(int t=0;t<TRACKS;++t){
    Modulation *m=&e->modulation[t];uint32_t moving=m->moving;
    if(!moving)continue;
    for(uint32_t mask=moving;mask;mask&=mask-1){
      int d=__builtin_ctz(mask);m->value[d]+=(m->target[d]-m->value[d])/remaining;
      if(m->value[d]==m->target[d])m->moving&=~(1u<<d);
    }
    if(moving&(1u<<(LFO_PITCH-1))){
      int cents=clamp(m->value[LFO_PITCH-1]*200/32767,-400,400);
      m->pitch_scale=cents?CENTS[cents+400]:1048576;
    }
  }
}
uint32_t synthesis_pitch(const Engine *e,int t,uint32_t increment){
  if(e->modulation[t].pitch_scale==1048576)return increment;
  return (uint64_t)increment*e->modulation[t].pitch_scale/1048576;
}
/* PolyBLEP corrects saw and pulse discontinuities. Triangle remains a simple
   continuous waveform; strong FM can still alias at this 16 kHz sample rate. */
static int32_t blep(uint32_t phase,uint32_t increment){
  if(!increment)return 0;
  if(phase<increment){int64_t x=(uint64_t)phase*32768/increment;return 2*x-x*x/32768-32768;}
  if(phase>UINT32_MAX-increment){int64_t x=-(int64_t)(((uint64_t)UINT32_MAX-phase+1)*32768/increment);return x*x/32768+2*x+32768;}
  return 0;
}
int32_t analog_wave(uint32_t phase,uint32_t increment,uint8_t wave,uint32_t pulse){
  int32_t value;
  if(wave==WAVE_SAW)value=(int32_t)(phase>>16)-32768-blep(phase,increment);
  else if(wave==WAVE_SQUARE){if(pulse<increment)pulse=increment;if(pulse>UINT32_MAX-increment)pulse=UINT32_MAX-increment;value=(phase<pulse?32767:-32767)+blep(phase,increment)-blep(phase-pulse,increment);}
  else if(wave==WAVE_TRIANGLE){int32_t ramp=(int32_t)(phase>>16)-32768;value=(ramp<0?-ramp:ramp)*2-32768;}
  else {uint32_t i=phase>>24,frac=(phase>>16)&255;value=(SINE[i]*(int32_t)(256-frac)+SINE[(i+1)&255]*(int32_t)frac)/256;}
  return clamp(value,-32767,32767);
}
int32_t analog_sample(Engine *e,Voice *v,int t){
  int32_t sum=0;int32_t width_offset=e->modulation[t].value[LFO_PULSE-1];
  for(int o=0;o<3;++o){const AnalogOsc *p=&v->synth.oscillators[o];uint32_t inc=limit_increment(synthesis_pitch(e,t,v->osc_inc[o]));
    if(p->level){
      uint32_t pulse=0;
      if(p->wave==WAVE_SQUARE){
        /* Exact floor(pulse * 2^32 / 100), without 64-bit division.
           Only pulse waves need width, and only nonzero modulation needs
           the wide signed multiply/divide. Saw/triangle/sine skip both. */
        int64_t width=(uint32_t)p->pulse*42949672u+((uint32_t)p->pulse*96u)/100;
        if(width_offset)width+=(int64_t)width_offset*1717986918/32767;
        if(width<214748364)width=214748364;
        if(width>4080218931ll)width=4080218931ll;
        pulse=width;
      }
      sum+=analog_wave(v->osc_phase[o],inc,p->wave,pulse)*p->level/100;
    }
    v->osc_phase[o]+=inc;
  }
  return sum/3;
}
static int32_t op_sample(Voice *v,int o,int32_t modulation,int32_t index,int32_t envelope){
  const FmOperator *p=&v->synth.operators[o];int32_t own=32767;
  if(v->op_decay[o]){uint32_t age=v->age-1;if(age>=v->op_decay[o])own=0;else{own=(v->op_decay[o]-age)*32767/v->op_decay[o];own=own*own/32767;}}
  uint32_t offset=(uint32_t)((int64_t)modulation*index*envelope/100);
  return (SINE[(v->op_phase[o]+offset)>>24]*p->level/100)*own/32767;
}
int32_t fm4_sample(Engine *e,Voice *v,int t,int32_t envelope){
  int32_t index=clamp(v->patch.fm+e->modulation[t].value[LFO_FM-1]*100/32767,0,100);
  uint32_t feedback=(uint32_t)((int64_t)v->feedback_sample*v->synth.feedback*32768/100);
  uint32_t phase=v->op_phase[3];v->op_phase[3]+=feedback;
  int32_t d=op_sample(v,3,0,index,envelope);v->op_phase[3]=phase;v->feedback_sample=d;
  int32_t a,b,c;
  switch(v->synth.algorithm){
    case FM_STACK:c=op_sample(v,2,d,index,envelope);b=op_sample(v,1,c,index,envelope);a=op_sample(v,0,b,index,envelope);break;
    case FM_PAIRS:c=op_sample(v,2,d,index,envelope);b=op_sample(v,1,0,index,envelope);a=(op_sample(v,0,b,index,envelope)+c)/2;break;
    case FM_BRANCH:c=op_sample(v,2,0,index,envelope);b=op_sample(v,1,0,index,envelope);a=op_sample(v,0,(b+c+d)/3,index,envelope);break;
    case FM_MIXED:c=op_sample(v,2,d,index,envelope);b=op_sample(v,1,0,index,envelope);a=(op_sample(v,0,c,index,envelope)+b)/2;break;
    default:c=op_sample(v,2,0,index,envelope);b=op_sample(v,1,0,index,envelope);a=(op_sample(v,0,0,index,envelope)+b+c+d)/4;break;
  }
  for(int o=0;o<4;++o)v->op_phase[o]+=limit_increment(synthesis_pitch(e,t,v->op_inc[o]));
  return a;
}
