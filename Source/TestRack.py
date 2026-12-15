"""Run with Python, NumPy and Pedalboard. Arguments are the new, v1.1, v1.2 and v1.3 VST3 bundles."""
import sys
import numpy as np
from pedalboard import load_plugin

from pathlib import Path
def load(bundle):
    path=Path(bundle).resolve()
    return load_plugin(str(path/'Contents'/'x86_64-win'/path.name))

fx = load(sys.argv[1])
print(fx, len(fx.parameters), flush=True)
old = load(sys.argv[2])
assert len(fx.parameters)==113
keys = list(fx.parameters)
assert keys[:11]==list(old.parameters)
old.drive = 67
old(np.zeros((2,512),dtype='float32'),44100)
fx.raw_state = old.raw_state
print('drive',old.drive,fx.drive)
assert abs(fx.drive-67)<.1
base = fx.raw_state
def set_param(i,v):
    fx.parameters[keys[i]].raw_value = float(v)

def settle(sr):
    # Flush pending host automation before resetting for a static render.
    fx(np.zeros((2,512),dtype='float32'),sr)

def audio(sr):
    t = np.arange(sr,dtype=float)/sr
    x = np.sin(t*1320)*.2 + .035*np.sin(t*33700)
    x[:sr//6] *= .0001
    x[sr//2:] = 0
    return np.array([x, np.roll(x,37)*.6],dtype='float32')

for legacy in [old,load(sys.argv[3])]:
    for i in range(5):
        legacy.parameters['amp'].raw_value=i/4
        legacy(audio(48000),48000)
        fx.raw_state=legacy.raw_state
        assert abs(fx.parameters['amp'].raw_value-i/7)<.0001, (i,fx.amp)
        np.testing.assert_allclose(fx(audio(48000),48000),legacy(audio(48000),48000),atol=.0001)
    legacy.parameters['amp'].raw_value=0
    legacy(audio(48000),48000)
    print('All five legacy models restored',flush=True)

previous=load(sys.argv[4])
assert len(previous.parameters)==85
# Host keys can include the displayed unit. The parameter IDs stay fixed.
old_keys=list(previous.parameters)
assert old_keys[::4][3:21]==keys[12:84:4]
signal=audio(48000)
for n in range(18):
    previous.parameters[old_keys[12+4*n]].raw_value=1.
    previous(signal,48000)
    fx.raw_state=previous.raw_state
    np.testing.assert_allclose(fx(signal,48000),previous(signal,48000),atol=.00015,err_msg=keys[12+n*4])
    previous.parameters[old_keys[12+4*n]].raw_value=0.
    previous(signal,48000)
print('Migrated v1.3 effects',flush=True)

signal[:,24000:]=.003*np.sin(np.arange(24000)*.11)
owners=[0,0,1,1,1,2,3,3,4,4,5,5,7,8,8,9,9,10,10,11,12,13,13,14,14,14,15,15]
for param,n in enumerate(owners,85):
    fx.raw_state=base
    set_param(12+4*n,1)
    if n==0: set_param(13,.75)
    if n==4: set_param(29,.8); set_param(31,.2)
    if n==5: set_param(33,.9)
    ys=[]
    for value in [0.,1.]:
        set_param(param,value)
        settle(48000)
        ys.append(fx(signal,48000))
    diff=np.max(abs(ys[0]-ys[1]))
    print(keys[param],diff,flush=True)
    assert diff>1e-7 and np.isfinite(diff),keys[param]

for sr in (44100,48000,96000):
    x = audio(sr)
    fx.raw_state = base
    ref = fx(x,sr)
    err = np.max(np.abs(ref-old(x,sr)))
    print(sr,'v1.1 max difference',err,flush=True)
    assert err < .0001
    for n in range(18):
        fx.raw_state = base
        k=12+4*n
        set_param(k,1)
        if n==4: set_param(k+1,.8)
        if n==17: set_param(k+1,0)
        settle(sr)
        y=fx(x,sr)
        assert np.isfinite(y).all()
        assert np.max(abs(y-ref))>1e-6, keys[k]
        if n in (13,14,15): assert np.max(abs(y[:,int(.65*sr):]))>.00001
        if n==17: assert np.max(abs(y))<=10**(-18/20)+.00001
    fx.raw_state=base
    for i in range(12,84,4): set_param(i,1)
    fx(x,sr)
    saved=fx.raw_state
    y=fx(x,sr)
    assert np.isfinite(y).all() and np.max(abs(y))>.001
    fx.raw_state=base
    fx.raw_state=saved
    np.testing.assert_allclose(fx(x,sr),y,atol=1e-5)
    set_param(11,1)
    settle(sr)
    np.testing.assert_allclose(fx(x,sr),ref,atol=1e-5)
    print('Passed individual effects, tails, limiter, state and FX bypass',flush=True)
    for extreme in [0.,1.]:
        fx.raw_state=base
        for i in range(12,84):
            set_param(i,1 if i%4==0 else extreme)
        settle(sr)
        for signal in (x[:1],x):
            out=fx(signal,sr,buffer_size=127)
            assert np.isfinite(out).all() and np.max(abs(out))<=1.0001
    print('Passed mono and stereo extremes',flush=True)
    fx.raw_state=base
    set_param(1,1)
    models=[]
    for n,name in enumerate(['Acoustic Clean','Deluxe Reverb','Soldano Style'],5):
        set_param(0,n/7)
        settle(sr)
        assert str(fx.amp)==name,(n,fx.amp)
        saved=fx.raw_state
        y=fx(x,sr)
        assert np.isfinite(y).all() and np.max(abs(y))>.01
        assert all(np.max(abs(y-z))>.01 for z in models)
        models.append(y)
        if n==5:
            np.testing.assert_allclose(fx(.5*x,sr),.5*y,atol=.00001)
        if n==6:
            assert np.max(abs(y[:,int(.6*sr):]))>.0001
            set_param(84,0)
            settle(sr)
            assert np.max(abs(fx(x,sr)[:,int(.6*sr):]))<.00001
        if n==7:
            assert np.max(abs(fx(.5*x,sr)-.5*y))>.05
        fx.raw_state=base
        fx.raw_state=saved
        np.testing.assert_allclose(fx(x,sr),y,atol=.00001)
        print(name,'peak',np.max(abs(y)),flush=True)








