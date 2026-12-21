#ifdef GROOVE_WATCH_UI
#include <pebble.h>
#include "ui_labels.h"
#include "ui_names.h"
const char *ui_name(unsigned group,unsigned row){
 static char text[4][24];static uint8_t next;
 char *out=text[next++&3];resource_load_byte_range(resource_get_handle(RESOURCE_ID_UI_LABELS),(UI_LABEL_OFFSETS[group]+row)*24,(uint8_t *)out,23);out[23]=0;return out;
}
#endif
