"""Prepare the isolated format tests and compare their rendered VST3 output."""
from pathlib import Path
import csv,json,sys,subprocess
import numpy as np
import soundfile as sf
from scipy.special import sph_harm_y
from onset import sources,fs

out=Path('results/v10')
variants=['room1','room3','room5','orbit2','orbit3','orbit4','left','fold','pair']
p=Path('build/v10').resolve()

def plane(azimuth,elevation):
    # Independent real ACN/SN3D reference, with scipy's phase removed.
    r=[]
    for n in range(6):
        for m in range(-n,n+1):
            h=sph_harm_y(n,abs(m),np.pi/2-elevation,azimuth)
            k=(-1)**m*np.sqrt((2 if m else 1)*4*np.pi/(2*n+1))
            r.append(k*(h.imag if m<0 else h.real))
    return np.stack(r,axis=-1).astype('f')

def prepare(lab):
    x=np.zeros((fs,36),dtype='f')
    x[np.arange(36)*631+100,np.arange(36)]=.15
    sf.write(lab/'matrix.wav',x,fs,subtype='FLOAT')
    sf.write(lab/'opposed.wav',np.stack([x[:,0],-x[:,0]],axis=1),fs,subtype='FLOAT')
    dry=sources()
    assert sum(map(len,dry))==49*fs
    sf.write(lab/'mono.wav',np.concatenate(dry),fs,subtype='FLOAT')
    t=np.arange(4*fs)/fs
    field=plane(np.pi*.5*t,.55*np.sin(np.pi*t))
    with sf.SoundFile(lab/'orbit.wav','w',samplerate=fs,channels=36,subtype='FLOAT') as f, \
         sf.SoundFile(lab/'stereo.wav','w',samplerate=fs,channels=2,subtype='FLOAT') as stereo:
        for x in dry:
            f.write(x[:,None]*field[np.arange(len(x))%len(t)])
            pan=np.pi/4*(1+np.sin(np.arange(len(x))*2*np.pi/(fs*2.4)))
            stereo.write(np.stack([x*np.cos(pan),x*np.sin(pan)],axis=1))

def directions(lab):
    # Use the encoded direct path at exactly two metres to isolate the
    # Cartesian encoder from filters, delays and the feedback network.
    errors=[]
    np.ones(1,dtype='<f4').tofile(lab/'unit.raw')
    for az,el in [(0,0),(90,0),(0,90),(-131,37),(43,-22),(174,73)]:
        a,e=np.deg2rad([az,el])
        src=50+20*np.array([np.cos(a)*np.cos(e),np.sin(a)*np.cos(e),np.sin(e)])
        room=[2,0,-12,0,0,0,0,2,25,10,10,10,*src,50,50,50,*([25]*6)]
        args=['build/win/Release/probe.exe',lab/'unit.raw',lab/'direct.raw',fs,1.8,0,-12,36,128,
              32,1,1.1,.42,.15,.15,0,.35,100,*([0]*11),*room]
        subprocess.check_output(list(map(str,args)))
        got=np.fromfile(lab/'direct.raw','<f4')*2
        errors.append(float(np.max(abs(got-plane(a,e)))))
    assert max(errors)<3.e-6
    return max(errors)

def check(lab):
    def read(name):
        data,sr=sf.read(lab/(name+'.wav'),dtype='float32')
        assert sr==fs and np.isfinite(data).all()
        return data
    def probe(x,k,block=127):
        x.astype('<f4').tofile(lab/'input.raw')
        args=['build/win/Release/probe.exe',lab/'input.raw',lab/'ref.raw',fs,1.8,0,-12,k,
              block,32,1,1.1,.42,.15,.15,1,.35]
        subprocess.check_output(list(map(str,args)))
        return np.fromfile(lab/'ref.raw','<f4').reshape(-1,k)
    report={'max_direction_error':directions(lab)}
    with (out/'channels.csv').open('w',newline='') as f:
        writer=csv.writer(f)
        writer.writerow(['Pin','ACN','Degree','m','SN3D_to_N3D'])
        for l in range(6):
            for m in range(-l,l+1):
                c=l*(l+1)+m
                writer.writerow([c+1,c,l,m,np.sqrt(2*l+1)])
    matrix=read('matrix')
    for n in range(1,6):
        k=(n+1)**2
        x=matrix[:,:k]
        y=read('hoa'+str(n))
        assert y.shape==matrix.shape and not np.any(y[:,k:])
        ref=probe(x,k)
        assert np.array_equal(ref,probe(x,k,1024))
        error=float(np.max(abs(y[:,:k]-ref)))
        print(n,'peak error',error,flush=True)
        assert error<1e-6 and not y[:1012].any()
        ear=None
        if (lab/f'ear{n}.wav').exists():
            ear=float(np.max(abs(read('ear'+str(n))-y)))
            assert ear<1e-6
        impulse=np.zeros_like(x)
        impulse[0,0]=1
        tail=probe(impulse,k).astype(float)*np.sqrt(np.repeat(np.arange(1,2*n+2,2),np.arange(1,2*n+2,2)))
        rank=np.linalg.matrix_rank(tail[4800:])
        assert rank==k
        report[n]=dict(width=k,rank=int(rank),error=error,ear_error=ear,
            rms_db=[round(float(10*np.log10(v)),2) for v in np.mean(y[:,:k]**2,axis=0)])
    assert not read('sumNull').any()
    opposed=read('opposed')
    basis=plane(np.array([np.pi/6,-np.pi/6]),np.zeros(2))[:,:16]
    pair=read('pairNull')
    error=float(np.max(abs(pair[:,:16]-probe(opposed@basis/np.sqrt(2),16))))
    assert error<1.e-6 and np.any(pair) and not np.any(pair[:,16:])
    report['stereo']=dict(pair_peak=float(abs(pair).max()),pair_error=error,fold_peak=0)
    for name in variants:
        y=read(name)
        assert y.shape==(fs*49,2) and .0001<abs(y).max()<.99 and np.any(y[:,0]!=y[:,1])
        sf.write(p/(name+'.wav'),y,fs,subtype='FLOAT')
    (out/'host.json').write_text(json.dumps(report,indent=2))
    print('All format checks passed')

if __name__=='__main__':
    lab=Path(sys.argv[1]).resolve()
    assert lab.name=='spatverb_lab'
    p.mkdir(exist_ok=True,parents=True)
    out.mkdir(exist_ok=True,parents=True)
    if '--prepare' in sys.argv: prepare(lab)
    else: check(lab)
