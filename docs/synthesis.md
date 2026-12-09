# Synthesis reference

[Documentation](README.md) · [PebbleGroove](../README.md)

## Oscillators, FM operators and LFOs

Select **Sound → Instrument → Analog** or **FM 4** for the new engines. Existing **Synth** (one oscillator) and **FM 2** (two operators) remain available for old patches. Engine settings provides the selected engine’s oscillator/operator controls; LFOs remain in Sound.

### Analog

**Sound → Engine settings → Oscillators** has three independent oscillators, each with:

- Sine, triangle, saw or pulse (Square) waveform.
- Octave −2…+2 and detune −50…+50 cents.
- Level 0–100%; zero disables that oscillator unless a level LFO raises it.
- Pulse width 5–95%, used by the pulse waveform.

The Oscillators menu also includes **Sub level** and **Noise level**, both 0–100%. Sub is a sine wave one octave below oscillator 1, following its tuning and pitch modulation. Noise uses the existing deterministic white-noise source. Both levels start at zero in existing songs and factory presets. Sub/noise use the same one-third contribution scale as each main oscillator; reduce oscillator levels if a heavily layered mix distorts.

**Sound → Filter → Filter type** selects **LP 2-pole**, **LP 4-pole**, **High-pass** or **Band-pass** for any instrument. LP2 preserves the previous sound. LP4 adds two cascaded smoothing poles; high-pass and band-pass use complementary outputs from the existing poles. Cutoff, resonance, the filter envelope and cutoff/resonance LFOs remain available. Filter type and sub/noise settings apply on the next triggered note and are included in user presets.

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

`artifacts/new-engines-demo.wav` (generated locally) is a 16-second native render featuring both engines. `artifacts/new-engines-audio.wav` (generated locally) records actual emulator playback while editing them. [artifacts/new-engines-preview.png](../docs/previews/new-engines-preview.png) shows the two editors and preset pages. Repeat UI capture with `tests/new_engines_walkthrough.py` using the Pebble tool's Python environment. New native tests cover isolated pluck tuning (within two cents at the tested C0–C7 notes), decay controls, high-to-low note history, legacy v5 field preservation, wavetable morphing, polyphonic/gliding/LFO block invariance and save/preset round trips. The offline phone backup test restored both engines and their user preset byte-for-byte in the emulator.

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

[Arp preview](../docs/previews/arp-preview.png) shows the roles and editor. `artifacts/arp-audio.wav` (generated locally) records FM4/Pluck arp playback; the `artifacts/demo.wav` (generated locally) now includes the new Perc/Arp lineup. Native tests cover all rates with swing, triplets across step/bar boundaries, direction/octave/custom voicings, root changes, ties, both gates, latch, mute phase, independent Random, source/legato changes, all six backends, pattern/song transitions, presets, save and migration. The emulator also verified v6 backup role migration and v7 arp/user-preset backup round trips byte-for-byte.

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
