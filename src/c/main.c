#include <pebble.h>
#include "groove.h"
#include "storage.h"
#include "backup.h"

/* All state is owned by the app task. Audio refills never sleep or wait. */
static Window *s_window;
static Layer *s_layer;
static AppTimer *s_audio_timer;
static Song s_song;
/* Import/Undo/load borrow the engine only while transport is stopped. */
static union { Engine engine;Song candidate; } s_audio;
#define s_engine s_audio.engine
static bool s_playing, s_editing, s_dirty,s_audio_ready;
static int s_track, s_step, s_row, s_home, s_pattern, s_copy_to = 1;
static int8_t s_solo = -1;
static SaveState s_store;
static int s_mixer_row;
static int s_osc,s_operator,s_lfo,s_slot;
static bool s_channel_from_track, s_fx_from_track;
enum { PCM_BLOCK_SAMPLES=256 };
static int16_t s_pcm[PCM_BLOCK_SAMPLES*2];
static uint32_t s_pending, s_offset;
static uint64_t s_draw_samples;
static uint32_t s_pump_count, s_zero_writes, s_max_pump_ms;
static uint32_t s_last_pump_end,s_max_gap_ms,s_max_render_ms,s_max_draw_ms;
/* time_ms fraction is reliable across the SDK's separately updated seconds
   field. These per-callback measurements are bounded below one second. */
static uint32_t audio_clock_ms(void){return time_ms(NULL,NULL);}
static uint32_t audio_elapsed(uint32_t started){return (audio_clock_ms()+1000-started)%1000;}
static char s_notice[48];
typedef enum { HOME, TRACK, GRID, DETAIL, SOUND, SESSION, HELP, MIXER, CHANNEL, FX, MASTER, TRACK_EQ, MASTER_EQ, MASTER_COMP, OSC_LIST, OSC_EDIT, FM_MENU, FM_OP, LFO_LIST, LFO_EDIT, AMP_ENV, FILTER_ENV, VOICING, CHORD_EDIT, LOCKS, PRESETS, ARRANGE, CHAIN_EDIT, BACKUP, ENGINE_SETTINGS, DRIVE_SETTINGS } Screen;
static Screen s_screen;
static void clicks(void *ctx);
static GColor s_bg, s_panel, s_accent[TRACKS];
static void redraw(void) { if (s_layer) layer_mark_dirty(s_layer); }
static void notice(const char *text) { snprintf(s_notice, sizeof(s_notice), "%s", text); redraw(); }
static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static Track *track(void) { return &s_song.patterns[s_pattern].tracks[s_track]; }
static Step *step(void) { return &track()->steps[s_step]; }
static void note_name(uint8_t note, char *out, size_t size) {
  static const char *names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  snprintf(out, size, "%s%d", names[note % 12], note / 12 - 1);
}

static int store_read(uint32_t key,void *bytes,size_t size,void *ctx) {return persist_read_data(key,bytes,size);}
static int store_write(uint32_t key,const void *bytes,size_t size,void *ctx) {return persist_write_data(key,bytes,size);}
static void store_remove(uint32_t key,void *ctx) {persist_delete(key);}
static const StorageIO s_io={store_read,store_write,store_remove,NULL};
static void load_song(void) {
  storage_load(&s_store,&s_song,&s_io);
  if(s_store.upgrade_roles)song_upgrade_roles(&s_song);
  s_dirty=s_store.migrated;s_pattern=s_song.current;
  APP_LOG(APP_LOG_LEVEL_INFO,"Loaded bank %d generation %lu, migrated %d, capacity %lu",
    s_store.bank,(unsigned long)s_store.generation,s_store.migrated,(unsigned long)persist_get_max_size());
  if(s_store.migrated)snprintf(s_notice,sizeof(s_notice),"Upgraded saved song");
}
static bool save_song(void) {
  if(!s_dirty && s_store.bank>=0)return true;
  if(!storage_save(&s_store,&s_song,&s_io))return false;
  s_dirty=false;
  APP_LOG(APP_LOG_LEVEL_INFO,"Saved generation %lu (%u packed bytes)",(unsigned long)s_store.generation,SONG_PACKED_SIZE);
  return true;
}
static void cancel_audio_timer(void) {
  if (s_audio_timer) { app_timer_cancel(s_audio_timer); s_audio_timer = NULL; }
}
static void stop_audio(void) {
  bool was_playing = s_playing;
  s_playing = false; cancel_audio_timer(); speaker_stop(); s_pending = s_offset = 0;
  for(int t=0;t<TRACKS;++t)s_engine.arps[t].held=0;
  s_engine.queued = -1;
  s_song.current = s_pattern;
  if (was_playing) {
    APP_LOG(APP_LOG_LEVEL_INFO, "Audio stop: %lu samples, %lu pumps, %lu full, max %lu ms",
      (unsigned long)s_engine.samples, (unsigned long)s_pump_count,
      (unsigned long)s_zero_writes, (unsigned long)s_max_pump_ms);
    APP_LOG(APP_LOG_LEVEL_INFO,"Audio timing: render %lu ms, callback gap %lu ms, draw %lu ms",
      (unsigned long)s_max_render_ms,(unsigned long)s_max_gap_ms,(unsigned long)s_max_draw_ms);
  }
  notice(save_song() ? "Stopped / saved" : "Save failed - try Save again");
}
static void speaker_finished(SpeakerFinishReason reason, void *ctx) {
  if (!s_playing) return;
  s_playing = false; cancel_audio_timer(); s_pending = s_offset = 0;
  APP_LOG(APP_LOG_LEVEL_WARNING, "Audio ended: %d", (int)reason);
  s_song.current = s_pattern; s_dirty = true;
  bool saved = save_song();
  notice(!saved ? "Audio ended / save failed" : reason == SpeakerFinishReasonPreempted ? "Audio interrupted / saved" : "Audio ended / saved");
}
static void audio_pump(void *unused) {
  s_audio_timer = NULL;
  if (!s_playing) return;
  uint32_t started=audio_clock_ms();
  if(s_pump_count){uint32_t gap=(started+1000-s_last_pump_end)%1000;if(gap>s_max_gap_ms)s_max_gap_ms=gap;}
  /* One 16ms PCM block per callback. Yield between blocks so the physical
     speaker's system-task refill can run, even while the app queue fills. */
  if(!s_pending){
    uint32_t render_start=audio_clock_ms();
    engine_render(&s_engine,s_pcm,PCM_BLOCK_SAMPLES);
    uint32_t elapsed=audio_elapsed(render_start);
    if(elapsed>s_max_render_ms)s_max_render_ms=elapsed;
    s_pending=PCM_BLOCK_SAMPLES*sizeof(s_pcm[0]);s_offset=0;
  }
  uint32_t written=speaker_stream_write((uint8_t *)s_pcm+s_offset,s_pending);
  if(!written){++s_zero_writes;s_audio_ready=true;}
  s_offset+=written;s_pending-=written;
  if(s_engine.finished){stop_audio();notice("Arrangement finished / saved");return;}
  ++s_pump_count;
  uint32_t elapsed=audio_elapsed(started);
  if(s_pump_count==1)APP_LOG(APP_LOG_LEVEL_INFO,"Started cooperative 256-sample refills");
  else if (elapsed > s_max_pump_ms) s_max_pump_ms = elapsed;
  if (s_audio_ready && s_engine.samples - s_draw_samples >= 3200) { s_draw_samples = s_engine.samples; redraw(); }
  s_last_pump_end=audio_clock_ms();
  if (s_playing) s_audio_timer = app_timer_register(written?1:5, audio_pump, NULL);
}
static void toggle_play(void) {
  if(backup_busy()){notice("Wait for backup transfer");return;}
  if (s_playing) { stop_audio(); return; }
  /* Prepare one complete 32ms speaker refill before starting its clock.
     Cold engine setup must not consume the first hardware audio deadline. */
  s_song.current=s_pattern;engine_start(&s_engine,&s_song);s_engine.solo=s_solo;
  engine_render(&s_engine,s_pcm,ARRAY_LENGTH(s_pcm));
  if (!speaker_stream_open(SpeakerPcmFormat_16kHz_16bit, s_song.volume)) {
    notice("Speaker busy / unavailable"); return;
  }
  s_playing = true;s_audio_ready=false;s_pending=sizeof(s_pcm);s_offset=0;
  s_pump_count = s_zero_writes = s_max_pump_ms = 0;
  s_last_pump_end=s_max_gap_ms=s_max_render_ms=s_max_draw_ms=0;
  s_draw_samples = 0;
  s_notice[0] = 0;
  APP_LOG(APP_LOG_LEVEL_INFO, "Audio start: 16k mono, eight tracks + FX, heap %lu", (unsigned long)heap_bytes_free());
  audio_pump(NULL); /* First playback draw waits for a cushion of queued PCM. */
}
static void choose_pattern(int pattern) {
  s_pattern = clamp(pattern, 0, PATTERNS - 1); s_dirty = true;
  if (s_playing) engine_queue(&s_engine, s_pattern);
  else s_song.current = s_pattern;
}

static void text(GContext *ctx, const char *value, int x, int y, int w, int h, const char *font, GColor color) {
  graphics_context_set_text_color(ctx, color);
  graphics_draw_text(ctx, value, fonts_get_system_font(font), GRect(x,y,w,h),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}
static void fill(GContext *ctx, GRect r, GColor color, int radius) {
  graphics_context_set_fill_color(ctx, color); graphics_fill_rect(ctx,r,radius,GCornersAll);
}
static void footer(GContext *ctx, int w, int h, const char *first, const char *second) {
  fill(ctx,GRect(0,h-35,w,35),s_panel,0);
  text(ctx,s_notice[0] ? s_notice : first,6,h-36,w-12,18,FONT_KEY_GOTHIC_14,GColorWhite);
  text(ctx,second,6,h-20,w-12,18,FONT_KEY_GOTHIC_14,GColorLightGray);
}
static void header(GContext *ctx, int w, const char *title, GColor color) {
  text(ctx,title,6,1,w-58,28,strlen(title)>12?FONT_KEY_GOTHIC_18_BOLD:FONT_KEY_GOTHIC_24_BOLD,color);
  const char *status = s_playing ? (speaker_is_muted() ? "MUTE" : "PLAY") : "STOP";
  text(ctx,status,w-49,8,45,20,FONT_KEY_GOTHIC_14_BOLD,s_playing ? GColorMintGreen : GColorLightGray);
  char buffer[48];
  if (s_playing && s_engine.queued >= 0) snprintf(buffer,sizeof(buffer),"A%d > A%d  /  %d BPM  /  %d%%",s_engine.pattern+1,s_engine.queued+1,s_song.bpm,s_song.swing);
  else snprintf(buffer,sizeof(buffer),"A%d  /  %d BPM  /  SW %d%%",s_pattern+1,s_song.bpm,s_song.swing);
  text(ctx,buffer,6,30,w-12,22,FONT_KEY_GOTHIC_18,GColorLightGray);
}
static void home_draw(GContext *ctx, int w, int h) {
  header(ctx,w,"PebbleGroove",GColorWhite);
  int first=s_home>=5?s_home-4:0;
  for(int row=first;row<TRACKS+2 && row<first+5;++row) {
    int y=56+(row-first)*27;
    fill(ctx,GRect(5,y,w-13,25),s_home==row?s_panel:s_bg,3);
    if(row>=TRACKS) {
      text(ctx,row==TRACKS?"MIXER  >":"SESSION / PATTERNS  >",12,y,w-24,24,
        FONT_KEY_GOTHIC_18_BOLD,s_home==row?GColorCyan:GColorWhite);
      continue;
    }
    Track *tr=&s_song.patterns[s_pattern].tracks[row];
    fill(ctx,GRect(6,y+3,3,19),s_accent[row],0);
    char buf[40];snprintf(buf,sizeof(buf),"%d  %s%s%s",row+1,track_name(row),tr->muted?"  M":"",s_solo==row?"  SOLO":"");
    text(ctx,buf,13,y-3,w-25,21,FONT_KEY_GOTHIC_18_BOLD,s_home==row?s_accent[row]:GColorWhite);
    for(int n=0;n<STEPS;++n) {
      int x=13+n*11;
      fill(ctx,GRect(x,y+19,8,4),tr->steps[n].velocity?s_accent[row]:GColorDarkGray,0);
      if(s_playing && s_engine.pattern==s_pattern && s_engine.step==n) {
        graphics_context_set_stroke_color(ctx,GColorWhite);graphics_draw_rect(ctx,GRect(x-1,y+17,10,8));
      }
    }
  }
  fill(ctx,GRect(w-5,57,2,133),GColorDarkGray,0);
  fill(ctx,GRect(w-5,57+first*133/(TRACKS+2),2,5*133/(TRACKS+2)),GColorCyan,0);
  footer(ctx,w,h,"SELECT open / UP-DOWN track","Hold SELECT: play / stop");
}
static void mixer_draw(GContext *ctx,int w,int h) {
  header(ctx,w,"MIXER",GColorCyan);
  int first=s_mixer_row>=6?s_mixer_row-5:0;
  for(int t=first;t<TRACKS+1 && t<first+6;++t) {
    int y=56+(t-first)*23;
    bool master=t==TRACKS;
    Track *tr=master?NULL:&s_song.patterns[s_pattern].tracks[t];
    int level=master?s_song.master.level:tr->patch.level;
    int meter=master?s_engine.master_meter:s_engine.meters[t];
    GColor accent=master?GColorCyan:s_accent[t];
    fill(ctx,GRect(5,y,w-13,22),s_mixer_row==t?s_panel:s_bg,3);
    char name[20],value[8],flags[8];if(master)snprintf(name,sizeof(name),"MASTER");else snprintf(name,sizeof(name),"%d %s",t+1,track_name(t));
    snprintf(value,sizeof(value),"%d",level);snprintf(flags,sizeof(flags),"%s%s",!master&&tr->muted?"M":"",!master&&s_solo==t?"S":"");
    text(ctx,name,10,y-1,75,22,FONT_KEY_GOTHIC_18_BOLD,accent);
    fill(ctx,GRect(88,y+9,35,4),GColorDarkGray,0);
    fill(ctx,GRect(88,y+9,level*35/100,4),!master&&tr->muted?GColorLightGray:accent,0);
    if(s_playing)fill(ctx,GRect(88,y+16,meter*35/32767,2),GColorWhite,0);
    text(ctx,value,130,y,28,20,FONT_KEY_GOTHIC_14_BOLD,GColorWhite);
    text(ctx,flags,164,y,22,20,FONT_KEY_GOTHIC_14_BOLD,GColorYellow);
  }
  fill(ctx,GRect(w-5,57,2,135),GColorDarkGray,0);
  fill(ctx,GRect(w-5,57+first*135/(TRACKS+1),2,6*135/(TRACKS+1)),GColorCyan,0);
  footer(ctx,w,h,"SELECT channel / Master","Hold SELECT: play / stop");
}
static void grid_draw(GContext *ctx,int w,int h) {
  char title[32]; snprintf(title,sizeof(title),"%d %s / STEPS",s_track+1,track_name(s_track));
  header(ctx,w,title,s_accent[s_track]);
  for (int n=0;n<STEPS;++n) {
    int x=8+(n%4)*47,y=58+(n/4)*30; Step *st=&track()->steps[n];
    fill(ctx,GRect(x,y,43,26),st->velocity?s_accent[s_track]:s_panel,3);
    if (n==s_step) {
      graphics_context_set_stroke_color(ctx,GColorWhite);
      graphics_context_set_stroke_width(ctx,2); graphics_draw_round_rect(ctx,GRect(x-2,y-2,47,30),4);
      graphics_context_set_stroke_width(ctx,1);
    }
    char label[16],note[8]; note_name(st->note,note,sizeof(note));
    snprintf(label,sizeof(label),"%02d %s",n+1,st->velocity?note:"--");
    text(ctx,label,x+2,y+1,40,21,FONT_KEY_GOTHIC_14_BOLD,st->velocity?GColorBlack:GColorWhite);
    if (st->cutoff) fill(ctx,GRect(x+36,y+21,4,3),GColorBlack,0);
    if (s_playing && s_engine.pattern==s_pattern && s_engine.step==n) fill(ctx,GRect(x+3,y+22,28,2),GColorWhite,0);
  }
  footer(ctx,w,h,"SELECT hit / hold UP: details","Hold SELECT: play / stop");
}
/* Chord-instrument quality belongs beside the sequenced root note. Keep
   canonical field IDs stable so the other instruments retain their menus. */
static int field_row(Screen screen,int row){
  if(track()->patch.instrument!=INST_CHORD)return row;
  if(screen==SOUND && row>=9)return row+1;
  if(screen==VOICING && row>=5)return row+1;
  if(screen==DETAIL){if(row==1)return 7;if(row>1)return row-1;}
  return row;
}
static int row_count(void) {
  switch(s_screen) { case TRACK:return 5; case DETAIL:return track()->patch.instrument==INST_CHORD?8:7; case SOUND:return track()->patch.instrument==INST_CHORD?18:19;
    case SESSION:return 12;case AMP_ENV:case FILTER_ENV:return 5;case VOICING:return track()->patch.instrument==INST_CHORD?7:8;case CHORD_EDIT:return 9;case LOCKS:return LOCK_COUNT*2;case PRESETS:return factory_preset_count()+USER_PRESETS;case ENGINE_SETTINGS:return track()->patch.instrument==INST_ARP?6:engine_parameter_count(track()->patch.instrument)?5:1;case ARRANGE:return 3+CHAIN_SLOTS;case CHAIN_EDIT:return 2;case BACKUP:return 2; case MIXER:return TRACKS+1;case CHANNEL:return 5;case FX:return 12;case DRIVE_SETTINGS:return 4;
    case MASTER:case TRACK_EQ:case MASTER_EQ:case MASTER_COMP:case FM_OP:return 3;
    case OSC_LIST:return 5;
    case OSC_EDIT:return 5;case FM_MENU:case LFO_EDIT:return 6;case LFO_LIST:return 2;default:return 0; }
}
static void row_text(int row,char *label,size_t lsize,char *value,size_t vsize) {
  row=field_row(s_screen,row);
  label[0]=value[0]=0;
  if(s_screen==TRACK) {
    static const char *labels[]={"Steps","Sound","Step details","Mixer","Effects"};
    snprintf(label,lsize,"%s",labels[row]);
    if(row==2)snprintf(value,vsize,"%02d",s_step+1);else snprintf(value,vsize,">");
  } else if(s_screen==CHANNEL) {
    static const char *labels[]={"Level","Mute","Solo","Effects","EQ"};
    snprintf(label,lsize,"%s",labels[row]);
    if(row==0)snprintf(value,vsize,"%d%%",track()->patch.level);
    if(row==1)snprintf(value,vsize,"%s",track()->muted?"On":"Off");
    if(row==2)snprintf(value,vsize,"%s",s_solo==s_track?"On":"Off");
    if(row>=3)snprintf(value,vsize,">");
  } else if(s_screen==MASTER) {
    static const char *labels[]={"Level","EQ","Compressor"};snprintf(label,lsize,"%s",labels[row]);
    if(row==0)snprintf(value,vsize,"%d%%",s_song.master.level);else snprintf(value,vsize,">");
  } else if(s_screen==TRACK_EQ || s_screen==MASTER_EQ) {
    static const char *labels[]={"Low","Mid","High"};snprintf(label,lsize,"%s",labels[row]);
    Equalizer *eq=s_screen==MASTER_EQ?&s_song.master.eq:&track()->eq;
    const int8_t *bands=(const int8_t *)eq;snprintf(value,vsize,"%+d dB",bands[row]);
  } else if(s_screen==MASTER_COMP) {
    static const char *labels[]={"Amount","Threshold","Makeup"};snprintf(label,lsize,"%s",labels[row]);
    const uint8_t *fields=(const uint8_t *)&s_song.master.compressor;
    if(row==2)snprintf(value,vsize,"%d.%02dx",(100+fields[row]*3)/100,(100+fields[row]*3)%100);
    else snprintf(value,vsize,"%d%%",fields[row]);
  } else if(s_screen==DRIVE_SETTINGS){static const char *n[]={"Type","Drive","Tone","Mix"};snprintf(label,lsize,"%s",n[row]);const uint8_t *v=(const uint8_t *)&track()->drive;if(row==0)snprintf(value,vsize,"%s",drive_type_name(v[0]));else snprintf(value,vsize,"%d%%",v[row]);
  } else if(s_screen==FX && row==11){snprintf(label,lsize,"Drive");snprintf(value,vsize,">");
  } else if(s_screen==FX) {
    static const char *labels[]={"Chorus","Ch. rate","Ch. depth","Delay","Delay time","Feedback","Reverb","Room","Compressor","Threshold","Makeup"};
    Effects *fx=&track()->fx;const uint8_t *fields=(const uint8_t *)fx;
    snprintf(label,lsize,"%s",labels[row]);
    if(row==1)snprintf(value,vsize,"%d.%02d Hz",(10+fx->chorus_rate)/100,(10+fx->chorus_rate)%100);
    else if(row==4)snprintf(value,vsize,"%d ms",fx->delay_time*10);
    else if(row==10)snprintf(value,vsize,"%d.%02dx",(100+fx->makeup*3)/100,(100+fx->makeup*3)%100);
    else snprintf(value,vsize,"%d%%",fields[row]);
  } else if(s_screen==DETAIL) {
    static const char *labels[]={"Note","Hit","Velocity","Cutoff lock","Gate","Tie","More locks"};
    if(row==7){snprintf(label,lsize,"Chord (track)");snprintf(value,vsize,"%s",chord_name(track()->patch.chord));return;}
    snprintf(label,lsize,"%s",labels[row]);
    if(row==0) note_name(step()->note,value,vsize);
    if(row==1) snprintf(value,vsize,"%s",step()->velocity?"On":"Off");
    if(row==2) snprintf(value,vsize,"%d",step()->velocity);
    if(row==3) { if(step()->cutoff) snprintf(value,vsize,"%d",step()->cutoff); else snprintf(value,vsize,"Off"); }
    if(row==4)snprintf(value,vsize,"%d%%",step()->gate?step()->gate:100);
    if(row==5)snprintf(value,vsize,"%s",step()->tie?"On":"Off");
    if(row==6)snprintf(value,vsize,">");
  } else if(s_screen==AMP_ENV || s_screen==FILTER_ENV){
    Workflow *f=&track()->workflow;static const char *a[]={"Mode","Attack","Decay","Sustain","Release"};static const char *b[]={"Amount","Attack","Decay","Sustain","Release"};snprintf(label,lsize,"%s",s_screen==AMP_ENV?a[row]:b[row]);
    if(s_screen==AMP_ENV){if(row==0)snprintf(value,vsize,"%s",f->amp_mode?"ADSR":"One shot");else if(row==1)snprintf(value,vsize,"%d ms",1+track()->patch.attack*4);else if(row==2)snprintf(value,vsize,"%d ms",10+track()->patch.decay*10);else snprintf(value,vsize,row==3?"%d%%":"%d ms",row==3?f->sustain:f->release*20);}
    else {int v[]={f->filter_amount,1+f->filter_attack*4,10+f->filter_decay*10,f->filter_sustain,f->filter_release*20};snprintf(value,vsize,row==0?"%+d%%":row==3?"%d%%":"%d ms",v[row]);}
  } else if(s_screen==VOICING){
    Workflow *f=&track()->workflow;static const char *n[]={"Voice mode","Polyphony","Glide","Glide mode","Chord enabled","Quality","Inversion","Voicing"};snprintf(label,lsize,"%s",n[row]);
    static const char *m[]={"Mono","Legato","Poly"};
    if(row==0)snprintf(value,vsize,"%s",m[f->voice_mode]);
    if(row==1)snprintf(value,vsize,"%d",f->polyphony);
    if(row==2)snprintf(value,vsize,"%d ms",f->glide*20);
    if(row==3)snprintf(value,vsize,"%s",f->glide_mode?"Legato":"Always");
    if(row==4)snprintf(value,vsize,"%s",f->chord_enabled?"On":"Off");
    if(row==5)snprintf(value,vsize,"%s",chord_name(track()->patch.chord));
    if(row==6)snprintf(value,vsize,"%d",f->inversion);
    if(row==7)snprintf(value,vsize,">");
  } else if(s_screen==CHORD_EDIT){
    Workflow *f=&track()->workflow;
    if(row==0){snprintf(label,lsize,"Spread");snprintf(value,vsize,"%s",voicing_name(f->spread));}
    else if(row==1){snprintf(label,lsize,"Custom notes");snprintf(value,vsize,"%d",f->custom_count);}
    else{snprintf(label,lsize,"Interval %d",row-1);snprintf(value,vsize,"%+d st",f->intervals[row-2]);}
  } else if(s_screen==LOCKS){
    static const char *n[]={"Resonance","Level","Pitch shift","FM amount","Pulse width","Delay wet"};int l=row/2;snprintf(label,lsize,"%s%s",n[l],row%2?"":" on");if(row%2)snprintf(value,vsize,l==LOCK_PITCH?"%+d st":"%d",step()->locks[l]);else snprintf(value,vsize,"%s",step()->lock_mask&(1<<l)?"On":"Off");
  } else if(s_screen==ENGINE_SETTINGS){
    uint8_t instrument=track()->patch.instrument;
    if(instrument==INST_ARP){static const char *names[]={"Source","Rate","Direction","Octaves","Gate","Latch"};snprintf(label,lsize,"%s",names[row]);Arpeggiator *a=&track()->arp;
      if(row==0)snprintf(value,vsize,"%s",arp_source_name(a->source));else if(row==1)snprintf(value,vsize,"%s",arp_rate_name(a->rate));else if(row==2)snprintf(value,vsize,"%s",arp_direction_name(a->direction));else if(row==3)snprintf(value,vsize,"%d",a->octaves);else if(row==4)snprintf(value,vsize,"%d%%",a->gate);else snprintf(value,vsize,"%s",a->latch?"On":"Off");}
    else if(!engine_parameter_count(instrument)){snprintf(label,lsize,"Use Wavetable");snprintf(value,vsize,"or Pluck");}
    else{snprintf(label,lsize,"%s",engine_parameter_name(instrument,row));int n=engine_parameter_get(&track()->synth,instrument,row);
      if(instrument==INST_WAVETABLE && row==0)snprintf(value,vsize,"%s",wavetable_bank_name(n));
      else if(instrument==INST_WAVETABLE && row==3){if(n)snprintf(value,vsize,"%d.%d Hz",n/10,n%10);else snprintf(value,vsize,"Stopped");}
      else snprintf(value,vsize,"%d%%",n);}
  } else if(s_screen==PRESETS){
    if(row<factory_preset_count()){snprintf(label,lsize,"%s",factory_preset_name(row));snprintf(value,vsize,"Load");}
    else{snprintf(label,lsize,"User %d",row-factory_preset_count()+1);snprintf(value,vsize,"%s",s_song.preset_mask&(1<<(row-factory_preset_count()))?"Load*":"Save");}
  } else if(s_screen==ARRANGE){
    if(row==0){snprintf(label,lsize,"Mode");snprintf(value,vsize,"%s",s_song.arrangement.mode?"Song":"Pattern");}
    else if(row==1){snprintf(label,lsize,"Loop");snprintf(value,vsize,"%s",s_song.arrangement.loop?"On":"Off");}
    else if(row==2){snprintf(label,lsize,"Slots");snprintf(value,vsize,"%d",s_song.arrangement.length);}
    else{int i=row-3;snprintf(label,lsize,"Chain %02d",i+1);snprintf(value,vsize,i<s_song.arrangement.length?"A%d x%d":"Inactive",s_song.arrangement.slots[i].pattern+1,s_song.arrangement.slots[i].repeats);}
  } else if(s_screen==CHAIN_EDIT){snprintf(label,lsize,"%s",row?"Repeats":"Pattern");snprintf(value,vsize,row?"%d":"A%d",row?s_song.arrangement.slots[s_slot].repeats:s_song.arrangement.slots[s_slot].pattern+1);
  } else if(s_screen==BACKUP){snprintf(label,lsize,"%s",row?"Restore":"Send to phone");snprintf(value,vsize,"%s",row?"Settings":">");
  } else if(s_screen==OSC_LIST) {
    if(row>=3){snprintf(label,lsize,"%s",row==3?"Sub level":"Noise level");snprintf(value,vsize,"%d%%",row==3?track()->timbre.sub:track()->timbre.noise);return;}
    snprintf(label,lsize,"Oscillator %d",row+1);const AnalogOsc *o=&track()->synth.oscillators[row];
    static const char *short_wave[]={"Sin","Tri","Saw","Pulse"};snprintf(value,vsize,"%s %d%%",short_wave[o->wave],o->level);
  } else if(s_screen==OSC_EDIT) {
    static const char *labels[]={"Waveform","Octave","Detune","Level","Pulse width"};snprintf(label,lsize,"%s",labels[row]);const AnalogOsc *o=&track()->synth.oscillators[s_osc];
    if(row==0)snprintf(value,vsize,"%s",wave_name(o->wave));
    if(row==1)snprintf(value,vsize,"%+d oct",o->octave);
    if(row==2)snprintf(value,vsize,"%+d ct",o->detune);
    if(row==3)snprintf(value,vsize,"%d%%",o->level);
    if(row==4)snprintf(value,vsize,"%d%%",o->pulse);
  } else if(s_screen==FM_MENU) {
    if(row==0){snprintf(label,lsize,"Algorithm");snprintf(value,vsize,"%s",fm_algorithm_name(track()->synth.algorithm));}
    else if(row==1){snprintf(label,lsize,"Feedback");snprintf(value,vsize,"%d%%",track()->synth.feedback);}
    else {snprintf(label,lsize,"Operator %d",row-1);const FmOperator *o=&track()->synth.operators[row-2];if(o->ratio)snprintf(value,vsize,"%d:1",o->ratio);else snprintf(value,vsize,"0.5:1");}
  } else if(s_screen==FM_OP) {
    static const char *labels[]={"Ratio","Level","Decay"};snprintf(label,lsize,"%s",labels[row]);const FmOperator *o=&track()->synth.operators[s_operator];
    if(row==0){if(o->ratio)snprintf(value,vsize,"%d:1",o->ratio);else snprintf(value,vsize,"0.5:1");}
    if(row==1)snprintf(value,vsize,"%d%%",o->level);
    if(row==2){if(o->decay==100)snprintf(value,vsize,"Amp env");else snprintf(value,vsize,"%d ms",10+o->decay*10);}
  } else if(s_screen==LFO_LIST) {
    snprintf(label,lsize,"LFO %d",row+1);const Lfo *o=&track()->synth.lfos[row];snprintf(value,vsize,"%s",lfo_target_name(o->depth?o->target:LFO_OFF));
  } else if(s_screen==LFO_EDIT) {
    static const char *labels[]={"Rate","Waveform","Depth","Destination","Sync","Retrigger"};snprintf(label,lsize,"%s",labels[row]);const Lfo *o=&track()->synth.lfos[s_lfo];
    if(row==0){if(o->sync)snprintf(value,vsize,"%s",lfo_sync_name(o->sync));else snprintf(value,vsize,"%d.%d Hz",o->rate/10,o->rate%10);}
    if(row==1)snprintf(value,vsize,"%s",lfo_shape_name(o->shape));
    if(row==2)snprintf(value,vsize,"%d%%",o->depth);
    if(row==3)snprintf(value,vsize,"%s",lfo_target_name(o->target));
    if(row==4)snprintf(value,vsize,"%s",lfo_sync_name(o->sync));
    if(row==5)snprintf(value,vsize,"%s",o->retrigger?"On":"Off");
  } else if(s_screen==SOUND) {
    static const char *labels[]={"Instrument","Waveform","Tune","Attack","Decay","Cutoff","Resonance","FM amount","FM ratio","Chord","Oscillators","FM operators","LFOs","Amp envelope","Filter envelope","Voice / chord","Presets","Engine settings","Filter type"};
    Patch *v=&track()->patch; snprintf(label,lsize,"%s",labels[row]);
    if(row==1 && v->instrument==INST_ANALOG3)snprintf(label,lsize,"Osc1 wave");
    if(row==8 && v->instrument==INST_FM4)snprintf(label,lsize,"Op2 ratio");
    switch(row) {
      case 0:snprintf(value,vsize,"%s",instrument_name(v->instrument));break;
      case 1:snprintf(value,vsize,"%s",wave_name(v->instrument==INST_ANALOG3?track()->synth.oscillators[0].wave:v->wave));break;
      case 2:snprintf(value,vsize,"%+d st",v->tune);break;
      case 3:snprintf(value,vsize,"%d ms",1+v->attack*4);break;
      case 4:snprintf(value,vsize,"%d ms",10+v->decay*10);break;
      case 5:snprintf(value,vsize,"%d",v->cutoff);break;
      case 6:snprintf(value,vsize,"%d",v->resonance);break;
      case 7:snprintf(value,vsize,"%d",v->fm);break;
      case 8:{int ratio=v->instrument==INST_FM4?track()->synth.operators[1].ratio:v->ratio;if(ratio)snprintf(value,vsize,"%d:1",ratio);else snprintf(value,vsize,"0.5:1");break;}
      case 9:snprintf(value,vsize,"%s",chord_name(v->chord));break;
      case 18:snprintf(value,vsize,"%s",filter_name(track()->timbre.filter));break;
      default:snprintf(value,vsize,">");break;
    }
  } else if(s_screen==SESSION) {
    static const char *labels[]={"Transport","Pattern","Tempo","Swing","Speaker vol.","Save","Copy to","Copy now","Help","Arrangement","Undo","Backup"};
    snprintf(label,lsize,"%s",labels[row]);
    switch(row) {
      case 0:snprintf(value,vsize,"%s",s_playing?"Stop":"Play");break;
      case 1:snprintf(value,vsize,"A%d",s_pattern+1);break;
      case 2:snprintf(value,vsize,"%d BPM",s_song.bpm);break;
      case 3:snprintf(value,vsize,"%d%%",s_song.swing);break;
      case 4:snprintf(value,vsize,"%d%%",s_song.volume);break;
      case 5:snprintf(value,vsize,"%s",s_dirty?"Unsaved":"Saved");break;
      case 6:snprintf(value,vsize,"A%d",s_copy_to+1);break;
      case 7:snprintf(value,vsize,"A%u > A%u",(unsigned)(s_pattern%4)+1,(unsigned)(s_copy_to%4)+1);break;
      default:snprintf(value,vsize,">");break;
    }
  }
}
static void list_draw(GContext *ctx,int w,int h) {
  char title[40];
  if(s_screen==DRIVE_SETTINGS)snprintf(title,sizeof(title),"%d %s / DRIVE",s_track+1,track_name(s_track));
  else if(s_screen==ENGINE_SETTINGS)snprintf(title,sizeof(title),"%s",track()->patch.instrument==INST_ARP?"ARPEGGIATOR":track()->patch.instrument==INST_WAVETABLE?"WAVETABLE":track()->patch.instrument==INST_PLUCK?"PLUCK":"ENGINE SETTINGS");
  else if(s_screen>=AMP_ENV){static const char *n[]={"AMP ENVELOPE","FILTER ENVELOPE","VOICE / CHORD","CHORD VOICING","STEP LOCKS","PRESETS","ARRANGEMENT","CHAIN SLOT","PHONE BACKUP"};snprintf(title,sizeof(title),"%s",n[s_screen-AMP_ENV]);}
  else if(s_screen==SESSION) snprintf(title,sizeof(title),"SESSION");
  else if(s_screen==MASTER)snprintf(title,sizeof(title),"MASTER");
  else if(s_screen==MASTER_EQ)snprintf(title,sizeof(title),"MASTER / EQ");
  else if(s_screen==MASTER_COMP)snprintf(title,sizeof(title),"MASTER / COMP");
  else if(s_screen==OSC_LIST)snprintf(title,sizeof(title),"%d %s / OSCS",s_track+1,track_name(s_track));
  else if(s_screen==OSC_EDIT)snprintf(title,sizeof(title),"%d %s / OSC %d",s_track+1,track_name(s_track),s_osc+1);
  else if(s_screen==FM_MENU)snprintf(title,sizeof(title),"%d %s / FM4",s_track+1,track_name(s_track));
  else if(s_screen==FM_OP)snprintf(title,sizeof(title),"%d %s / OP %d",s_track+1,track_name(s_track),s_operator+1);
  else if(s_screen==LFO_LIST)snprintf(title,sizeof(title),"%d %s / LFOS",s_track+1,track_name(s_track));
  else if(s_screen==LFO_EDIT)snprintf(title,sizeof(title),"%d %s / LFO %d",s_track+1,track_name(s_track),s_lfo+1);
  else if(s_screen==DETAIL) snprintf(title,sizeof(title),"STEP %02d / TRACK %d",s_step+1,s_track+1);
  else snprintf(title,sizeof(title),"%d %s / %s",s_track+1,track_name(s_track),s_screen==SOUND?"SOUND":s_screen==CHANNEL?"MIX":s_screen==FX?"FX":s_screen==TRACK_EQ?"EQ":"TRACK");
  header(ctx,w,title,(s_screen==SESSION || s_screen==MASTER || s_screen==MASTER_EQ || s_screen==MASTER_COMP)?GColorCyan:s_accent[s_track]);
  int total=row_count(),first=s_row>=6?s_row-5:0;
  for(int row=first;row<total && row<first+6;++row) {
    int y=56+(row-first)*23;
    bool selected=row==s_row;
    fill(ctx,GRect(5,y,w-13,22),selected?(s_editing?GColorCyan:s_panel):s_bg,3);
    char label[28],value[24]; row_text(row,label,sizeof(label),value,sizeof(value));
    GColor color=selected && s_editing?GColorBlack:GColorWhite;
    text(ctx,label,10,y-1,98,22,FONT_KEY_GOTHIC_18,color);
    text(ctx,value,109,y-1,w-121,22,FONT_KEY_GOTHIC_18_BOLD,selected&&!s_editing?GColorCyan:color);
  }
  if(total>6) {
    fill(ctx,GRect(w-5,57,2,135),GColorDarkGray,0);
    fill(ctx,GRect(w-5,57+first*135/total,2,6*135/total),GColorCyan,0);
  }
  footer(ctx,w,h,s_editing?"UP/DOWN value / SELECT done":s_screen==PRESETS?"Hold UP: overwrite user slot":(s_screen==TRACK_EQ||s_screen==MASTER_EQ)?"Crossovers: 250 Hz / 2.5 kHz":s_screen==OSC_LIST?"Analog / SELECT edit or open":s_screen==OSC_EDIT?"Analog engine / SELECT edit":s_screen==FM_MENU?"FM4 / SELECT edit or open":(s_screen==LFO_LIST)?"SELECT LFO / BACK returns":"UP/DOWN field / SELECT edit","Hold SELECT: play / stop");
}
static void help_draw(GContext *ctx,int w,int h) {
  header(ctx,w,"QUICK GUIDE",GColorCyan);
  text(ctx,"Hold SELECT: play / stop\nSelect a track, then Steps.\nUP/DOWN moves the cursor.\nSELECT turns a hit on or off.\nHold UP for note / velocity.\nMixer: level, mute, solo, FX.\nChorus / delay / reverb / comp.\nSaved on stop and exit.",7,55,w-14,138,FONT_KEY_GOTHIC_14,GColorWhite);
  footer(ctx,w,h,"BACK returns to Session","Hold SELECT: play / stop");
}
static void draw(Layer *layer,GContext *ctx) {
  uint32_t started=s_playing?audio_clock_ms():0;
  GRect bounds=layer_get_bounds(layer); int w=bounds.size.w,h=bounds.size.h;
  fill(ctx,bounds,s_bg,0);
  if(s_screen==HOME) home_draw(ctx,w,h);
  else if(s_screen==GRID) grid_draw(ctx,w,h);
  else if(s_screen==MIXER) mixer_draw(ctx,w,h);
  else if(s_screen==HELP) help_draw(ctx,w,h);
  else list_draw(ctx,w,h);
  if(s_playing){uint32_t elapsed=audio_elapsed(started);if(elapsed>s_max_draw_ms)s_max_draw_ms=elapsed;}
}
static void change_value(int delta) {
  int row=field_row(s_screen,s_row);
  s_dirty=true;
  if(s_screen==DETAIL) {
    Step *st=step();
    switch(row) {
      case 7:track()->patch.chord=clamp(track()->patch.chord+delta,0,CHORD_COUNT-1);break;
      case 0:st->note=clamp(st->note+delta,12,96);break;
      case 1:st->velocity=delta>0?100:0;break;
      case 2:st->velocity=clamp(st->velocity+delta,0,127);break;
      case 3:st->cutoff=clamp(st->cutoff+delta,0,100);break;
      case 4:st->gate=clamp((st->gate?st->gate:100)+delta,1,100);break;case 5:st->tie=delta>0;break;
    }
  } else if(s_screen==AMP_ENV || s_screen==FILTER_ENV){Workflow *f=&track()->workflow;
    if(s_screen==AMP_ENV){switch(row){case 0:f->amp_mode=delta>0;break;case 1:track()->patch.attack=clamp(track()->patch.attack+delta,0,100);break;case 2:track()->patch.decay=clamp(track()->patch.decay+delta,0,100);break;case 3:f->sustain=clamp(f->sustain+delta,0,100);break;case 4:f->release=clamp(f->release+delta,0,100);break;}}
    else{if(row==0)f->filter_amount=clamp(f->filter_amount+delta,-100,100);else{uint8_t *v=&f->filter_attack;v[row-1]=clamp(v[row-1]+delta,0,100);}}
  } else if(s_screen==VOICING){Workflow *f=&track()->workflow;switch(row){case 0:f->voice_mode=clamp(f->voice_mode+delta,0,2);break;case 1:f->polyphony=clamp(f->polyphony+delta,1,7);break;case 2:f->glide=clamp(f->glide+delta,0,100);break;case 3:f->glide_mode=delta>0;break;case 4:f->chord_enabled=delta>0;break;case 5:track()->patch.chord=clamp(track()->patch.chord+delta,0,CHORD_COUNT-1);break;case 6:f->inversion=clamp(f->inversion+delta,0,6);break;}
  } else if(s_screen==CHORD_EDIT){Workflow *f=&track()->workflow;if(row==0)f->spread=clamp(f->spread+delta,0,3);else if(row==1)f->custom_count=clamp(f->custom_count+delta,1,7);else f->intervals[row-2]=clamp(f->intervals[row-2]+delta,-24,36);
  } else if(s_screen==LOCKS){int l=row/2;if(row%2)step()->locks[l]=clamp(step()->locks[l]+delta,l==LOCK_PITCH?-24:0,l==LOCK_PITCH?24:100);else if(delta>0)step()->lock_mask|=1<<l;else step()->lock_mask&=~(1<<l);
  } else if(s_screen==ARRANGE){Arrangement *a=&s_song.arrangement;if(row==0)a->mode=delta>0;else if(row==1)a->loop=delta>0;else if(row==2)a->length=clamp(a->length+delta,1,CHAIN_SLOTS);
  } else if(s_screen==CHAIN_EDIT){ChainSlot *v=&s_song.arrangement.slots[s_slot];if(row)v->repeats=clamp(v->repeats+delta,1,16);else v->pattern=clamp(v->pattern+delta,0,3);
  } else if(s_screen==ENGINE_SETTINGS){uint8_t instrument=track()->patch.instrument;if(instrument==INST_ARP){uint8_t *a=(uint8_t *)&track()->arp;static const uint8_t lo[]={0,0,0,1,1,0},hi[]={5,5,3,3,100,1};a[row]=clamp(a[row]+delta,lo[row],hi[row]);}else if(engine_parameter_count(instrument)){int lo=instrument==INST_PLUCK && row==3?5:0,hi=instrument==INST_WAVETABLE && row==0?3:instrument==INST_PLUCK && row==3?95:100;int v=engine_parameter_get(&track()->synth,instrument,row);engine_parameter_set(&track()->synth,instrument,row,clamp(v+delta,lo,hi));}
  } else if(s_screen==SOUND) {
    Patch *p=&track()->patch;
    switch(row) {
      case 0:p->instrument=clamp(p->instrument+delta,0,INST_COUNT-1);break;
      case 1:if(p->instrument==INST_ANALOG3)track()->synth.oscillators[0].wave=clamp(track()->synth.oscillators[0].wave+delta,0,WAVE_COUNT-1);else p->wave=clamp(p->wave+delta,0,WAVE_COUNT-1);break;
      case 2:p->tune=clamp(p->tune+delta,-24,24);break;
      case 3:p->attack=clamp(p->attack+delta,0,100);break;
      case 4:p->decay=clamp(p->decay+delta,0,100);break;
      case 5:p->cutoff=clamp(p->cutoff+delta,1,100);break;
      case 6:p->resonance=clamp(p->resonance+delta,0,100);break;
      case 7:p->fm=clamp(p->fm+delta,0,100);break;
      case 8:if(p->instrument==INST_FM4)track()->synth.operators[1].ratio=clamp(track()->synth.operators[1].ratio+delta,0,8);else p->ratio=clamp(p->ratio+delta,1,8);break;
      case 9:p->chord=clamp(p->chord+delta,0,CHORD_COUNT-1);break;
      case 18:track()->timbre.filter=clamp(track()->timbre.filter+delta,0,FILTER_COUNT-1);break;
    }
  } else if(s_screen==OSC_LIST){
    if(row==3)track()->timbre.sub=clamp(track()->timbre.sub+delta,0,100);
    if(row==4)track()->timbre.noise=clamp(track()->timbre.noise+delta,0,100);
  } else if(s_screen==OSC_EDIT) {
    AnalogOsc *o=&track()->synth.oscillators[s_osc];
    switch(row){case 0:o->wave=clamp(o->wave+delta,0,WAVE_COUNT-1);break;case 1:o->octave=clamp(o->octave+delta,-2,2);break;case 2:o->detune=clamp(o->detune+delta,-50,50);break;case 3:o->level=clamp(o->level+delta,0,100);break;case 4:o->pulse=clamp(o->pulse+delta,5,95);break;}
  } else if(s_screen==FM_MENU) {
    if(row==0)track()->synth.algorithm=clamp(track()->synth.algorithm+delta,0,FM_ALGORITHM_COUNT-1);
    else if(row==1)track()->synth.feedback=clamp(track()->synth.feedback+delta,0,100);
  } else if(s_screen==FM_OP) {
    FmOperator *o=&track()->synth.operators[s_operator];uint8_t *fields=(uint8_t *)o;fields[row]=clamp(fields[row]+delta,0,row==0?8:100);
  } else if(s_screen==LFO_EDIT) {
    Lfo *o=&track()->synth.lfos[s_lfo];
    switch(row){case 0:if(o->sync)o->sync=clamp(o->sync+delta,1,7);else o->rate=clamp(o->rate+delta,1,100);break;case 1:o->shape=clamp(o->shape+delta,0,LFO_SHAPE_COUNT-1);break;case 2:o->depth=clamp(o->depth+delta,0,100);break;case 3:o->target=clamp(o->target+delta,0,LFO_TARGET_COUNT-1);break;case 4:o->sync=clamp(o->sync+delta,0,7);break;case 5:o->retrigger=delta>0;break;}
  } else if(s_screen==DRIVE_SETTINGS){uint8_t *v=(uint8_t *)&track()->drive;v[row]=clamp(v[row]+delta,0,row?100:DRIVE_TYPE_COUNT-1);
  } else if(s_screen==FX) {
    uint8_t *fields=(uint8_t *)&track()->fx;
    int low=row==4?1:0,high=row==4?50:row==5?90:100;
    fields[row]=clamp(fields[row]+delta,low,high);
  } else if(s_screen==TRACK_EQ || s_screen==MASTER_EQ) {
    Equalizer *eq=s_screen==MASTER_EQ?&s_song.master.eq:&track()->eq;
    int8_t *bands=(int8_t *)eq;bands[row]=clamp(bands[row]+delta,-12,12);
  } else if(s_screen==MASTER_COMP) {
    uint8_t *fields=(uint8_t *)&s_song.master.compressor;fields[row]=clamp(fields[row]+delta,0,100);
  } else if(s_screen==MASTER) {
    s_song.master.level=clamp(s_song.master.level+delta,0,100);
  } else if(s_screen==CHANNEL) {
    if(row==0)track()->patch.level=clamp(track()->patch.level+delta,0,100);
  } else if(s_screen==SESSION) {
    switch(row) {
      case 1:choose_pattern(s_pattern+delta);break;
      case 2:s_song.bpm=clamp(s_song.bpm+delta,40,240);break;
      case 3:s_song.swing=clamp(s_song.swing+delta,0,50);break;
      case 4:s_song.volume=clamp(s_song.volume+delta,0,100);speaker_set_volume(s_song.volume);break;
      case 6:s_copy_to=clamp(s_copy_to+delta,0,PATTERNS-1);break;
    }
  }
}
static void direction(ClickRecognizerRef recognizer,void *ctx) {
  if(backup_busy())return;
  s_notice[0]=0;
  int delta=click_recognizer_get_button_id(recognizer)==BUTTON_ID_UP?-1:1;
  if(s_editing) change_value(-delta);
  else if(s_screen==HOME) s_home=(s_home+delta+TRACKS+2)%(TRACKS+2);
  else if(s_screen==MIXER)s_mixer_row=(s_mixer_row+delta+TRACKS+1)%(TRACKS+1);
  else if(s_screen==GRID) s_step=(s_step+delta+STEPS)%STEPS;
  else if(s_screen!=HELP) s_row=(s_row+delta+row_count())%row_count();
  redraw();
}
static void enter(Screen screen) {
  s_screen=screen;s_row=0;s_editing=false;
  window_set_click_config_provider(s_window,clicks);redraw();
}
static void begin_edit(void){if(!storage_checkpoint(&s_song,&s_io))notice("Undo snapshot failed");s_editing=true;}
static void select_click(ClickRecognizerRef recognizer,void *ctx) {
  if(backup_busy()){notice("Wait for backup transfer");return;}
  s_notice[0]=0;
  if(s_editing) { s_editing=false;redraw();return; }
  int row=field_row(s_screen,s_row);
  switch(s_screen) {
    case HOME:
      if(s_home==TRACKS+1)enter(SESSION);
      else if(s_home==TRACKS)enter(MIXER);
      else {s_track=s_home;enter(TRACK);}break;
    case TRACK:
      if(row==0) enter(GRID);
      else if(row==1) enter(SOUND);
      else if(row==2) enter(DETAIL);
      else if(row==3) {s_channel_from_track=true;enter(CHANNEL);}
      else {s_fx_from_track=true;enter(FX);}
      break;
    case GRID:storage_checkpoint(&s_song,&s_io);step()->velocity=step()->velocity?0:100;s_dirty=true;break;
    case SOUND:
      if(row==18)begin_edit();else if(row==10)enter(OSC_LIST);else if(row==11)enter(FM_MENU);else if(row==12)enter(LFO_LIST);else if(row==17)enter(ENGINE_SETTINGS);else if(row>=13)enter(row==16?PRESETS:(Screen)(AMP_ENV+row-13));else begin_edit();break;
    case OSC_LIST:if(row>=3)begin_edit();else{s_osc=row;enter(OSC_EDIT);}break;
    case FM_MENU:if(row>=2){s_operator=row-2;enter(FM_OP);}else begin_edit();break;
    case LFO_LIST:s_lfo=row;enter(LFO_EDIT);break;
    case VOICING:if(row==7)enter(CHORD_EDIT);else begin_edit();break;
    case DETAIL:if(row==6)enter(LOCKS);else begin_edit();break;
    case BACKUP:if(s_playing){notice("Stop before backup");break;}if(row)notice("Open phone app settings");else backup_export();break;
    case PRESETS:storage_checkpoint(&s_song,&s_io);if(row<factory_preset_count())factory_preset_apply(track(),row);else {int i=row-factory_preset_count();if(s_song.preset_mask&(1<<i))patch_set(track(),&s_song.presets[i]);else{patch_get(&s_song.presets[i],track());s_song.preset_mask|=1<<i;}}s_dirty=true;notice("Preset applied / user slot saved");break;
    case ARRANGE:if(row>=3){s_slot=row-3;enter(CHAIN_EDIT);}else begin_edit();break;
    case ENGINE_SETTINGS:if(track()->patch.instrument==INST_ARP || engine_parameter_count(track()->patch.instrument))begin_edit();break;
    case FX:if(row==11)enter(DRIVE_SETTINGS);else begin_edit();break;
    case DRIVE_SETTINGS:case AMP_ENV:case FILTER_ENV:case CHORD_EDIT:case LOCKS:case CHAIN_EDIT:case TRACK_EQ:case MASTER_EQ:case MASTER_COMP:case OSC_EDIT:case FM_OP:case LFO_EDIT:begin_edit();break;
    case MIXER:
      if(s_mixer_row==TRACKS)enter(MASTER);
      else {s_track=s_mixer_row;s_channel_from_track=false;enter(CHANNEL);}break;
    case MASTER:
      if(row==0)begin_edit();else enter(row==1?MASTER_EQ:MASTER_COMP);break;
    case CHANNEL:
      if(row==0)begin_edit();
      else if(row==1){storage_checkpoint(&s_song,&s_io);track()->muted=!track()->muted;s_dirty=true;}
      else if(row==2){s_solo=s_solo==s_track?-1:s_track;s_engine.solo=s_solo;}
      else if(row==3){s_fx_from_track=false;enter(FX);}
      else enter(TRACK_EQ);
      break;
    case SESSION:
      if(row==0) toggle_play();
      else if(row==5) {
        if(s_playing) notice("Save on stop (hold SELECT)"); else notice(save_song()?"All patterns saved":"Save failed - try again");
      } else if(row==7) {
        if(s_copy_to==s_pattern) notice("Choose a different destination");
        else if(s_playing) notice("Stop before copying a pattern");
        else {storage_checkpoint(&s_song,&s_io);s_song.patterns[s_copy_to]=s_song.patterns[s_pattern];s_dirty=true;notice("Pattern copied / not yet saved");}
      } else if(row==8) enter(HELP);
      else if(row==9)enter(ARRANGE);
      else if(row==10){if(s_playing)notice("Stop before Undo");else{bool ok=storage_undo(&s_song,&s_io);s_pattern=s_song.current;s_dirty|=ok;notice(ok?"Last edit undone":"No Undo available");}}
      else if(row==11)enter(BACKUP);
      else begin_edit();
      break;
    default:break;
  }
  redraw();
}
static void select_long(ClickRecognizerRef recognizer,void *ctx) { toggle_play(); }
static void details_long(ClickRecognizerRef recognizer,void *ctx) {
  if(backup_busy())return;
  if(s_screen==PRESETS && s_row>=factory_preset_count()){storage_checkpoint(&s_song,&s_io);int i=s_row-factory_preset_count();patch_get(&s_song.presets[i],track());s_song.preset_mask|=1<<i;s_dirty=true;notice("User preset overwritten");return;}
  if(s_screen==GRID) {s_notice[0]=0;enter(DETAIL);}
}
static void back_click(ClickRecognizerRef recognizer,void *ctx) {
  s_notice[0]=0;
  if(s_editing) {s_editing=false;redraw();return;}
  switch(s_screen) {
    case HOME:window_stack_pop(true);return;
    case TRACK:case SESSION:case MIXER:enter(HOME);break;
    case CHANNEL:enter(s_channel_from_track?TRACK:MIXER);if(s_channel_from_track)s_row=3;break;
    case DRIVE_SETTINGS:enter(FX);s_row=11;break;
    case FX:enter(s_fx_from_track?TRACK:CHANNEL);s_row=s_fx_from_track?4:3;break;
    case MASTER:enter(MIXER);break;
    case MASTER_EQ:enter(MASTER);s_row=1;break;
    case MASTER_COMP:enter(MASTER);s_row=2;break;
    case TRACK_EQ:enter(CHANNEL);s_row=4;break;
    case OSC_EDIT:enter(OSC_LIST);s_row=s_osc;break;
    case OSC_LIST:enter(SOUND);s_row=10;break;
    case FM_OP:enter(FM_MENU);s_row=s_operator+2;break;
    case FM_MENU:enter(SOUND);s_row=11;break;
    case LFO_EDIT:enter(LFO_LIST);s_row=s_lfo;break;
    case LFO_LIST:enter(SOUND);s_row=12;break;
    case GRID:case SOUND:enter(TRACK);break;
    case DETAIL:enter(GRID);break;
    case ENGINE_SETTINGS:enter(SOUND);s_row=17;break;
    case AMP_ENV:case FILTER_ENV:case VOICING:case PRESETS:enter(SOUND);break;
    case CHORD_EDIT:enter(VOICING);s_row=7;break;
    case LOCKS:enter(DETAIL);s_row=6;break;
    case CHAIN_EDIT:enter(ARRANGE);s_row=s_slot+3;break;
    case ARRANGE:case BACKUP:enter(SESSION);break;
    case HELP:enter(SESSION);s_row=8;break;
  }
  if(track()->patch.instrument==INST_CHORD){
    if(s_screen==SOUND && s_row>=9)--s_row;
    if(s_screen==VOICING && s_row>=5)--s_row;
    if(s_screen==DETAIL && s_row>=1)++s_row;
  }
  redraw();
}
static void clicks(void *ctx) {
  window_single_repeating_click_subscribe(BUTTON_ID_UP,175,direction);
  window_single_repeating_click_subscribe(BUTTON_ID_DOWN,175,direction);
  window_single_click_subscribe(BUTTON_ID_SELECT,select_click);
  window_single_click_subscribe(BUTTON_ID_BACK,back_click);
  window_long_click_subscribe(BUTTON_ID_SELECT,500,select_long,NULL);
  if(s_screen==GRID || s_screen==PRESETS) window_long_click_subscribe(BUTTON_ID_UP,650,details_long,NULL);
}
static void disappear(Window *window) {
  if(s_playing) stop_audio();
  else if(!save_song()) APP_LOG(APP_LOG_LEVEL_ERROR,"Save on exit failed");
}
static void load(Window *window) {
  Layer *root=window_get_root_layer(window);
  s_layer=layer_create(layer_get_bounds(root));
  if(!s_layer) {APP_LOG(APP_LOG_LEVEL_ERROR,"No drawing layer");return;}
  layer_set_update_proc(s_layer,draw);layer_add_child(root,s_layer);
}
static void unload(Window *window) {layer_destroy(s_layer);s_layer=NULL;}
static void backup_notice(const char *msg){if(s_playing)stop_audio();if(!strcmp(msg,"Backup restored / saved")){s_pattern=s_song.current;s_dirty=false;}notice(msg);}
static void init(void) {
  s_bg=GColorBlack;s_panel=GColorOxfordBlue;
  s_accent[0]=GColorCyan;s_accent[1]=GColorMintGreen;s_accent[2]=GColorLavenderIndigo;s_accent[3]=GColorOrange;
  s_accent[4]=GColorMelon;s_accent[5]=GColorYellow;s_accent[6]=GColorVividCerulean;s_accent[7]=GColorMagenta;
  storage_set_workspace(&s_audio.candidate);load_song();backup_init(&s_song,&s_store,&s_io,backup_notice);s_engine.queued=-1;s_engine.solo=-1;
  s_window=window_create();if(!s_window) return;
  window_set_background_color(s_window,s_bg);
  window_set_click_config_provider(s_window,clicks);
  window_set_window_handlers(s_window,(WindowHandlers){.load=load,.unload=unload,.disappear=disappear});
  speaker_set_finish_callback(speaker_finished,NULL);
  window_stack_push(s_window,true);
}
static void deinit(void) {
  backup_deinit();
  s_playing=false;cancel_audio_timer();speaker_set_finish_callback(NULL,NULL);speaker_stop();
  if(!save_song()) APP_LOG(APP_LOG_LEVEL_ERROR,"Save on shutdown failed");
  if(s_window) window_destroy(s_window);
}
int main(void) {init();app_event_loop();deinit();}
