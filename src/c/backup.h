#pragma once
#include <pebble.h>
#include "storage.h"
void backup_init(Song *song,SaveState *save,const StorageIO *io,void (*changed)(const char *));
void backup_export(void);
void backup_set_control_handler(void (*handler)(DictionaryIterator *));
bool backup_busy(void);
void backup_deinit(void);
