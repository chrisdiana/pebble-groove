#!/usr/bin/env python3
"""Pack fixed menu labels in flash, keeping them out of watch code/RAM."""
from pathlib import Path
import json,sys
root=Path(__file__).resolve().parents[1]
groups=json.loads((root/'resources/ui-labels.json').read_text())
labels=[text.encode() for group in groups for text in group]
assert all(len(text)<24 for text in labels)
packed=b''.join(text+b'\0'*(24-len(text)) for text in labels)
path=root/'resources/data/ui-labels.bin'
if '--check' in sys.argv:assert path.read_bytes()==packed,'Run python3 tools/build_ui_labels.py'
else:path.write_bytes(packed)
