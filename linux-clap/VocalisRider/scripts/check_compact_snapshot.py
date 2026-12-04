#!/usr/bin/env python3
"""Verify distributable compact visuals and, when available, their shared authority."""
from pathlib import Path
import hashlib, json, sys
root = Path(__file__).resolve().parents[1]
snapshot = root / 'third_party/VocalisVisual'
manifest = json.loads((snapshot / 'MANIFEST.json').read_text())
authority = root.parent / 'VocalisShared/Compact'
errors = []
for name, expected in manifest.items():
    path = snapshot / name
    if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != expected:
        errors.append(str(path))
    source = authority / name
    if authority.is_dir() and (not source.is_file() or not path.is_file() or source.read_bytes() != path.read_bytes()):
        errors.append(str(source))
if errors:
    print('FAIL compact snapshot:', *errors, sep='\n')
    sys.exit(1)
print('PASS compact snapshot:', len(manifest), 'files; shared authority', 'checked' if authority.is_dir() else 'not present (packaged build)')
