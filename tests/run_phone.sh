#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
sh tools/build_phone.sh
mkdir -p build/tests artifacts
cc -O2 -Isrc/c src/c/groove.c src/c/workflow.c src/c/engines.c src/c/drive.c src/c/arp.c src/c/synthesis.c src/c/storage.c phone/dsp.c tests/test_phone_dsp.c -o build/tests/test_phone_dsp
build/tests/test_phone_dsp
node tests/test_phone_dsp.js
node tests/test_phone_bridge.js
if [ "${1:-}" = "--browser" ]; then node tests/phone_page_browser.js; fi
