"""Late-field experiments. Render with tools/evolve.py PATH_TO_SPATVERB_LAB."""
import sys, json
from pathlib import Path
import numpy as np
from onset import fs, render, probe, clips

p=Path('build/v7').resolve()
out=Path('results/v7')
variants={
    'reference': (1,1,0,0,0,0,0,.08),
    'above': (1.6,.55,0,0,0,0,0,.08),
    'below': (.55,1.6,0,0,0,0,0,.08),
    'quick': (1,1,.28,65,0,0,0,.08),
    'slow': (1,1,1.6,65,0,0,0,.08),
    'bass': (1,1,1.6,65,0,-100,0,.08),
    'air': (1,1,1.6,65,0,100,0,.08),
    'sway': (1,1,1.6,65,0,0,90,.17),
    'arc': (1.6,.55,1.1,-55,-30,0,75,.12)
}
# Real ACN basis. Convert each SN3D stream and decoding vector to N3D.
def beams(az,el):
    a,b=np.meshgrid(np.radians(az),np.radians(el))
    x,y,z=np.cos(a)*np.cos(b),np.sin(a)*np.cos(b),np.sin(b)
    h=[np.ones_like(x),y,z,x,np.sqrt(3)*x*y,np.sqrt(3)*y*z,(3*z*z-1)/2,
       np.sqrt(3)*x*z,np.sqrt(.75)*(x*x-y*y),
       np.sqrt(.625)*y*(3*x*x-y*y),np.sqrt(15)*x*y*z,np.sqrt(.375)*y*(5*z*z-1),
       .5*z*(5*z*z-3),np.sqrt(.375)*x*(5*z*z-1),np.sqrt(3.75)*z*(x*x-y*y),
       np.sqrt(.625)*x*(x*x-3*y*y)]
    return np.stack(h,axis=-1).reshape(-1,16)*np.repeat([1,3,5,7],[1,3,5,7])
grid=beams(np.linspace(180,-180,49),np.linspace(90,-90,25))

def analyse(y,name,source):
    # 100 ms look windows at 20 fps. Project the small covariance matrices
    # instead of decoding 1,225 full-length loudspeaker feeds.
    x=y.reshape(-1,fs//20,16).astype(float)
    c=x.transpose(0,2,1)@x
    c[1:]+=c[:-1].copy()
    power=np.einsum('tij,ij->ti',grid@c,grid)
    peak=power.max(axis=1,keepdims=True)
    db=10*np.log10(np.maximum(power,1e-22)/np.maximum(peak,1e-20))
    pixels=np.clip(255*(1+db/24),0,255).astype('uint8')
    pixels[peak[:,0]<peak.max()*1.e-8]=0
    pixels.tofile(p/(source+'-'+name+'.map'))

def measure():
    folder=p/'measurement'
    folder.mkdir(exist_ok=True)
    def response(x,name,block=127):
        return probe(x,variants[name],block=block,folder=folder,option='--evolve')
    x=np.zeros(fs*4)
    x[0]=1
    report={}
    for key in variants:
        y=response(x,key)
        assert not y[:912].any() and np.any(y[912])
        def field(t,u):
            seg=y[round(t*fs):round(u*fs)].astype(float)
            m=seg.T@seg
            poles=beams(np.arange(0,360,30),[65,-65]).reshape(2,12,16)
            levels=np.einsum('...i,ij,...j->...',poles,m,poles).sum(1)
            steer=beams([65,-115],[0])
            contrast=np.diag(steer@m@steer.T)
            return np.round([10*np.log10(levels[0]/levels[1]),10*np.log10(contrast[0]/contrast[1])],2).tolist()
        report[key]=dict(early=field(.019,.1),late=field(.85,1.3),end=field(1.75,2.35))
        print(key,report[key],flush=True)
    assert report['above']['late'][0]>6 and report['below']['late'][0]<-6
    assert abs(report['quick']['late'][1])<4
    assert report['slow']['early'][1]>12 and report['slow']['late'][1]>4
    assert abs(report['slow']['end'][1])<4
    for n in (1,16):
        x=np.random.default_rng(72).normal(0,.01,(fs,n))
        if n==1:x=x[:,0]
        assert np.array_equal(response(x,'arc'),response(x,'arc',1024))
        if (p/'probe060.exe').exists():
            assert np.array_equal(response(x,'reference'),probe(x,None,program=p/'probe060.exe',folder=folder))
    (out/'field.json').write_text(json.dumps(report,indent=2))
if __name__=='__main__':
    p.mkdir(exist_ok=True,parents=True)
    out.mkdir(exist_ok=True,parents=True)
    if len(sys.argv)>1: render(sys.argv[1],variants,p,'--evolve',analyse)
    else: measure()
