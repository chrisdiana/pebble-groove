#!/usr/bin/env python3
"""Recreate the lossless octave/rounding DDS table from the original fixture."""
from pathlib import Path
import struct
root=Path(__file__).resolve().parents[1]
a=struct.unpack('<128I',(root/'tests/fixtures/note-increments.bin').read_bytes())
top=[a[(127-pc)//12*12+pc] for pc in range(12)]
r=[]
for n,value in enumerate(a):
 h=(127-n%12)//12*12+n%12;r.append(value-(a[h]>>((h-n)//12)))
assert min(r)>=0 and max(r)<=1
bits=[sum(r[i+j]<<j for j in range(8)) for i in range(0,128,8)]
code='/* Exact octave reconstruction, including the original rounding bits. */\nstatic const uint32_t NOTE_TOP[]={'+','.join(str(v)+'u' for v in top)+'};\nstatic const uint8_t NOTE_ROUND[]={'+','.join(map(str,bits))+'};\nstatic inline uint32_t note_increment(int note){int pc=note%12,highest=(127-pc)/12*12+pc;return (NOTE_TOP[pc]>>((highest-note)/12))+((NOTE_ROUND[note/8]>>(note%8))&1);}\n'
p=root/'src/c/tables.h';s=p.read_text();s=s[:s.index('/* Exact octave reconstruction')]+code;p.write_text(s)
print('DDS increments: 512 -> 64 bytes, all 128 original values exact')
