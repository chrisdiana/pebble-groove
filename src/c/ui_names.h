#pragma once
/* Resource-backed names on the watch; native DSP keeps its constant strings. */
const char *ui_name(unsigned group,unsigned row);

/* Appended name groups in resources/ui-labels.json; keep earlier groups stable. */
#define UI_NOTE_NAMES 34
#define UI_DEMO_NAMES 35
#define UI_DRUM_NAMES 36
#define UI_AMP_NAMES 37
#define UI_ENV_NAMES 38
#define UI_VOICE_NAMES 39
#define UI_LOCK_NAMES 40
#define UI_SHORT_WAVES 41
#define UI_DEMO_KINDS 42
