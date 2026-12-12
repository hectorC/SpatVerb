"""Pack a local, synchronised, lossless comparison with concealed repeats."""
import io, json, base64
from pathlib import Path
import numpy as np
import soundfile as sf
from onset import sources, variants, clips, p, out, fs

def encode(y):
    buf=io.BytesIO()
    assert abs(y).max()<.9
    sf.write(buf,np.rint(y*32767).astype('int16'),fs,format='FLAC',subtype='PCM_16')
    return base64.b64encode(buf.getvalue()).decode()

def rms(y):
    return np.sqrt(np.mean(y*y))

dry=sources()
bank=[{'dry':encode(x)} for x in dry]
report={}
for key in variants:
    full,sr=sf.read(p/(key+'.wav'))
    assert sr==fs and full.shape==(sum(map(len,dry)),2)
    report[key]={}
    pos=0
    for i,x in enumerate(dry):
        label,length,_,_=clips[i]
        y=full[pos:pos+len(x)].copy()
        pos+=len(x)
        # Use a common gain throughout each clip, including the full tail.
        y[-4800:]*=np.linspace(1,0,4800)[:,None]**2
        raw=rms(y)
        y*=.016/raw
        assert np.isfinite(y).all() and abs(y+x[:,None]).max()<.9
        chunk=encode(y)
        z=sf.read(io.BytesIO(base64.b64decode(chunk)))[0]
        assert abs(rms(z)-.016)<2e-6
        report[key][label]=dict(raw_db=float(20*np.log10(raw)),peak=float(abs(z).max()),wet_db=float(20*np.log10(rms(z))))
        bank[i][key]=chunk
(out/'levels.json').write_text(json.dumps(report,indent=2))
template=Path(__file__).with_suffix('.html').read_text(encoding='utf8')
html=template.replace('%CLIPS%',json.dumps(clips)).replace('%SOUNDS%',json.dumps(bank))
(out/'listen.html').write_text(html,encoding='utf8')
print('Player bytes',len(html))
