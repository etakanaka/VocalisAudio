#!/usr/bin/env python3
"""A stale build cannot be installed or packaged as definitive Voice."""
from pathlib import Path
import json, subprocess, sys, tempfile, importlib.util
root = Path(__file__).resolve().parents[1]
metadata = json.loads((root / 'plugin.json').read_text())
with tempfile.TemporaryDirectory(prefix='vocalis-old-build-') as temp:
    temp = Path(temp)
    source = temp / 'build' / (metadata['target'] + '_artefacts') / 'Release/CLAP' / (metadata['name'] + '.clap')
    source.parent.mkdir(parents=True)
    source.write_bytes(b'historical old editor')
    dest = temp / 'install'
    cmd = [sys.executable, str(root/'scripts/clap_project.py'), 'install', str(dest), '--build-dir', str(temp/'build')]
    result = subprocess.run(cmd, text=True, capture_output=True)
    if result.returncode == 0 or 'Refusing stale or non-compact' not in result.stderr or dest.exists():
        raise SystemExit('FAIL old editor installation was not rejected safely')
    source.write_bytes(b'VOCALIS_VOICE_COMPACT_UI_V1 VOCALIS_TEST_GEOMETRY_LOG')
    result = subprocess.run(cmd, text=True, capture_output=True)
    if result.returncode == 0 or 'Refusing diagnostic Voice module' not in result.stderr or dest.exists():
        raise SystemExit('FAIL diagnostic installation was not rejected safely')
print('PASS stale Voice installation rejected before destination creation')
spec=importlib.util.spec_from_file_location('installer',root/'scripts/clap_project.py')
installer=importlib.util.module_from_spec(spec);spec.loader.exec_module(installer)
with tempfile.TemporaryDirectory(prefix='vocalis-outside-backup-') as temp:
    base=Path(temp);source=base/'new.clap';source.write_bytes(b'new compact')
    dest=base/'search'/'Voice.clap';dest.parent.mkdir();dest.write_bytes(b'old working')
    archive=base/'recovery';installer.install(source,dest,metadata['id'],True,archive)
    backups=list(archive.iterdir())
    if dest.read_bytes()!=b'new compact' or len(backups)!=1 or backups[0].read_bytes()!=b'old working':
        raise SystemExit('FAIL outside-search backup or replacement')
    if list(dest.parent.glob('*.backup-*')):
        raise SystemExit('FAIL recovery backup remains in plugin search path')
print('PASS replacement backup is preserved outside plugin search path')
