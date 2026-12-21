#!/usr/bin/env python3
"""Pack immutable Gothic18Bold track labels from the verified emulator raster."""
from pathlib import Path
import struct,sys
from PIL import Image
root=Path(__file__).resolve().parents[1];im=Image.open(root/'resources/track-labels.png').convert('1');assert im.size==(61,176)
out=bytearray()
for row in range(8):
 data=bytearray(176)
 for y in range(22):
  for x in range(61):
   if im.getpixel((x,row*22+y)):data[y*8+x//8]|=1<<(7-x%8)
 out+=struct.pack('<HHhhhh',8,0x1004,0,0,61,22)+data+bytes([0,255])
target=root/'resources/data/track-labels.bin'
if '--check' in sys.argv:assert target.read_bytes()==out,'Run tools/build_track_labels.py'
else:target.write_bytes(out)
print('Packed eight track labels:',len(out),'flash bytes')
