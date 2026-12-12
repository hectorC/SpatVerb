"""Regenerate the baseline report and original synthetic audition material."""
from pathlib import Path
import subprocess, json, csv, hashlib, sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter, sosfilt

fs = 48000
out = Path("results")
out.mkdir(exist_ok=True)
probe = Path(sys.argv[1] if len(sys.argv)>1 else "build/headless/Release/probe.exe").resolve()
def render(x, rt=1.8, pre=0, gain=-12, width=16, block=127):
    x.astype("<f4").tofile(out/"mono.raw")
    cmd=[probe,out/"mono.raw",out/"wet.raw",fs,rt,pre,gain,width,block]
    meta=json.loads(subprocess.check_output(list(map(str,cmd))))
    meta.update(rate=fs,rt=rt,pre_ms=pre,wet_db=gain,channels=width,format="ACN/SN3D",block=block,
                build=hashlib.sha256(probe.read_bytes()).hexdigest(),network="static16-v1")
    return np.fromfile(out/"wet.raw","<f4").reshape(-1,width),meta

def save(name,y,meta):
    wavfile.write(out/(name+".wav"),fs,y.astype("f"))
    (out/(name+".json")).write_text(json.dumps(meta,indent=2))

def analyse(y):
    energy=np.sum(np.square(y,dtype=float),axis=1)
    edc=10*np.log10(np.maximum(1e-18,np.cumsum(energy[::-1])[::-1]/energy.sum()))
    result={"range_db":float(-edc[-1]),"end_rms_db":10*np.log10(1e-30+energy[-2400:].mean())}
    for name,hi,lo in [("EDT",0,-10),("T20",-5,-25),("T30",-5,-35)]:
        idx=np.flatnonzero((edc<=hi)&(edc>=lo))
        if len(idx)<10 or edc[-1]>lo-10: raise ValueError("insufficient range")
        t=idx/fs
        a,b=np.polyfit(t,edc[idx],1)
        result[name]=-60/a
        result[name+"_slope"]=a
        result[name+"_rms_db"]=np.std(edc[idx]-a*t-b)
    return edc,result

def density(y,ms):
    n=int(fs*ms/1000)
    values=[]
    for i in range(0,fs//2,96):
        w=y[i:i+n]
        sd=w.std(axis=0)
        values.append(np.mean((np.abs(w-w.mean(axis=0))>sd)&(sd>1e-10),axis=0)/.3173)
    return np.array(values)

def plot(series,low,high):
    svg='<svg width="670" height="165" viewBox="0 0 670 165"><rect width="670" height="165" fill="#162334"/>'
    for a,col in zip(series,["#55e4ce","#fdb870","#a999fa","#f0f3ff"]):
        pts=" ".join(f"{i*660/(len(a)-1)+5:.1f},{155-145*(v-low)/(high-low):.2f}" for i,v in enumerate(a))
        svg+=f'<polyline stroke="{col}" stroke-width="1.6" fill="none" points="{pts}"/>'
    return svg+"</svg>"

html=['<meta charset="utf-8"><title>SpatVerb baseline</title><style>body{font:16px system-ui;margin:4em auto;max-width:760px}td,th{padding:6px;text-align:right}th{background:#dbeeea}</style>',
      "<h1>SpatVerb · Static 16</h1><p>48 kHz · ACN/SN3D · mono excitation · flat feedback · no diffusion or modulation. Automated DSP results only.</p>",
      "<h2>Measured T30 in seconds</h2><table><tr><th>Target<th>Broad<th>125<th>250<th>500<th>1k<th>2k<th>4k<th>8k"]
rows=[]
passed=True
curves=[]
for rt in [.5,1,2,5]:
    x=np.zeros(int(fs*(rt*1.7+.5)))
    x[0]=1
    y,meta=render(x,rt)
    save(f"IR-{rt}-RAW-HOA16-DO-NOT-PLAY",y,meta)
    onset=int(np.flatnonzero(np.max(abs(y),axis=1))[0])
    z,_=render(x,rt,block=2048)
    residual=float(np.max(np.abs(y-z)))
    passed &= onset==meta["samples"][0] and residual<1e-5
    html.append(f"<tr><td>{rt}")
    for band in [0,125,250,500,1000,2000,4000,8000]:
        signal=y if not band else sosfilt(butter(4,[band/np.sqrt(2),band*np.sqrt(2)],fs=fs,btype="bandpass",output="sos"),y,axis=0)
        edc,data=analyse(signal)
        if not band: curves.append(edc[:fs*5:480])
        error=abs(data["T30"]/rt-1)
        status="report" if band in (125,8000) else ("pass" if error<=(.1 if band else .05) else "FAIL")
        passed &= status!="FAIL"
        rows.append(dict(rt=rt,band=band,onset=onset,null=residual,status=status,**data))
        html.append(f'<td>{data["T30"]:.3f}'+(" !" if status=="FAIL" else ""))
    if rt==2: neutral=y
with (out/"decay.csv").open("w",newline="") as f:
    table=csv.DictWriter(f,fieldnames=list(rows[0]))
    table.writeheader()
    table.writerows(rows)
html+=["</table><p>! marks a miss. Broadband ±5%, 250 Hz to 4 kHz ±10%. Edge bands are informational. Pooled raw-channel energy, fourth-order Butterworth octave filters, reverse integration. <a href='decay.csv'>Fit residuals, slopes, end RMS and nulls</a>.</p>",
       f"<p>First arrival {onset} samples ({onset/fs*1000:.3f} ms). Largest block null {max(r['null'] for r in rows):.3g}. Seed {meta['seed']}. Delays {meta['samples']}.</p>",
       "<h3>Energy decay · 0 to 5 s · 0 to −80 dB</h3>",plot([np.maximum(-80,c) for c in curves],-80,0)]
# Reference stereo cardioids at +/- 45 degrees, without HRTFs.
def stereo(y):
    return .5*(y[:,0,None]+.70710678*(y[:,3,None]+y[:,1,None]*np.array([1,-1])))
d=[density(stereo(neutral),ms) for ms in [20,40]]
np.savetxt(out/"density.csv",np.column_stack([np.arange(250)*2,*d]),delimiter=",",header="start_ms,L20,R20,L40,R40")
html+=["<h3>Echo density · 0 to 500 ms · 0 to 1.4</h3>",plot([a.mean(axis=1) for a in d],0,1.4),
       "<p>20 ms (green) and 40 ms (orange) stereo cardioid means. Window start, 2 ms hop, demeaned, σ floor 1e−10, Gaussian divisor 0.3173. <a href='density.csv'>Both channels</a>. Sparse early arrivals are expected in this undiffused baseline.</p>"]
n3d=neutral[4800:48000].astype(float)*np.sqrt(np.repeat([1,3,5,7],[1,3,5,7]))
cov=n3d.T@n3d
cov/=np.trace(cov)/16
np.savetxt(out/"covariance.csv",cov,delimiter=",")
eig=np.linalg.eigvalsh(cov)
html.append(f"<p>Neutral normalized N3D covariance eigenvalues {eig.min():.3f} to {eig.max():.3f}, 100–1000 ms, single seed. <a href='covariance.csv'>Matrix</a>.</p>")
rng=np.random.default_rng(101)
t=np.arange(fs*9)/fs
dry=np.zeros_like(t)
for start,hz in [(0.2,220),(1.1,329.63),(2,440),(3,293.66),(4.5,146.83),(5,220),(5.5,349.23)]:
    u=t[t>=start]-start
    dry[t>=start]+=.05*(np.sin(2*np.pi*hz*u)+.35*np.sin(4.01*np.pi*hz*u))*np.exp(-5*u)+.035*rng.normal(size=len(u))*np.exp(-140*u)
wavfile.write(out/"dry.wav",fs,dry.astype("f"))
bandnoise=sosfilt(butter(4,[350,3000],fs=fs,btype="bandpass",output="sos"),rng.normal(size=fs))
wavfile.write(out/"band-noise.wav",fs,(bandnoise*.01).astype("f"))
pulse=np.zeros(fs*4,"f")
pulse[0]=.01
wavfile.write(out/"pulse.wav",fs,pulse)
save("IDs-RAW-HOA16-DO-NOT-PLAY",np.eye(16)[np.arange(4*fs)//12000]*pulse[np.arange(4*fs)%12000,None],{"rate":fs,"step":12000,"layout":"ACN"})
directions=np.zeros((fs*4,16))
directions[::fs]=.01*np.array([[1,0,0,1,0,0,-.5,0,.8660254,0,0,0,0,-.6123724,0,.7905694],
    [1,1,0,0,0,0,-.5,0,-.8660254,-.7905694,0,-.6123724,0,0,0,0],
    [1,0,1,0,0,0,1,0,0,0,0,0,1,0,0,0],
    [1,0,0,-1,0,0,-.5,0,.8660254,0,0,0,0,.6123724,0,-.7905694]])
save("Directions-RAW-HOA16-DO-NOT-PLAY",directions,{"order":["front","left","up","rear"],"step":fs,"format":"ACN/SN3D"})
for label,rt,pre in [("Neutral",2,0),("Hall",1.9,18)]:
    wet,m=render(dry,rt,pre)
    save(label+"-RAW-HOA16-DO-NOT-PLAY",wet,m)
    pair=stereo(wet)
    pair*=.006/np.sqrt(np.mean(pair**2))
    for tag,audio in [("wet",pair),("mix",pair+dry[:,None])]:
        assert np.max(abs(audio))<.9
        wavfile.write(out/f"{label}-{tag}-stereo.wav",fs,audio.astype("f"))
with (out/"cpu.csv").open("w",newline="") as f:
    subprocess.run([probe,"bench"],stdout=f,check=True)
cpu=[r for r in csv.DictReader((out/"cpu.csv").open()) if r["rate"]=="48000" and r["block"]=="128"]
html+=["<h2>Core benchmark</h2><p>Serial instances, 48 kHz / 128, 100 warmup + 1000 timed blocks. Wall time, no wrapper. <a href='cpu.csv'>All conditions</a>.</p>"]
for r in cpu: html.append(f"<p>{r['instances']} instance(s) · p99 {r['p99_ms']} ms · maximum {r['worst_ms']} ms</p>")
passed &= float(cpu[0]["p99_ms"])<.53
html.append("<h2>Decay, onset, block null and single-instance p99 gates "+("passed" if passed else "need review")+"</h2>")
(out/"report.html").write_text("\n".join(html),encoding="utf8")
for path in ["mono.raw","wet.raw"]: (out/path).unlink()
print("Automated gates",passed)
sys.exit(0 if passed else 1)
