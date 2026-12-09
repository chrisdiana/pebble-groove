# Mixer and effects

[Documentation](README.md) · [PebbleGroove](../README.md)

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

Each track has **Track → EQ**, also available through **Mixer → channel → EQ**, independently saved in each pattern. Track EQ processes its sound and effect tails before the channel fader. EQ now offers five overlapping bands, labeled **Low, Low mid, Mid, High mid and High**, each adjustable ±12 dB, plus a ±12 dB preamp and bypass. The graph places band gain dots along a log-frequency axis, with four split markers along the bottom. Frequency changes move the split markers and the adjacent gain dots. It is a schematic of the band settings, rather than a measured response or spectrum. Buttons edit the selected control. With **Session → Touch** enabled (and system touch on), drag gain dots left/right to move their frequency range and up/down to adjust dB, or drag the bottom split markers horizontally to choose a frequency. Band drags move the neighboring splits, preferring the original band width; they do not add independent parametric center/Q controls. Frequency drags snap to the available ordered Hz choices. Track and master EQ have the same controls. The complementary crossovers default to 250, 800, 2500 and 5000 Hz. The four split controls below Bypass adjust these boundaries using stepped Hz choices, keeping the boundaries strictly ordered. These controls change broad band ranges rather than narrow parametric centers. Flat settings are bit-exact. Older three-band settings migrate by sharing their mid/high gains across the new split bands, preserving their audio response. Reduce preamp when boosting several bands to preserve headroom.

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

[Drive preview](../docs/previews/drive-preview.png) shows all four types. `artifacts/drive-demo.wav` (generated locally) is a16-second native render; `artifacts/drive-types-audio.wav` (generated locally) captures switching between types during playback. After starting a fresh private emulator and making an initial PBW install, run `tests/drive_walkthrough.py` in the Pebble tool Python environment to repeat UI capture. Drive native tests cover exact bypass, int32 extremes, distinct modes, symmetry, DC removal, silence, activation, channel isolation, block invariance, factory defaults and preset/save round trips. Interrupted-write tests cover the v5→v6 migration, and emulator tests verify both v5/v6 phone restore plus Undo byte-for-byte.

### Adjustable EQ frequencies (0.12.0)

In Track → EQ or Master → EQ, scroll below Bypass to Low split, Low-mid split, High-mid split and High split. SELECT edits a frequency; UP/DOWN chooses the next valid Hz setting. Neighboring splits cannot cross. Each split has eight choices, constrained by its neighbors; changing an upper split can make more lower-split choices available. Existing songs retain their crossover frequencies and audio response. v11 saves the frequency choices in songs, user presets, Undo and file backups, with v1–v10 save migration. The pitch lookup is losslessly compressed; all 801 original pitch scales match exactly.

[Track EQ frequency controls](../docs/previews/eq-frequency-track.png) · [Master EQ frequency controls](../docs/previews/eq-frequency-master.png).

[Two-axis EQ dot editing](previews/eq-dot-drag.png). Enable Session → Touch, then drag a band dot horizontally for frequency range and vertically for gain.
