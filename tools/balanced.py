"""Compare the streaming engine to the original B/D audition at 48 kHz."""
from pathlib import Path
import subprocess, sys, tempfile
import numpy as np
from scipy.signal import oaconvolve
from spatial_experiment import taps

def audition():
    h=.85*taps(19,1200,150)
    h[0]+=.15
    h/=np.linalg.norm(h)
    for _ in range(90):
        z=np.fft.rfft(h,8192)
        h=np.fft.irfft(z/np.maximum(abs(z),1e-9))[:1200]
        h[-100:]*=np.cos(np.linspace(0,np.pi/2,100))**2
    return h/np.linalg.norm(h)

def run(folder):
    exe=Path(sys.argv[1] if len(sys.argv)>1 else 'build/headless/Release/probe.exe')
    def render(x,high,amount,block=127):
        src,dst=folder/'input',folder/'output'
        x.astype('<f4').tofile(src)
        args=[exe,src,dst,48000,1.8,0,-12,16,block,32,amount,1.1,high,.15,.15,int(x.ndim==2),.35]
        subprocess.check_output(list(map(str,args)))
        return np.fromfile(dst,'<f4').reshape(-1,16)
    rng=np.random.default_rng(19)
    h=audition()
    for width in (1,16):
        x=np.zeros((96000,width))
        x[257:12257]=rng.normal(0,.02,(12000,width))
        x[0]=.5
        if width==1: x=x[:,0]
        for high in (.65,.42):
            for amount in (1,.45):
                k=h*amount
                k[0]+=1-amount
                k/=np.linalg.norm(k)
                filtered=oaconvolve(x,k if width==1 else k[:,None],axes=0)[:len(x)]
                ref=render(filtered,high,0)
                y=render(x,high,amount)
                assert np.array_equal(y,render(x,high,amount,64))
                error=np.linalg.norm(y-ref)/np.linalg.norm(ref)
                print(f'{width}ch high={high} diffusion={amount} relative error {error:.3g}')
                assert error<1e-5 and not y[:912].any()
if __name__=='__main__':
    with tempfile.TemporaryDirectory() as td:
        run(Path(td))
