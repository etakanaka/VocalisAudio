#!/usr/bin/env python3
"""Validate exact, self-contained font and wrapper snapshots without a sibling checkout."""
import json,hashlib,sys
from pathlib import Path
for arg in sys.argv[1:]:
 root=Path(arg)
 for manifest,base in [(root/'third_party/VocalisBranding/MANIFEST.json',root/'third_party/VocalisBranding'),(root/'third_party/CLAP_MANIFEST.json',root/'third_party/clap-juce-extensions')]:
  for rel,expected in json.loads(manifest.read_text()).items():
   f=base/rel
   if not f.is_file() or hashlib.sha256(f.read_bytes()).hexdigest()!=expected:raise SystemExit(f'FAIL snapshot integrity: {f}')
 print('PASS packaged branding/fonts/wrapper integrity:',root)
