# Build, test and install

[Documentation](README.md) · [PebbleGroove](../README.md)

## Upgrade from Wrist Groove

PebbleGroove keeps the same app UUID, so installing this PBW updates the existing app. All four saved patterns, notes, velocities, cutoff locks, patches, levels, mute choices, tempo, swing and volume are migrated:

- Old Kick → track 4; Snare → track 5; Hat → track 6; old synth track → Bass, track 2.
- New Lead, Chords, Perc and Arp tracks start empty, ready to sequence, so an existing song gains no unexpected notes.
- Migrated effects start bypassed to preserve the old arrangement.
- Old saves are removed only after the new snapshot commits successfully.

Older saves migrate automatically, retaining existing parameters and envelope mode. The current version uses a lossless **8,670-byte** v13 packed song, two checksummed banks with commit records written last, plus one Undo snapshot. Old v5 saves and user presets gain **Drive Off**. Together the snapshots use about 24 KiB, within the tested firmware's 1 MiB capacity. The previous bank remains valid through migration until the new commit succeeds. Delay's µ-law storage makes echoes slightly different from older PCM fixtures: the v0.3 fixture measures **0.109% RMS difference**. Stop or exit normally to save; force-quitting before saving can lose recent edits.

## Build and install

Developed with Pebble SDK **4.44**, Pebble Tool **5.3.0** and recent PebbleOS with the Speaker API.

```sh
cd pebble-groove
npm ci
pebble build
pebble install --cloudpebble build/pebble-groove.pbw
```

The bundle includes the watchapp, foreground phone player and native file-access helper. Playback remains mono 16 kHz. The stopped audio engine lends memory to load/import/save operations; live Undo checkpoints stream one chunk at a time so they never overwrite audio state. See the release validation file for the measured watch memory footprint and test results.

The latest development bundle is [releases/pebble-groove-0.20.0.pbw](../releases/pebble-groove-0.20.0.pbw). Open it with the Pebble mobile app, or build `build/pebble-groove.pbw` from source. Older builds and raw recordings remain local and are excluded from Git.

## Tests and previews

Previews are included under `docs/previews/`. Scripts generate local recordings and logs under ignored `artifacts/`; those outputs are not part of the repository.

```sh
sh tests/run.sh
```

Native tests run the actual DSP, editor geometry and storage code under AddressSanitizer/UndefinedBehaviorSanitizer. They cover timing at every supported tempo, swing, block-size invariance, eight-track output, extended chords, all four effects, effect isolation and tails, mute/solo, extreme settings, EQ frequency response, exact flat EQ bypass, digital master level, unclipped-bus compression, maximum EQ/makeup headroom, lossless save round trips, every interrupted-write position, corrupted-bank fallback, storage quota, and migration from real v0.1/v0.2/v0.3/v0.4 save fixtures. Additional synthesis tests check v0.3 audio regression within 1% RMS after echo compression, oscillator tuning/mixing, FM algorithms/feedback, all LFO routes and timing/retrigger, block invariance with active modulation, measured PolyBLEP alias reduction, and eight fully loaded Analog/FM4 engines.

`artifacts/demo.wav` (generated locally) is a 16-second render of the four new eight-track patterns. Screenshots and [artifacts/preview.gif](../docs/previews/preview.gif) are from the Time 2 emulator. `artifacts/synthesis-audio.wav` (generated locally) records actual emulator audio during Analog/FM4/LFO editing; [artifacts/validation.json](../releases/validation-0.20.0.json) identifies the tested bundle and source.

For an isolated emulator that does not disturb another project:

```sh
python3 tests/start_emulator.py --fresh
python3 tests/synthesis_walkthrough.py
```

The synthesis walkthrough edits independent oscillators, operator routing/levels/decay and four LFOs across two tracks during playback, then compares the rendered settings after restart. Requires Pillow. Master/EQ and earlier eight-track walkthroughs remain in `tests/`. For real old-PBW upgrades, start a **fresh** private emulator and run `python3 tests/emulator_walkthrough.py --migration-v2` (v0.2) or `--migration` (v0.1).

`--fresh` replaces only this project's private test flash image; stop that private emulator first. Its PID and monitor port are in `build/emulator.json`; send `quit` to that monitor to close it and finalize the WAV. Native, migration and UI testing do not modify the physical watch's song.

The workflow/editor capture scripts use the Pebble tool Python environment (which supplies `websocket-client`); run `tests/workflow_walkthrough.py` there after starting the private emulator and making an initial install. `tests/phone_config.py` opens/closes its phone settings, and `tests/phone_backup_browser.js` accepts `PLAYWRIGHT_PATH` and `CHROMIUM_PATH` for an external browser test installation.

Additional workflow tests cover all chord shapes/inversions/spreads, ADSR gates/ties/legato/glide, bounded polyphony, zero-valued parameter locks, song chains, presets, Undo and the backup protocol with retries and malformed input. Phone settings are exercised in a browser and transfer checks run against the emulator.

Code is split between `src/c/groove.c` (DSP/sequencer), `src/c/synthesis.c` (oscillators/operators/modulation), `src/c/storage.c` (codec, snapshots and migration), `src/c/workflow.c` (chords/envelopes/presets), `src/c/backup.c` and `src/pkjs/` (phone backup), and `src/c/main.c` (watch UI and nonblocking PCM transport). Playback preloads audio before the first UI draw; the private eight-engine probe checks the resulting recording for internal silence gaps. To repeat that load test, run `tests/engine_stress_walkthrough.py` followed by `tests/playback_probe.py` on the private emulator. These change only the emulator song. The app targets Time 2 only. Real-watch battery life and worst-case CPU margin remain to be measured.




The final v0.8 emulator stress song uses eight32nd-note arps at240 BPM, all six sound sources, three-octave extended chords, shared20-voice polyphony, glide, maximum Soft Drive and other FX. It recorded no internal zero runs of5 ms or more (longest0.023 ms), with maximum steady refill time34 ms. An exact arithmetic optimization reduced envelope/glide CPU work;64,000 stress samples matched the previous math bit-for-bit. This is emulator evidence; real-watch CPU headroom and battery life remain unmeasured.

### Building and testing the phone page

The generated `phone/config.html` and its source manifest are checked in, so a normal `pebble build` needs only the Pebble SDK. When changing shared DSP, the phone wrapper, page or protocol, regenerate it with installed Emscripten:

```sh
sh tools/build_phone.sh
pebble build
sh tests/run_phone.sh
# Optional browser tests; install Playwright separately or set PLAYWRIGHT_PATH.
sh tests/run_phone.sh --browser
```

The build rejects stale phone DSP/page assets. Browser tests exercise foreground WebAudio/WASM, pattern queues, native-file bridge mocks, file import and actual browser downloads. Native/WASM PCM is compared byte-for-byte. `tests/session_touch_walkthrough.py` uses the private emulator’s QMP touchscreen to check disabled/enabled touch, grid taps/swipes, ADSR dragging, scope and primary watch playback; `tests/phone_control_watch.py` checks phone-ready acknowledgements, stale sessions and Perc presets. Actual Android/iOS file pickers and audio routing still require checking on a phone.

## App Store preparation

The 0.17.0 publishing kit includes listing copy, release notes, a launcher icon, both store icons, five native-size screenshots and a banner. See [PUBLISHING.md](../PUBLISHING.md) for assets, verification details and the submission command. This candidate is prepared locally; it has not been published.

Fixed watch menu labels are packed into flash resources from `resources/ui-labels.json`. Run `python3 tools/build_ui_labels.py` after editing them; the watch build checks for stale resources.


Chord banks are compiled from `resources/chord-banks.json` by `python3 tools/build_chord_banks.py`. The watch reads compact note/name records from flash only when selecting or triggering a chord; native and WASM use the same generated note table. Bank 0 preserves legacy free-chord audio. v13 adds one bank byte per track and user preset; v1–v12 imports default it to zero. Rebuild generated assets in order: chord banks, demos, blank song, phone player, then `pebble build`. Menu-only inlining is restricted to retain RAM headroom; DSP optimization flags are unchanged.
