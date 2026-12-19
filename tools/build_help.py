#!/usr/bin/env python3
"""Pack fixed-size help pages so text stays in resources, outside watch RAM."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
pages=[
'''Hold SELECT: play / stop
UP/DOWN selects / changes
SELECT opens / edits
Hold UP in Steps: note
Pattern sounds Off: edit all
Tap steps / swipe patterns
ADSR: buttons or drag handles
Saved on stop and exit.''',
'''One oscillator with simple
wave shapes. Clean bass,
chip leads and soft tones.
Try Waveform in Engine
settings; shape it with
Filter and Amp envelope.''',
'''Three oscillators mixed
with sub and noise. Warm
bass, thick leads and pads.
Adjust waves, tuning and
levels in Engine settings.
Detune for a wider sound.''',
'''Two operators create
bright, metallic tones.
Good for bells and bass.
In Engine settings, adjust
FM amount for brightness
and FM ratio for tone.''',
'''Four operators and routing
algorithms build richer FM.
Try electric pianos, bells
and glassy pads. In Engine
settings, change operators,
Algorithm and Feedback.''',
'''Morph between wave shapes
for evolving digital tones.
Good for moving pads and
vocal-like leads. In Engine
settings, choose a bank and
adjust Position and Scan.''',
'''A vibrating-string model
for plucked, struck and
metallic sounds. Try bass,
harp or guitar-like notes.
Engine settings: damping,
decay, brightness and pick.''',
'''30 types and custom chords.
Track > Chord banks:
100 banks / 1,200 voicings.
Pick a style, bank and pad.
SELECT writes / hold DOWN next.
Tap pads / swipe steps.
Hold UP: change bank.''',
'''Drums and percussion:
kick, snare, hat, toms and
metal. Pick a Drum model in
Engine settings, or load a
preset. Amp envelope decay
sets the length of the hit.''',
'''Turns a root chord into
repeating single notes.
Engine settings sets rate,
direction, octaves and gate.
Choose a Source there, then
edit its engine controls.''',
'''Session > Arrangement:
Choose Song mode.
Set Slots, then choose each
pattern and its repeat count.
4 patterns; up to 16 slots.
Each slot repeats 1-16 times.
Loop Off plays through once.
Hold SELECT to start / stop.'''
]
assert len(pages)==11
for page in pages:
 assert len(page.encode('ascii'))<224
 assert len(page.splitlines())<=8
out=root/'resources/data/help.bin';out.write_bytes(b''.join(p.encode('ascii').ljust(224,b'\0') for p in pages))
print('Packed 11 help pages, 224 bytes per page')
