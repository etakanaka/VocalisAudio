#!/usr/bin/env python3
"""Verify the self-contained Compact snapshot and workspace authority when present."""
import hashlib,json,sys
from pathlib import Path
dest=Path(sys.argv[1]);manifest=json.loads((dest/'MANIFEST.json').read_text())
actual={str(f.relative_to(dest)):hashlib.sha256(f.read_bytes()).hexdigest() for f in dest.rglob('*') if f.is_file() and f.name!='MANIFEST.json'}
if actual!=manifest:raise SystemExit('Compact snapshot integrity mismatch')
project=Path(__file__).resolve().parents[1]
for ancestor in (project,*project.parents):
 source=ancestor/'VocalisShared/Compact'
 if source.is_dir():
  canonical={str(f.relative_to(source)):hashlib.sha256(f.read_bytes()).hexdigest() for f in source.rglob('*') if f.is_file()}
  if canonical!=manifest:raise SystemExit('Compact snapshot differs from canonical authority')
  print('PASS Compact snapshot and workspace authority',len(manifest));break
else:print('PASS self-contained Compact snapshot',len(manifest))
