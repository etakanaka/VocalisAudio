# Copyright (C) 2026 Enos Takanaka; AI-assisted using OpenAI Codex. AGPL-3.0-or-later.
from pathlib import Path
import wave
import math
from array import array
base=Path(__file__).resolve().parents[1]/'artifacts'
def read(path):
    with wave.open(str(path),'rb') as w:
        assert w.getnchannels()==2 and w.getframerate()==48000
        size=w.getsampwidth();raw=w.readframes(w.getnframes())
    scale=float(2**(8*size-1))
    return array('d',(int.from_bytes(raw[n:n+size],'little',signed=True)/scale for n in range(0,len(raw),size)))
x=read(base/'reaper-source.wav');y=read(base/'reaper-batch-output.wav');sr=48000
assert len(x)==len(y)==16*sr*2
assert all(math.isfinite(v) for v in y)
assert max(abs(v) for v in y[:sr*2])<1.e-6
assert max(abs(v) for v in y[15*sr*2:])<1.e-6
assert max(abs(y[i]-y[i+1]) for i in range(0,len(y),2))<1.e-6
measurements=[]
for start,end in [(4,5),(9,10),(13,14)]:
    a=x[start*sr*2:end*sr*2];b=y[start*sr*2:end*sr*2]
    measurements.append(10*math.log10(sum(v*v for v in b)/sum(v*v for v in a)))
assert measurements[0]>1 and measurements[1]<-1,measurements
assert max(measurements)<=9.1 and min(measurements)>=-12.1
print('PASS REAPER batch offline rendering: 16 s stereo/48 kHz; finite output, silent sections, stereo link')
print('Measured correction (4-5 s / 9-10 s / 13-14 s): '+', '.join(f'{v:.3f} dB' for v in measurements))
print('Peak output: '+str(max(abs(v) for v in y)))
