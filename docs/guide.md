# User guide

[Documentation](README.md) · [PebbleGroove](../README.md)

## Play and navigate

**Hold SELECT** to play or stop from any screen. The app opens stopped.

- UP/DOWN selects a track or field. SELECT opens it or enters value editing.
- While editing, UP increases and DOWN decreases; hold to repeat. SELECT or BACK finishes editing.
- BACK returns one level; from the overview it exits and saves.
- In the step grid, SELECT toggles a hit and **hold UP** opens note, velocity and cutoff-lock details.
- All eight tracks and **SESSION** fit on the overview. The global mixer is under **Session → Mixer** (the first Session row); each track retains its channel Mixer shortcut.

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

## Arrangement, presets, Undo and backup

**Session → Arrangement** selects Pattern or Song mode, looping and 1–16 chain slots. Each slot selects A1–A4 and 1–16 repetitions. Song mode follows the chain at bar boundaries; with Loop off it releases voices after the final bar and allows a two-second effects tail before stopping. Manual pattern queues still apply at bar boundaries.

**Sound → Presets** offers **61 factory patches and four user slots**. The added bank includes Toms, deep/punch kicks, brush snare, closed/open hats, rim shot, shaker, sub foundation, noise bass, LP4 velvet, bandpass keys, pulse motion, dust arp, glass bells and warm string. Existing user slots retain their saved identities. SELECT loads a factory/occupied user slot, or saves into an empty user slot. **Hold UP** over a user slot to overwrite it with the current sound. A preset includes engine, envelopes, voice/chord settings, oscillators/operators/LFOs, effects, EQ and level; it preserves sequencer steps and mute choices.

**Session → Undo** restores one previous edit or operation. Entering a value editor checkpoints once; grid toggles, mute, copying, preset operations and restoring a backup also checkpoint. Stop playback before Undo. The checkpoint lives in persistent storage, keeping audio RAM available. Undo is one level, without redo.

**Session → Backup → Send to phone** captures a song snapshot. In PebbleGroove’s settings in the phone app, use **Get song from watch**, then **Save backup file** and choose a folder. **Import backup file** opens a file picker and restores a validated JSON backup to the watch. The phone app asks for access only to the file or folder you choose. A text fallback remains under Text fallback for older workflows. Song transfers stop watch playback; restoring stops phone playback as well.

Backups include all patterns, tracks, patches, FX/EQ/master, arrangement and user presets. Transfers acknowledge offsets and retry; invalid or incomplete imports leave the song unchanged. The current format is **v13 (8,670 bytes)**, with v5–v12 JSON import and v1–v12 on-watch save migration. Audio output and touch are device preferences and are not changed by importing a song.

## Phone output and touch

**Session → Audio output** selects **Watch** (default) or **Phone**. For phone playback, open PebbleGroove’s settings in the current Pebble mobile app (2.0 or later), tap **Enable phone audio**, then choose Phone on the watch and hold SELECT. The watch sends a song snapshot; the phone runs the same C DSP compiled to WebAssembly and follows the phone’s media/headphone output. Keep both the watchapp and the phone player open. This is foreground playback, not background or screen-locked audio. Buttons on the watch still start/stop playback, queue patterns and edit sounds; completed edits synchronize through fresh snapshots. Switch back to Watch for standalone playback.

**Session → Touch** is Off by default. When enabled, tap steps to toggle hits and swipe horizontally across the grid to change patterns (queued at a bar boundary while playing). Tap a menu row to select it, then tap again to open/edit. Tap the top-right transport icon to play/stop. Buttons always remain available. System touch must also be enabled on the watch. The sensor is unsubscribed when the app preference is off or the window disappears.

## Waveforms, envelopes and engine icons

**Track → Waveform** shows a small live trace of the selected track after channel effects/EQ/level and before the master bus. UP/DOWN changes tracks; SELECT opens its Sound menu. The trace is captured during rendering and only collected on the watch while the view is open. Phone mode sends the phone-rendered trace back to the watch. The Oscillator editor also shows a static wave-shape preview; touch the preview to cycle shape, or edit Waveform with buttons.

Amp and Filter envelope pages show editable ADSR curves above their parameter rows. Use UP/DOWN, SELECT and repeat as before, or drag Attack, Decay, Sustain and Release handles. Mode/filter amount remains in the first row. The curve is a schematic of the settings; exact times and sustain percentages are shown in the rows. In One shot mode the unused sustain/release portion is dimmed. Small engine icons appear next to tracks and the instrument setting.

[ADSR touch editor](../docs/previews/adsr-touch.png) · [Live waveform](../docs/previews/live-waveform.png) · [Phone player and files](../docs/previews/phone-player-files.png)


### Load the factory demo

Open **Session → Load demo**, choose one of the three songs, then confirm **Load demo**. Cancel or Back leaves the current song unchanged. Loading replaces the current song’s notes, patterns, patches, mix and arrangement, while retaining all four user-preset slots, speaker volume, audio-output preference and Touch preference. **Session → Undo** restores the previous song until another edit replaces the Undo snapshot. Back up a song first if you want to keep it beyond that.

Neon Causeway runs at 118 BPM with 6% swing. A1–A4 follow Am9, Fmaj7, Cmaj9 and Gadd9, two bars each. It combines FM tine keys, Mini-style analog bass, soft extended chords, kick/snare/offbeat hats, rim/tom fills and a plucked arpeggiator. Press and hold SELECT to play; Song mode follows the eight-bar chain.

[Load-demo confirmation](../docs/previews/demo-confirm.png) · [Demo playback](../docs/previews/demo-playing.png).

**Session → Help** includes the quick controls guide, descriptions of the synth engines and arpeggiator, and a song-chaining guide. UP/DOWN or SELECT changes pages; with Touch enabled, swipe horizontally or tap the text. BACK returns to Session. Help text is stored as a raw resource; regenerate it with `python3 tools/build_help.py`.

[Engine guide](../docs/previews/help-analog.png) · [Song-chaining guide](../docs/previews/help-arrangement.png).

### Song library and demos (0.17.0)

**Session → Song slots** provides four complete song snapshots, separate from the working song’s autosave and the four user-patch slots. Choose Save here or Load song; overwriting and loading require confirmation. Loading supports Undo and preserves the speaker volume. Each slot uses two checksummed banks so an interrupted write retains its previous committed copy.

**Session → Load demo** now offers Neon Causeway (original), Afterglow (110 BPM synthwave with Juno-style Analog lead and chorus pad), and Cloud Station (72 BPM ambient with layered chords, plucks, reverb and delay). Both new songs chain four patterns into eight bars. Demo loading retains user presets and device preferences; existing saved songs are retained on upgrade. Step details is now the last Track menu item.

Factory patches and demo snapshots are loaded from flash on the watch, leaving more heap available. Analog PWM scaling replaces a wide division with mathematically equivalent 32-bit arithmetic, verified against 11.9 million input combinations. Native sanitizer tests cover slot interruptions, migration, demo playback in Normal/Eco, and factory-patch parity; phone output matches the native renderer. QEMU checks cover navigation, slots, demos and Undo.

The five store captures are the [feature tour](../screenshots/emery_overview.gif), [Sound](../screenshots/emery_sound.png), [Waveform](../screenshots/emery_waveform.png), [Envelope](../screenshots/emery_envelope.png), and [adjusted EQ](../screenshots/emery_eq.png), in that order. The tour also shows Effects, mixer, steps and the song library. Social artwork has a framed watch and bands: [square banner](../screenshots/banner-social-square.png). It is separate from the unframed store captures. Its imagegen prompt is saved in [tools/social-square-prompt.txt](../tools/social-square-prompt.txt).

## Condensed and Expanded views

**Session → View**, directly below Eco mode, selects Condensed (default) or Expanded. Condensed keeps all eight tracks and Session visible together. Expanded uses 45-pixel track, mixer and menu rows, with four visible at a time in standard lists and scrolling to reach the remaining items. On Home, each track has a full-width row of larger step blocks below its name. EQ and envelope parameter rows also become taller while keeping their graphs visible.

Use UP/DOWN to navigate. With Session → Touch enabled, tap a row to select it, tap it again to open/edit it, and swipe vertically through expanded lists. Graph drags and step-grid gestures keep their existing functions. View is a device preference saved immediately, retained across song loads and restarts, and excluded from song backups; changing it does not replace Undo.

[Expanded tracks](previews/expanded-home.png) · [View setting](previews/expanded-session.png) · [Expanded mixer](previews/expanded-mixer.png).

## Song playback and pattern sound scope

In Song mode, Home follows the pattern currently playing, including its step strip and cursor. Stop leaves the overview on that active section; Play starts the arrangement again from its first chain slot. Opening a track from Home selects the currently playing pattern for editing. Pattern choices queued for the next bar still show the current pattern until they take effect. An editor stays on its selected pattern while playback advances. Phone playback uses the phone’s progress reports for the same overview/stop behavior.

**Session → Pattern sounds**, below View, defaults **Off**. Sound edits then apply to that track across A1–A4: instruments, engine controls, oscillators/FM operators, LFOs, envelopes, chord/arp controls, effects, EQ, presets and track level. Mute edits are shared too; Solo already applies to the whole track. Notes, hits, velocity, gates, ties and step locks remain independent in each pattern.

Turn **Pattern sounds On** to edit sounds and levels independently in each pattern, as in earlier releases. This is a saved device editing preference and is excluded from song backups. Changing it alone does not alter any song data or replace Undo. Existing songs, demos, imports and slot loads retain their stored pattern sounds; with the option Off, editing a track or applying a preset copies that track’s complete sound settings to the other patterns. Saving a user-preset slot does not change other patterns. One Undo restores the whole linked edit.

[Pattern sounds setting](../screenshots/emery_pattern_sounds.png) · [Home following a song](../screenshots/emery_song_follow.png).

## Chord banks and progressions

![Chord bank picker](previews/chord-banks.png)

Open **Chords → Chord banks**, choose a style, then a bank. There are 34 styles, 100 banks and 1,200 supplied voicings, including Pop, Jazz, Synthwave, House, Neo Soul, Cinematic and interval stacks. Each bank has 12 chord pads. The supplied note pitches determine playback; their original chord labels are retained even where a label and its notes differ.

- UP/DOWN chooses a pad; SELECT writes that chord to the selected step and auditions it on the watch when stopped. Existing velocity, gate, ties and locks stay intact; a rest becomes a hit.
- Hold DOWN to advance to the next step. With touch enabled, tap a chord pad to write it and swipe left/right to move between steps.
- BACK returns to the same 16-step grid, now showing chord names. Hold UP on a step to reopen its chord picker; with touch, tap a grid cell to open it. Physical SELECT on the grid still toggles a rest/hit. Track → Step details retains velocity, gate and lock editing.
- Hold UP in the picker to choose another style/bank. Choose **Free chords / Off** to return to the original chord-type controls. Editing the free chord-type field also turns the bank off.

A bank is a track sound setting, shared across patterns by default. Each step independently selects one of its 12 pads. Enable Session → Pattern sounds for different banks in different patterns. Pad selection writes neutral C4–B4 selector notes; ordinary note edits can transpose a selected voicing by octaves, and track Tune/pitch locks transpose normally. Bank voicings preserve their supplied inversions and spacing; free-mode inversion/spread controls do not alter them.

Banks also work with the Arp track: its direction, rate and octave settings act on the supplied voicing. Its quick audition plays the first note through the selected arp synth source. Quick auditions are disabled when Audio output is Phone; hold SELECT to hear your sequence through the phone player. Auditions do not interrupt an already playing song.

## Reset the working song

Choose **Session → Reset song**, then select **Reset song** on the confirmation page; Cancel is selected initially. Playback stops, all four patterns become empty, the arrangement returns to pattern mode, tempo returns to 120 BPM, and starter sounds and a flat mix are restored. **Session → Undo** restores the previous song until your next edit. Named song slots, user presets, speaker volume and device preferences are preserved. Save an idea to a song slot before resetting if you want to keep it permanently.

Watch playback has a short 384 ms startup lead-in (128 ms for auditions). The playhead follows the estimated speaker position; animation refresh adapts to drawing cost. Session Help shows the installed version on its first page.
