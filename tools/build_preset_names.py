#!/usr/bin/env python3
"""Store factory-preset labels in flash for the watch UI; DSP names stay native."""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1];source=(root/'src/c/workflow.c').read_text()
block=re.search(r'factory_names\[\]=\{(.*?)\};',source,re.S).group(1)
names=re.findall(r'"([^"]+)"',block)
assert names and all(len(n.encode('ascii'))<=16 for n in names)
(root/'resources/data/preset-names.bin').write_bytes(b''.join(n.encode('ascii').ljust(17,b'\0') for n in names))
print('Packed %d factory preset labels'%len(names))
