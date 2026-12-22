# Publishing PebbleGroove

Published release: **0.20.4**, for **Pebble Time 2** (`emery`) in **Tools & Utilities**. Developer: **Chris Diana**.

Live listing: [PebbleGroove on the Pebble Store](https://apps.repebble.com/f764d05b13db437bad4a0173). App ID: `f764d05b13db437bad4a0173`. The published PBW matches the tested release byte-for-byte. Screenshots, icons and the Emery banner are recorded in `store/release.json`.

Keep UUID `dd7755bc-53ae-4d79-a856-c54498de027b` for updates so existing installs and saved songs belong to the same app. This candidate uses the v13 song format with v1–v12 save migration and all 61 factory patches. It includes launcher/store artwork and submission materials, plus Filter and effect submenus, five-band graphic track/master EQ, adjustable crossover frequencies, preamp and bypass. Current native sanitizer tests also validate the eight-bar demo, zero clipped samples and all 128 losslessly reconstructed DDS increments. Current native sanitizer tests cover the five-band responses, v9 persisted-bank migration, legacy audio parity and v11 song/preset round trips; active EQ also matches the phone renderer byte-for-byte. Attack/Decay shortcuts have moved to the full Amp envelope editor. The new Neon Causeway demo is available through Session → Load demo, with confirmation, user-preset preservation and Undo. Existing saved songs remain intact during upgrade.

Release **0.20.4** adds chord banks, Reset song, audible-position transport tracking and playback workload improvements. Remaining physical-watch stutter is under investigation. Verification and publication records are in `releases/validation-0.20.4.json`.

GitHub release: [PebbleGroove v0.20.4](https://github.com/chrisdiana/pebble-groove/releases/tag/v0.20.4), tagged at the tested code commit. Downloaded release assets match local checksums; the record is in `releases/github-0.20.4.json`.

## Release files

| Item | Path |
| --- | --- |
| Release bundle | `releases/pebble-groove-0.20.4.pbw` |
| Verification and hashes | `store/release.json` |
| Listing description | `store/description.txt` |
| Release notes | `store/release-notes.txt` |
| Small / large store icons | `resources/store/icon_80x80.png`, `resources/store/icon_144x144.png` |
| Launcher icon | `resources/images/launcher_icon.png` |
| Listing banner | `screenshots/banner.png` (720 × 320) |
| First screenshot | `screenshots/emery_overview.gif` (multi-page feature tour) |
| Remaining screenshots | `screenshots/emery_sound.png`, `emery_waveform.png`, `emery_envelope.png`, `emery_eq.png` |

The five upload images are unframed, native 200 × 228 captures of the release PBW. The static overview and preset browser are extra review images. The banner was uploaded separately through the official dashboard API; the installed CLI has no banner option.

The repository is currently private. Omit the source URL in the listing; making the repository public is a separate decision. No change to repository visibility is part of this preparation.

## Before release

Review the prepared artwork and description. The native synthesis/storage tests and phone bridge/browser checks are recorded in the previous validation reports, and the new candidate is built and exercised in Emery QEMU. The current phone audio/file features still need physical-phone validation: audio enable, headphone routing, selected-file import and selected-folder export. Phone audio requires the watchapp and player page to remain open; do not advertise background or screen-locked playback. Touch starts off; standalone watch audio starts on.

The optional file plugin requests ReadFiles and WriteFiles only for user-selected backups. No account, location, microphone or network music service is needed for standalone use.

## Rebuild and capture

```sh
pebble build
python3 tests/start_emulator.py --fresh
~/.local/share/uv/tools/pebble-tool/bin/python tools/capture_store_assets.py
~/.local/share/uv/tools/pebble-tool/bin/python tools/create_store_assets.py
```

The capture script uses only the private emulator described by `build/emulator.json`. Start it fresh to use the factory demo patterns and default preferences. It changes only emulator state. Capture the release after every binary change, visually review the images, then run `~/.local/share/uv/tools/pebble-tool/bin/python tools/prepare_store.py` to validate sizes/metadata, copy the release bundle, refresh hashes and create the local upload-kit ZIP. If synthesis or phone sources change, regenerate the phone bundle first with `sh tools/build_phone.sh`.

## Future publication commands

Version 0.20.4 has already been published; use a new version for the next release. Sign in with the same Pebble account/developer identity used for TinyCity. The following command is a **live publication**, not a draft operation. The store has no review queue; the CLI publishes immediately even without `--is-published`.

```sh
pebble login
pebble publish --pbw releases/pebble-groove-0.20.4.pbw \
  --non-interactive \
  --name PebbleGroove \
  --description "$(cat store/description.txt)" \
  --release-notes "$(cat store/release-notes.txt)" \
  --category tools \
  --source " " \
  --icon-small resources/store/icon_80x80.png \
  --icon-large resources/store/icon_144x144.png \
  --no-gif-all-platforms \
  --screenshots screenshots/emery_overview.gif screenshots/emery_sound.png \
    screenshots/emery_waveform.png screenshots/emery_envelope.png screenshots/emery_eq.png
```

Alternatively use the [Developer Dashboard](https://developer.repebble.com/dashboard): create a new watchapp, upload the PBW, copy the prepared description and notes, choose Tools & Utilities, upload both icons and the five screenshots, and upload the banner. Review visibility before submitting. Publication is recorded in `store/release.json` and `releases/validation-0.20.4.json`, including the public download checksum and verified asset URLs. Keep the same verification process for future releases.

For later releases, keep the UUID, choose an unused version, rebuild and verify, then update the existing listing. Listing copy and banner edits after creation use the Dashboard; the CLI creation flags do not update those fields on existing apps.

## References

- [Preparing a Submission](https://developer.repebble.com/guides/appstore-publishing/preparing-a-submission/)
- [Publishing an App](https://developer.repebble.com/guides/appstore-publishing/publishing-an-app/)

Social-only artwork: `screenshots/banner-social-square.png` (1254 × 1254), with watch frame and bands. Keep it separate from the five native-size store captures. This candidate adds four song slots and the Afterglow/Cloud Station demos; generated resources and test evidence are recorded in the release manifest.
