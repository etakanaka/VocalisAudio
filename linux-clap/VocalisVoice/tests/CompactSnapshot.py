#!/usr/bin/env python3
"""Check the packaged Compact snapshot, and its canonical source when present."""
import hashlib, json, sys
from pathlib import Path
source, dest = map(Path, sys.argv[1:])
manifest = json.loads((dest / 'MANIFEST.json').read_text())
for name, expected in manifest.items():
    f = dest / name
    if not f.is_file() or hashlib.sha256(f.read_bytes()).hexdigest() != expected:
        raise SystemExit('snapshot mismatch: ' + str(f))
actual = {str(f.relative_to(dest)) for f in dest.rglob('*') if f.is_file() and f.name != 'MANIFEST.json'}
if actual != set(manifest):
    raise SystemExit('snapshot file set mismatch')
if source.is_dir():
    canonical = {str(f.relative_to(source)): hashlib.sha256(f.read_bytes()).hexdigest() for f in source.rglob('*') if f.is_file()}
    if canonical != manifest:
        raise SystemExit('canonical Compact source mismatch')
print('PASS Compact snapshot files', len(manifest), 'canonical checked', source.is_dir())
