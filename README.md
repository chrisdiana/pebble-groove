# PebbleGroove

**A full-featured groovebox on your wrist.** Make beats, write melodies and shape sounds on Pebble Time 2, with standalone watch audio and optional phone playback for headphones.

![PebbleGroove](screenshots/banner.png)

**8 synth engines · 8 tracks · 61 presets**

## Features

- **Sequence full songs:** four 16-step patterns, tempo and swing, pattern chaining, note velocity, gates, ties and parameter locks.
- **Explore eight engines:** Synth, Analog, FM2, FM4, Chords, Wavetable, Pluck and Perc, plus a dedicated arpeggiator with selectable synth sources.
- **Design your sounds:** three Analog oscillators, four-operator FM, two LFOs per track, filters, amp/filter envelopes and glide.
- **Play richer harmony:** 30 chord types, custom intervals, inversions and voicings.
- **Mix on your wrist:** track levels, mute/solo, chorus, delay, reverb, drive, compression and five-band EQ; master level, compression and EQ.
- **See and touch your sound:** live waveforms, editable envelope graphs, button controls and optional touch editing.
- **Keep your ideas:** four song save slots, working-song autosave, Undo, four user-patch slots and file backup/import through the phone app.
- **Start making music:** 61 factory presets and three loadable demos—Neon Causeway, synthwave Afterglow and ambient Cloud Station.

## Screenshots

| Feature tour | Sound | Waveform | Envelope | EQ |
| :---: | :---: | :---: | :---: | :---: |
| ![Feature tour](screenshots/emery_overview.gif) | ![Sound controls](screenshots/emery_sound.png) | ![Live waveform](screenshots/emery_waveform.png) | ![Amp envelope](screenshots/emery_envelope.png) | ![Adjusted graphic EQ](screenshots/emery_eq.png) |

## Get started

Download [PebbleGroove 0.17.0](releases/pebble-groove-0.17.0.pbw) and open it with the Pebble mobile app. Requires **Pebble Time 2** with Speaker API support.

Hold **SELECT** to play or stop. **UP/DOWN** selects a track or setting; **SELECT** opens it; **BACK** returns. In Steps, SELECT toggles a hit and holding UP opens note editing. Find the mixer, song slots and demos in **SESSION**.

Watch audio is the default. Optional phone playback follows the phone’s media/headphone output and requires the watchapp and phone player page to remain open; background and screen-locked playback are not supported.

## Documentation

See the [user guide](docs/guide.md), [synthesis reference](docs/synthesis.md), and [mixer/effects reference](docs/mixing.md) for detailed controls. For source builds and verification, see [development](docs/development.md). Store materials are in the [publishing guide](PUBLISHING.md), with implementation notes in [development history](docs/history.md).

By Chris Diana. Classic-inspired presets are interpretations, rather than exact hardware emulations.
