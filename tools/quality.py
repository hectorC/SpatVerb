"""Generate the 0.2 listening comparisons, density, tone and repeatability checks."""
from pathlib import Path
import json,subprocess,csv
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter,sosfilt
from spatial_experiment import read,stereo

out=Path("results/v2")
out.mkdir(exist_ok=True,parents=True)
exe=Path("build/headless/Release/probe.exe")
fs=48000
def render(x,lines=32,amount=.85,low=1.1,high=.65,motion=.15,rate=.15,memory=.35,rt=1.8,pre=0,block=127):
    k=16 if x.ndim==1 else x.shape[1]
    x.astype("f").tofile(out/"input.bin")
    cmd=[exe,out/"input.bin",out/"output.bin",fs,rt,pre,-12,k,block,lines,amount,low,high,motion,rate,int(x.ndim==2),memory]
    meta=json.loads(subprocess.check_output(list(map(str,cmd))))
    y=np.fromfile(out/"output.bin","f").reshape(-1,k)
    assert len(x)==len(y) and np.isfinite(y).all()
    return y,meta
def decay(y):
    energy=(y.astype(float)**2).sum(axis=1)
    integral=np.cumsum(energy[::-1])[::-1]
    db=10*np.log10(np.maximum(1e-24,integral/integral[0]))
    idx=np.where((db<-5)&(db>-35))[0]
    assert len(idx)>200 and db[-1]<-50
    fit=np.polyfit(idx/fs,db[idx],1)
    return float(-60/fit[0])
def density(y,t):
    w=stereo(y)[int(t*fs):int(t*fs)+960]
    return float(np.mean(abs(w-w.mean(axis=0))>w.std(axis=0))/.3173)
def save(name,y,dry=None):
    pair=stereo(y)
    pair*=.006/np.sqrt(np.mean(pair**2))
    if dry is not None: pair+=dry[:,None]
    assert np.max(abs(pair))<.95
    wavfile.write(out/(name+".wav"),fs,np.rint(pair*32767).astype("<i2"))
def metrics(y,meta):
    onset=int(np.flatnonzero(np.any(y!=0,axis=1))[0])
    assert onset==meta["samples"][0]
    row={"onset":onset,"broad":decay(y),"density50":density(y,.05),"density100":density(y,.1)}
    for hz in (125,250,500,1000,2000,4000,8000):
        filt=butter(4,[hz/np.sqrt(2),hz*np.sqrt(2)],fs=fs,btype="bandpass",output="sos")
        row[str(hz)]=decay(sosfilt(filt,y,axis=0))
    scaled=y[4800:48000]*np.sqrt(np.repeat([1,3,5,7],[1,3,5,7]))
    cov=scaled.T@scaled
    eig=np.linalg.eigvalsh(cov*16/np.trace(cov))
    row.update(eig_min=float(eig.min()),eig_max=float(eig.max()))
    return row

impulse=np.zeros(4*fs)
impulse[0]=1
dry=read("dry")
rows={}
for n in (16,32,64):
    for name,params in [("flat",dict(amount=0,low=1,high=1,motion=0,rt=2)),("room",{})]:
        y,meta=render(impulse,n,**params)
        assert np.array_equal(y,render(impulse,n,block=2048,**params)[0])
        row=metrics(y,meta)
        if name=="flat":
            assert abs(row["broad"]-2)<.1 and all(abs(row[str(f)]-2)<.2 for f in [250,500,1000,2000,4000])
        if n==16 and name=="flat":
            legacy=read("IR-2-RAW-HOA16-DO-NOT-PLAY")
            assert np.array_equal(y[:len(legacy)],legacy)
        rows[name+str(n)]=row
        print(name,n,row,flush=True)
    save("network"+str(n),render(dry,n)[0])
for name,kw in [("no-motion",dict(motion=0)),("flat-tone",dict(low=1,high=1)),("sparse",dict(amount=0))]:
    save(name,render(dry,**kw)[0])
for k in (4,16):
    x=read(f"Orbit-in-RAW-HOA{k}-DO-NOT-PLAY")
    y,_=render(x)
    assert np.array_equal(y,render(x,block=257)[0])
    save("orbit"+str(k),y)
    save("diffuse"+str(k),render(x,memory=0)[0])
    wavfile.write(out/f"Orbit-return-RAW-HOA{k}-DO-NOT-PLAY.wav",fs,y)
# Allow a complete 30 s tail after the last note.
long=np.pad(dry,(0,fs*32))
y,_=render(long,64,amount=1,low=1,high=.8,motion=.4,rt=30,pre=45)
save("suspended",y)
rows["suspended"]={"tail_rms_15s":float(np.sqrt(np.mean(y[15*fs:16*fs]**2))),
                   "tail_rms_39s":float(np.sqrt(np.mean(y[39*fs:40*fs]**2)))}
(out/"quality.json").write_text(json.dumps(rows,indent=2))
for file in ["input.bin","output.bin"]: (out/file).unlink()

