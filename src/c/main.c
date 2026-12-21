/* Keep menu code compact without changing DSP compiler optimizations. */
#pragma GCC optimize ("no-inline-functions-called-once", "no-inline-small-functions")
#include <pebble.h>
#include "groove.h"
#include "storage.h"
#include "backup.h"
#include "editor.h"
#include "eq_editor.h"
#include "track_edit.h"
#include "ui_labels.h"
#include "ui_names.h"
#include "chord_banks_data.h"
#include "playback_clock.h"

/* All state is owned by the app task. Audio refills never sleep or wait. */
static Window *s_window;
static Layer *s_layer;
static AppTimer *s_audio_timer;
static Song s_song;
/* Import/Undo/load borrow the engine only while transport is stopped. */
static union { Engine engine;struct {Song candidate;uint8_t packed[SONG_PACKED_SIZE];} stopped; } s_audio;
_Static_assert(sizeof(s_audio.stopped)<=sizeof(Engine),"Stopped workspace fits engine");
#define s_engine s_audio.engine
static bool s_playing, s_editing, s_dirty,s_audition;
static uint8_t s_bank_style,s_pad;
static int s_track, s_step, s_row, s_home, s_pattern, s_copy_to = 1;
static int8_t s_solo = -1;
static SaveState s_store;
static int s_mixer_row;
static int s_osc,s_operator,s_lfo,s_slot;
static bool s_channel_from_track, s_fx_from_track, s_eq_from_track,s_detail_from_track;
static int s_demo,s_song_slot,s_slot_action;
enum { PCM_BLOCK_SAMPLES=256, AUDIO_PRIME_BYTES=12288 };
static int16_t s_pcm[PCM_BLOCK_SAMPLES*2];
static uint32_t s_pending, s_offset,s_prime_pending;
static uint32_t s_draw_time;
static uint8_t s_draw_state;
static PlaybackClock s_playback;
static uint32_t s_audio_queued,s_queue_clock,s_audio_wall_ms;
static uint32_t s_pump_count, s_zero_writes, s_max_pump_ms;
static uint32_t s_last_pump_end,s_max_gap_ms,s_max_render_ms,s_max_draw_ms;
static uint32_t s_render_total_ms,s_render_blocks,s_render_late,s_audio_starves,s_draw_total_ms,s_draw_count;
/* time_ms fraction is reliable across the SDK's separately updated seconds
   field. These per-callback measurements are bounded below one second. */
static uint32_t audio_clock_ms(void){return time_ms(NULL,NULL);}
static uint32_t audio_elapsed(uint32_t started){return (audio_clock_ms()+1000-started)%1000;}
static char s_notice[48];
typedef enum { HOME, TRACK, GRID, DETAIL, SOUND, SESSION, HELP, MIXER, CHANNEL, FX, MASTER, TRACK_EQ, MASTER_EQ, MASTER_COMP, OSC_LIST, OSC_EDIT, FM_MENU, FM_OP, LFO_LIST, LFO_EDIT, AMP_ENV, FILTER_ENV, VOICING, CHORD_EDIT, LOCKS, PRESETS, ARRANGE, CHAIN_EDIT, BACKUP, ENGINE_SETTINGS, DRIVE_SETTINGS, SCOPE, FILTER, EFFECT, DEMO, DEMO_LIST, SONG_SLOT_LIST, SONG_SLOT, SLOT_CONFIRM, RESET, BANK_STYLE, BANK_LIST, BANK_PADS } Screen;
static Screen s_screen;
static uint8_t s_output,s_touch_enabled,s_eco,s_expanded,s_pattern_sounds,s_phone_step,s_phone_pattern;
static bool s_phone_active,s_phone_pending,s_touch_tracking,s_touch_drag;
static uint32_t s_phone_session;static AppTimer *s_phone_timer;
static int8_t s_phone_scope[64];
static int8_t s_phone_queued=-1;
static GPoint s_touch_start;static int s_touch_field;
static Equalizer s_eq_touch_start;
static void touch_apply(void);
static void enter(Screen screen);
static void begin_edit(void);
static void select_click(ClickRecognizerRef recognizer,void *ctx);
static void phone_sync(void);
static void audition(void);
static bool playing(void){return s_playing||s_phone_active||s_phone_pending;}
static void phone_send(int op,int value){DictionaryIterator *it;if(app_message_outbox_begin(&it)!=APP_MSG_OK)return;dict_write_uint32(it,1,op);dict_write_uint32(it,2,s_phone_session);dict_write_uint32(it,3,value);dict_write_uint32(it,4,s_track);dict_write_uint32(it,7,s_solo+1);app_message_outbox_send();}
static void phone_heartbeat(void *ctx){(void)ctx;s_phone_timer=NULL;if(s_phone_active||s_phone_pending){phone_send(14,0);s_phone_timer=app_timer_register(2000,phone_heartbeat,NULL);}}
static void phone_stop(void){if(s_phone_active||s_phone_pending)phone_send(8,0);s_phone_active=s_phone_pending=false;s_phone_queued=-1;if(s_phone_timer){app_timer_cancel(s_phone_timer);s_phone_timer=NULL;}}
static void preferences_save(void){persist_write_int(900,0x50470000|s_touch_enabled|(s_output<<1)|(s_eco<<2)|(s_expanded<<3)|(s_pattern_sounds<<4));}

static void clicks(void *ctx);
static GColor s_bg, s_panel, s_accent[TRACKS];
static void redraw(void) { if (s_layer) layer_mark_dirty(s_layer); }
static void notice(const char *text) { snprintf(s_notice, sizeof(s_notice), "%s", text); redraw(); }
static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static void playback_sync(void){
 if(!s_playing||s_audition)return;
 uint32_t drained=audio_elapsed(s_queue_clock)*16,queued=s_audio_queued>drained?s_audio_queued-drained:0,heard;
 if(playback_cursor((uint32_t)s_engine.samples,s_pending/2,queued,s_playback.active,&heard))playback_hear(&s_playback,heard);
 if(s_playback.active && s_phone_queued==(s_playback.state>>4))s_phone_queued=-1;
}
static int active_pattern(void){return s_playing?(s_audition?s_engine.pattern:s_playback.state>>4):s_phone_active?s_phone_pattern:s_pattern;}
static int active_step(void){return s_playing?(s_audition?s_engine.step:s_playback.state&15):s_phone_active?s_phone_step:s_step;}
static int view_pattern(void){return s_screen==HOME?active_pattern():s_pattern;}
static void hold_section(void){int pattern=active_pattern();s_dirty|=s_song.current!=pattern;s_pattern=s_song.current=pattern;}
static void sound_edited(void){track_sound_edit(&s_song,s_pattern,s_track,s_pattern_sounds,NULL);}
static Track *track(void) { return &s_song.patterns[s_pattern].tracks[s_track]; }
static Step *step(void) { return &track()->steps[s_step]; }
static void note_name(uint8_t note, char *out, size_t size) {

  snprintf(out, size, "%s%d", ui_name(UI_NOTE_NAMES,note % 12), note / 12 - 1);
}

static int store_read(uint32_t key,void *bytes,size_t size,void *ctx) {return persist_read_data(key,bytes,size);}
static int store_write(uint32_t key,const void *bytes,size_t size,void *ctx) {return persist_write_data(key,bytes,size);}
static void store_remove(uint32_t key,void *ctx) {persist_delete(key);}
static const StorageIO s_io={store_read,store_write,store_remove,NULL};
static void load_song(void) {
  if(!storage_load(&s_store,&s_song,&s_io)){song_demo(&s_song);s_dirty=true;}
  if(s_store.upgrade_roles)song_upgrade_roles(&s_song);
  s_dirty|=s_store.migrated;s_pattern=s_song.current;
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
static const char *demo_name(int i){return ui_name(UI_DEMO_NAMES,i);}
static void loaded_song(void){s_pattern=s_song.current;s_solo=-1;s_dirty=true;s_home=0;enter(HOME);notice(save_song()?"Song loaded; hold SELECT":"Loaded; save pending");}
static bool playback_frame_due(void){
 if(!s_draw_time || active_pattern()!=((s_draw_state>>4)&3))return true;
 uint32_t interval=s_max_draw_ms*10;if(interval<100)interval=100;if(interval>300)interval=300;
 if(s_audio_wall_ms-s_draw_time<interval)return false;
 if(s_screen==HOME||s_screen==GRID)return s_playback.active && (s_playback.state|64)!=s_draw_state;
 return s_screen==MIXER||s_screen==SCOPE;
}
static void cancel_audio_timer(void) {
  if (s_audio_timer) { app_timer_cancel(s_audio_timer); s_audio_timer = NULL; }
}
static void stop_audio(void) {
  bool was_playing = s_playing;
  if(s_audition){s_audition=false;s_playing=false;cancel_audio_timer();speaker_stop();s_pending=s_offset=s_prime_pending=0;redraw();return;}
  if(was_playing){playback_sync();hold_section();}
  uint32_t wall=s_audio_wall_ms+audio_elapsed(s_queue_clock);
  s_playing = false; cancel_audio_timer(); speaker_stop(); s_pending = s_offset = s_prime_pending = 0;
  for(int t=0;t<TRACKS;++t)s_engine.arps[t].held=0;
  s_engine.queued = -1;
  s_song.current = s_pattern;
  if (was_playing) {
    APP_LOG(APP_LOG_LEVEL_INFO, "Audio stop: %lu samples / %lu ms, %lu pumps, %lu full, max %lu ms",
      (unsigned long)s_engine.samples, (unsigned long)wall, (unsigned long)s_pump_count,
      (unsigned long)s_zero_writes, (unsigned long)s_max_pump_ms);
    APP_LOG(APP_LOG_LEVEL_INFO,"Audio: avg %lu max %lu ms, late %lu/%lu, empty %lu, gap %lu draw %lu/%lu ms",
      (unsigned long)(s_render_blocks?s_render_total_ms/s_render_blocks:0),(unsigned long)s_max_render_ms,
      (unsigned long)s_render_late,(unsigned long)s_render_blocks,(unsigned long)s_audio_starves,(unsigned long)s_max_gap_ms,(unsigned long)(s_draw_count?s_draw_total_ms/s_draw_count:0),(unsigned long)s_max_draw_ms);
  }
  notice(save_song() ? "Stopped / saved" : "Save failed - try Save again");
}
static void speaker_finished(SpeakerFinishReason reason, void *ctx) {
  if (!s_playing) return;
  if(s_audition){stop_audio();return;}
  playback_sync();hold_section();s_playing = false; cancel_audio_timer(); s_pending = s_offset = s_prime_pending = 0;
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
  uint32_t written;
  if(s_prime_pending){
    /* Fill the kernel queue cheaply before asking the CPU for live music.
       A short silent lead-in provides reserve without another PCM buffer. */
    int16_t silence[PCM_BLOCK_SAMPLES/2]={0};
    uint32_t bytes=s_prime_pending<sizeof(silence)?s_prime_pending:sizeof(silence);
    written=speaker_stream_write((uint8_t *)silence,bytes);s_prime_pending-=written;
  }else{
    /* Reuse the complete prefill buffer. Tiny refills spend more time yielding
       and recover too slowly after a screen draw or scheduler stall. */
    if(!s_pending){
      uint32_t render_start=audio_clock_ms();
      int samples=ARRAY_LENGTH(s_pcm);
      engine_render(&s_engine,s_pcm,samples);
      uint32_t elapsed=audio_elapsed(render_start);
      if(elapsed>s_max_render_ms)s_max_render_ms=elapsed;
      s_render_total_ms+=elapsed;++s_render_blocks;
      if(elapsed>ARRAY_LENGTH(s_pcm)*1000/SAMPLE_RATE)++s_render_late;
      s_pending=samples*sizeof(s_pcm[0]);s_offset=0;
    }
    written=speaker_stream_write((uint8_t *)s_pcm+s_offset,s_pending);
    s_offset+=written;s_pending-=written;
  }
  if(!written){++s_zero_writes;}
  /* Track submitted PCM against elapsed playback time. Generated samples
     alone are not a buffer cushion when rendering falls behind real time. */
  uint32_t now=audio_clock_ms(),consumed=((now+1000-s_queue_clock)%1000)*16;
  s_audio_wall_ms+=consumed/16;s_queue_clock=now;
  if(!s_prime_pending&&s_audio_wall_ms>384&&consumed>s_audio_queued)++s_audio_starves;
  s_audio_queued=(s_audio_queued>consumed?s_audio_queued-consumed:0)+written/2;
  playback_sync();
  if(s_engine.finished){bool preview=s_audition;stop_audio();if(!preview)notice("Arrangement finished / saved");return;}
  ++s_pump_count;
  uint32_t elapsed=audio_elapsed(started);
  if(s_pump_count==1)APP_LOG(APP_LOG_LEVEL_INFO,"Priming stream; 32ms refills");
  else if (elapsed > s_max_pump_ms) s_max_pump_ms = elapsed;
  /* Budget a slow frame plus the next refill and a scheduler delay. */
  if (!s_prime_pending && s_audio_queued>=1536 &&
      playback_frame_due()) { s_draw_time=s_audio_wall_ms;s_draw_state=s_playback.state|(s_playback.active?64:0);redraw(); }
  s_last_pump_end=audio_clock_ms();
  if (s_playing) s_audio_timer = app_timer_register(written?1:5, audio_pump, NULL);
}
static void toggle_play(void) {
  if(s_phone_active||s_phone_pending){if(s_phone_active)hold_section();phone_stop();notice(save_song()?"Phone stopped / saved":"Save failed");return;}
  if(backup_busy()){notice("Wait for backup transfer");return;}
  if (s_playing) { stop_audio(); return; }
  if(s_output){s_phone_session++;APP_LOG(APP_LOG_LEVEL_INFO,"Phone session: %lu",(unsigned long)s_phone_session);s_phone_pending=true;s_phone_queued=-1;s_phone_pattern=s_song.arrangement.mode?s_song.arrangement.slots[0].pattern:s_pattern;phone_send(7,s_pattern);phone_heartbeat(NULL);notice("Open phone player / enable audio");return;}
  /* Prepare one complete 32ms speaker refill before starting its clock.
     Cold engine setup must not consume the first hardware audio deadline. */
  s_song.current=s_pattern;engine_start(&s_engine,&s_song);if(s_audition)engine_audition(&s_engine,s_track,s_step,s_pattern);s_engine.eco=s_eco;s_engine.solo=s_audition?s_track:s_solo;s_engine.scope_track=s_screen==SCOPE?s_track:-1;
  playback_reset(&s_playback,s_engine.pattern);s_engine.playback=s_audition?NULL:&s_playback;s_phone_queued=-1;
  engine_render(&s_engine,s_pcm,ARRAY_LENGTH(s_pcm));
  if (!speaker_stream_open(SpeakerPcmFormat_16kHz_16bit, s_song.volume)) {
    notice("Speaker busy / unavailable"); return;
  }
  s_playing = true;s_pending=sizeof(s_pcm);s_offset=0;s_prime_pending=s_audition?4096:AUDIO_PRIME_BYTES;
  s_pump_count = s_zero_writes = s_max_pump_ms = 0;
  s_last_pump_end=s_max_gap_ms=s_max_render_ms=s_max_draw_ms=0;
  s_render_total_ms=s_render_blocks=s_render_late=s_audio_starves=s_draw_total_ms=s_draw_count=0;
  s_draw_time = 0;s_audio_queued=0;s_audio_wall_ms=0;s_queue_clock=audio_clock_ms();
  s_notice[0] = 0;
  APP_LOG(APP_LOG_LEVEL_INFO, "Audio start: v%s 16k mono, Eco %u, heap %lu", GROOVE_RELEASE,(unsigned)s_eco, (unsigned long)heap_bytes_free());
  audio_pump(NULL); /* First playback draw waits for a cushion of queued PCM. */
}
static void audition(void){
 if(s_audition)stop_audio();
 if(playing()||s_output)return;
 s_audition=true;toggle_play();if(!s_playing)s_audition=false;
}
static void bank_label(int bank,int key,char *out,size_t size){
 if(!size)return;
 uint8_t raw[24];resource_load_byte_range(resource_get_handle(RESOURCE_ID_CHORD_BANKS),((bank-1)*12+key)*29+5,raw,24);snprintf(out,size,"%s",(char *)raw);
}
static void style_label(int style,char *out,size_t size){
 uint8_t raw[24];resource_load_byte_range(resource_get_handle(RESOURCE_ID_CHORD_BANKS),1200*29+style*24,raw,24);snprintf(out,size,"%s",(char *)raw);
}
static void bank_assign(void){
 if(!storage_checkpoint(&s_song,&s_io)){notice("Undo snapshot failed");return;}
 step()->note=60+s_pad;if(!step()->velocity)step()->velocity=100;s_dirty=true;phone_sync();audition();
}
static void choose_pattern(int pattern) {
  s_pattern = clamp(pattern, 0, PATTERNS - 1); s_dirty = true;
  if (s_playing){engine_queue(&s_engine,s_pattern);s_phone_queued=s_pattern==active_pattern()?-1:s_pattern;}
  else if(s_phone_active){s_phone_queued=s_pattern==s_phone_pattern?-1:s_pattern;phone_send(9,s_pattern);s_song.current=s_pattern;}
  else s_song.current = s_pattern;
}

static void text(GContext *ctx, const char *value, int x, int y, int w, int h, const char *font, GColor color) {
  if(!value[0])return;
  graphics_context_set_text_color(ctx, color);
  graphics_draw_text(ctx, value, fonts_get_system_font(font), GRect(x,y,w,h),
    GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}
static void fill(GContext *ctx, GRect r, GColor color, int radius) {
  graphics_context_set_fill_color(ctx, color); graphics_fill_rect(ctx,r,radius,GCornersAll);
}
static void footer(GContext *ctx,int w,int h,const char *first,const char *second){
  fill(ctx,GRect(0,h-14,w,14),s_panel,0);
  text(ctx,s_notice[0]?s_notice:first[0]?first:second,6,h-15,w-12,15,FONT_KEY_GOTHIC_09,GColorWhite);
}
static void header(GContext *ctx,int w,const char *title,GColor color){
  text(ctx,title,6,1,w-76,27,FONT_KEY_GOTHIC_18_BOLD,color);
  char pattern[8];int queued=s_playing?s_phone_queued:-1;
  if(queued>=0)snprintf(pattern,sizeof(pattern),"A%d>%d",active_pattern()+1,queued+1);
  else if(s_phone_active&&s_phone_queued>=0)snprintf(pattern,sizeof(pattern),"A%d>%d",s_phone_pattern+1,s_phone_queued+1);
  else snprintf(pattern,sizeof(pattern),"A%d",view_pattern()+1);
  bool compact_pattern=queued>=0||(s_phone_active&&s_phone_queued>=0);
  text(ctx,pattern,w-61,compact_pattern?5:2,34,24,compact_pattern?FONT_KEY_GOTHIC_14_BOLD:FONT_KEY_GOTHIC_18_BOLD,GColorLightGray);
  GColor status=s_phone_pending?GColorYellow:playing()?GColorMintGreen:GColorLightGray;
  graphics_context_set_stroke_color(ctx,status);graphics_context_set_stroke_width(ctx,1);
  if(s_phone_pending){graphics_draw_circle(ctx,GPoint(w-13,14),6);graphics_draw_line(ctx,GPoint(w-13,14),GPoint(w-13,10));graphics_draw_line(ctx,GPoint(w-13,14),GPoint(w-10,16));}
  else if(playing()){for(int x=0;x<=12;++x)graphics_draw_line(ctx,GPoint(w-19+x,8+x/2),GPoint(w-19+x,20-x/2));}
  else fill(ctx,GRect(w-18,8,12,12),status,0);
  if(s_playing&&speaker_is_muted()){graphics_context_set_stroke_color(ctx,GColorRed);graphics_draw_line(ctx,GPoint(w-19,20),GPoint(w-7,8));}
}
static void engine_icon(GContext *ctx,int engine,int x,int y,GColor color){
 graphics_context_set_stroke_color(ctx,color);graphics_context_set_stroke_width(ctx,1);
 if(engine<3||engine==INST_TOM||engine==INST_PERC){graphics_draw_circle(ctx,GPoint(x+6,y+6),5);graphics_draw_line(ctx,GPoint(x,y+2),GPoint(x+11,y+9));}
 else if(engine==INST_ARP){for(int i=0;i<4;++i)graphics_draw_line(ctx,GPoint(x+i*3,y+11),GPoint(x+i*3,y+9-i*3));}
 else if(engine==INST_FM||engine==INST_FM4){graphics_draw_circle(ctx,GPoint(x+2,y+3),2);graphics_draw_circle(ctx,GPoint(x+9,y+9),2);graphics_draw_line(ctx,GPoint(x+3,y+4),GPoint(x+8,y+8));}
 else if(engine==INST_ANALOG3){for(int i=0;i<3;++i){graphics_draw_line(ctx,GPoint(x+i*4,y+10),GPoint(x+i*4+3,y+2));graphics_draw_line(ctx,GPoint(x+i*4+3,y+2),GPoint(x+i*4+3,y+10));}}
 else if(engine==INST_WAVETABLE){for(int i=0;i<3;++i){int row=y+i*4;graphics_draw_line(ctx,GPoint(x,row+2),GPoint(x+3,row));graphics_draw_line(ctx,GPoint(x+3,row),GPoint(x+8,row+3));graphics_draw_line(ctx,GPoint(x+8,row+3),GPoint(x+12,row+1));}}
 else if(engine==INST_PLUCK){graphics_draw_line(ctx,GPoint(x,y+6),GPoint(x+4,y+2));graphics_draw_line(ctx,GPoint(x+4,y+2),GPoint(x+8,y+10));graphics_draw_line(ctx,GPoint(x+8,y+10),GPoint(x+12,y+6));}
 else{int rows=engine==INST_CHORD?2:1;for(int r=0;r<rows;++r){graphics_draw_line(ctx,GPoint(x,y+6+r*4),GPoint(x+3,y+1+r*4));graphics_draw_line(ctx,GPoint(x+3,y+1+r*4),GPoint(x+8,y+10+r*2));graphics_draw_line(ctx,GPoint(x+8,y+10+r*2),GPoint(x+12,y+6+r*4));}}
}
static EditorList track_layout(int selected){return editor_list(selected,32,s_expanded?45:20,212);}
static EditorList menu_layout(void){bool wave=s_screen==OSC_EDIT;return editor_list(s_row,wave?68:32,s_expanded?45:wave?28:22,212);}
static EditorList eq_layout(void){return editor_list(s_row,110,s_expanded?34:17,212);}
static EditorList env_layout(void){return editor_list(s_row,128,s_expanded?40:17,213);}
static void scroll_bar(GContext *ctx,int w,EditorList list,int total){if(total<=list.visible)return;int height=list.height*list.visible;fill(ctx,GRect(w-4,list.start,2,height),GColorDarkGray,0);fill(ctx,GRect(w-4,list.start+list.first*height/total,2,list.visible*height/total),GColorCyan,0);}
static void home_draw(GContext *ctx, int w, int h) {
  header(ctx,w,"PebbleGroove",GColorWhite);
  EditorList list=track_layout(s_home);
  uint32_t label_data[48];resource_load_byte_range(resource_get_handle(RESOURCE_ID_TRACK_LABELS),0,(uint8_t *)label_data,190);
  GBitmap *label_bitmap=gbitmap_create_with_data((uint8_t *)label_data);
  for(int row=list.first;row<=TRACKS&&row<list.first+list.visible;++row){
    int top=32+(row-list.first)*list.height,y=top+(list.height-20)/2;if(s_home==row)fill(ctx,GRect(5,top,w-10,list.height-1),s_panel,2);
    if(row==TRACKS){
      graphics_context_set_stroke_color(ctx,s_home==row?GColorCyan:GColorWhite);graphics_context_set_stroke_width(ctx,1);
      GPoint center=GPoint(16,y+9);graphics_draw_circle(ctx,center,4);graphics_draw_circle(ctx,center,1);
      for(int k=0;k<8;++k){int dx=k==0||k==4?0:k<4?1:-1,dy=k==2||k==6?0:k<2||k==7?-1:1;graphics_draw_line(ctx,GPoint(center.x+dx*5,center.y+dy*5),GPoint(center.x+dx*6,center.y+dy*6));}
      text(ctx,"SESSION",28,y-3,w-40,22,FONT_KEY_GOTHIC_18_BOLD,s_home==row?GColorCyan:GColorWhite);continue;}
    int pattern=view_pattern();Track *tr=&s_song.patterns[pattern].tracks[row];fill(ctx,GRect(5,s_expanded?top+5:y+3,2,s_expanded?34:14),s_accent[row],0);
    engine_icon(ctx,tr->patch.instrument,10,s_expanded?top+5:y+3,s_accent[row]);
    if(label_bitmap){resource_load_byte_range(resource_get_handle(RESOURCE_ID_TRACK_LABELS),row*190,(uint8_t *)label_data,190);gbitmap_get_palette(label_bitmap)[1]=s_home==row?s_accent[row]:GColorWhite;graphics_context_set_compositing_mode(ctx,GCompOpSet);graphics_draw_bitmap_in_rect(ctx,label_bitmap,GRect(26,s_expanded?top+1:y-3,61,22));}
    else{char name[16];snprintf(name,sizeof(name),"%d %s",row+1,track_name(row));text(ctx,name,26,s_expanded?top+1:y-3,s_expanded?w-60:61,22,FONT_KEY_GOTHIC_18_BOLD,s_home==row?s_accent[row]:GColorWhite);}
    text(ctx,tr->muted?"M":s_solo==row?"S":"",s_expanded?w-24:87,s_expanded?top+7:y+2,11,14,FONT_KEY_GOTHIC_09,GColorYellow);
    for(int n=0;n<STEPS;++n){int x=s_expanded?10+n*11+n/4:100+n*6,step_y=s_expanded?top+27:y+8;fill(ctx,GRect(x,step_y,s_expanded?9:4,s_expanded?11:5),tr->steps[n].velocity?s_accent[row]:GColorDarkGray,0);
      if((s_playing&&!s_audition&&s_playback.active&&active_pattern()==pattern&&active_step()==n)||(s_phone_active&&s_phone_pattern==pattern&&s_phone_step==n)){graphics_context_set_stroke_color(ctx,GColorWhite);graphics_draw_rect(ctx,GRect(x-1,step_y-2,s_expanded?11:6,s_expanded?15:9));}}
  }
  if(label_bitmap)gbitmap_destroy(label_bitmap);
  scroll_bar(ctx,w,list,TRACKS+1);
  footer(ctx,w,h,"SELECT open / UP-DOWN track","Hold SELECT: play / stop");
}
static void mixer_draw(GContext *ctx,int w,int h) {
  header(ctx,w,"MIXER",GColorCyan);
  EditorList list=track_layout(s_mixer_row);
  for(int t=list.first;t<=TRACKS&&t<list.first+list.visible;++t) {
    int top=32+(t-list.first)*list.height,y=top+(list.height-20)/2;
    bool master=t==TRACKS;
    Track *tr=master?NULL:&s_song.patterns[s_pattern].tracks[t];
    int level=master?s_song.master.level:tr->patch.level;
    int meter=master?s_engine.master_meter:s_engine.meters[t];
    GColor accent=master?GColorCyan:s_accent[t];
    if(s_mixer_row==t)fill(ctx,GRect(5,top,w-13,list.height-1),s_panel,2);
    char name[20],value[8],flags[8];if(master)snprintf(name,sizeof(name),"MASTER");else snprintf(name,sizeof(name),"%d %s",t+1,track_name(t));
    snprintf(value,sizeof(value),"%d",level);snprintf(flags,sizeof(flags),"%s%s",!master&&tr->muted?"M":"",!master&&s_solo==t?"S":"");
    text(ctx,name,10,y-3,75,22,FONT_KEY_GOTHIC_18_BOLD,accent);
    fill(ctx,GRect(88,y+9,35,4),GColorDarkGray,0);
    fill(ctx,GRect(88,y+9,level*35/100,4),!master&&tr->muted?GColorLightGray:accent,0);
    if(s_playing)fill(ctx,GRect(88,y+16,meter*35/32767,2),GColorWhite,0);
    text(ctx,value,130,y,28,20,FONT_KEY_GOTHIC_14_BOLD,GColorWhite);
    text(ctx,flags,164,y,22,20,FONT_KEY_GOTHIC_14_BOLD,GColorYellow);
  }
  scroll_bar(ctx,w,list,TRACKS+1);
  footer(ctx,w,h,"SELECT channel / Master","Hold SELECT: play / stop");
}
static void grid_draw(GContext *ctx,int w,int h) {
  char title[32]; snprintf(title,sizeof(title),"%d %s / STEPS",s_track+1,track_name(s_track));
  header(ctx,w,title,s_accent[s_track]);
  for (int n=0;n<STEPS;++n) {
    int x=8+(n%4)*47,y=34+(n/4)*43; Step *st=&track()->steps[n];
    fill(ctx,GRect(x,y,43,39),st->velocity?s_accent[s_track]:s_panel,3);
    if (n==s_step) {
      graphics_context_set_stroke_color(ctx,GColorWhite);
      graphics_context_set_stroke_width(ctx,2); graphics_draw_round_rect(ctx,GRect(x-2,y-2,47,43),4);
      graphics_context_set_stroke_width(ctx,1);
    }
    char label[16],note[24]; if(track()->timbre.bank)bank_label(track()->timbre.bank,st->note%12,note,sizeof(note));else note_name(st->note,note,sizeof(note));
    snprintf(label,sizeof(label),"%02d",n+1);
    text(ctx,label,x+3,y+1,37,14,FONT_KEY_GOTHIC_09,st->velocity?GColorBlack:GColorWhite);
    text(ctx,st->velocity?note:"--",x+3,y+11,37,24,track()->timbre.bank?FONT_KEY_GOTHIC_14_BOLD:FONT_KEY_GOTHIC_18_BOLD,st->velocity?GColorBlack:GColorWhite);
    if (st->cutoff) fill(ctx,GRect(x+35,y+3,5,5),GColorBlack,0);
    if (s_playing && !s_audition && s_playback.active && active_pattern()==s_pattern && active_step()==n) fill(ctx,GRect(x+3,y+36,32,2),GColorWhite,0);
  }
  footer(ctx,w,h,track()->timbre.bank?(s_touch_enabled?"Tap chord / swipe patterns":"SELECT hit / hold UP: chords"):(s_touch_enabled?"Tap hit / swipe patterns":"SELECT hit / hold UP: details"),"Hold SELECT: play / stop");
}
/* Sound menu layout uses stable field IDs; chord quality stays in note
   editing for the dedicated Chords instrument. */
static bool eq_screen(void){return s_screen==TRACK_EQ||s_screen==MASTER_EQ;}
static Equalizer *current_eq(void){return s_screen==MASTER_EQ?&s_song.master.eq:&track()->eq;}
static int eq_field(int row){static const uint8_t fields[]={0,3,1,4,2,5,6};return fields[row];}
static uint8_t s_effect;
static int effect_field(int row){static const uint8_t start[]={0,3,6,8};return start[s_effect]+row;}
static const uint8_t sound_fields[]={0,2,17,23,12,13,16,15,9};
static uint8_t engine_instrument(void){return track()->patch.instrument==INST_ARP?arp_source_instrument(track()->arp.source):track()->patch.instrument;}
static int engine_field(int row){
  uint8_t i=engine_instrument();
  if(i==INST_ANALOG3)return 20; /* Oscillators */
  if(i==INST_FM4)return row?21:7; /* Operators / FM amount */
  if(i==INST_FM)return row?8:7;
  if(i==INST_PERC || i<3 || i==INST_TOM)return 22;
  return 1; /* Synth / Chords waveform */
}
static uint8_t perc_model(void){uint8_t i=track()->patch.instrument;return i==INST_KICK?2:i==INST_SNARE?3:i==INST_HAT?4:i==INST_TOM?1:track()->timbre.perc;}
static int engine_rows(void){uint8_t i=engine_instrument();int n=engine_parameter_count(i);return (track()->patch.instrument==INST_ARP?6:0)+(n?n:i==INST_FM4||i==INST_FM?2:1);}
static int field_row(Screen screen,int row){
  if(screen==SESSION){static const uint8_t fields[]={15,9,10,0,1,2,3,4,5,17,6,7,8,11,12,16,18,19,13,14,20};return fields[row];}
  if(screen==TRACK){static const uint8_t fields[]={0,1,3,4,5,6,7,2};return fields[row+(row==6 && track()->patch.instrument!=INST_CHORD && track()->patch.instrument!=INST_ARP)];}
  if(screen==SOUND)return sound_fields[row];
  if(screen==EFFECT)return effect_field(row);
  if(screen==FILTER){static const uint8_t fields[]={5,6,18,14};return fields[row];}
  if(track()->patch.instrument!=INST_CHORD)return row;
  if(screen==VOICING && row>=5)return row+1;
  if(screen==DETAIL){if(row==1)return 7;if(row>1)return row-1;}
  return row;
}
static int sound_row(int field){for(unsigned i=0;i<sizeof(sound_fields);++i)if(sound_fields[i]==field)return i;return 0;}
static int row_count(void) {
  switch(s_screen) { case BANK_STYLE:return CHORD_STYLE_COUNT+1;case BANK_LIST:return bank_ranges[s_bank_style][1];case BANK_PADS:return 12;case TRACK:return (track()->patch.instrument==INST_CHORD||track()->patch.instrument==INST_ARP)?8:7; case DETAIL:return track()->patch.instrument==INST_CHORD?8:7; case SOUND:return track()->patch.instrument==INST_CHORD?8:9;case FILTER:return 4;
    case HELP:return 11;case SESSION:return 21;case DEMO_LIST:return 3;case SONG_SLOT_LIST:return SONG_SLOTS;case SONG_SLOT:case SLOT_CONFIRM:case DEMO:case RESET:return 2;case AMP_ENV:case FILTER_ENV:return 5;case VOICING:return track()->patch.instrument==INST_CHORD?7:8;case CHORD_EDIT:return 9;case LOCKS:return LOCK_COUNT*2;case PRESETS:return factory_preset_count()+USER_PRESETS;case ENGINE_SETTINGS:return engine_rows();case ARRANGE:return 3+CHAIN_SLOTS;case CHAIN_EDIT:return 2;case BACKUP:return 2; case MIXER:return TRACKS+1;case CHANNEL:return 5;case FX:return 5;case EFFECT:return s_effect==2?2:3;case DRIVE_SETTINGS:return 4;
    case TRACK_EQ:case MASTER_EQ:return 11;case MASTER:case MASTER_COMP:case FM_OP:return 3;
    case OSC_LIST:return 5;
    case OSC_EDIT:return 5;case FM_MENU:case LFO_EDIT:return 6;case LFO_LIST:return 2;default:return 0; }
}
static void ui_label(int group,int row,char *label,size_t size){
 if(!size)return;
 size_t count=size<24?size-1:23;
 resource_load_byte_range(resource_get_handle(RESOURCE_ID_UI_LABELS),(UI_LABEL_OFFSETS[group]+row)*24,(uint8_t *)label,count);label[count]=0;
}
static void sound_row_text(int row,char *label,size_t lsize,char *value,size_t vsize){
    Patch *v=&track()->patch; if(row<19)ui_label(10,row,label,lsize);else label[0]=0;
    if(row==1 && engine_instrument()==INST_ANALOG3)snprintf(label,lsize,"Osc1 wave");
    if(row==8 && engine_instrument()==INST_FM4)snprintf(label,lsize,"Op2 ratio");
    if(row==23){snprintf(label,lsize,"Filter");snprintf(value,vsize,">");return;}
    if(row==20 || row==21 || row==22){snprintf(label,lsize,"%s",row==20?"Oscillators":row==21?"FM operators":"Drum model");if(row==22){snprintf(value,vsize,"%s",ui_name(UI_DRUM_NAMES,perc_model()));}else snprintf(value,vsize,">");return;}
    switch(row) {
      case 0:snprintf(value,vsize,"%s",instrument_name(v->instrument));break;
      case 1:snprintf(value,vsize,"%s",wave_name(engine_instrument()==INST_ANALOG3?track()->synth.oscillators[0].wave:v->wave));break;
      case 2:snprintf(value,vsize,"%+d st",v->tune);break;
      case 3:snprintf(value,vsize,"%d ms",1+v->attack*4);break;
      case 4:snprintf(value,vsize,"%d ms",10+v->decay*10);break;
      case 5:snprintf(value,vsize,"%d",v->cutoff);break;
      case 6:snprintf(value,vsize,"%d",v->resonance);break;
      case 7:snprintf(value,vsize,"%d",v->fm);break;
      case 8:{int ratio=engine_instrument()==INST_FM4?track()->synth.operators[1].ratio:v->ratio;if(ratio)snprintf(value,vsize,"%d:1",ratio);else snprintf(value,vsize,"0.5:1");break;}
      case 9:snprintf(value,vsize,"%s",chord_name(v->chord));break;
      case 18:snprintf(value,vsize,"%s",filter_name(track()->timbre.filter));break;
      default:snprintf(value,vsize,">");break;
    }
}
static void row_text(int row,char *label,size_t lsize,char *value,size_t vsize) {
  row=field_row(s_screen,row);
  label[0]=value[0]=0;
    if(s_screen==BANK_STYLE){if(!row)snprintf(label,lsize,"Free chords / Off");else style_label(row-1,label,lsize);snprintf(value,vsize,">");return;}
  if(s_screen==BANK_LIST){snprintf(label,lsize,"Bank %d",row+1);bank_label(bank_ranges[s_bank_style][0]+row,0,value,vsize);return;}
  if(s_screen==TRACK && row==7){snprintf(label,lsize,"Chord banks");snprintf(value,vsize,"%s",track()->timbre.bank?"On >":"Off >");return;}

  if(s_screen==TRACK) {
    ui_label(9,row,label,lsize);
    if(row==2)snprintf(value,vsize,"%02d",s_step+1);else snprintf(value,vsize,">");
  } else if(s_screen==CHANNEL) {
    ui_label(8,row,label,lsize);
    if(row==0)snprintf(value,vsize,"%d%%",track()->patch.level);
    if(row==1)snprintf(value,vsize,"%s",track()->muted?"On":"Off");
    if(row==2)snprintf(value,vsize,"%s",s_solo==s_track?"On":"Off");
    if(row>=3)snprintf(value,vsize,">");
  } else if(s_screen==MASTER) {
    ui_label(7,row,label,lsize);
    if(row==0)snprintf(value,vsize,"%d%%",s_song.master.level);else snprintf(value,vsize,">");
  } else if(s_screen==TRACK_EQ || s_screen==MASTER_EQ) {
    ui_label(11,row,label,lsize);const int8_t *bands=(const int8_t *)current_eq();
    if(row>=7)snprintf(value,vsize,"%u Hz",equalizer_frequency(current_eq(),row-7));else if(row==6)snprintf(value,vsize,"%s",bands[6]?"On":"Off");else snprintf(value,vsize,"%+d dB",bands[eq_field(row)]);
  } else if(s_screen==MASTER_COMP) {
    ui_label(6,row,label,lsize);
    const uint8_t *fields=(const uint8_t *)&s_song.master.compressor;
    if(row==2)snprintf(value,vsize,"%d.%02dx",(100+fields[row]*3)/100,(100+fields[row]*3)%100);
    else snprintf(value,vsize,"%d%%",fields[row]);
  } else if(s_screen==DRIVE_SETTINGS){ui_label(12,row,label,lsize);const uint8_t *v=(const uint8_t *)&track()->drive;if(row==0)snprintf(value,vsize,"%s",drive_type_name(v[0]));else snprintf(value,vsize,"%d%%",v[row]);
  } else if(s_screen==FX){ui_label(13,row,label,lsize);snprintf(value,vsize,">");
  } else if(s_screen==EFFECT) {
    Effects *fx=&track()->fx;const uint8_t *fields=(const uint8_t *)fx;
    ui_label(5,row,label,lsize);
    if(row==1)snprintf(value,vsize,"%d.%02d Hz",(10+fx->chorus_rate)/100,(10+fx->chorus_rate)%100);
    else if(row==4)snprintf(value,vsize,"%d ms",fx->delay_time*10);
    else if(row==10)snprintf(value,vsize,"%d.%02dx",(100+fx->makeup*3)/100,(100+fx->makeup*3)%100);
    else snprintf(value,vsize,"%d%%",fields[row]);
  } else if(s_screen==DETAIL) {
    if(row==7){snprintf(label,lsize,"Chord / bank");if(track()->timbre.bank)bank_label(track()->timbre.bank,step()->note%12,value,vsize);else snprintf(value,vsize,"%s",chord_name(track()->patch.chord));return;}
    ui_label(4,row,label,lsize);
    if(row==0){if(track()->timbre.bank)snprintf(label,lsize,"Pad / octave");note_name(step()->note,value,vsize);}
    if(row==1) snprintf(value,vsize,"%s",step()->velocity?"On":"Off");
    if(row==2) snprintf(value,vsize,"%d",step()->velocity);
    if(row==3) { if(step()->cutoff) snprintf(value,vsize,"%d",step()->cutoff); else snprintf(value,vsize,"Off"); }
    if(row==4)snprintf(value,vsize,"%d%%",step()->gate?step()->gate:100);
    if(row==5)snprintf(value,vsize,"%s",step()->tie?"On":"Off");
    if(row==6)snprintf(value,vsize,">");
  } else if(s_screen==AMP_ENV || s_screen==FILTER_ENV){
    Workflow *f=&track()->workflow;snprintf(label,lsize,"%s",s_screen==AMP_ENV?ui_name(UI_AMP_NAMES,row):ui_name(UI_ENV_NAMES,row));
    if(s_screen==AMP_ENV){if(row==0)snprintf(value,vsize,"%s",f->amp_mode?"ADSR":"One shot");else if(row==1)snprintf(value,vsize,"%d ms",1+track()->patch.attack*4);else if(row==2)snprintf(value,vsize,"%d ms",10+track()->patch.decay*10);else snprintf(value,vsize,row==3?"%d%%":"%d ms",row==3?f->sustain:f->release*20);}
    else {int v[]={f->filter_amount,1+f->filter_attack*4,10+f->filter_decay*10,f->filter_sustain,f->filter_release*20};snprintf(value,vsize,row==0?"%+d%%":row==3?"%d%%":"%d ms",v[row]);}
  } else if(s_screen==VOICING){
    Workflow *f=&track()->workflow;ui_label(14,row,label,lsize);

    if(row==0)snprintf(value,vsize,"%s",ui_name(UI_VOICE_NAMES,f->voice_mode));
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
    int l=row/2;snprintf(label,lsize,"%s%s",ui_name(UI_LOCK_NAMES,l),row%2?"":" on");if(row%2)snprintf(value,vsize,l==LOCK_PITCH?"%+d st":"%d",step()->locks[l]);else snprintf(value,vsize,"%s",step()->lock_mask&(1<<l)?"On":"Off");
  } else if(s_screen==ENGINE_SETTINGS){
    uint8_t instrument=engine_instrument();
    if(track()->patch.instrument==INST_ARP && row<6){ui_label(15,row,label,lsize);Arpeggiator *a=&track()->arp;
      if(row==0)snprintf(value,vsize,"%s",arp_source_name(a->source));else if(row==1)snprintf(value,vsize,"%s",arp_rate_name(a->rate));else if(row==2)snprintf(value,vsize,"%s",arp_direction_name(a->direction));else if(row==3)snprintf(value,vsize,"%d",a->octaves);else if(row==4)snprintf(value,vsize,"%d%%",a->gate);else snprintf(value,vsize,"%s",a->latch?"On":"Off");}
    else{
      if(track()->patch.instrument==INST_ARP)row-=6;
      if(!engine_parameter_count(instrument)){sound_row_text(engine_field(row),label,lsize,value,vsize);return;}
      snprintf(label,lsize,"%s",engine_parameter_name(instrument,row));int n=engine_parameter_get(&track()->synth,instrument,row);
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
    snprintf(value,vsize,"%s %d%%",ui_name(UI_SHORT_WAVES,o->wave),o->level);
  } else if(s_screen==OSC_EDIT) {
    ui_label(3,row,label,lsize);const AnalogOsc *o=&track()->synth.oscillators[s_osc];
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
    ui_label(2,row,label,lsize);const FmOperator *o=&track()->synth.operators[s_operator];
    if(row==0){if(o->ratio)snprintf(value,vsize,"%d:1",o->ratio);else snprintf(value,vsize,"0.5:1");}
    if(row==1)snprintf(value,vsize,"%d%%",o->level);
    if(row==2){if(o->decay==100)snprintf(value,vsize,"Amp env");else snprintf(value,vsize,"%d ms",10+o->decay*10);}
  } else if(s_screen==LFO_LIST) {
    snprintf(label,lsize,"LFO %d",row+1);const Lfo *o=&track()->synth.lfos[row];snprintf(value,vsize,"%s",lfo_target_name(o->depth?o->target:LFO_OFF));
  } else if(s_screen==LFO_EDIT) {
    ui_label(1,row,label,lsize);const Lfo *o=&track()->synth.lfos[s_lfo];
    if(row==0){if(o->sync)snprintf(value,vsize,"%s",lfo_sync_name(o->sync));else snprintf(value,vsize,"%d.%d Hz",o->rate/10,o->rate%10);}
    if(row==1)snprintf(value,vsize,"%s",lfo_shape_name(o->shape));
    if(row==2)snprintf(value,vsize,"%d%%",o->depth);
    if(row==3)snprintf(value,vsize,"%s",lfo_target_name(o->target));
    if(row==4)snprintf(value,vsize,"%s",lfo_sync_name(o->sync));
    if(row==5)snprintf(value,vsize,"%s",o->retrigger?"On":"Off");
  } else if(s_screen==SOUND || s_screen==FILTER) {
    sound_row_text(row,label,lsize,value,vsize);
  } else if(s_screen==DEMO_LIST){snprintf(label,lsize,"%s",demo_name(row));snprintf(value,vsize,"%s",ui_name(UI_DEMO_KINDS,row));
  } else if(s_screen==SONG_SLOT_LIST){snprintf(label,lsize,"Slot %d",row+1);snprintf(value,vsize,"%s",storage_slot_exists(row,&s_io)?"Saved":"Empty");
  } else if(s_screen==SONG_SLOT){snprintf(label,lsize,"%s",row?"Load song":"Save here");snprintf(value,vsize,"%s",storage_slot_exists(s_song_slot,&s_io)?">":"Empty");
  } else if(s_screen==SLOT_CONFIRM){snprintf(label,lsize,"%s",row?(s_slot_action?"Load song":"Overwrite"):"Cancel");snprintf(value,vsize,">");
  } else if(s_screen==RESET){snprintf(label,lsize,"%s",row?"Reset song":"Cancel");snprintf(value,vsize,">");
  } else if(s_screen==DEMO){snprintf(label,lsize,"%s",row?"Load demo":"Cancel");snprintf(value,vsize,">");
  } else if(s_screen==SESSION) {
    ui_label(0,row,label,lsize);
    switch(row) {
      case 0:snprintf(value,vsize,"%s",playing()?"Stop":"Play");break;
      case 1:snprintf(value,vsize,"A%d",s_pattern+1);break;
      case 2:snprintf(value,vsize,"%d BPM",s_song.bpm);break;
      case 3:snprintf(value,vsize,"%d%%",s_song.swing);break;
      case 4:snprintf(value,vsize,"%d%%",s_song.volume);break;
      case 5:snprintf(value,vsize,"%s",s_dirty?"Unsaved":"Saved");break;
      case 6:snprintf(value,vsize,"A%d",s_copy_to+1);break;
      case 12:snprintf(value,vsize,"%s",s_output?"Phone":"Watch");break;
      case 19:snprintf(value,vsize,"%s",s_pattern_sounds?"On":"Off");break;
      case 18:snprintf(value,vsize,"%s",s_expanded?"Expanded":"Condensed");break;
      case 16:snprintf(value,vsize,"%s",s_eco?"On":"Off");break;
      case 13:snprintf(value,vsize,"%s",s_touch_enabled?"On":"Off");break;
      case 7:snprintf(value,vsize,"A%u > A%u",(unsigned)(s_pattern%4)+1,(unsigned)(s_copy_to%4)+1);break;
      default:snprintf(value,vsize,">");break;
    }
  }
}
static void list_draw(GContext *ctx,int w,int h) {
  char title[40];
  if(s_screen==BANK_STYLE)snprintf(title,sizeof(title),"CHORD STYLES");
  else if(s_screen==BANK_LIST)style_label(s_bank_style,title,sizeof(title));
  else if(s_screen==DRIVE_SETTINGS)snprintf(title,sizeof(title),"%d %s / DRIVE",s_track+1,track_name(s_track));
  else if(s_screen==RESET)snprintf(title,sizeof(title),"RESET SONG?");
  else if(s_screen==DEMO)snprintf(title,sizeof(title),"%s",demo_name(s_demo));
  else if(s_screen==DEMO_LIST)snprintf(title,sizeof(title),"DEMO SONGS");
  else if(s_screen==SONG_SLOT_LIST)snprintf(title,sizeof(title),"SONG SLOTS");
  else if(s_screen==SONG_SLOT)snprintf(title,sizeof(title),"SONG SLOT %d",s_song_slot+1);
  else if(s_screen==SLOT_CONFIRM)snprintf(title,sizeof(title),"%s SLOT %d?",s_slot_action?"LOAD":"OVERWRITE",s_song_slot+1);
  else if(s_screen==EFFECT){ui_label(16,s_effect,title,sizeof(title));}
  else if(s_screen==FILTER)snprintf(title,sizeof(title),"%d %s / FILTER",s_track+1,track_name(s_track));
  else if(s_screen==ENGINE_SETTINGS)snprintf(title,sizeof(title),"%s",track()->patch.instrument==INST_ARP?"ARPEGGIATOR":track()->patch.instrument==INST_WAVETABLE?"WAVETABLE":track()->patch.instrument==INST_PLUCK?"PLUCK":"ENGINE SETTINGS");
  else if(s_screen>=AMP_ENV){ui_label(17,s_screen-AMP_ENV,title,sizeof(title));}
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
  bool wave_edit=s_screen==OSC_EDIT;
  if(wave_edit){const AnalogOsc *osc=&track()->synth.oscillators[s_osc];GPoint previous=GPoint(8,46);uint32_t pulse=osc->pulse*42949672u+osc->pulse*96u/100;
    graphics_context_set_stroke_color(ctx,s_accent[s_track]);for(int i=0;i<64;++i){int v=analog_wave((uint32_t)i<<26,0,osc->wave,pulse);GPoint point=GPoint(8+i*184/63,46-v*11/32767);if(i)graphics_draw_line(ctx,previous,point);previous=point;}}
  EditorList list=menu_layout();int total=row_count(),visible=list.visible,first=list.first;
  for(int row=first;row<total && row<first+visible;++row) {
    int top=list.start+(row-first)*list.height,y=top+(list.height-22)/2;
    bool selected=row==s_row;
    if(selected)fill(ctx,GRect(5,top,w-13,list.height),s_editing?GColorCyan:s_panel,3);
    char label[28],value[24]; row_text(row,label,sizeof(label),value,sizeof(value));
    GColor color=selected && s_editing?GColorBlack:GColorWhite;
  if(s_screen==SOUND && field_row(SOUND,row)==0)engine_icon(ctx,track()->patch.instrument,94,y+5,color);
    text(ctx,label,10,y-1,s_screen==BANK_STYLE?w-26:98,22,FONT_KEY_GOTHIC_18,color);
    if(s_screen!=BANK_STYLE)text(ctx,value,109,y-1,w-121,22,FONT_KEY_GOTHIC_18_BOLD,selected&&!s_editing?GColorCyan:color);
  }
  scroll_bar(ctx,w,list,total);
  footer(ctx,w,h,s_editing?"UP/DOWN value / SELECT done":s_screen==SESSION&&field_row(SESSION,s_row)==19?"Off: edit all / On: this pattern":(s_screen==DEMO||s_screen==RESET)?"Replaces song; Undo available":s_screen==PRESETS?"Hold UP: overwrite user slot":(s_screen==TRACK_EQ||s_screen==MASTER_EQ)?"Crossovers: 250 Hz / 2.5 kHz":s_screen==OSC_LIST?"Analog / SELECT edit or open":s_screen==OSC_EDIT?"Tap wave / SELECT edit":s_screen==FM_MENU?"FM4 / SELECT edit or open":(s_screen==LFO_LIST)?"SELECT LFO / BACK returns":"UP/DOWN field / SELECT edit","Hold SELECT: play / stop");
}
static void envelope_draw(GContext *ctx,int w,int h){
 bool amp=s_screen==AMP_ENV;Workflow *wf=&track()->workflow;
 int a=amp?track()->patch.attack:wf->filter_attack,d=amp?track()->patch.decay:wf->filter_decay;
 int sustain=amp?wf->sustain:wf->filter_sustain,r=amp?wf->release:wf->filter_release;
 header(ctx,w,amp?"AMP ENVELOPE":"FILTER ENVELOPE",s_accent[s_track]);
 GPoint previous=GPoint(10,122);graphics_context_set_stroke_color(ctx,GColorDarkGray);graphics_draw_line(ctx,previous,GPoint(190,122));
 for(int field=1;field<=4;++field){int x,y;envelope_point(field,a,d,sustain,r,&x,&y);GPoint point=GPoint(x,y);GColor color=amp&&!wf->amp_mode&&field>=3?GColorDarkGray:s_accent[s_track];graphics_context_set_stroke_color(ctx,color);graphics_context_set_stroke_width(ctx,s_row==field?2:1);graphics_draw_line(ctx,previous,point);graphics_draw_circle(ctx,point,s_row==field?3:2);previous=point;}
 graphics_context_set_stroke_width(ctx,1);
 EditorList list=env_layout();for(int row=list.first;row<5&&row<list.first+list.visible;++row){int top=list.start+(row-list.first)*list.height,y=top+(list.height-17)/2;bool selected=row==s_row;fill(ctx,GRect(6,top,w-12,list.height),selected?(s_editing?GColorCyan:s_panel):s_bg,2);char label[28],value[24];row_text(row,label,sizeof(label),value,sizeof(value));GColor color=selected&&s_editing?GColorBlack:GColorWhite;text(ctx,label,10,y-2,98,18,FONT_KEY_GOTHIC_14,color);text(ctx,value,110,y-2,w-120,18,FONT_KEY_GOTHIC_14_BOLD,color);}
 scroll_bar(ctx,w,list,5);
 footer(ctx,w,h,s_editing?"UP/DOWN value / SELECT done":"SELECT edit / drag ADSR handles","Hold SELECT: play / stop");
}
static void scope_draw(GContext *ctx,int w,int h){
 header(ctx,w,"WAVEFORM",s_accent[s_track]);engine_icon(ctx,track()->patch.instrument,10,35,s_accent[s_track]);char name[40];snprintf(name,sizeof(name),"%d %s / %s",s_track+1,track_name(s_track),instrument_name(track()->patch.instrument));text(ctx,name,28,29,w-38,24,FONT_KEY_GOTHIC_18_BOLD,GColorWhite);
 graphics_context_set_stroke_color(ctx,GColorDarkGray);graphics_draw_rect(ctx,GRect(8,60,w-16,145));graphics_draw_line(ctx,GPoint(9,132),GPoint(w-9,132));
 graphics_context_set_stroke_color(ctx,s_accent[s_track]);GPoint previous=GPoint(8,132);for(int i=0;i<64;++i){int v=s_phone_active?s_phone_scope[i]:s_playing?s_engine.scope[(s_engine.scope_pos+i)&63]:0;GPoint point=GPoint(8+i*(w-16)/63,132-v*68/127);if(i)graphics_draw_line(ctx,previous,point);previous=point;}
 footer(ctx,w,h,"UP/DOWN track / SELECT sound",playing()?"Hold SELECT: stop":"Hold SELECT: play for live audio");
}
static void eq_draw(GContext *ctx,int w,int h){
 header(ctx,w,s_screen==MASTER_EQ?"MASTER / EQ":"TRACK / EQ",s_screen==MASTER_EQ?GColorCyan:s_accent[s_track]);
 const int8_t *bands=(const int8_t *)current_eq();graphics_context_set_stroke_color(ctx,GColorDarkGray);
 graphics_draw_rect(ctx,GRect(15,36,w-30,66));graphics_draw_line(ctx,GPoint(16,64),GPoint(w-16,64));
 GPoint previous=GPoint(16,64);for(int b=0;b<5;++b){int x=eq_band_x(current_eq(),b,w);GPoint point=GPoint(x,64-bands[eq_field(b)]*2);graphics_context_set_stroke_color(ctx,bands[6]?GColorDarkGray:GColorCyan);if(b)graphics_draw_line(ctx,previous,point);fill(ctx,GRect(x-2,point.y-2,5,5),b==s_row?GColorWhite:GColorCyan,1);previous=point;}
 for(int split=0;split<4;++split){int x=eq_split_x(current_eq(),split,w);graphics_context_set_stroke_color(ctx,s_row==split+7?GColorWhite:GColorDarkGray);graphics_draw_line(ctx,GPoint(x,38),GPoint(x,98));fill(ctx,GRect(x-3,96,7,5),s_row==split+7?GColorWhite:GColorCyan,1);}
 EditorList list=eq_layout();int first=list.first;for(int row=first;row<11&&row<first+list.visible;++row){int top=list.start+(row-first)*list.height,y=top+(list.height-17)/2;bool selected=row==s_row;fill(ctx,GRect(5,top,w-10,list.height),selected?(s_editing?GColorCyan:s_panel):s_bg,2);GColor color=selected&&s_editing?GColorBlack:GColorWhite;char label[24],value[16];row_text(row,label,sizeof(label),value,sizeof(value));text(ctx,label,10,y-3,100,20,FONT_KEY_GOTHIC_14_BOLD,color);text(ctx,value,115,y-3,w-125,20,FONT_KEY_GOTHIC_14_BOLD,color);}
 scroll_bar(ctx,w,list,11);
 footer(ctx,w,h,s_editing?"UP/DOWN value / SELECT done":s_touch_enabled?"Dots: Hz + dB / splits: Hz":"EQ / SELECT edit","Hold SELECT: play / stop");
}
static void help_draw(GContext *ctx,int w,int h) {
  static const uint8_t engines[]={INST_SYNTH,INST_ANALOG3,INST_FM,INST_FM4,INST_WAVETABLE,INST_PLUCK,INST_CHORD,INST_PERC,INST_ARP};
  header(ctx,w,s_row==0?"QUICK GUIDE":s_row==10?"ARRANGEMENT":instrument_name(engines[s_row-1]),GColorCyan);
  char body[224];size_t n=resource_load_byte_range(resource_get_handle(RESOURCE_ID_HELP_TEXT),s_row*224,(uint8_t *)body,sizeof(body)-1);body[n]=0;
  text(ctx,body,7,34,w-14,178,s_row==0||s_row==10?FONT_KEY_GOTHIC_14:FONT_KEY_GOTHIC_18,GColorWhite);
  char page[32];if(!s_row)snprintf(page,sizeof(page),"v%s / UP-DOWN: pages",GROOVE_RELEASE);else snprintf(page,sizeof(page),"%d/11 UP/DOWN / SELECT next",s_row+1);footer(ctx,w,h,page,"BACK returns to Session");
}
static void bank_draw(GContext *ctx,int w,int h){
 char label[40];snprintf(label,sizeof(label),"CHORD / STEP %02d",s_step+1);header(ctx,w,label,s_accent[s_track]);
 bank_label(track()->timbre.bank,s_pad,label,sizeof(label));text(ctx,label,8,28,w-16,22,FONT_KEY_GOTHIC_18_BOLD,GColorWhite);
 int8_t intervals[7];int root=60+s_pad,n=track_chord(track(),root,intervals,&root);char notes[40]={0};
 for(int i=0;i<n;++i){char note[8];note_name(root+intervals[i],note,sizeof(note));snprintf(notes+strlen(notes),sizeof(notes)-strlen(notes),"%s%s",i?" ":"",note);}
 text(ctx,notes,8,49,w-16,18,FONT_KEY_GOTHIC_14,GColorLightGray);
 for(int i=0;i<12;++i){int x=8+i%4*47,y=71+i/4*46;fill(ctx,GRect(x,y,43,42),i==s_pad?s_accent[s_track]:s_panel,3);bank_label(track()->timbre.bank,i,label,sizeof(label));text(ctx,label,x+2,y+9,40,30,FONT_KEY_GOTHIC_14_BOLD,i==s_pad?GColorBlack:GColorWhite);}
 footer(ctx,w,h,"SELECT write / hold UP: banks","Swipe steps / hold DOWN: next");
}
static void draw(Layer *layer,GContext *ctx) {
  playback_sync();
  uint32_t started=s_playing?audio_clock_ms():0;
  GRect bounds=layer_get_bounds(layer); int w=bounds.size.w,h=bounds.size.h;
  fill(ctx,bounds,s_bg,0);
  if(s_screen==HOME) home_draw(ctx,w,h);
  else if(s_screen==BANK_PADS)bank_draw(ctx,w,h);
  else if(s_screen==GRID) grid_draw(ctx,w,h);
  else if(s_screen==MIXER) mixer_draw(ctx,w,h);
  else if(s_screen==HELP) help_draw(ctx,w,h);
  else if(eq_screen())eq_draw(ctx,w,h);
  else if(s_screen==AMP_ENV||s_screen==FILTER_ENV)envelope_draw(ctx,w,h);
  else if(s_screen==SCOPE)scope_draw(ctx,w,h);
  else list_draw(ctx,w,h);
  if(s_playing){uint32_t elapsed=audio_elapsed(started);if(elapsed>s_max_draw_ms)s_max_draw_ms=elapsed;s_draw_total_ms+=elapsed;++s_draw_count;}
}
static void change_sound_field(int row,int delta){
    Patch *p=&track()->patch;
    switch(row) {
      case 0:if(p->instrument<3||p->instrument==INST_TOM)track()->timbre.perc=p->instrument==INST_KICK?2:p->instrument==INST_SNARE?3:p->instrument==INST_HAT?4:1;p->instrument=instrument_next(p->instrument,delta);break;
      case 1:if(engine_instrument()==INST_ANALOG3)track()->synth.oscillators[0].wave=clamp(track()->synth.oscillators[0].wave+delta,0,WAVE_COUNT-1);else p->wave=clamp(p->wave+delta,0,WAVE_COUNT-1);break;
      case 2:p->tune=clamp(p->tune+delta,-24,24);break;
      case 3:p->attack=clamp(p->attack+delta,0,100);break;
      case 4:p->decay=clamp(p->decay+delta,0,100);break;
      case 5:p->cutoff=clamp(p->cutoff+delta,1,100);break;
      case 6:p->resonance=clamp(p->resonance+delta,0,100);break;
      case 7:p->fm=clamp(p->fm+delta,0,100);break;
      case 8:if(engine_instrument()==INST_FM4)track()->synth.operators[1].ratio=clamp(track()->synth.operators[1].ratio+delta,0,8);else p->ratio=clamp(p->ratio+delta,1,8);break;
      case 9:p->chord=clamp(p->chord+delta,0,CHORD_COUNT-1);track()->timbre.bank=0;break;
      case 22:track()->timbre.perc=clamp(perc_model()+delta,0,4);p->instrument=INST_PERC;break;
      case 18:track()->timbre.filter=clamp(track()->timbre.filter+delta,0,FILTER_COUNT-1);break;
    }
}
static bool sound_edit_screen(void){
 switch(s_screen){
 case SOUND:case FILTER:case AMP_ENV:case FILTER_ENV:case VOICING:case CHORD_EDIT:case ENGINE_SETTINGS:case OSC_LIST:case OSC_EDIT:case FM_MENU:case FM_OP:case LFO_EDIT:case DRIVE_SETTINGS:case EFFECT:case TRACK_EQ:return true;
 case CHANNEL:return s_row==0;
 case DETAIL:return field_row(DETAIL,s_row)==7;
 default:return false;
 }
}
static void change_value(int delta) {
  int row=field_row(s_screen,s_row);
  if(s_screen==SESSION && row==19){s_pattern_sounds=delta>0;preferences_save();return;}
  if(s_screen==SESSION && row==18){s_expanded=delta>0;preferences_save();return;}
  if(s_screen==SESSION && row==16){if(s_playing)stop_audio();s_eco=delta>0;preferences_save();return;}
  if(s_screen==SESSION && row>=12 && row<=13){if(row==12){if(s_playing)stop_audio();if(s_phone_active)hold_section();phone_stop();s_output=delta>0;}else{s_touch_enabled=delta>0;touch_apply();}preferences_save();return;}
  bool shared=sound_edit_screen()&&!s_pattern_sounds;PatchData previous;
  if(shared)patch_get(&previous,track());
  s_dirty=true;
  if(s_screen==DETAIL) {
    Step *st=step();
    switch(row) {
      case 7:track()->patch.chord=clamp(track()->patch.chord+delta,0,CHORD_COUNT-1);track()->timbre.bank=0;break;
      case 0:st->note=clamp(st->note+delta,12,96);break;
      case 1:st->velocity=delta>0?100:0;break;
      case 2:st->velocity=clamp(st->velocity+delta,0,127);break;
      case 3:st->cutoff=clamp(st->cutoff+delta,0,100);break;
      case 4:st->gate=clamp((st->gate?st->gate:100)+delta,1,100);break;case 5:st->tie=delta>0;break;
    }
  } else if(s_screen==AMP_ENV || s_screen==FILTER_ENV){Workflow *f=&track()->workflow;
    if(s_screen==AMP_ENV){switch(row){case 0:f->amp_mode=delta>0;break;case 1:track()->patch.attack=clamp(track()->patch.attack+delta,0,100);break;case 2:track()->patch.decay=clamp(track()->patch.decay+delta,0,100);break;case 3:f->sustain=clamp(f->sustain+delta,0,100);break;case 4:f->release=clamp(f->release+delta,0,100);break;}}
    else{if(row==0)f->filter_amount=clamp(f->filter_amount+delta,-100,100);else{uint8_t *v=&f->filter_attack;v[row-1]=clamp(v[row-1]+delta,0,100);}}
  } else if(s_screen==VOICING){Workflow *f=&track()->workflow;switch(row){case 0:f->voice_mode=clamp(f->voice_mode+delta,0,2);break;case 1:f->polyphony=clamp(f->polyphony+delta,1,7);break;case 2:f->glide=clamp(f->glide+delta,0,100);break;case 3:f->glide_mode=delta>0;break;case 4:f->chord_enabled=delta>0;break;case 5:track()->patch.chord=clamp(track()->patch.chord+delta,0,CHORD_COUNT-1);track()->timbre.bank=0;break;case 6:f->inversion=clamp(f->inversion+delta,0,6);break;}
  } else if(s_screen==CHORD_EDIT){Workflow *f=&track()->workflow;if(row==0)f->spread=clamp(f->spread+delta,0,3);else if(row==1)f->custom_count=clamp(f->custom_count+delta,1,7);else f->intervals[row-2]=clamp(f->intervals[row-2]+delta,-24,36);
  } else if(s_screen==LOCKS){int l=row/2;if(row%2)step()->locks[l]=clamp(step()->locks[l]+delta,l==LOCK_PITCH?-24:0,l==LOCK_PITCH?24:100);else if(delta>0)step()->lock_mask|=1<<l;else step()->lock_mask&=~(1<<l);
  } else if(s_screen==ARRANGE){Arrangement *a=&s_song.arrangement;if(row==0)a->mode=delta>0;else if(row==1)a->loop=delta>0;else if(row==2)a->length=clamp(a->length+delta,1,CHAIN_SLOTS);
  } else if(s_screen==CHAIN_EDIT){ChainSlot *v=&s_song.arrangement.slots[s_slot];if(row)v->repeats=clamp(v->repeats+delta,1,16);else v->pattern=clamp(v->pattern+delta,0,3);
  } else if(s_screen==ENGINE_SETTINGS){uint8_t instrument=engine_instrument();
    if(track()->patch.instrument==INST_ARP && row<6){uint8_t *a=(uint8_t *)&track()->arp;static const uint8_t lo[]={0,0,0,1,1,0},hi[]={5,5,3,3,100,1};a[row]=clamp(a[row]+delta,lo[row],hi[row]);}
    else{if(track()->patch.instrument==INST_ARP)row-=6;
      if(engine_parameter_count(instrument)){int lo=instrument==INST_PLUCK && row==3?5:0,hi=instrument==INST_WAVETABLE && row==0?3:instrument==INST_PLUCK && row==3?95:100;int v=engine_parameter_get(&track()->synth,instrument,row);engine_parameter_set(&track()->synth,instrument,row,clamp(v+delta,lo,hi));}
      else change_sound_field(engine_field(row),delta);}
  } else if(s_screen==SOUND || s_screen==FILTER) {
    change_sound_field(row,delta);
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
  } else if(s_screen==EFFECT) {
    uint8_t *fields=(uint8_t *)&track()->fx;
    int low=row==4?1:0,high=row==4?50:row==5?90:100;
    fields[row]=clamp(fields[row]+delta,low,high);
  } else if(s_screen==TRACK_EQ || s_screen==MASTER_EQ) {
    Equalizer *eq=s_screen==MASTER_EQ?&s_song.master.eq:&track()->eq;
    if(row>=7)equalizer_frequency_step(eq,row-7,delta);else{int8_t *bands=(int8_t *)eq;int field=eq_field(row);bands[field]=row==6?delta>0:clamp(bands[field]+delta,-12,12);}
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
  if(shared)track_sound_edit(&s_song,s_pattern,s_track,false,&previous);
}
static void direction(ClickRecognizerRef recognizer,void *ctx) {
  if(backup_busy())return;
  s_notice[0]=0;
  int delta=click_recognizer_get_button_id(recognizer)==BUTTON_ID_UP?-1:1;
  if(s_editing) change_value(-delta);
  else if(s_screen==HOME) s_home=(s_home+delta+TRACKS+1)%(TRACKS+1);
  else if(s_screen==MIXER)s_mixer_row=(s_mixer_row+delta+TRACKS+1)%(TRACKS+1);
  else if(s_screen==SCOPE){s_track=(s_track+delta+TRACKS)%TRACKS;if(s_playing)s_engine.scope_track=s_track;if(s_phone_active)phone_send(13,s_track);}
  else if(s_screen==HELP)s_row=(s_row+delta+11)%11;
  else if(s_screen==BANK_PADS)s_pad=(s_pad+delta+12)%12;
  else if(s_screen==GRID) s_step=(s_step+delta+STEPS)%STEPS;
  else if(s_screen!=HELP) s_row=(s_row+delta+row_count())%row_count();
  redraw();
}
static void enter(Screen screen) {
  s_screen=screen;s_row=0;s_editing=false;
  if(s_playing)s_engine.scope_track=screen==SCOPE?s_track:-1;
  if(screen==SCOPE && s_phone_active)phone_send(13,s_track);
  window_set_click_config_provider(s_window,clicks);redraw();
}
static void begin_edit(void){if(!storage_checkpoint(&s_song,&s_io))notice("Undo snapshot failed");s_editing=true;}
static void select_click(ClickRecognizerRef recognizer,void *ctx) {
  if(backup_busy()){notice("Wait for backup transfer");return;}
  s_notice[0]=0;
  if(s_editing) { s_editing=false;phone_sync();redraw();return; }
  int row=field_row(s_screen,s_row);
  switch(s_screen) {
    case HOME:
      s_pattern=view_pattern();
      if(s_home==TRACKS)enter(SESSION);
      else {s_track=s_home;enter(TRACK);}break;
    case BANK_STYLE:
      if(!row){if(storage_checkpoint(&s_song,&s_io)){track()->timbre.bank=0;sound_edited();s_dirty=true;phone_sync();enter(GRID);}}else{s_bank_style=row-1;enter(BANK_LIST);}break;
    case BANK_LIST:
      if(storage_checkpoint(&s_song,&s_io)){track()->timbre.bank=bank_ranges[s_bank_style][0]+row;sound_edited();s_dirty=true;phone_sync();s_pad=step()->note%12;enter(BANK_PADS);}break;
    case BANK_PADS:bank_assign();break;
    case TRACK:
      if(row==7)enter(BANK_STYLE);
      else if(row==0) enter(GRID);
      else if(row==1) enter(SOUND);
      else if(row==2){s_detail_from_track=true;enter(DETAIL);}
      else if(row==3) {s_channel_from_track=true;enter(CHANNEL);}
      else if(row==4){s_fx_from_track=true;enter(FX);}else if(row==5){s_eq_from_track=true;enter(TRACK_EQ);}else enter(SCOPE);
      break;
    case GRID:storage_checkpoint(&s_song,&s_io);step()->velocity=step()->velocity?0:100;s_dirty=true;phone_sync();break;
    case SCOPE:enter(SOUND);break;
    case HELP:s_row=(s_row+1)%11;break;
    case SOUND:
      if(row==23)enter(FILTER);else if(row==12)enter(LFO_LIST);else if(row==17)enter(ENGINE_SETTINGS);else if(row>=13)enter(row==16?PRESETS:(Screen)(AMP_ENV+row-13));else begin_edit();break;
    case FILTER:if(row==14)enter(FILTER_ENV);else begin_edit();break;
    case OSC_LIST:if(row>=3)begin_edit();else{s_osc=row;enter(OSC_EDIT);}break;
    case FM_MENU:if(row>=2){s_operator=row-2;enter(FM_OP);}else begin_edit();break;
    case LFO_LIST:s_lfo=row;enter(LFO_EDIT);break;
    case VOICING:if(row==7)enter(CHORD_EDIT);else begin_edit();break;
    case DETAIL:if(row==6)enter(LOCKS);else begin_edit();break;
    case BACKUP:if(s_playing){notice("Stop before backup");break;}if(row)notice("Open phone app settings");else backup_export();break;
    case PRESETS:storage_checkpoint(&s_song,&s_io);if(row<factory_preset_count()){factory_preset_apply(track(),row);sound_edited();}else {int i=row-factory_preset_count();if(s_song.preset_mask&(1<<i)){patch_set(track(),&s_song.presets[i]);sound_edited();}else{patch_get(&s_song.presets[i],track());s_song.preset_mask|=1<<i;}}s_dirty=true;phone_sync();notice("Preset applied / user slot saved");break;
    case ARRANGE:if(row>=3){s_slot=row-3;enter(CHAIN_EDIT);}else begin_edit();break;
    case ENGINE_SETTINGS:{int engine_row=row-(track()->patch.instrument==INST_ARP?6:0);int field=engine_field(engine_row);
      if(engine_row>=0 && !engine_parameter_count(engine_instrument()) && field==20)enter(OSC_LIST);
      else if(engine_row>=0 && !engine_parameter_count(engine_instrument()) && field==21)enter(FM_MENU);
      else begin_edit();
      break;}
    case FX:if(row==4)enter(DRIVE_SETTINGS);else{s_effect=row;enter(EFFECT);}break;
    case EFFECT:begin_edit();break;
    case DRIVE_SETTINGS:case AMP_ENV:case FILTER_ENV:case CHORD_EDIT:case LOCKS:case CHAIN_EDIT:case TRACK_EQ:case MASTER_EQ:case MASTER_COMP:case OSC_EDIT:case FM_OP:case LFO_EDIT:begin_edit();break;
    case MIXER:
      if(s_mixer_row==TRACKS)enter(MASTER);
      else {s_track=s_mixer_row;s_channel_from_track=false;enter(CHANNEL);}break;
    case MASTER:
      if(row==0)begin_edit();else enter(row==1?MASTER_EQ:MASTER_COMP);break;
    case CHANNEL:
      if(row==0)begin_edit();
      else if(row==1){storage_checkpoint(&s_song,&s_io);track()->muted=!track()->muted;track_mute_edit(&s_song,s_pattern,s_track,s_pattern_sounds);s_dirty=true;phone_sync();}
      else if(row==2){s_solo=s_solo==s_track?-1:s_track;s_engine.solo=s_solo;phone_sync();}
      else if(row==3){s_fx_from_track=false;enter(FX);}
      else {s_eq_from_track=false;enter(TRACK_EQ);}
      break;
    case DEMO_LIST:s_demo=row;enter(DEMO);break;
    case SONG_SLOT_LIST:s_song_slot=row;enter(SONG_SLOT);break;
    case SONG_SLOT:
      s_slot_action=row;
      if(row&&!storage_slot_exists(s_song_slot,&s_io)){notice("This slot is empty");break;}
      if(row||storage_slot_exists(s_song_slot,&s_io)){enter(SLOT_CONFIRM);break;}
      s_song.current=s_pattern;notice(storage_slot_save(s_song_slot,&s_song,&s_io)?"Song saved in slot":"Slot save failed");break;
    case SLOT_CONFIRM:
      if(!row){enter(SONG_SLOT);s_row=s_slot_action;break;}
      if(!s_slot_action){s_song.current=s_pattern;bool ok=storage_slot_save(s_song_slot,&s_song,&s_io);enter(SONG_SLOT);notice(ok?"Song saved in slot":"Slot save failed");break;}
      s_song.current=s_pattern;
      if(!storage_checkpoint(&s_song,&s_io)){notice("Undo unavailable; not loaded");break;}
      {uint8_t volume=s_song.volume;if(storage_slot_load(s_song_slot,&s_song,&s_io)){s_song.volume=volume;loaded_song();}else notice("Slot empty or damaged");}break;
    case RESET:case DEMO:{bool reset=s_screen==RESET;
      if(!row){enter(reset?SESSION:DEMO_LIST);s_row=reset?20:s_demo;break;}
      if(s_playing)stop_audio();
      phone_stop();s_song.current=s_pattern;
      if(!storage_checkpoint(&s_song,&s_io)){notice("Undo unavailable; not loaded");break;}
      {Song *demo=storage_candidate_acquire();if(!demo){notice("Demo workspace unavailable");break;}
       bool ok=true;if(!reset&&!s_demo)song_demo(demo);else{uint32_t id=reset?RESOURCE_ID_BLANK_SONG:s_demo==1?RESOURCE_ID_DEMO_SYNTHWAVE:RESOURCE_ID_DEMO_AMBIENT;ok=resource_load(resource_get_handle(id),storage_buffer(),SONG_PACKED_SIZE)==SONG_PACKED_SIZE&&song_unpack(demo,storage_buffer(),SONG_PACKED_SIZE);}
       if(ok){memcpy(demo->presets,s_song.presets,sizeof(s_song.presets));demo->preset_mask=s_song.preset_mask;demo->volume=s_song.volume;s_song=*demo;}storage_candidate_release(demo);
       if(ok){loaded_song();if(reset){s_track=s_step=0;s_copy_to=1;if(!s_dirty)notice("Song reset; Undo available");}}else notice("Song data unavailable");}break;}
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
      else if(row==14)enter(DEMO_LIST);
      else if(row==20)enter(RESET);
      else if(row==17){if(s_playing)stop_audio();phone_stop();enter(SONG_SLOT_LIST);}
      else if(row==15)enter(MIXER);
      else if(row==12||row==13||row==16||row==18||row==19)s_editing=true;
      else begin_edit();
      break;
    default:break;
  }
  redraw();
}
static void select_long(ClickRecognizerRef recognizer,void *ctx) { toggle_play(); }
static void next_chord(ClickRecognizerRef r,void *ctx){(void)r;(void)ctx;s_step=(s_step+1)%STEPS;s_pad=step()->note%12;redraw();}
static void details_long(ClickRecognizerRef recognizer,void *ctx) {
  if(backup_busy())return;
  if(s_screen==PRESETS && s_row>=factory_preset_count()){storage_checkpoint(&s_song,&s_io);int i=s_row-factory_preset_count();patch_get(&s_song.presets[i],track());s_song.preset_mask|=1<<i;s_dirty=true;notice("User preset overwritten");return;}
  if(s_screen==BANK_PADS){enter(BANK_STYLE);return;}
  if(s_screen==GRID) {s_notice[0]=0;s_detail_from_track=false;if(track()->timbre.bank){s_pad=step()->note%12;enter(BANK_PADS);}else enter(DETAIL);}
}
static void back_click(ClickRecognizerRef recognizer,void *ctx) {
  s_notice[0]=0;
  if(s_editing) {s_editing=false;redraw();return;}
  switch(s_screen) {
    case HOME:window_stack_pop(true);return;
    case TRACK:case SESSION:enter(HOME);break;
    case MIXER:enter(SESSION);s_row=0;break;
    case CHANNEL:enter(s_channel_from_track?TRACK:MIXER);if(s_channel_from_track)s_row=2;break;
    case DRIVE_SETTINGS:enter(FX);s_row=4;break;
    case EFFECT:enter(FX);s_row=s_effect;break;
    case FX:enter(s_fx_from_track?TRACK:CHANNEL);s_row=3;break;
    case MASTER:enter(MIXER);break;
    case MASTER_EQ:enter(MASTER);s_row=1;break;
    case MASTER_COMP:enter(MASTER);s_row=2;break;
    case TRACK_EQ:enter(s_eq_from_track?TRACK:CHANNEL);s_row=4;break;
    case OSC_EDIT:enter(OSC_LIST);s_row=s_osc;break;
    case OSC_LIST:enter(ENGINE_SETTINGS);s_row=track()->patch.instrument==INST_ARP?6:0;break;
    case FM_OP:enter(FM_MENU);s_row=s_operator+2;break;
    case FM_MENU:enter(ENGINE_SETTINGS);s_row=(track()->patch.instrument==INST_ARP?6:0)+1;break;
    case LFO_EDIT:enter(LFO_LIST);s_row=s_lfo;break;
    case LFO_LIST:enter(SOUND);s_row=sound_row(12);break;
    case GRID:enter(TRACK);break;
    case SOUND:enter(TRACK);s_row=1;break;
    case SCOPE:enter(TRACK);s_row=5;break;
    case DETAIL:enter(s_detail_from_track?TRACK:GRID);if(s_detail_from_track)s_row=6;break;
    case ENGINE_SETTINGS:enter(SOUND);s_row=sound_row(17);break;
    case AMP_ENV:enter(SOUND);s_row=sound_row(13);break;
    case FILTER_ENV:enter(FILTER);s_row=3;break;
    case FILTER:enter(SOUND);s_row=sound_row(23);break;
    case VOICING:enter(SOUND);s_row=sound_row(15);break;
    case PRESETS:enter(SOUND);s_row=sound_row(16);break;
    case CHORD_EDIT:enter(VOICING);s_row=7;break;
    case LOCKS:enter(DETAIL);s_row=6;break;
    case CHAIN_EDIT:enter(ARRANGE);s_row=s_slot+3;break;
    case ARRANGE:enter(SESSION);s_row=1;break;
    case BACKUP:enter(SESSION);s_row=13;break;
    case HELP:enter(SESSION);s_row=12;break;
    case DEMO:enter(DEMO_LIST);s_row=s_demo;break;
    case DEMO_LIST:enter(SESSION);s_row=19;break;
    case BANK_STYLE:enter(TRACK);s_row=6;break;
    case BANK_LIST:enter(BANK_STYLE);s_row=s_bank_style+1;break;
    case BANK_PADS:if(s_audition)stop_audio();enter(GRID);break;
    case RESET:enter(SESSION);s_row=20;break;
    case SONG_SLOT_LIST:enter(SESSION);s_row=9;break;
    case SONG_SLOT:enter(SONG_SLOT_LIST);s_row=s_song_slot;break;
    case SLOT_CONFIRM:enter(SONG_SLOT);s_row=s_slot_action;break;
  }
  if(track()->patch.instrument==INST_CHORD){
    if(s_screen==VOICING && s_row>=5)--s_row;
    if(s_screen==DETAIL && s_row>=1)++s_row;
  }
  redraw();
}
static void clicks(void *ctx) {
  if(s_screen==BANK_PADS)window_long_click_subscribe(BUTTON_ID_DOWN,650,next_chord,NULL);
  window_single_repeating_click_subscribe(BUTTON_ID_UP,175,direction);
  window_single_repeating_click_subscribe(BUTTON_ID_DOWN,175,direction);
  window_single_click_subscribe(BUTTON_ID_SELECT,select_click);
  window_single_click_subscribe(BUTTON_ID_BACK,back_click);
  window_long_click_subscribe(BUTTON_ID_SELECT,500,select_long,NULL);
  if(s_screen==GRID || s_screen==PRESETS || s_screen==BANK_PADS) window_long_click_subscribe(BUTTON_ID_UP,650,details_long,NULL);
}
static void phone_sync(void){if((s_phone_active||s_phone_pending) && !backup_busy())phone_send(12,0);}
static uint32_t control_number(DictionaryIterator *it,int key){Tuple *t=dict_find(it,key);return t?t->value->uint32:0;}
static void phone_received(DictionaryIterator *it){
 if(control_number(it,2)!=s_phone_session||!s_output)return;
 int op=control_number(it,1),status=control_number(it,7);
 if(op==10){if(status==1&&s_phone_pending){s_phone_pending=false;s_phone_active=true;notice("Phone playing");}else if(status==0){if(s_phone_active)hold_section();phone_stop();notice(save_song()?"Phone stopped / saved":"Save failed");}}
 if(op==11&&s_phone_active){s_phone_step=control_number(it,3)%STEPS;s_phone_pattern=control_number(it,4)%PATTERNS;if(s_phone_queued==s_phone_pattern)s_phone_queued=-1;Tuple *data=dict_find(it,6);if(data&&data->type==TUPLE_BYTE_ARRAY&&data->length==64)memcpy(s_phone_scope,data->value->data,64);redraw();}
}
static void touch_value(int field,int x,int y){
 bool shared=s_screen!=MASTER_EQ&&!s_pattern_sounds;PatchData previous;
 if(shared)patch_get(&previous,track());
 if(eq_screen()){if(field>=8)eq_drag_frequency(current_eq(),field-8,x,layer_get_bounds(s_layer).size.w);else{int band=field-1,w=layer_get_bounds(s_layer).size.w;eq_drag_band(current_eq(),&s_eq_touch_start,band,eq_band_x(&s_eq_touch_start,band,w)+x-s_touch_start.x,w);int8_t *bands=(int8_t *)current_eq();const int8_t *start=(const int8_t *)&s_eq_touch_start;bands[eq_field(band)]=clamp(start[eq_field(band)]+(s_touch_start.y-y)/2,-12,12);}if(shared)track_sound_edit(&s_song,s_pattern,s_track,false,&previous);s_dirty=true;return;}
 Workflow *wf=&track()->workflow;bool amp=s_screen==AMP_ENV;int attack=amp?track()->patch.attack:wf->filter_attack;int value=envelope_value(field,x,y,attack);
 if(amp){if(field==1)track()->patch.attack=value;if(field==2)track()->patch.decay=value;if(field==3)wf->sustain=value;if(field==4)wf->release=value;}
 else{if(field==1)wf->filter_attack=value;if(field==2)wf->filter_decay=value;if(field==3)wf->filter_sustain=value;if(field==4)wf->filter_release=value;}
 if(shared)track_sound_edit(&s_song,s_pattern,s_track,false,&previous);
 s_dirty=true;
}
static void touch_received(const TouchEvent *event,void *context){
 (void)context;if(!s_touch_enabled||event->non_navigational||backup_busy())return;
 if(event->type==TouchEvent_Touchdown){s_touch_start=GPoint(event->x,event->y);s_touch_tracking=true;s_touch_drag=false;s_touch_field=0;
  if(eq_screen()&&event->y>=33&&event->y<=104){s_touch_field=eq_touch_target(current_eq(),event->x,event->y,layer_get_bounds(s_layer).size.w);s_row=s_touch_field-1;s_eq_touch_start=*current_eq();begin_edit();touch_value(s_touch_field,event->x,event->y);redraw();}
  else if((s_screen==AMP_ENV||s_screen==FILTER_ENV)&&event->y>=32&&event->y<=125){Workflow *wf=&track()->workflow;bool amp=s_screen==AMP_ENV;int a=amp?track()->patch.attack:wf->filter_attack,d=amp?track()->patch.decay:wf->filter_decay,su=amp?wf->sustain:wf->filter_sustain,r=amp?wf->release:wf->filter_release,best=626;
   for(int field=1;field<=4;++field){int x,y;envelope_point(field,a,d,su,r,&x,&y);int distance=(x-event->x)*(x-event->x)+(y-event->y)*(y-event->y);if(distance<best){best=distance;s_touch_field=field;}}
   if(s_touch_field){s_row=s_touch_field;begin_edit();touch_value(s_touch_field,event->x,event->y);redraw();}}
  return;
 }
 if(!s_touch_tracking)return;
 int dx=event->x-s_touch_start.x,dy=event->y-s_touch_start.y;if(dx*dx+dy*dy>64)s_touch_drag=true;
 if(s_touch_field){touch_value(s_touch_field,event->x,event->y);if(event->type==TouchEvent_Liftoff){s_editing=false;s_touch_tracking=false;phone_sync();redraw();}else if(audio_elapsed(s_last_pump_end)>80)redraw();return;}
 if(event->type!=TouchEvent_Liftoff)return;
 s_touch_tracking=false;
 if(s_screen==BANK_PADS){if(s_touch_drag){if(abs(dx)>35&&abs(dy)<40)s_step=(s_step+(dx<0?1:15))%16;}else{int col=(event->x-8)/47,row=(event->y-71)/46;if(event->x>=8&&event->y>=71&&col<4&&row<3){s_pad=row*4+col;bank_assign();}}redraw();return;}
 if(s_screen==HELP&&s_touch_drag&&abs(dx)>35&&abs(dy)<40){s_row=(s_row+(dx<0?1:10))%11;redraw();return;}
 if(s_screen==GRID&&s_touch_drag&&abs(dx)>35&&abs(dy)<25){choose_pattern((s_pattern+(dx<0?1:3))%PATTERNS);redraw();return;}
 if(s_expanded&&s_touch_drag&&abs(dy)>24&&abs(dy)>abs(dx)&&s_screen!=GRID&&s_screen!=SCOPE&&s_screen!=HELP){
  int *selected=s_screen==HOME?&s_home:s_screen==MIXER?&s_mixer_row:&s_row;
  EditorList list=s_screen==HOME||s_screen==MIXER?track_layout(*selected):eq_screen()?eq_layout():s_screen==AMP_ENV||s_screen==FILTER_ENV?env_layout():menu_layout();
  int total=s_screen==HOME||s_screen==MIXER?TRACKS+1:row_count();
  if(s_touch_start.y>=list.start){*selected=editor_list_swipe(list,*selected,total,dy);s_editing=false;redraw();}return;
 }
 if(s_touch_drag)return;
 if(event->y<30&&event->x>=174){toggle_play();return;}
 if(s_screen==OSC_EDIT&&event->y>=31&&event->y<63){storage_checkpoint(&s_song,&s_io);AnalogOsc *osc=&track()->synth.oscillators[s_osc];osc->wave=(osc->wave+1)%WAVE_COUNT;sound_edited();s_dirty=true;phone_sync();redraw();return;}
 if(s_screen==SCOPE){select_click(NULL,NULL);return;}
 if(s_screen==HELP){if(event->y>=32){s_row=(s_row+1)%11;redraw();}return;}
 if(s_screen==GRID){int cell=grid_cell(event->x,event->y);if(cell>=0&&cell==grid_cell(s_touch_start.x,s_touch_start.y)){s_step=cell;if(track()->timbre.bank){s_pad=step()->note%12;enter(BANK_PADS);return;}storage_checkpoint(&s_song,&s_io);step()->velocity=step()->velocity?0:100;s_dirty=true;phone_sync();redraw();}return;}
 int row=-1;
 if(s_screen==HOME){row=editor_list_hit(track_layout(s_home),event->y,TRACKS+1);if(row>=0&&row<=TRACKS){if(row==s_home)select_click(NULL,NULL);else{s_home=row;redraw();}}return;}
 if(s_screen==MIXER){row=editor_list_hit(track_layout(s_mixer_row),event->y,TRACKS+1);if(row>=0&&row<=TRACKS){if(row==s_mixer_row)select_click(NULL,NULL);else{s_mixer_row=row;redraw();}}return;}
 if(eq_screen()){row=editor_list_hit(eq_layout(),event->y,11);}
 else if(s_screen==AMP_ENV||s_screen==FILTER_ENV){row=editor_list_hit(env_layout(),event->y,5);}
 else if(s_screen!=HELP&&s_screen!=SCOPE){row=editor_list_hit(menu_layout(),event->y,row_count());}
 if(row>=0&&row<row_count()){
  if(row==s_row&&s_screen==SESSION){int field=field_row(SESSION,row);if(field==12||field==13||field==16||field==18||field==19){change_value((field==12?s_output:field==16?s_eco:field==18?s_expanded:field==19?s_pattern_sounds:s_touch_enabled)?-1:1);s_editing=false;redraw();return;}}
  if(row==s_row&&s_screen==AMP_ENV&&row==0){storage_checkpoint(&s_song,&s_io);track()->workflow.amp_mode=!track()->workflow.amp_mode;sound_edited();s_dirty=true;s_editing=false;phone_sync();redraw();return;}
  if(row==s_row)select_click(NULL,NULL);else{s_row=row;s_editing=false;redraw();}
 }
}
static void touch_apply(void){
 touch_service_unsubscribe();s_touch_tracking=false;
 if(s_touch_enabled&&touch_service_is_enabled())touch_service_subscribe(touch_received,NULL);
 else if(s_touch_enabled)notice("Enable system touch in Settings");
}
static void touch_appear(Window *window){(void)window;touch_apply();}
static void disappear(Window *window) {
  touch_service_unsubscribe();if(s_phone_active)hold_section();phone_stop();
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
static void backup_notice(const char *msg){s_touch_tracking=false;s_touch_field=0;if(s_phone_pending&&!strcmp(msg,"Backup saved on phone"))msg="Open phone settings / enable audio";if(!strcmp(msg,"Receiving phone backup"))phone_stop();if(s_playing)stop_audio();if(!strcmp(msg,"Backup restored / saved")){s_pattern=s_song.current;s_dirty=false;s_home=0;enter(HOME);}notice(msg);}
static void init(void) {
  s_phone_session=(uint32_t)time(NULL);s_bg=GColorBlack;s_panel=GColorOxfordBlue;
  s_accent[0]=GColorCyan;s_accent[1]=GColorMintGreen;s_accent[2]=GColorLavenderIndigo;s_accent[3]=GColorMagenta;
  s_accent[4]=GColorOrange;s_accent[5]=GColorMelon;s_accent[6]=GColorYellow;s_accent[7]=GColorVividCerulean;
  storage_set_workspace(&s_audio.stopped.candidate);storage_set_buffer(s_audio.stopped.packed);load_song();backup_init(&s_song,&s_store,&s_io,backup_notice);backup_set_control_handler(phone_received);s_engine.queued=-1;s_engine.solo=-1;
  s_window=window_create();if(!s_window) return;
  window_set_background_color(s_window,s_bg);
  window_set_click_config_provider(s_window,clicks);
  window_set_window_handlers(s_window,(WindowHandlers){.load=load,.unload=unload,.disappear=disappear,.appear=touch_appear});
  window_set_touch_bridge_disabled(s_window,true);
  int prefs=persist_read_int(900);if((prefs&0xffff0000)==0x50470000){s_output=(prefs>>1)&1;s_touch_enabled=prefs&1;s_eco=(prefs>>2)&1;s_expanded=(prefs>>3)&1;s_pattern_sounds=(prefs>>4)&1;}
  speaker_set_finish_callback(speaker_finished,NULL);
  window_stack_push(s_window,true);
}
static void deinit(void) {
  phone_stop();touch_service_unsubscribe();backup_deinit();
  s_playing=false;cancel_audio_timer();speaker_set_finish_callback(NULL,NULL);speaker_stop();
  if(!save_song()) APP_LOG(APP_LOG_LEVEL_ERROR,"Save on shutdown failed");
  if(s_window) window_destroy(s_window);
}
int main(void) {init();app_event_loop();deinit();}
