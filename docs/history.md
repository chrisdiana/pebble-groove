# Development history

[Documentation](README.md) · [PebbleGroove](../README.md)

### Playback performance update (0.8.1)

Solo and mute now suspend inaudible track Drive/FX/EQ processing. Voice envelopes and LFO clocks continue; rejoining a channel clears its suspended effect history to avoid replaying stale delay/reverb tails. Song format and saved settings remain version 7.

A five-run native benchmark of 20 seconds of the default song reduced solo rendering from 62.87 ms to 34.30 ms (45%); default full-mix and solo PCM hashes remained identical. These host timings do not establish the real watch's audio deadline. `artifacts/dropout-comparison.txt` records the results; the original silent-track processing regression is in `artifacts/dropout-red.txt`.

To benchmark a build, compile the DSP sources plus `tests/bench_playback.c` into a shared library with optimization, then run `python3 tests/bench_playback.py path/to/library.dylib`. The benchmark reports median render time and PCM SHA-256 for full mix and solo.

### Full-mix refill update (0.8.2)

Audio production now yields after each 256-sample block instead of rendering up to five blocks in one callback. The first playback redraw waits until speaker backpressure confirms a full queue; subsequent playback redraws run at five updates per second. Successful writes request a 1 ms refill, while a full queue retries after 5 ms. This preserves the 16 kHz stream and all eight tracks/effects.

Compressor percentage scaling uses exact quotient/remainder arithmetic instead of software 64-bit division, with a bounded 32-bit gain calculation and wide fallback for high master levels. A 100,000-input differential test verifies both output and detector/gain state against the original arithmetic. Default full-mix and solo PCM hashes match the previous build. The ARM compressor has one remaining wide divide site (high-headroom fallback), down from three. Native host full-mix timing improved from 90.38 ms to 86.40 ms per 20 audio seconds; host timing does not measure watch headroom.

Stop logs include maximum render-block time, callback scheduling gap and drawing time. Fractional-clock differences handle second rollover; measurements assume each individual operation/gap is shorter than one second. The first smaller-callback experiment exposed a 32 ms startup gap at 208 ms in QEMU; deferring the initial draw until the queue is full eliminated it in the default-song rerun. Real-watch stuttering remains unconfirmed until physical playback is checked.

### Voice and modulation update (0.8.4)

Shared polyphonic voices are indexed once per sample into per-track masks instead of scanning all 12 slots eight times. Rendering retains the same track/voice order, including noise RNG order. Modulation interpolates only routes whose values are moving, and recalculates pitch scaling only while pitch modulation moves. LFO clocks continue at the existing control rate, including Off LFOs, so enabling an LFO preserves its phase.

Five-run host medians: default full mix 84.85→75.43 ms per 20 audio seconds (11% less), solo 34.88→22.39 ms (36% less). Eight-arp stress full mix 259.70→251.95 ms (3% less). Default, solo and stress PCM hashes are unchanged. A further 320,000-sample differential run covers all LFO shapes/routes/sync settings plus depth/Off changes during playback and matches exactly. All native ASan/UBSan tests pass. These measurements do not establish physical-watch headroom or prove the remaining stutter is resolved.

Additional 0.8.4 changes: analog pulse-width work runs only for audible square oscillators; the unmodulated width uses exact 32-bit quotient/remainder scaling. Saw, triangle, sine and zero-level oscillators skip that work, and zero pulse modulation skips its wide division. Combined-change host medians were 85.91→76.74 ms for default full mix and 35.13→22.69 ms for solo, with identical PCM. The full eight-arp stress comparison also remained bit-exact (264.40→260.00 ms).

An intermittent startup failure was reproduced as 31.93 ms of internal silence immediately after the first 16 ms. Play now renders a complete 32 ms block before opening the speaker, writes that prepared block immediately, then resumes 16 ms cooperative refills. The first final-build capture passed with a longest internal zero run of 0.045 ms, max render 5 ms, callback gap 12 ms and draw 6 ms in QEMU. Runtime heap was 2736 bytes.

### Chord note editor (0.8.5)

For the Chords instrument, holding UP in Steps opens Note followed by Chord (track), Hit and Velocity. The same track-wide chord quality setting has moved out of Sound and Voice/chord for this instrument. Other instruments retain their existing chord menus. Root notes remain per step; quality remains shared by the track. Conditional row mapping preserves submenu selection and Back navigation. Verified Minor→Major editing, Locks/oscillator/voicing return paths and unchanged Lead note editing in private Emery QEMU.

### Expanded synthesis (0.9.0)

Adds Analog sub/noise mixer levels, four selectable filter modes and five LFO destinations for oscillator1/2/3, sub and noise levels. v8 stores the new controls and widened LFO destination IDs; v7 user instrument choices remain intact during upgrade. Legacy factory sound and active legacy-LFO renders match 0.8.5 bit-for-bit.

The bounded runtime envelope state is now16 bytes; the801-entry Q20 pitch-ratio table uses exact signed residuals against an affine baseline, reducing its storage from3204 to1602 bytes without interpolation. This offsets the added voice/filter/modulation state. Native tests cover filter response, sub tuning, deterministic noise, all five new LFO destinations,20voice LP4/sub/noise extremes, preset/codec round trips, old backup formats and interrupted v7→v8 writes.

### Interface and phone expansion (0.10.0)

Adds Session output/touch preferences, foreground phone audio, file backup controls, touch pattern editing, waveform/ADSR views and engine icons. Sixteen factory patches are appended. Perc has stored drum-model metadata; legacy Kick/Snare/Hat/Toms IDs remain accepted internally so saved songs sound the same. v9 explicitly stores the Perc preset model. Streaming Undo plus a stopped-only packed buffer recovers the memory needed for the new interface.

### Sound menu cleanup (0.10.3)

Attack and Decay are edited in Amp envelope, alongside Sustain and Release. Engine-specific controls are grouped in Engine settings, including direct editing of the selected Arp source. Chord and Voice / chord are at the bottom; the dedicated Chords engine retains chord quality in note editing. Back restores the parent menu selection. [Sound menu](../docs/previews/menu-sound-bottom.png) · [Engine settings](../docs/previews/menu-fm4.png).

The Filter submenu groups cutoff, resonance, filter type and filter envelope. Per-step cutoff locks remain in note editing; existing saved filter settings are unchanged.

### Filter, effects and graphic EQ (0.11.0)

Sound → Filter groups Cutoff, Resonance, Filter type and Filter envelope. Effects now opens separate Chorus, Delay, Reverb, Compressor and Drive pages. Track and master EQ have five graphic bands, preamp, bypass and a touch-editable gain curve. v10 stores all EQ settings in songs, Undo, user presets and backups; v1–v9 saves migrate automatically. Whole-program optimization keeps the additions within watch RAM.

[Filter controls](../docs/previews/filter-menu.png) · [Effect pages](../docs/previews/effects-submenus.png) · [Track graphic EQ](../docs/previews/graphic-eq-track.png) · [Master graphic EQ](../docs/previews/graphic-eq-master.png).

Track → EQ opens the same channel EQ directly; Back returns to the selected EQ shortcut. Opening EQ through the mixer returns to the channel controls.

### Compact layout (0.14.0)

The overview shows all eight tracks and Session together. Session contains the global mixer, which shows all eight channels and Master at once. Track → Mixer still opens that track’s channel controls. Pattern number and a transport icon occupy the top right; tempo and swing are edited in Session. Triangle means playing, square means stopped, yellow clock means waiting for phone audio, and a red slash indicates the watch speaker is muted. Footers use one small line. The step grid, envelope/scope plots and parameter lists use the freed space, with matching touch targets.

[Compact overview](../docs/previews/compact-overview.png) · [Expanded step grid](../docs/previews/compact-grid.png) · [All-channel mixer](../docs/previews/compact-mixer.png).

### Transport and track order (0.15.0)

Playback refreshes the transport icon even when every speaker write succeeds. Normal and queued pattern labels are centered beside the icon. The default order is Lead, Bass, Chords, Arp, Kick, Snare, Hat, Perc. v12 migrates complete tracks from v1–v11 songs and backups, preserving notes, sounds, effects, EQ and mute state.

Factory preset names use a flash resource to retain watch heap capacity; regenerate it with `python3 tools/build_preset_names.py` when changing factory labels.

### Demo performance and Session mixer (0.15.1)

Mixer is the first Session item. Flat EQ and zero-amount chorus skip redundant mixing calculations while retaining filter/buffer history for live edits. The full-demo native benchmark runs about 16% faster with identical PCM output. Native sanitizer and phone parity tests pass. The emulator does not reproduce the reported physical-watch stutter; real-device confirmation remains necessary.

### Session navigation (0.15.2)

The main-screen row is SESSION. Its first three items are Mixer, Arrangement and Undo; other items follow in their previous relative order. Back from Arrangement returns to its Session row.

Physical-watch logs after the previous optimization still show timing spikes (62 ms render, 29 ms callback gap, 26 ms draw); emulator playback does not reproduce these. The remaining stutter is unresolved.

### Audio deadlines (0.15.3)

FM operator modulation and feedback now use exact 32-bit percentage scaling, removing software 64-bit division from the operator sample loop on ARM. Audio output remains byte-identical. The watch pump estimates queued playback time from accepted PCM bytes and elapsed time. Its initial transport update waits for 32 ms of audio; subsequent automatic redraws require a 64 ms reserve. Under load the play cursor and meters may update less often so audio has priority. User input still redraws immediately.

The real-pump regression reproduces slow rendering with a 26 ms redraw: the old scheduler performs nine unsafe refreshes and the new one only the initial transport update. Native sanitizer, phone parity and emulator playback checks pass; physical-watch confirmation of the remaining stutter is still required.

### Cached effects, Eco mode and Session icon (0.16.0)

Session has a gear icon on the main screen. Session → Eco mode sits directly below Audio output and defaults Off. It is a device preference, retained across restarts and demo loads, and does not travel in song backups. Changing it stops watch playback; restart to use the selected quality. Phone playback retains full quality.

Normal mode caches effect coefficients once per render block, refreshing them at pattern boundaries. Reverb ring positions are shared across channels. Zero-amount chorus, delay and reverb skip their buffer processing; re-enabling starts fresh wet history, with a short chorus fade. Mute/solo rejoin invalidates old buffers without large synchronous clears. A comparison across the complete demo and all eight solo tracks matched 2,880,000 Normal-mode PCM samples exactly to v0.15.3. Enabling an effect after bypass intentionally does not restore an old hidden tail.

Eco retains every track and the 16 kHz synth engine. Chorus interpolation runs at 8 kHz, and delay/reverb at 2 kHz instead of 4 kHz, with time parameters adjusted to retain musical timing. Wet effects have lower bandwidth; Eco is not bit-identical to Normal. Both modes render a 100 ms delay at the expected time, and the full Eco demo passes the no-clipping and block-invariance checks.

Speaker refills use 128-sample blocks while the estimated queue is low and 256-sample blocks with headroom, keeping the existing 512-sample startup buffer. Sine and wavetable data use lossless symmetry packing; every reconstructed sample is tested against original binary fixtures. Physical-watch stutter confirmation is still required; desktop/emulator timing is not a watch performance guarantee.

[Eco settings](../docs/previews/eco-settings.png) · [Session gear](../docs/previews/compact-overview.png).

### Buffered start (0.16.1)

Physical v0.16.0 timing showed full-mix renders up to 15 ms, callback gaps up to 28 ms and 26 ms redraws, without any full-queue backpressure. A solo run sounded clean and regularly filled the queue. This narrowed the next candidate to stream reserve and scheduling; it did not prove all remaining stutter had the same cause.

Watch playback now submits a 128 ms silent lead-in before its prepared first music block. This builds queue reserve cheaply, retains every music sample, and uses a small temporary zero buffer rather than another permanent PCM allocation. The first redraw waits until priming has completed. Both Normal and Eco use the lead-in; phone playback is unchanged. Starting playback has an extra short delay.

`python3 tests/test_audio_queue.py` exercises the actual pump with synthetic watch-sized render peaks, 26 ms redraws and 28 ms scheduling stalls. v0.16.0 reproduces a post-start silence gap; v0.16.1 passes all 16 render-spike phases with exact PCM ordering. An optional C source path lets the test check an older pump. Emulator playback also passes; physical-watch confirmation remains required. Stop logs now include elapsed milliseconds alongside generated music samples, to distinguish a draining reserve from sustained DSP overload.

### Chord banks and clean-slate songs (0.20.0)

Added 100 chord banks / 1,200 supplied voicings across 34 styles, a 12-pad chord picker, chord names in the existing step grid, button/touch progression entry and finite watch-speaker auditions. Track bank choices follow linked/independent pattern sound settings and persist in slots, patches and v13 backups. Existing songs migrate with free chord mode intact. Session → Reset song has a Cancel-first confirmation, silent starter patterns, preserved slots/user presets/preferences and Undo recovery.

### Playback recovery after slow frames (0.20.1)

The previous pump switched to 128-sample refills when its queue estimate fell below 64 ms. A replay of 38 ms drawing work, 39 ms scheduling delays and periodic render spikes reproduced both speaker gaps and playhead refresh starvation: after the reserve fell, small refills recovered too slowly, and automatic redraws kept waiting for headroom. The 60-second regression produced 1,257 ms of unintended silence and a 58.8-second playhead hold.

Playback now reuses all 512 samples of the existing PCM buffer for each render, reducing refill/timer overhead. Automatic frames require 96 ms of estimated queued audio to budget a slow draw, the next render and scheduling delay. Priming, sample rate, synth voices and effects are unchanged; there is no new PCM allocation. With a conservative 2,048-sample modeled speaker FIFO, all 16 render-spike phases pass a 60-second replay with exact PCM order, no silent gaps and playhead holds under 350 ms. Emulator validation exercises all 16 steps and Song pattern transitions. Physical listening is still needed to assess any remaining DSP overload in a particular song.

### Exact LFO clock arithmetic (0.20.2)

Tempo-synced LFO increments used a software 64-bit divide on every 1 kHz control tick, for up to 16,000 calls per second when all LFOs are synced. Quotient/remainder identities now compute the same increments using bounded 32-bit products and power-of-two shifts. No clock caching, phase reset, modulation-rate reduction or added PCM buffer is involved. Inactive LFOs still advance, including sample-and-hold RNG wrap events.

ASan/UBSan checks cover 482,400 combinations of every valid tempo, free rate, sync setting and representative phase/wrap state against the previous wide formula. A differential render with all LFO shapes/routes and mid-play Off/depth changes matches all 320,000 samples. Default full-mix and solo hashes are also unchanged, and phone/native PCM parity passes. The Cortex-M33 assembly has zero software wide-divider call sites in `synthesis_tick`, down from one. Host full-mix medians were essentially unchanged (78.71 vs 78.53 ms per 20 audio seconds); host timing does not establish watch CPU headroom or prove the remaining physical stutter is eliminated.

### Physical-stutter follow-up (0.20.3)

A physical v0.20.2 run still stuttered: 39 ms maximum render time for a 32 ms PCM block, 31 ms maximum drawing time and 34 ms maximum scheduling gap, with no full-queue returns in the captured 7.27 seconds. The synthetic peak replay passed, so that model does not establish the physical cause or capture the duration of any render bursts. Stop logs now include mean render time and the number of steady blocks exceeding 32 ms.

Home, Mixer and generic menus no longer repaint unselected rows over the freshly cleared background. Eight Condensed/Expanded emulator captures remain pixel-identical; Condensed Home avoids 28,880 redundant fill pixels per full frame. DSP prepares track/master EQ coefficients and gains once per render block and at pattern boundaries. Crossovers use an algebraically identical single-product recurrence, retaining exact filter state and signed rounding. Bounded voice gain/cutoff products use 32-bit arithmetic, and drum pitch bends skip their completed sweep. Voices, sample rate, envelopes, filters and effects remain active.

ASan/UBSan checks compare 276,864 EQ samples and complete filter state across all 1,442 valid frequency combinations, changing gains/preamp/bypass and full-range inputs. Differential PCM checks cover live EQ edits and Song boundaries, and modulation changes; native/phone audio parity and the full native suite pass. Cortex-M33 voice code has zero signed wide-divider call sites, down from two; drum wide division remains during the active sweep. Host full-mix timing changes were small/noisy and are not claimed as physical-watch improvement. The next physical listening/timing capture is required.


### Audible transport and drawing budget (0.20.4)

The playhead previously followed the renderer ahead of the speaker queue. Recorded sample timestamps now advance the display at the estimated audible position, including pattern transitions and stopping within a section. The regression reproduces the old mismatch and tests pending PCM, startup silence, timestamp wrap and unchanged rendered audio.

Normal watch playback primes 384 ms of silence (auditions retain 128 ms), with no additional permanent PCM buffer. Automatic animation adapts to measured drawing cost at 100–300 ms intervals; static menus avoid continuous refresh. Home caches fixed track label glyphs and skips empty text. UI names move into flash resources to retain sufficient heap. Sample rate, voices, engines and effects are unchanged.

Native sanitizer tests, native/WASM audio parity, eight pixel-identical UI captures and emulator Song playback pass. The emulator observed 141 playhead changes, all 16 positions and four pattern labels with a longest hold of 174 ms. These measurements do not prove physical-watch stutter is resolved: additional startup reserve absorbs scheduling bursts, not sustained CPU overload. Versioned logs now include estimated queue empties and average/maximum drawing time; physical listening and timing remain required.
