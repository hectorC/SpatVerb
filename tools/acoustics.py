"""Run impulse checks first, then pass the path to the isolated SpatVerb lab."""
import json, subprocess, sys
from pathlib import Path
import numpy as np
from scipy import signal
from onset import fs, render, probe, exe

p=Path("build/v8").resolve()
out=Path("results/v8")
def room(size=(12,9,5),surfaces=(0,)*6,linked=True,early=True,late=True):
    length,width,height=size
    # Maintain the same two-metre source distance and 1.5 m ear height.
    positions=[50+200/length,50,150/height,50,50,150/height]
    return [100,0,0,0,0,0,0,0,0,0,0,0,
            1,100,-12,int(not early),0,int(not late),0,2,8,*size,*positions,*([14]*6),
            '--materials',int(linked),*surfaces]
small=(6,5,3)
large=(24,18,10)
hard=(4,2,4,4,3,4)
draped=(4,2,6,6,3,4)
studio=(7,2,7,7,5,7)
variants={
    'small':room(small),'middle':room(),'large':room(large),
    'hard':room(surfaces=hard),'draped':room(surfaces=draped),'studio':room(surfaces=studio),
    'early':room(surfaces=draped,late=False),'late':room(surfaces=draped,early=False),
    'manualSmall':room(small,linked=False),'manualLarge':room(large,linked=False)
}
def decay_time(y,edges):
    band=signal.sosfilt(signal.butter(3,edges,fs=fs,btype='bandpass',output='sos'),y,axis=0)
    en=np.cumsum((band*band).sum(1)[::-1])[::-1]
    db=10*np.log10(np.maximum(en/en[0],1e-25))
    idx=np.flatnonzero((db<-10)&(db>-30))
    return round(-60/np.polyfit(idx/fs,db[idx],1)[0],3)

def measure():
    x=np.zeros(fs*6)
    x[0]=1
    x.astype('<f4').tofile(p/'impulse.bin')
    report={}
    for name,params in variants.items():
        cmd=[exe,p/'impulse.bin',p/'result.bin',fs,1.8,0,-12,16,127,32,1,1.1,.42,.15,.15,0,.35,*params]
        data=json.loads(subprocess.check_output(list(map(str,cmd))).decode().splitlines()[0])
        y=np.fromfile(p/'result.bin','<f4').reshape(-1,16)
        assert np.isfinite(y).all() and np.any(y) and not np.any(y[0])
        if name.startswith('manual') and (p/'probe070.exe').exists():
            old=probe(x,params[:-8],rt=1.8,program=p/'probe070.exe',folder=p,option=None)
            assert np.max(abs(y-old))<1.e-6
        if name=='draped': combined=y
        if name=='early': early=y
        if name=='late': assert np.max(abs(early+y-combined))<1.e-6
        y=y.astype(float)*np.sqrt(np.repeat([1,3,5,7],[1,3,5,7]))
        onset=np.nonzero(y)[0][0]
        measured=[decay_time(y,edges) for edges in ([88,177],[710,1410],[5660,11310])] if name!='early' else [None]*3
        energy=np.sum(y**2,axis=1)
        report[name]=dict(bands=data.get("bands",[1.98,1.8,.756]),pre=data.get("pre",0),
                          buildup=data.get("buildup",0),first_ms=round(onset/48,2),
                          measured_s=measured[1],measured_bands_s=measured,
                          energy_db=round(10*np.log10(energy.sum()),2))
        print(name,report[name],flush=True)
    for keys in [('small','middle','large'),('studio','draped','hard')]:
        times=[report[key]['measured_bands_s'] for key in keys]
        assert np.all(np.diff(times,axis=0)>0)
    assert abs(report['manualSmall']['measured_s']-report['manualLarge']['measured_s'])<.02
    assert report['early']['first_ms']<report['late']['first_ms']
    (out/'rooms.json').write_text(json.dumps(report,indent=2))
if __name__=='__main__':
    p.mkdir(exist_ok=True,parents=True)
    out.mkdir(exist_ok=True,parents=True)
    if len(sys.argv)>1: render(sys.argv[1],variants,p,None,decay=1.8)
    else: measure()
