# PebbleGroove

**A full-featured groovebox on your wrist.** Make beats, write melodies and shape sounds on Pebble Time 2, with standalone watch audio and optional phone playback for headphones.

![PebbleGroove](screenshots/banner.png)

[Get PebbleGroove on the Pebble Store](https://apps.repebble.com/f764d05b13db437bad4a0173) · [GitHub release v0.20.4](https://github.com/chrisdiana/pebble-groove/releases/tag/v0.20.4)

## Features

- **Sequence full songs:** four 16-step patterns, tempo and swing, pattern chaining, note velocity, gates, ties and parameter locks.
- **Explore 8 engines:** Synth, Analog, FM2, FM4, Chords, Wavetable, Pluck and Perc, plus a dedicated arpeggiator with selectable synth sources.
- **Design your sounds:** three Analog oscillators, four-operator FM, two LFOs per track, filters, amp/filter envelopes and glide.
- **Play richer harmony:** 100 chord banks with 1,200 supplied voicings, a touch chord-pad picker, plus 30 free chord types, custom intervals and inversions.
- **Mix on your wrist:** track levels, mute/solo, chorus, delay, reverb, drive, compression and five-band EQ; master level, compression and EQ.
- **See and touch your sound:** live waveforms, editable envelope graphs, button controls, optional touch editing, and Condensed or Expanded layouts.
- **Keep your ideas:** four song save slots, working-song autosave, Undo, four user-patch slots and file backup/import through the phone app.
- **Start making music:** 61 factory presets, three loadable demos and a clean-slate song reset with Undo.

## Screenshots

| Feature tour | Sound | Waveform | Envelope | EQ |
| :---: | :---: | :---: | :---: | :---: |
| ![Feature tour](screenshots/emery_overview.gif) | ![Sound controls](screenshots/emery_sound.png) | ![Live waveform](screenshots/emery_waveform.png) | ![Amp envelope](screenshots/emery_envelope.png) | ![Adjusted graphic EQ](screenshots/emery_eq.png) |

## Inside the groovebox

**8 flexible tracks.** Start with Lead, Bass, Chords, Arp, Kick, Snare, Hat and Perc. These are musical roles: each track can use any instrument. Sequence melodies, drums and chords across four patterns, then chain patterns into a song. Each track has its own sound, modulation, effects and mix controls. Sound edits apply across its patterns by default; enable Pattern sounds in Session for independent sounds per pattern.

**8 synth engines, plus an arpeggiator.** Synth covers direct oscillator tones; Analog layers oscillators for basses, leads and pads; FM2 and FM4 create electric pianos, bells and evolving digital timbres. Wavetable morphs between harmonic frames, Pluck models ringing strings, Chords generates rich harmony, and Perc supplies synthesized drums. The arpeggiator turns chord shapes into moving phrases using a selectable synth source.

**Oscillators and FM operators.** Analog combines three independently tuned oscillators with sine, triangle, saw and pulse waves, detune, levels and pulse width, plus sub and noise layers. FM4 offers four operators with individual ratios, levels and decays, five routing algorithms and feedback. Shape the result with resonant low-pass, high-pass or band-pass filters, amp/filter envelopes, glide and voice modes.

**Two LFOs per track.** Add vibrato, filter sweeps, tremolo, PWM or shifting FM intensity. Each LFO has its own waveform, depth, destination and retrigger behavior, with free-running or tempo-synced timing. Analog oscillator, sub and noise levels can also be modulated. Per-step parameter locks add precise changes to individual hits.

**Independent effects and a complete mixer.** Every track has chorus, delay, reverb, compression and drive, with Soft clip, Hard clip, Fuzz and Wavefold types. Five-band graphic EQ adds adjustable frequency boundaries, preamp and bypass. Balance tracks with levels, mute/solo and live meters, then finish the mix with master EQ, compression and level.

## Get started

Install [PebbleGroove from the Pebble Store](https://apps.repebble.com/f764d05b13db437bad4a0173) for Pebble Time 2, or download the [v0.20.4 PBW](releases/pebble-groove-0.20.4.pbw) and open it with the Pebble mobile app.

Hold **SELECT** to play or stop. **UP/DOWN** selects a track or setting; **SELECT** opens it; **BACK** returns. In Steps, SELECT toggles a hit and holding UP opens note editing. Find the mixer, song slots and demos in **SESSION**.

## Documentation

- [user guide](docs/guide.md)
- [synthesis reference](docs/synthesis.md)
- [mixer/effects reference](docs/mixing.md)

## Development

- [development](docs/development.md)
- [publishing guide](PUBLISHING.md)
- [development history](docs/history.md)
