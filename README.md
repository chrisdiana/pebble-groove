# PebbleGroove

**A full-featured groovebox on your wrist.** Build beats, write melodies and shape your own sounds with an eight-track groovebox for Pebble Time 2. Play through the watch’s speaker wherever inspiration strikes, or switch to the foreground phone player for headphone listening.

- **Create complete grooves:** four 16-step patterns, swing, pattern chaining, parameter locks and a dedicated arpeggiator.
- **Explore a full synth palette:** three-oscillator Analog, two- and four-operator FM, Wavetable, Pluck, Synth, Chords and Perc engines.
- **Start with inspiring sounds:** 61 factory presets, including classic-inspired basses, leads, pads and electric pianos, plus four slots for your own patches.
- **Go beyond basic chords:** 30 chord types, custom intervals, inversions and voicings.
- **Shape every track:** envelopes, LFOs, filters, chorus, delay, reverb, drive, compression and EQ, with a mixer and master processing.
- **Make it hands-on:** button controls, optional touch editing, live waveform displays and adjustable envelope graphs.
- **Keep your ideas:** save songs on the watch and export or import backup files through the phone app.

Version **0.17.0** · Pebble Time 2 (`emery`, 200 × 228). Standalone watch audio is the default. Optional phone playback requires the player page to stay open.

## Play and navigate

**Hold SELECT** to play or stop from any screen. The app opens stopped.

- UP/DOWN selects a track or field. SELECT opens it or enters value editing.
- While editing, UP increases and DOWN decreases; hold to repeat. SELECT or BACK finishes editing.
- BACK returns one level; from the overview it exits and saves.
- In the step grid, SELECT toggles a hit and **hold UP** opens note, velocity and cutoff-lock details.
- All eight tracks and **Session / Patterns** fit on the overview. The global mixer is under **Session → Mixer** (UP from the first Session row); each track retains its channel Mixer shortcut.

There are four independent, saved 16-step patterns, A1–A4. Session controls tempo (40–240 BPM), swing (0–50%), speaker volume, bar-boundary pattern switching and pattern copying. Hold SELECT to stop and save before copying or explicitly saving.

## Eight tracks

| Track | Default sound |
|---|---|
| 1 Lead | Four-operator FM |
| 2 Bass | Three-oscillator Analog synth |
| 3 Chords | Up to seven simultaneous chord tones |
| 4 Arp | Chord arpeggiator using a selectable synth source |
| 5 Kick | Pitch-swept sine drum |
| 6 Snare | Noise and pitched body |
| 7 Hat | High-passed noise |
| 8 Perc | Perc family: metallic percussion and drum presets |

Each track can use any instrument. Kick, Snare, Hat and Toms are presets of **Perc**, rather than separate choices in the instrument selector. Older songs retain their original drum sound generation. Track names describe their intended roles. The chord instrument plays up to seven simultaneous tones. For the Chords instrument, hold UP in Steps and choose **Chord (track)** directly below **Note**. Quality is shared by the track; each step supplies its root note. **Sound → Voice / chord** contains inversions and the voicing editor. Other instruments retain their Sound chord controls.

There are **30 chord types**: minor, major, sus2, sus4, diminished, augmented, power, major/minor sixths, dominant/major/minor/minor-major sevenths, half-diminished and diminished sevenths, dominant/major/minor ninths, add9/minor add9, dominant/minor/major elevenths and thirteenths, 7sus4, quartal, cluster and Custom. Custom supports 1–7 intervals, each −24…+36 semitones. Inversions 0–6 raise the lowest tone by an octave per inversion; spreads are Close, Open (alternate tones raised), Drop 2 and Wide. The custom interval editor is always available; select **Custom** quality to hear its intervals.

**Chord enabled** also applies the selected shape to Synth, Analog and FM engines, with one synth voice per tone. The Chords instrument always uses its internal chord generator. Voice mode offers Mono, Legato and Poly; Polyphony sets the per-track overlapping-note limit (1–7). A chord reserves at least its number of tones. There are eight dedicated voices plus **12 shared extra voices**, so the whole app is bounded at 20 simultaneous synth voices. Extra notes steal older voices under load; eight seven-note Analog/FM chords cannot all sustain their full voicings at once. The dedicated Chords engine generates up to seven tones inside one voice and is the more economical choice for several chord tracks.

The Sound menu contains Instrument, Tune, Engine settings, Filter, LFOs, Amp envelope, Presets, Voice / chord and Chord. **Sound → Filter** groups Cutoff, Resonance, Filter type and Filter envelope. Chord quality is last for non-Chords instruments; the dedicated Chords instrument keeps quality beside the root note in step editing. Edit the full ADSR in Amp envelope. Engine settings contains waveform for Synth/Chords, oscillators for Analog, FM amount/ratio for FM2, FM amount and operators for FM4, drum model for Perc, and the Wavetable/Pluck controls. Arp shows its six performance controls followed by its selected source engine’s controls. Sound changes apply at the next triggered hit. Level is in the Mixer.

Each step has a note (C0–C7), velocity (0–127; zero means rest), cutoff lock (Off or 1–100), gate length and tie, plus six additional parameter locks. Toggling a step on sets velocity to 100. Fresh installations include **Neon Causeway**, an original eight-bar demo using four patterns and a looping arrangement. Existing saved songs are retained on upgrade.

## Oscillators, FM operators and LFOs

Select **Sound → Instrument → Analog** or **FM 4** for the new engines. Existing **Synth** (one oscillator) and **FM 2** (two operators) remain available for old patches. Engine settings provides the selected engine’s oscillator/operator controls; LFOs remain in Sound.

### Analog

**Sound → Engine settings → Oscillators** has three independent oscillators, each with:

- Sine, triangle, saw or pulse (Square) waveform.
- Octave −2…+2 and detune −50…+50 cents.
- Level 0–100%; zero disables that oscillator unless a level LFO raises it.
- Pulse width 5–95%, used by the pulse waveform.

The Oscillators menu also includes **Sub level** and **Noise level**, both 0–100%. Sub is a sine wave one octave below oscillator 1, following its tuning and pitch modulation. Noise uses the existing deterministic white-noise source. Both levels start at zero in existing songs and factory presets. Sub/noise use the same one-third contribution scale as each main oscillator; reduce oscillator levels if a heavily layered mix distorts.

**Sound → Filter type** selects **LP 2-pole**, **LP 4-pole**, **High-pass** or **Band-pass** for any instrument. LP2 preserves the previous sound. LP4 adds two cascaded smoothing poles; high-pass and band-pass use complementary outputs from the existing poles. Cutoff, resonance, the filter envelope and cutoff/resonance LFOs remain available. Filter type and sub/noise settings apply on the next triggered note and are included in user presets.

The oscillators feed the existing amp envelope and selected resonant filter. Mixing uses a fixed division by three, so changing one oscillator's level changes its contribution rather than renormalizing the others. Saw/pulse use PolyBLEP corrections to reduce aliasing. Effective pulse width is bounded at high pitches, and frequencies are bounded below Nyquist; triangle and strong PWM can still alias at this sample rate.

### Four-operator FM

**Sound → Engine settings → FM operators** provides Algorithm, Feedback and four operator editors. Each operator has a ratio (0.5:1 or 1:1–8:1), level, and independent decay. Decay's **Amp env** setting follows the main envelope without an extra decay; other values add an operator-specific decay, allowing timbre to change during a note.

| Algorithm | Routing |
|---|---|
| Stack | 4 → 3 → 2 → 1 |
| Pairs | 2 → 1 plus 4 → 3 |
| Branch | 2, 3 and 4 → 1 |
| Mixed | 4 → 3 → 1 plus carrier 2 |
| Additive | Four carriers |

Feedback uses operator 4's previous sample. Sound → Engine settings → FM amount is the global modulation depth; feedback remains an independent control. Carrier mixing is normalized by the algorithm's carrier count. Synthesis and operator changes apply on the next hit. Strong FM can generate aliased sidebands despite the operator frequency bounds.

### Two LFOs per track

**Sound → LFOs** opens LFO 1 and LFO 2. They have independent settings:

- **Rate:** 0.1–10 Hz free-running, or a musical cycle length when synced.
- **Waveform:** sine, triangle, ramp, square or sample-and-hold.
- **Depth:** 0–100%; zero is exact bypass.
- **Destination:** pitch, cutoff, level, pulse width, FM amount, resonance, oscillator 1/2/3 levels, sub level, noise level or Off. The five oscillator/mixer destinations affect Analog voices, including an Arp using the Analog source.
- **Sync:** Free, 1/16, 1/8, 1/4, 1/2, one bar, two bars or four bars. When synced, Rate edits this same cycle length.
- **Retrigger:** restart that LFO on each note, independently of tempo sync.

Free-running LFO phases continue through rests and notes. Tempo changes alter synced speed without resetting phase. LFO settings apply live; the 1 kHz modulation clock follows sample counts and interpolates between control ticks.

At full depth, one LFO provides up to ±2 semitones of pitch, ±50 cutoff/resonance points, ±40 pulse-width percentage points, or ±100 FM-amount points. Level modulation attenuates from unity down to silence. Routes add before their bounds are applied. Cutoff modulation is applied after the patch/step cutoff lock; saved patch/step values remain unchanged. Pulse modulation affects Analog pulse oscillators; FM modulation affects FM2/FM4. Both LFOs start bypassed in migrated saves.

## Envelopes, glide and step locks

**Sound → Amp envelope** selects the original One shot mode or ADSR. Attack and Decay alias the existing sound controls; Sustain is 0–100%, Release is 0–2 seconds. A gate releases from the envelope's current level. Migrated songs keep One shot until you opt into ADSR.

**Sound → Filter → Filter envelope** adds signed amount (−100…+100%) with its own attack, decay, sustain and release. It combines with the step cutoff and LFO modulation. **Voice / chord → Glide** offers 0–2 seconds of pitch glide in cents; Always glides between notes, while Legato mode glides only when a note continues an active legato voice. Legato voice mode continues envelopes across adjacent occupied steps; a rest releases them.

Step details adds **Gate** (1–100% of the actual swung step) and **Tie**. An occupied tied step continues the preceding voice without retriggering; a rest breaks the tie. Ties retain the original pitch and patch. Gate and ties shape ADSR voices; legacy One shot amplitude remains its original finite attack/decay.

**Step details → More locks** has separate enable and value rows for resonance, channel level, pitch shift (−24…+24 semitones), FM amount, pulse width and delay wet amount. Explicit enable flags allow zero-valued locks. Cutoff remains the quick lock in step details. Channel level/delay locks apply to the track for that step, including tails, and reset to patch settings at the next unlocked step. Pitch, resonance, FM and pulse settings are captured on triggered voices.

## Arrangement, presets, Undo and backup

**Session → Arrangement** selects Pattern or Song mode, looping and 1–16 chain slots. Each slot selects A1–A4 and 1–16 repetitions. Song mode follows the chain at bar boundaries; with Loop off it releases voices after the final bar and allows a two-second effects tail before stopping. Manual pattern queues still apply at bar boundaries.

**Sound → Presets** offers **61 factory patches and four user slots**. The added bank includes Toms, deep/punch kicks, brush snare, closed/open hats, rim shot, shaker, sub foundation, noise bass, LP4 velvet, bandpass keys, pulse motion, dust arp, glass bells and warm string. Existing user slots retain their saved identities. SELECT loads a factory/occupied user slot, or saves into an empty user slot. **Hold UP** over a user slot to overwrite it with the current sound. A preset includes engine, envelopes, voice/chord settings, oscillators/operators/LFOs, effects, EQ and level; it preserves sequencer steps and mute choices.

**Session → Undo** restores one previous edit or operation. Entering a value editor checkpoints once; grid toggles, mute, copying, preset operations and restoring a backup also checkpoint. Stop playback before Undo. The checkpoint lives in persistent storage, keeping audio RAM available. Undo is one level, without redo.

**Session → Backup → Send to phone** captures a song snapshot. In PebbleGroove’s settings in the phone app, use **Get song from watch**, then **Save backup file** and choose a folder. **Import backup file** opens a file picker and restores a validated JSON backup to the watch. The phone app asks for access only to the file or folder you choose. A text fallback remains under Text fallback for older workflows. Song transfers stop watch playback; restoring stops phone playback as well.

Backups include all patterns, tracks, patches, FX/EQ/master, arrangement and user presets. Transfers acknowledge offsets and retry; invalid or incomplete imports leave the song unchanged. The current format is **v12 (8,634 bytes)**, with v5–v11 JSON import and v1–v11 on-watch save migration. Audio output and touch are device preferences and are not changed by importing a song.

## Phone output and touch

**Session → Audio output** selects **Watch** (default) or **Phone**. For phone playback, open PebbleGroove’s settings in the current Pebble mobile app (2.0 or later), tap **Enable phone audio**, then choose Phone on the watch and hold SELECT. The watch sends a song snapshot; the phone runs the same C DSP compiled to WebAssembly and follows the phone’s media/headphone output. Keep both the watchapp and the phone player open. This is foreground playback, not background or screen-locked audio. Buttons on the watch still start/stop playback, queue patterns and edit sounds; completed edits synchronize through fresh snapshots. Switch back to Watch for standalone playback.

**Session → Touch** is Off by default. When enabled, tap steps to toggle hits and swipe horizontally across the grid to change patterns (queued at a bar boundary while playing). Tap a menu row to select it, then tap again to open/edit. Tap the top-right transport icon to play/stop. Buttons always remain available. System touch must also be enabled on the watch. The sensor is unsubscribed when the app preference is off or the window disappears.

## Waveforms, envelopes and engine icons

**Track → Waveform** shows a small live trace of the selected track after channel effects/EQ/level and before the master bus. UP/DOWN changes tracks; SELECT opens its Sound menu. The trace is captured during rendering and only collected on the watch while the view is open. Phone mode sends the phone-rendered trace back to the watch. The Oscillator editor also shows a static wave-shape preview; touch the preview to cycle shape, or edit Waveform with buttons.

Amp and Filter envelope pages show editable ADSR curves above their parameter rows. Use UP/DOWN, SELECT and repeat as before, or drag Attack, Decay, Sustain and Release handles. Mode/filter amount remains in the first row. The curve is a schematic of the settings; exact times and sustain percentages are shown in the rows. In One shot mode the unused sustain/release portion is dimmed. Small engine icons appear next to tracks and the instrument setting.

[ADSR touch editor](docs/previews/adsr-touch.png) · [Live waveform](docs/previews/live-waveform.png) · [Phone player and files](docs/previews/phone-player-files.png)


## Wavetable and Pluck engines (v0.6)

Select **Sound → Instrument → Wavetable / Pluck**, then **Sound → Engine settings**. Settings apply on the next triggered note. Six new factory patches are appended in **Sound → Presets**: Glass scan, Vocal sweep, Digital pad, Soft pluck, Bright string and Metal pluck. The four user slots follow all factory patches and retain their saved identities.

### Wavetable

- **Bank:** Shapes, Hollow, Vocal or Metal. Each contains five harmonic frames.
- **Position:** 0–100%, smoothly interpolating between frames.
- **Scan depth:** 0–100%, moving around the base position within a note.
- **Scan rate:** Stopped or 0.1–10 Hz. Each new voice starts its own scan phase.
- **Brightness:** 0–100%; zero is sine, higher values blend in the morphed frame.

The built-in tables have two harmonic levels, with crossfades to reduced-harmonic frames and then sine at high pitches to reduce aliasing. Phase lookup and frame morphing interpolate. Output remains bounded below Nyquist. **LFO → Pulse** modulates wavetable position; the two normal LFOs remain independent of the engine's scan. Pitch, cutoff, resonance and level modulation also apply.

### Pluck

A Karplus–Strong feedback string excited once per note, with a fractional internal clock and 2–64 samples per voice. This is a decaying physical string model, with no continuously injected noise.

- **Damping:** 0–100%; higher values darken the output without changing the tuned feedback filter.
- **String decay:** 0–100%; controls loss in the resonator. Higher values sustain longer. This is separate from the amp envelope's Decay.
- **Brightness:** 0–100%; controls the excitation's high-frequency content.
- **Pick position:** 5–95%, shaping the initial harmonic balance.
- **Noise mix:** 0–100%; blends a pitched sine excitation with noise.

Treble strings naturally decay faster than bass strings. The common amp envelope and gate can shorten a string's natural tail; use ADSR release to let it ring. Pitch LFO, glide, ties and legato are supported. Large legato pitch changes resample the string state rather than adding another excitation. The Pulse-width step lock also sets pick position for the next Pluck note. The existing chord choices and shared polyphonic pool apply to both new engines.

Both engines use the existing track FX, EQ, mixer and master processing. Synth parameters share storage across engines: switching instruments preserves their bytes; use a factory or user preset for a complete starting patch. The new engines retain all existing song and user-preset settings through the v6 codec migration. New instrument IDs require v0.6 or newer to play; v0.5 cannot load patches containing them.

`artifacts/new-engines-demo.wav` (generated locally) is a 16-second native render featuring both engines. `artifacts/new-engines-audio.wav` (generated locally) records actual emulator playback while editing them. [artifacts/new-engines-preview.png](docs/previews/new-engines-preview.png) shows the two editors and preset pages. Repeat UI capture with `tests/new_engines_walkthrough.py` using the Pebble tool's Python environment. New native tests cover isolated pluck tuning (within two cents at the tested C0–C7 notes), decay controls, high-to-low note history, legacy v5 field preservation, wavetable morphing, polyphonic/gliding/LFO block invariance and save/preset round trips. The offline phone backup test restored both engines and their user preset byte-for-byte in the emulator.

## Perc and Arp tracks (v0.8)

The lineup is **Lead, Bass, Chords, Kick, Snare, Hat, Perc, Arp**. Track7 is now the broader Perc role; Toms is available as a Perc preset. Fresh songs use metallic percussion there. Existing tom patches keep their sound, notes, mixer and effects.

Track 4 is **Arp** (previously track 8). During upgrade from a pre-v7 saved format, its sequence, tuning, envelopes, mixer, EQ and effects are retained while its instrument becomes Arp. Synth, Analog, FM2, FM4, Wavetable and Pluck become their matching arp source; percussion or the internal chord engine maps to Synth. Older saved user presets are retained unchanged. Current-format saves/imports retain any explicit instrument choice you make afterward. Any track can select the Arp instrument.

Open **Arp → Sound → Engine settings** for:

- **Source:** Synth, Analog, FM2, FM4, Wave or Pluck.
- **Rate:** quarter, eighth, sixteenth, thirty-second, eighth triplet or sixteenth triplet (`T`).
- **Direction:** Up, Down, Up/down (without repeated endpoints) or Random.
- **Octaves:**1–3. Extended/custom voicings are sorted and duplicate pitches removed; notes outside the supported range are omitted.
- **Gate:**1–100% for each generated note, followed by its amp release.
- **Latch:** hold the root chord across empty sequencer steps until a new root, Stop, or a transition out of Arp.

Each occupied step supplies a chord root, velocity and per-note locks. Choose the chord in **Sound → Chord**, and inversion/spread/custom intervals under **Voice/chord**. As with the dedicated Chords engine, Arp uses the selected chord even if the simultaneous-chord toggle is Off. It plays one tone at a time through the source, using the existing amp/filter envelopes, glide, LFOs and per-track FX.

New roots replace the held root but retain the arp's clock and position. Ties retain the old root and continue the sequence. With Latch off, rests stop the arp; a shortened sequencer Step Gate can end the phrase early unless the next step ties it. With Latch on, use Arp Gate for articulation; the root remains held across rests. Level/delay locks follow the held root while latched. Muting suppresses sound without shifting arp phase. Stop/restart clears the latch.

Straight and triplet timing follow the sequencer's swung sixteenth spans at96 musical ticks per quarter. Rate changes take effect by restarting scheduling at the next sixteenth boundary. Most other settings affect the next generated note. With Legato and Gate100%, a held envelope can continue; a closed gate or changed source starts a fresh articulation. Arp notes share the same20-voice pool as other synths.

Three factory presets are appended without changing old preset identities: **Up arp**, **FM arp**, and **Plucked arp**. User slots follow the factory bank. The selected source engine’s controls follow the six arpeggiator controls in Engine settings, including direct Wavetable and Pluck editing.

[Arp preview](docs/previews/arp-preview.png) shows the roles and editor. `artifacts/arp-audio.wav` (generated locally) records FM4/Pluck arp playback; the `artifacts/demo.wav` (generated locally) now includes the new Perc/Arp lineup. Native tests cover all rates with swing, triplets across step/bar boundaries, direction/octave/custom voicings, root changes, ties, both gates, latch, mute phase, independent Random, source/legato changes, all six backends, pattern/song transitions, presets, save and migration. The emulator also verified v6 backup role migration and v7 arp/user-preset backup round trips byte-for-byte.

## Mixer

**Mixer → select a channel** opens Level, Mute, Solo, Effects and EQ. The overview and mixer both show mute/solo flags. The mixer displays live peak meters under each level bar during playback, including a Master output meter. From Lead, UP wraps directly to Master.

- Level changes immediately, including effect tails.
- Mute silences the whole channel, including its effects.
- Solo selects one channel and temporarily overrides mute choices. Turning solo off restores those choices. Solo resets when the app closes.
- Each Track menu also has shortcuts to its Mixer controls and Effects.

## Master level, compression and EQ

Select **Mixer → Master** (UP from Lead) for:

- **Level:** a digital master fader from 0–100%, applied after master processing. Zero silences the whole mix, including effect tails.
- **EQ:** five graphic gain bands (±12 dB), preamp (±12 dB) and bypass.
- **Compressor:** Amount, Threshold and Makeup, using the same 4:1 dynamics behavior as the track compressors. It processes the full summed bus before final PCM clipping.

Master settings apply to the whole song and remain the same when patterns change. They are separate from **Session → Speaker vol.**, which controls the physical speaker volume. Master defaults are 100% level, flat EQ and bypassed compression, preserving the previous mix.

Each track has **Track → EQ**, also available through **Mixer → channel → EQ**, independently saved in each pattern. Track EQ processes its sound and effect tails before the channel fader. EQ now offers five overlapping bands, labeled **Low, Low mid, Mid, High mid and High**, each adjustable ±12 dB, plus a ±12 dB preamp and bypass. The curve displays band gains rather than a measured spectrum. Buttons edit the selected control; with Touch enabled, drag the curve handles. Track and master EQ have the same controls. The complementary crossovers default to 250, 800, 2500 and 5000 Hz. The four split controls below Bypass adjust these boundaries using stepped Hz choices, keeping the boundaries strictly ordered. These controls change broad band ranges rather than narrow parametric centers. Flat settings are bit-exact. Older three-band settings migrate by sharing their mid/high gains across the new split bands, preserving their audio response. Reduce preamp when boosting several bands to preserve headroom.

## Per-track effects

Effects opens five submenus: Chorus, Delay, Reverb, Compressor and Drive. Every channel has its own processing. Amount zero bypasses that effect. Changes are audible while playing. Effects are saved independently for every track in every pattern.

| Effect | Controls | Behavior |
|---|---|---|
| Drive | Type, Drive, Tone, Mix | Soft clip, Hard clip, Fuzz or Wavefold; Off bypasses |
| Chorus | Amount, rate, depth | Modulated delay mixed with the dry voice; rate 0.10–1.10 Hz |
| Delay | Amount, time, feedback | 10–500 ms echoes; feedback capped at 90% |
| Reverb | Amount, room | Four damped combs and an all-pass diffuser; Room controls decay |
| Compressor | Amount, threshold, makeup | Envelope-controlled 4:1 compression with fixed attack/release; threshold is percent of full scale; makeup is 1–4× |

Signal flow: synth → Drive → chorus → delay/reverb sends → track compressor → track EQ → channel level → sum → master EQ → master compressor → master level → final PCM clipping. The master processor retains headroom above 16-bit until the final output; the compressor is not a brickwall limiter. Audio output is **16 kHz, 16-bit mono**. Chorus runs at 16 kHz; delay uses an 8-bit µ-law buffer and reverb uses a 16-bit buffer, both at 4 kHz with averaged input and smoothed reconstruction, giving them a darker sound while keeping eight independent chains inside watch RAM. Delay time is free-running in milliseconds.

The watch's system mute and Quiet Time settings still apply; muted playback is labeled MUTE. Continuous synthesis and effects use more battery than normal watch use.

## Drive types (v0.7)

Open **Track → Effects → Drive**, or **Mixer → channel → Effects → Drive**. Drive is independent for every track in every pattern and is processed before chorus/delay/reverb.

- **Type:** Off, Soft clip, Hard clip, Fuzz or Wavefold. Soft clip is smooth saturation; Hard clip limits peaks sharply; Fuzz uses asymmetric clipping with DC removal; Wavefold repeatedly folds peaks back into the waveform.
- **Drive:** 0–100%, scaling input gain from 1× to 16×.
- **Tone:** 0–100%, dark to bright, on the wet path.
- **Mix:** 0–100%, dry/wet balance.

Off, Drive0 and Mix0 are exact bypasses. New/migrated songs and factory presets start Off, with Drive35, Tone70 and Mix100 ready for choosing a type. User presets, pattern copy, saves, Undo and phone backups include all four Drive fields. Type changes restart only the wet effect state, with a short activation fade.

The waveshaper uses 2× processing and a seven-tap lowpass decimator to reduce aliasing, followed by a DC blocker. Active dry/wet paths are aligned to its 1.5-sample delay (about0.094 ms). Strong distortion and folding can still alias at the16 kHz output rate. The native coherent3.5 kHz clipping test reduced the aliased third/fundamental ratio from0.3247 to0.0968; this measures one test tone, not every signal.

[Drive preview](docs/previews/drive-preview.png) shows all four types. `artifacts/drive-demo.wav` (generated locally) is a16-second native render; `artifacts/drive-types-audio.wav` (generated locally) captures switching between types during playback. After starting a fresh private emulator and making an initial PBW install, run `tests/drive_walkthrough.py` in the Pebble tool Python environment to repeat UI capture. Drive native tests cover exact bypass, int32 extremes, distinct modes, symmetry, DC removal, silence, activation, channel isolation, block invariance, factory defaults and preset/save round trips. Interrupted-write tests cover the v5→v6 migration, and emulator tests verify both v5/v6 phone restore plus Undo byte-for-byte.

## Upgrade from Wrist Groove

PebbleGroove keeps the same app UUID, so installing this PBW updates the existing app. All four saved patterns, notes, velocities, cutoff locks, patches, levels, mute choices, tempo, swing and volume are migrated:

- Old Kick → track 4; Snare → track 5; Hat → track 6; old synth track → Bass, track 2.
- New Lead, Chords, Perc and Arp tracks start empty, ready to sequence, so an existing song gains no unexpected notes.
- Migrated effects start bypassed to preserve the old arrangement.
- Old saves are removed only after the new snapshot commits successfully.

Older saves migrate automatically, retaining existing parameters and envelope mode. The current version uses a lossless **8,634-byte** v12 packed song, two checksummed banks with commit records written last, plus one Undo snapshot. Old v5 saves and user presets gain **Drive Off**. Together the snapshots use about 24 KiB, within the tested firmware's 1 MiB capacity. The previous bank remains valid through migration until the new commit succeeds. Delay's µ-law storage makes echoes slightly different from older PCM fixtures: the v0.3 fixture measures **0.109% RMS difference**. Stop or exit normally to save; force-quitting before saving can lose recent edits.

## Build and install

Developed with Pebble SDK **4.44**, Pebble Tool **5.3.0** and recent PebbleOS with the Speaker API.

```sh
cd pebble-groove
npm ci
pebble build
pebble install --cloudpebble build/pebble-groove.pbw
```

The bundle includes the watchapp, foreground phone player and native file-access helper. Playback remains mono 16 kHz. The stopped audio engine lends memory to load/import/save operations; live Undo checkpoints stream one chunk at a time so they never overwrite audio state. See the release validation file for the measured watch memory footprint and test results.

The latest committed installable bundle is [releases/pebble-groove-0.17.0.pbw](releases/pebble-groove-0.17.0.pbw). Open it with the Pebble mobile app, or build `build/pebble-groove.pbw` from source. Older builds and raw recordings remain local and are excluded from Git.

## Tests and previews

Previews are included under `docs/previews/`. Scripts generate local recordings and logs under ignored `artifacts/`; those outputs are not part of the repository.

```sh
sh tests/run.sh
```

Native tests run the actual DSP, editor geometry and storage code under AddressSanitizer/UndefinedBehaviorSanitizer. They cover timing at every supported tempo, swing, block-size invariance, eight-track output, extended chords, all four effects, effect isolation and tails, mute/solo, extreme settings, EQ frequency response, exact flat EQ bypass, digital master level, unclipped-bus compression, maximum EQ/makeup headroom, lossless save round trips, every interrupted-write position, corrupted-bank fallback, storage quota, and migration from real v0.1/v0.2/v0.3/v0.4 save fixtures. Additional synthesis tests check v0.3 audio regression within 1% RMS after echo compression, oscillator tuning/mixing, FM algorithms/feedback, all LFO routes and timing/retrigger, block invariance with active modulation, measured PolyBLEP alias reduction, and eight fully loaded Analog/FM4 engines.

`artifacts/demo.wav` (generated locally) is a 16-second render of the four new eight-track patterns. Screenshots and [artifacts/preview.gif](docs/previews/preview.gif) are from the Time 2 emulator. `artifacts/synthesis-audio.wav` (generated locally) records actual emulator audio during Analog/FM4/LFO editing; [artifacts/validation.json](releases/validation-0.17.0.json) identifies the tested bundle and source.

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

### Interface and phone expansion (0.10.0)

Adds Session output/touch preferences, foreground phone audio, file backup controls, touch pattern editing, waveform/ADSR views and engine icons. Sixteen factory patches are appended. Perc has stored drum-model metadata; legacy Kick/Snare/Hat/Toms IDs remain accepted internally so saved songs sound the same. v9 explicitly stores the Perc preset model. Streaming Undo plus a stopped-only packed buffer recovers the memory needed for the new interface.

### Expanded melodic preset bank

Twenty-four additional patches follow the existing bank (61 factory patches total); user slots and existing patch identities are preserved. Classic-inspired patches are interpretations using PebbleGroove’s engines, not original factory dumps or exact hardware models.

| Engine | New patches |
|---|---|
| Analog | Mini bass, Mini lead, Juno chorus, Juno PWM, Acid 303, Reese bass, Jump brass, String machine |
| FM4 | DX tine EP, DX solid bass, DX marimba, DX glass pad |
| FM2 | FM2 rubber, FM2 chime |
| Synth | Chip pulse, Pure organ |
| Chords | Dream ninth, House minor7 |
| Wavetable | Hollow motion, Vocal cloud |
| Pluck | Harp pluck, Muted guitar |
| Arp | Berlin arp, Neon arp |

Mini patches use three-oscillator subtractive bass/lead voicings. Juno-inspired patches emphasize saw/pulse, PWM and chorus ([Roland’s architecture description](https://www.roland.com/uk/promos/AVP-Posts/Roland-Icon-Series-The-JUNO-106-Synthesizer/?lang=en-GB)). DX-inspired patches use our four-operator FM engine for electric-piano, bass and mallet colors ([Yamaha’s DX history](https://uk.yamaha.com/en/musical-instruments/keyboards/explore/synth-40th/history/chapter02/index.html)); this is a smaller architecture than the DX7. Try bass patches in octaves 2–3, keys and chords in octaves 3–5, and mallets/plucks in octaves 4–6.

## App Store preparation

The 0.17.0 publishing kit includes listing copy, release notes, a launcher icon, both store icons, five native-size screenshots and a banner. See [PUBLISHING.md](PUBLISHING.md) for assets, verification details and the submission command. This candidate is prepared locally; it has not been published.

### Sound menu cleanup (0.10.3)

Attack and Decay are edited in Amp envelope, alongside Sustain and Release. Engine-specific controls are grouped in Engine settings, including direct editing of the selected Arp source. Chord and Voice / chord are at the bottom; the dedicated Chords engine retains chord quality in note editing. Back restores the parent menu selection. [Sound menu](docs/previews/menu-sound-bottom.png) · [Engine settings](docs/previews/menu-fm4.png).

The Filter submenu groups cutoff, resonance, filter type and filter envelope. Per-step cutoff locks remain in note editing; existing saved filter settings are unchanged.

### Filter, effects and graphic EQ (0.11.0)

Sound → Filter groups Cutoff, Resonance, Filter type and Filter envelope. Effects now opens separate Chorus, Delay, Reverb, Compressor and Drive pages. Track and master EQ have five graphic bands, preamp, bypass and a touch-editable gain curve. v10 stores all EQ settings in songs, Undo, user presets and backups; v1–v9 saves migrate automatically. Whole-program optimization keeps the additions within watch RAM.

[Filter controls](docs/previews/filter-menu.png) · [Effect pages](docs/previews/effects-submenus.png) · [Track graphic EQ](docs/previews/graphic-eq-track.png) · [Master graphic EQ](docs/previews/graphic-eq-master.png).

Track → EQ opens the same channel EQ directly; Back returns to the selected EQ shortcut. Opening EQ through the mixer returns to the channel controls.

### Adjustable EQ frequencies (0.12.0)

In Track → EQ or Master → EQ, scroll below Bypass to Low split, Low-mid split, High-mid split and High split. SELECT edits a frequency; UP/DOWN chooses the next valid Hz setting. Neighboring splits cannot cross. Each split has eight choices, constrained by its neighbors; changing an upper split can make more lower-split choices available. Existing songs retain their crossover frequencies and audio response. v11 saves the frequency choices in songs, user presets, Undo and file backups, with v1–v10 save migration. The pitch lookup is losslessly compressed; all 801 original pitch scales match exactly.

[Track EQ frequency controls](docs/previews/eq-frequency-track.png) · [Master EQ frequency controls](docs/previews/eq-frequency-master.png).

### Load the factory demo

Open **Session → Load demo**, then choose **Load demo** on the Neon Causeway confirmation screen. Cancel or Back leaves the current song unchanged. Loading replaces the current song’s notes, patterns, patches, mix and arrangement, while retaining all four user-preset slots, speaker volume, audio-output preference and Touch preference. **Session → Undo** restores the previous song until another edit replaces the Undo snapshot. Back up a song first if you want to keep it beyond that.

Neon Causeway runs at 118 BPM with 6% swing. A1–A4 follow Am9, Fmaj7, Cmaj9 and Gadd9, two bars each. It combines FM tine keys, Mini-style analog bass, soft extended chords, kick/snare/offbeat hats, rim/tom fills and a plucked arpeggiator. Press and hold SELECT to play; Song mode follows the eight-bar chain.

[Load-demo confirmation](docs/previews/demo-confirm.png) · [Demo playback](docs/previews/demo-playing.png).

**Session → Help** includes the quick controls guide, descriptions of all nine engine choices, and a song-chaining guide. UP/DOWN or SELECT changes pages; with Touch enabled, swipe horizontally or tap the text. BACK returns to Session. Help text is stored as a raw resource; regenerate it with `python3 tools/build_help.py`.

[Engine guide](docs/previews/help-analog.png) · [Song-chaining guide](docs/previews/help-arrangement.png).

### Compact layout (0.14.0)

The overview shows all eight tracks and Session together. Session contains the global mixer, which shows all eight channels and Master at once. Track → Mixer still opens that track’s channel controls. Pattern number and a transport icon occupy the top right; tempo and swing are edited in Session. Triangle means playing, square means stopped, yellow clock means waiting for phone audio, and a red slash indicates the watch speaker is muted. Footers use one small line. The step grid, envelope/scope plots and parameter lists use the freed space, with matching touch targets.

[Compact overview](docs/previews/compact-overview.png) · [Expanded step grid](docs/previews/compact-grid.png) · [All-channel mixer](docs/previews/compact-mixer.png).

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

[Eco settings](docs/previews/eco-settings.png) · [Session gear](docs/previews/compact-overview.png).

### Buffered start (0.16.1)

Physical v0.16.0 timing showed full-mix renders up to 15 ms, callback gaps up to 28 ms and 26 ms redraws, without any full-queue backpressure. A solo run sounded clean and regularly filled the queue. This narrowed the next candidate to stream reserve and scheduling; it did not prove all remaining stutter had the same cause.

Watch playback now submits a 128 ms silent lead-in before its prepared first music block. This builds queue reserve cheaply, retains every music sample, and uses a small temporary zero buffer rather than another permanent PCM allocation. The first redraw waits until priming has completed. Both Normal and Eco use the lead-in; phone playback is unchanged. Starting playback has an extra short delay.

`python3 tests/test_audio_queue.py` exercises the actual pump with synthetic watch-sized render peaks, 26 ms redraws and 28 ms scheduling stalls. v0.16.0 reproduces a post-start silence gap; v0.16.1 passes all 16 render-spike phases with exact PCM ordering. An optional C source path lets the test check an older pump. Emulator playback also passes; physical-watch confirmation remains required. Stop logs now include elapsed milliseconds alongside generated music samples, to distinguish a draining reserve from sustained DSP overload.


### Song library and demos (0.17.0)

**Session → Song slots** provides four complete song snapshots, separate from the working song’s autosave and the four user-patch slots. Choose Save here or Load song; overwriting and loading require confirmation. Loading supports Undo and preserves the speaker volume. Each slot uses two checksummed banks so an interrupted write retains its previous committed copy.

**Session → Load demo** now offers Neon Causeway (original), Afterglow (110 BPM synthwave with Juno-style Analog lead and chorus pad), and Cloud Station (72 BPM ambient with layered chords, plucks, reverb and delay). Both new songs chain four patterns into eight bars. Demo loading retains user presets and device preferences; existing saved songs are retained on upgrade. Step details is now the last Track menu item.

Factory patches and demo snapshots are loaded from flash on the watch, leaving more heap available. Analog PWM scaling replaces a wide division with mathematically equivalent 32-bit arithmetic, verified against 11.9 million input combinations. Native sanitizer tests cover slot interruptions, migration, demo playback in Normal/Eco, and factory-patch parity; phone output matches the native renderer. QEMU checks cover navigation, slots, demos and Undo.

The five store captures are the [feature tour](screenshots/emery_overview.gif), [Sound](screenshots/emery_sound.png), [Waveform](screenshots/emery_waveform.png), [Envelope](screenshots/emery_envelope.png), and [adjusted EQ](screenshots/emery_eq.png), in that order. The tour also shows Effects, mixer, steps and the song library. Social artwork has a framed watch and bands: [square banner](screenshots/banner-social-square.png). It is separate from the unframed store captures. Its imagegen prompt is saved in [tools/social-square-prompt.txt](tools/social-square-prompt.txt).
