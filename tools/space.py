"""Check the wet field independently of the JUCE wrapper with measured impulse responses."""
from pathlib import Path
import json,subprocess,tempfile,sys
import numpy as np
from scipy.special import sph_harm_y
from scipy.io import wavfile

out=Path("results/v3")
out.mkdir(exist_ok=True,parents=True)
exe=Path("build/headless/Release/probe.exe")
fs=48000
def basis(directions,k):
    x,y,z=directions.T
    az=np.arctan2(y,x)
    theta=np.arccos(np.clip(z,-1,1))
    rows=[]
    for n in range(int(np.sqrt(k))):
        for m in range(-n,n+1):
            value=sph_harm_y(n,abs(m),theta,az)
            rows.append((-1.)**m*np.sqrt(4*np.pi*(2 if m else 1))*(value.imag if m<0 else value.real))
    return np.array(rows).T

def measure(y,k):
    # Evaluate N3D covariance on a Fibonacci grid independent of the plugin quadrature.
    y=y[4800:48000].astype(float)*np.sqrt(np.repeat([1,3,5,7],[1,3,5,7])[:k])
    cov=y.T@y
    t=np.arange(2048)+.5
    z=1-2*t/len(t)
    az=np.pi*(3-np.sqrt(5))*t
    r=np.sqrt(1-z*z)
    dirs=np.stack([r*np.cos(az),r*np.sin(az),z],axis=1)
    def energy(d):
        q=basis(d,k)
        return np.sum((q@cov)*q,axis=1)
    p=energy(dirs)
    v=p@dirs/p.sum()
    t=np.linspace(0,2*np.pi,181)
    def polar(d):
        return np.round(10*np.log10(energy(np.stack(d,axis=1))/p.mean()),3).tolist()
    zero=np.zeros_like(t)
    return dict(centroid=v.tolist(),power=float(p.mean()),
                horizontal=polar([np.cos(t),np.sin(t),zero]),
                vertical=polar([np.cos(t),zero,np.sin(t)]))

neutral=[100,0,0,0,0,0,0,0,0,0,0,0]
cases={"neutral":[],"frontal":[0],"left":[100,100,90],"right":[100,100,-90],
       "upper":[100,0,0,0,100],"lower":[100,0,0,0,-100],
       "horizon":[100,0,0,0,0,-100],"poles":[100,0,0,0,0,100],
       "rotate":[100,100,90,0,0,0,0,0,0,180],
       "brightTop":[100,0,0,0,0,0,1,6,-12],"brightBase":[100,0,0,0,0,0,1,-12,6]}
with tempfile.TemporaryDirectory(dir="build") as folder:
    src=Path(folder)/"source.bin"
    dst=Path(folder)/"wet.bin"
    def render(x,k,settings,block=127,engine=exe):
        x.astype("f").tofile(src)
        args=[engine,src,dst,fs,1.8,0,-12,k,block,32,.85,1.1,.65,.15,.15,int(x.ndim==2),.35]
        subprocess.run(list(map(str,args+settings)),check=True,stdout=subprocess.DEVNULL)
        y=np.fromfile(dst,"f").reshape(-1,k)
        assert np.isfinite(y).all() and len(y)==len(x)
        return y
    data={}
    for k in (4,16):
        x=np.zeros(fs)
        x[0]=1
        group={}
        for name,values in cases.items():
            args=values+neutral[len(values):]
            y=render(x,k,args)
            assert not np.any(y[:912]) and np.any(y[912])
            group[name]=measure(y,k)
            if name=="neutral": reference=y
            if name=="left": left=y
            if name=="rotate":
                signs=np.array([(-1.)**m for n in range(int(np.sqrt(k))) for m in range(-n,n+1)])
                assert np.max(abs(y-left*signs))<1e-6
        for name,axis,sign in (("frontal",0,1),("left",1,1),("right",1,-1),("upper",2,1),("lower",2,-1),("rotate",1,-1)):
            assert group[name]["centroid"][axis]*sign>.22
        for name,entry in group.items():
            entry["gain_db"]=float(10*np.log10(entry["power"]/group["neutral"]["power"]))
            if not name.startswith("bright"): assert abs(entry["gain_db"])<1
        orbit=wavfile.read(f"results/Orbit-in-RAW-HOA{k}-DO-NOT-PLAY.wav")[1]
        if len(sys.argv)>1:
            assert np.array_equal(reference,render(x,k,[],engine=sys.argv[1]))
            assert np.array_equal(render(orbit,k,neutral),render(orbit,k,[],engine=sys.argv[1]))
            print("Exact previous-build impulse and orbit match",k)
        all_on=[80,80,90,30,25,-20,1,3,-9,45,30,-60]
        y=render(orbit,k,all_on)
        assert np.array_equal(y,render(orbit,k,all_on,block=2048))
        data[str(k)]=group
        print(k,"max absolute shape-only level change",max(abs(v["gain_db"]) for n,v in group.items() if not n.startswith("bright")))
    (out/"field.json").write_text(json.dumps(data,indent=1))
