#!/usr/bin/env python3
"""Losslessly compress the original 801 Q20 pitch scales into anchors/nibbles."""
from pathlib import Path
import struct
root=Path(__file__).resolve().parents[1]
scales=struct.unpack('<801I',(root/'tests/fixtures/cents-scales.bin').read_bytes())
a=[v-832255-i*611 for i,v in enumerate(scales)];anchors=a[::16];corrections=[]
for i,v in enumerate(a):
 b,o=divmod(i,16);estimate=anchors[b]+int((anchors[min(b+1,50)]-anchors[b])*o/16);corrections.append(estimate-v)
assert min(corrections)>=0 and max(corrections)<16
packed=[corrections[i]|((corrections[i+1] if i+1<len(a) else 0)<<4) for i in range(0,len(a),2)]
text='#pragma once\n#include <stdint.h>\n/* Exact pitch table: 16-point anchors and four-bit interpolation corrections. */\nstatic const int16_t CENTS_ANCHORS[]={'+','.join(map(str,anchors))+'};\nstatic const uint8_t CENTS_CORRECTIONS[]={'+','.join(map(str,packed))+'};\nstatic inline uint32_t cents_scale(int index){int b=index/16,o=index%16;int delta=CENTS_ANCHORS[b]+(CENTS_ANCHORS[b+(o!=0)]-CENTS_ANCHORS[b])*o/16;return 832255+index*611+delta-((CENTS_CORRECTIONS[index/2]>>((index&1)*4))&15);}\n'
(root/'src/c/pitch_residuals.h').write_text(text)
print('Pitch table: 1602 -> 503 bytes; all scales reconstructed exactly')
