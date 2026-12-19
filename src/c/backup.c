#include "backup.h"
#include <stdlib.h>
#include <string.h>
/* BEGIN / DATA / COMMIT with one outstanding chunk. ACK offsets make retries
   idempotent; data only replaces a song after validation and durable commit. */
enum { OP=1,SESSION,OFFSET,LENGTH,HASH,DATA,STATUS };
static Song *song;static SaveState *save;static const StorageIO *io;static void (*notice)(const char *);
static uint32_t session,offset,checksum,last_session,transfer_size;static bool active,exporting,committed;static uint8_t pending_op,retries;
static AppTimer *timer;
static void (*control_handler)(DictionaryIterator *);
void backup_set_control_handler(void (*handler)(DictionaryIterator *)){control_handler=handler;}
static uint32_t hash(const uint8_t *p,size_t size){uint32_t h=2166136261u;for(size_t i=0;i<size;++i)h=(h^p[i])*16777619u;return h;}
static void cancel(void){if(timer){app_timer_cancel(timer);timer=NULL;}}
static uint32_t number(DictionaryIterator *it,int key){Tuple *t=dict_find(it,key);return t?t->value->uint32:0;}
static void send(uint8_t op,uint32_t off,uint8_t status){DictionaryIterator *it;if(app_message_outbox_begin(&it)!=APP_MSG_OK)return;dict_write_uint32(it,OP,op);dict_write_uint32(it,SESSION,session);dict_write_uint32(it,OFFSET,off);dict_write_uint32(it,STATUS,status);
  if(op==2){dict_write_uint32(it,LENGTH,transfer_size);dict_write_uint32(it,HASH,checksum);}
  if(op==3){size_t n=transfer_size-off;if(n>256)n=256;dict_write_data(it,DATA,storage_buffer()+off,n);}
  app_message_outbox_send();
}
static void expired(void *ctx){(void)ctx;timer=NULL;if(!active)return;if(!exporting || ++retries>4){active=false;notice("Backup timed out / unchanged");return;}send(pending_op,offset,0);timer=app_timer_register(2500,expired,NULL);}
static void arm(void){cancel();timer=app_timer_register(exporting?2500:30000,expired,NULL);}
static void next(void){pending_op=offset>=transfer_size?4:3;retries=0;send(pending_op,offset,0);arm();}
void backup_export(void){if(active){notice("Backup already in progress");return;}notice("Preparing phone backup");if(!song_pack(song,storage_buffer())){notice("Backup validation failed");return;}session=(uint32_t)time(NULL)^save->generation;offset=0;transfer_size=SONG_PACKED_SIZE;checksum=hash(storage_buffer(),transfer_size);active=exporting=true;committed=false;pending_op=2;retries=0;send(2,0,0);arm();notice("Sending backup to phone");}
static void received(DictionaryIterator *it,void *ctx){(void)ctx;uint32_t op=number(it,OP),sid=number(it,SESSION),off=number(it,OFFSET);
  if(op>=7){if(control_handler)control_handler(it);return;}
  if(op==1){backup_export();return;}
  if(op==6){cancel();active=false;notice("Backup canceled");return;}
  if(op==2){if(active && (sid!=session || exporting)){return;}if(number(it,LENGTH)!=SONG_PACKED_SIZE && number(it,LENGTH)!=SONG_V12_SIZE && number(it,LENGTH)!=SONG_V10_SIZE && number(it,LENGTH)!=SONG_V9_SIZE && number(it,LENGTH)!=SONG_V5_SIZE && number(it,LENGTH)!=SONG_V6_SIZE && number(it,LENGTH)!=SONG_V7_SIZE && number(it,LENGTH)!=SONG_V8_SIZE)return;
    if(!active){active=true;exporting=false;transfer_size=number(it,LENGTH);session=sid;offset=0;checksum=number(it,HASH);committed=false;notice("Receiving phone backup");}send(5,offset,0);arm();return;}
  if(op==4 && !active && committed && sid==last_session){session=sid;send(5,transfer_size,0);return;}
  if(!active || sid!=session)return;
  if(op==5 && exporting){if(number(it,STATUS)){cancel();active=false;notice("Phone rejected backup");return;}
    if(pending_op==2 && off==0){next();return;}
    if(pending_op==3){size_t n=transfer_size-offset;if(n>256)n=256;if(off!=offset+n)return;offset=off;next();return;}
    if(pending_op==4 && off==transfer_size){cancel();active=false;notice("Backup saved on phone");}return;}
  if(exporting)return;
  if(op==3){Tuple *t=dict_find(it,DATA);if(!t || t->type!=TUPLE_BYTE_ARRAY || !t->length || t->length>256 || off+t->length>transfer_size){send(5,offset,1);return;}
    if(off==offset){memcpy(storage_buffer()+off,t->value->data,t->length);offset+=t->length;}send(5,offset,0);arm();return;}
  if(op==4){cancel();bool ok=offset==transfer_size && checksum==hash(storage_buffer(),transfer_size);Song *candidate=ok?storage_candidate_acquire():NULL;ok=ok && candidate && song_unpack(candidate,storage_buffer(),transfer_size);
    if(ok && storage_buffer()[0]<7)song_upgrade_roles(candidate);
    if(ok){ok=storage_checkpoint(song,io) && storage_save(save,candidate,io);if(ok)*song=*candidate;}storage_candidate_release(candidate);committed=ok;last_session=session;active=false;send(5,offset,ok?0:1);notice(ok?"Backup restored / saved":"Restore rejected / unchanged");}
}
void backup_init(Song *s,SaveState *ss,const StorageIO *i,void (*cb)(const char *)){song=s;save=ss;io=i;notice=cb;app_message_register_inbox_received(received);app_message_open(512,512);}
bool backup_busy(void){return active;}
void backup_deinit(void){cancel();app_message_deregister_callbacks();}
