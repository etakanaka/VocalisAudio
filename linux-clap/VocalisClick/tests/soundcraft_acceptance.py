#!/usr/bin/env python3
"""Load this build through an isolated CLAP path and capture the actual SoundCraft editor."""
from pathlib import Path
import json, socket, subprocess, time, os, shutil

ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'artifacts'/'soundcraft';OUT.mkdir(parents=True,exist_ok=True)
PORT=18773
bundle=ROOT/'build-clap'/'VocalisClick_artefacts'/'Release'/'CLAP'/'Vocalis Click.clap'
test_home=OUT/'isolated-home';clap_dir=test_home/'.clap';clap_dir.mkdir(parents=True,exist_ok=True)
isolated=clap_dir/bundle.name
if isolated.exists():isolated.unlink()
shutil.copy2(bundle,isolated)
env=dict(os.environ,HOME=str(test_home),XDG_CONFIG_HOME=str(test_home/'.config'),XDG_DATA_HOME=str(test_home/'.local/share'),XDG_CACHE_HOME=str(test_home/'.cache'),SOUNDCRAFT_NO_PREFS='1',CLAP_PATH=str(clap_dir))
app=subprocess.Popen(['soundcraft','--control',str(PORT)],env=env,stdout=(OUT/'soundcraft.log').open('w'),stderr=subprocess.STDOUT)
bridge=None;seq=0
def rpc(method,params):
 global seq
 seq+=1;bridge.stdin.write(json.dumps({'jsonrpc':'2.0','id':seq,'method':method,'params':params})+'\n');bridge.stdin.flush();r=json.loads(bridge.stdout.readline())
 if 'error'in r or r.get('result',{}).get('isError'):raise RuntimeError(r)
 return r.get('result',{})
def tool(name,args=None):return rpc('tools/call',{'name':name,'arguments':args or {}})
def decode(r):
 for c in r.get('content',[]):
  if c.get('type')=='text':
   try:return json.loads(c['text'])
   except json.JSONDecodeError:return c['text']
 return r
try:
 for _ in range(100):
  try:
   with socket.create_connection(('127.0.0.1',PORT),timeout=.2):break
  except OSError:time.sleep(.2)
 else:raise RuntimeError('SoundCraft MCP port did not become ready')
 bridge=subprocess.Popen(['soundcraft-cli','mcp','--connect',str(PORT)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=(OUT/'mcp.stderr').open('w'),text=True,bufsize=1)
 rpc('initialize',{'protocolVersion':'2025-06-18','capabilities':{},'clientInfo':{'name':'Vocalis Click acceptance','version':'1'}})
 found=decode(tool('execute',{'command':'engine.clap_plugins','params':{'rescan':True}}));entry=next((p for p in found if p.get('plugin_id')=='audio.vocalis.click'),None)
 if not entry or Path(entry.get('path','')).resolve()!=isolated.resolve():raise RuntimeError(f'Wrong CLAP bundle loaded: {entry}')
 print(f'PASS isolated fresh bundle discovery: {entry["path"]}',flush=True)
 tool('execute',{'command':'track.new','params':{'name':'Vocalis Click Acceptance','format':'stereo'}})
 session=decode(tool('inspect_session',{'detail':'full'}));track=next(t for t in session['tracks'] if t.get('name')=='Vocalis Click Acceptance')
 tool('execute',{'command':'mix.insert','params':{'track':track['id'],'slot':0,'plugin':'clap:audio.vocalis.click'}});tool('execute',{'command':'window.mix'})
 tool('ui_set',{'state':{'window_size':[1600.0,1000.0],'plugin_windows':[[track['id'],0]]}});time.sleep(1.0);tool('click',{'x':1525.0,'y':175.0});time.sleep(1.5)
 lines=subprocess.run(['wmctrl','-lpG'],capture_output=True,text=True,check=True).stdout.splitlines();window=None
 for line in lines:
  fields=line.split(None,7)
  if len(fields)>=8 and int(fields[5])==960 and int(fields[6])==640 and 'Vocalis Click' in fields[7]:window=fields;break
 if window is None:
  tool('ui_inspect');raise RuntimeError('Vocalis Click editor window not found')
 ident=window[0];shot=OUT/'vocalis-click-actual-editor.png';raw=shot.with_suffix('.xwd')
 subprocess.run(['wmctrl','-ir',ident,'-b','add,above'],check=False);time.sleep(.3);subprocess.run(['xwd','-silent','-id',ident,'-out',str(raw)],check=True);subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-f','xwd_pipe','-i',str(raw),'-frames:v','1',str(shot)],check=True);raw.unlink()
 print(f'PASS SoundCraft editor capture {shot}',flush=True)
finally:
 if bridge:bridge.stdin.close();bridge.wait(timeout=10)
 try:
  with socket.create_connection(('127.0.0.1',PORT),timeout=3) as s:s.sendall(b'{"id":1,"method":"app.quit","params":{}}\n');s.recv(1000)
 except OSError:app.terminate()
 app.wait(timeout=20)
