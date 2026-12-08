#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/phone
emcc -Oz -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c phone/dsp.c -sMODULARIZE=1 -sEXPORT_NAME=createGrooveDSP -sSINGLE_FILE=1 -sENVIRONMENT=web,node -sFILESYSTEM=0 -sINITIAL_MEMORY=8388608 -sSTACK_SIZE=1048576 -sEXPORTED_FUNCTIONS='["_pg_load","_pg_start","_pg_render","_pg_queue","_pg_solo","_pg_scope_track","_pg_scope","_pg_scope_pos","_pg_pattern","_pg_step","_pg_finished","_pg_volume","_malloc","_free"]' -sEXPORTED_RUNTIME_METHODS='["HEAP16","HEAPU8","HEAP8"]' -o build/phone/dsp.js
python3 tools/build_phone.py
