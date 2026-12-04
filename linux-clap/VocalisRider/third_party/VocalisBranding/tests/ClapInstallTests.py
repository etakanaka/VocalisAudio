"""Isolated CLAP installer rollback and ownership tests; no HOME redirection."""
import importlib.util,tempfile,sys,json
from pathlib import Path
from unittest.mock import patch
root=Path(sys.argv[1]);spec=importlib.util.spec_from_file_location('installer',root/'scripts/clap_project.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
meta=json.loads((root/'plugin.json').read_text())
with tempfile.TemporaryDirectory(prefix='vocalis-clap-install-') as tmp:
 d=Path(tmp);source=d/'source.clap';source.write_bytes(b'new-plugin');dest=d/'plugins'/source.name;dest.parent.mkdir();other=dest.parent/'Other.clap';other.write_bytes(b'keep')
 m.install(source,dest,meta['id']);assert dest.read_bytes()==source.read_bytes()
 try:m.install(source,dest,meta['id'])
 except RuntimeError:pass
 else:raise AssertionError('overwrite without --replace')
 dest.write_bytes(b'original')
 with patch.object(m.shutil,'copy2',side_effect=OSError('copy fault')):
  try:m.install(source,dest,meta['id'],True)
  except OSError:pass
  else:raise AssertionError('copy fault not propagated')
 assert dest.read_bytes()==b'original'
 replace=m.os.replace
 def fail_commit(src,target):
  if '.vocalis-stage-' in str(src):raise OSError('commit fault')
  return replace(src,target)
 with patch.object(m.os,'replace',side_effect=fail_commit):
  try:m.install(source,dest,meta['id'],True)
  except OSError:pass
  else:raise AssertionError('commit fault not propagated')
 assert dest.read_bytes()==b'original'
 m.install(source,dest,meta['id'],True);assert any(p.read_bytes()==b'original' for p in dest.parent.glob('*.backup-*'))
 m.uninstall(dest,meta['id']);assert not dest.exists();assert other.read_bytes()==b'keep'
 dest.symlink_to(other)
 for op in [lambda:m.install(source,dest,meta['id'],True),lambda:m.uninstall(dest,meta['id'])]:
  try:op()
  except RuntimeError:pass
  else:raise AssertionError('symlink accepted')
 assert other.read_bytes()==b'keep'
print('PASS CLAP installer hash, copy/commit rollback, explicit replacement, backup, ownership and symlink safety')
