#!/usr/bin/env python3
"""Vocalis Audio CLAP packaging and explicit, recoverable user-local installation."""
from pathlib import Path
import argparse, hashlib, json, os, shutil, tarfile, tempfile, time

def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def install(source, destination, plugin_id, replace=False, backup_dir=None):
    if destination.is_symlink() or (destination.exists() and not destination.is_file()):
        raise RuntimeError('Refusing symlink or non-file destination')
    if destination.exists() and not replace:raise RuntimeError('Already installed; use --replace to retain a backup and replace')
    destination.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='.vocalis-stage-',dir=destination.parent) as tmp:
        stage=Path(tmp)/source.name;shutil.copy2(source,stage)
        if digest(stage)!=digest(source):raise RuntimeError('Staged checksum mismatch')
        backup=None
        if destination.exists():
            backup_name=destination.name+'.backup-'+str(time.time_ns())
            if backup_dir is None:
                backup=destination.with_name(backup_name)
                os.replace(destination,backup)
            else:
                backup_dir.mkdir(parents=True,exist_ok=True)
                backup=backup_dir/backup_name
                shutil.copy2(destination,backup)
                if digest(backup)!=digest(destination):raise RuntimeError('Backup checksum mismatch')
        try:os.replace(stage,destination)
        except BaseException:
            if backup and not destination.exists():os.replace(backup,destination)
            raise
    destination.with_name(destination.name+'.vocalis-owned.json').write_text(json.dumps({'id':plugin_id,'sha256':digest(destination)}))

def uninstall(destination,plugin_id):
    marker=destination.with_name(destination.name+'.vocalis-owned.json')
    if destination.is_symlink() or not destination.is_file() or not marker.is_file():raise RuntimeError('Refusing unmarked, missing or symlink plugin')
    data=json.loads(marker.read_text())
    if data!={'id':plugin_id,'sha256':digest(destination)}:raise RuntimeError('Ownership/checksum mismatch')
    destination.unlink();marker.unlink()

def main():
    root=Path(__file__).resolve().parents[1]
    metadata=json.loads((root/'plugin.json').read_text())
    a=argparse.ArgumentParser();a.add_argument('action',choices=['install','uninstall','package']);a.add_argument('destination',nargs='?');a.add_argument('--replace',action='store_true');a.add_argument('--build-dir',default='build-clap');args=a.parse_args()
    source=root/args.build_dir/(metadata['target']+'_artefacts')/'Release/CLAP'/(metadata['name']+'.clap')
    destination=Path(args.destination).expanduser() if args.destination else Path.home()/'.clap'
    if args.action=='uninstall':uninstall(destination/source.name,metadata['id']);return
    if not source.is_file():raise RuntimeError('Build Release CLAP first: '+str(source))
    if b'VOCALIS_VOICE_COMPACT_UI_V1' not in source.read_bytes():raise RuntimeError('Refusing stale or non-compact Voice build; run scripts/build.sh first')
    if b'VOCALIS_TEST_GEOMETRY_LOG' in source.read_bytes() or b'DiagTrace.h' in source.read_bytes():raise RuntimeError('Refusing diagnostic Voice module')
    if args.action=='install':
        backups=Path(os.environ.get('XDG_DATA_HOME', str(Path.home()/'.local/share')))/'vocalis-audio/voice-backups'
        install(source,destination/source.name,metadata['id'],args.replace,backups);return
    out=root/'dist';out.mkdir(exist_ok=True);archive=out/(root.name+'-linux-x86_64-clap.tar.gz')
    with tarfile.open(archive,'w:gz') as tar:
        tar.add(source,arcname=source.name)
        # Exact sources, pinned wrapper and branding dependencies; no build outputs.
        for name in ['CMakeLists.txt','README.md','LICENSE.md','NOTICE.md','plugin.json','src','scripts','tests','docs','third_party']:
            path=root/name
            if path.exists():tar.add(path,arcname='source/'+name,filter=lambda info: None if '__pycache__' in Path(info.name).parts or '.git' in Path(info.name).parts or info.name.endswith('.pyc') else info)
    archive.with_suffix(archive.suffix+'.sha256').write_text(digest(archive)+'  '+archive.name+'\n')
    print(archive)
if __name__=='__main__':main()
