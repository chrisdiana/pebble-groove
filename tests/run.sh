#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/tests artifacts
python3 tools/build_ui_labels.py --check
cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c tests/test_groove.c -o build/tests/test_groove
build/tests/test_groove artifacts/demo.wav
cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c -DGROOVE_WATCH tests/test_storage.c -o build/tests/test_storage
build/tests/test_storage

cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_synthesis.c -lm -o build/tests/test_synthesis
build/tests/test_synthesis
cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_workflow.c -o build/tests/test_workflow
build/tests/test_workflow
node tests/test_backup.js
cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_engines.c -lm -o build/tests/test_engines
build/tests/test_engines
cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_drive.c -lm -o build/tests/test_drive
build/tests/test_drive

cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_arp.c -o build/tests/test_arp
build/tests/test_arp
cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_timbre.c -o build/tests/test_timbre
build/tests/test_timbre

cc -std=c11 -O1 -Wall -Wextra -Werror -Isrc/c tests/test_editors.c -o build/tests/test_editors
build/tests/test_editors

node tests/test_phone_bridge.js

cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_eq.c -lm -o build/tests/test_eq
build/tests/test_eq

cc -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_demo.c -lm -o build/tests/test_demo
build/tests/test_demo

python3 tests/test_transport_redraw.py

cc -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c tests/test_realtime_fx.c -o build/tests/test_realtime_fx
build/tests/test_realtime_fx

cc -std=c11 -O2 -Wall -Wextra -Werror -Isrc/c tests/test_waveform_tables.c -o build/tests/test_waveform_tables
build/tests/test_waveform_tables

python3 tests/test_audio_queue.py
python3 tests/test_playback_stalls.py

cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c -DGROOVE_WATCH tests/test_song_slots.c -o build/tests/test_song_slots
build/tests/test_song_slots
cc -std=c11 -O2 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_demo_library.c -lm -o build/tests/test_demo_library
build/tests/test_demo_library

cc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c tests/test_pwm_width.c -o build/tests/test_pwm_width
build/tests/test_pwm_width

cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c tests/test_eq_editor.c -o build/tests/test_eq_editor
build/tests/test_eq_editor

cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c tests/test_track_edit.c -o build/tests/test_track_edit
build/tests/test_track_edit

cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -DGROOVE_WATCH -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_song_reset.c -o build/tests/test_song_reset
build/tests/test_song_reset
cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_chord_banks.c -o build/tests/test_chord_banks
build/tests/test_chord_banks

cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_lfo_clock.c -o build/tests/test_lfo_clock
build/tests/test_lfo_clock

cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_eq_exact.c -o build/tests/test_eq_exact
build/tests/test_eq_exact

python3 tests/test_audible_playhead.py
cc -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c tests/test_playback_clock.c -o build/tests/test_playback_clock
build/tests/test_playback_clock
