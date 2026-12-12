"""Offline only. Compare dense excitation and same-order directional memory."""
from pathlib import Path
import json
import numpy as np
from scipy.io import wavfile
from scipy.signal import oaconvolve

root=Path("results")
fs=48000
def read(file):
    sr,y=wavfile.read(root/(file+".wav"))
    assert sr==fs
    return y.astype(float)
def save(file,y):
    assert np.isfinite(y).all() and np.max(abs(y))<1
    wavfile.write(root/(file+".wav"),fs,y.astype("f"))

def taps(seed,duration,count):
    rng=np.random.default_rng(seed)
    h=np.zeros(duration)
    positions=np.arange(count)*duration//count+rng.integers(0,duration//count,count)
    positions[0]=0
    h[positions]=rng.choice([-1.,1.],count)
    h*=np.exp(-np.arange(duration)*2/duration)
    return h/np.linalg.norm(h)

def conv(x,h):
    return oaconvolve(x,h[:,None],axes=0)[:len(x)]

def stereo(x):
    return .5*(x[:,0,None]+np.sqrt(.5)*(x[:,3,None]+x[:,1,None]*np.array([1,-1])))

def audition(name,x):
    y=stereo(x)
    save(name,y*(.006/np.sqrt(np.mean(y*y))))

def field(x,kernel):
    # A common short scalar FIR retains all ACN ratios exactly. Independent
    # orthogonal remappings of the FDN response excite the diffuse tail.
    k=x.shape[1]
    order=int(np.sqrt(k))-1
    assert k in (4,16)
    factors=np.sqrt(np.repeat(np.arange(order+1)*2+1,np.arange(order+1)*2+1))
    rng=np.random.default_rng(105)
    near=conv(x,np.r_[np.zeros(576),taps(203,3840,240)])
    tail=np.zeros_like(x)
    ir=kernel[:fs*2,:k]*factors
    ir/=np.linalg.norm(ir)
    for j in range(k):
        rotated=ir[:,rng.permutation(k)]*rng.choice([-1.,1.],k)
        tail+=oaconvolve(x[:,j,None]*factors[j],rotated,axes=0)[:len(x)]
    return near,tail/factors

if __name__=="__main__":
    dry=read("dry")
    plain=read("Neutral-RAW-HOA16-DO-NOT-PLAY")
    kernel=conv(read("IR-2-RAW-HOA16-DO-NOT-PLAY"),taps(19,1200,150))
    dense=conv(plain,taps(19,1200,150))
    audition("A-static-stereo",plain)
    audition("B-diffused-stereo",dense)
    report={}
    for name,ir in [("static",read("IR-2-RAW-HOA16-DO-NOT-PLAY")),("diffused",kernel)]:
        w=stereo(ir)[4800:5760]
        report[name]=float(np.mean(abs(w-w.mean(axis=0))>w.std(axis=0))/.3173)
    # Horizontal ACN/SN3D orbit. Test W-only, left and a rotating source.
    a=np.arange(len(dry))*2*np.pi/(fs*6)
    c,s=np.cos,np.sin
    z=np.zeros_like(a)
    enc=np.column_stack([z+1,s(a),z,c(a),np.sqrt(.75)*s(2*a),z,z-.5,z,np.sqrt(.75)*c(2*a),
        np.sqrt(.625)*s(3*a),z,-np.sqrt(.375)*s(a),z,-np.sqrt(.375)*c(a),z,np.sqrt(.625)*c(3*a)])
    for k in (4,16):
        for left in (False,True):
            vec=enc[72000,:k].copy() if left else np.eye(k)[0]
            impulse=np.zeros((fs//2,k))
            impulse[0]=vec
            near,tail=field(impulse,kernel)
            assert np.max(abs(near-near[:,0,None]*vec))<1e-10
            assert np.max(abs(tail[:912]))<1e-10 and np.max(abs(near[:576]))<1e-10
            assert np.linalg.matrix_rank(tail[4800:])==k
        x=dry[:,None]*enc[:,:k]
        near,tail=field(x,kernel)
        wet=.12*near+.15*tail
        save(f"Orbit-in-RAW-HOA{k}-DO-NOT-PLAY",x)
        save(f"Orbit-wet-RAW-HOA{k}-DO-NOT-PLAY",wet)
        audition(f"Orbit-{k}-wet-stereo",wet)
        report[str(k)]="W and left directional FIR ratios, onset and late rank passed"
    print(report)
    (root/"experiment.json").write_text(json.dumps(report,indent=2))

