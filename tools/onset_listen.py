"""Pack a local, synchronised, lossless comparison with concealed repeats."""
import io, json, base64, sys
from pathlib import Path
import numpy as np
import soundfile as sf
from onset import sources, variants, clips, p, out, fs

evolving='--evolve' in sys.argv
rooms='--rooms' in sys.argv
formats='--formats' in sys.argv
if formats:
    from formats import variants, p, out
elif rooms:
    from acoustics import variants, p, out
elif evolving:
    from evolve import variants, p, out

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
prefix='formats' if formats else 'rooms' if rooms else 'evolve' if evolving else 'onset'
modes=Path(__file__).with_name(prefix+'_modes.js').read_text(encoding='utf8')
field=''
if formats:
    field=Path(__file__).with_name('formats_field.html').read_text(encoding='utf8')
    template=template.replace('%TITLE%','Spatial detail and stereo input').replace('%VERSION%','0.9')
    template=template.replace("clips[i][2]+' s decay'","'ACN / SN3D · 64 lines'").replace('3rd order','Orders 1–5')
    template=template.replace('The reference uses the %BASELINE% defaults with the decay shown above.',
                              'The optional dry signal is centred. The channel strip shows active outputs before decoding.')
elif rooms:
    modes=modes.replace('%ROOMS%',(out/'rooms.json').read_text())
    field=Path(__file__).with_name('rooms_field.html').read_text(encoding='utf8')
    template=template.replace('%TITLE%','How the room shapes the tail').replace('%VERSION%','0.8')
    template=template.replace("clips[i][2]+' s decay'","'Room Send · 2 m apart'")
    template=template.replace('The reference uses the %BASELINE% defaults with the decay shown above.',
                              'The bars show decay targets. Material profiles are illustrative.')
elif evolving:
    maps=[{k:base64.b64encode((p/(name+'-'+k+'.map')).read_bytes()).decode()
           for k in variants} for name,*_ in clips]
    modes=modes.replace('%MAPS%',json.dumps(maps))
    field=Path(__file__).with_name('evolve_field.html').read_text(encoding='utf8')
template=template.replace('%MODES%',modes).replace('%FIELD%',field)
template=template.replace('%TITLE%','How the field evolves' if evolving else 'Listen to the tail')
template=template.replace('%BASELINE%','0.6.0' if evolving else '0.5.1').replace('%VERSION%','0.7' if evolving else '0.6')
html=template.replace('%CLIPS%',json.dumps(clips)).replace('%SOUNDS%',json.dumps(bank))
(out/'listen.html').write_text(html,encoding='utf8')
print('Player bytes',len(html))
