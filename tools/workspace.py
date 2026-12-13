"""Verify the reloaded VST3 and two host automation envelopes on the isolated direct path."""
from pathlib import Path
import json, sys
import numpy as np
import soundfile as sf

lab=Path(sys.argv[1])
assert lab.name=='spatverb_lab'
rate=48000
if '--prepare' in sys.argv:
    sf.write(lab/'tone.wav',.05*np.sin(2*np.pi*440*np.arange(2*rate)/rate),rate,subtype='FLOAT')
    sys.exit(0)
report={}
for model,filename in [('Diffuse Field','automation.wav'),('Room Simulation','roomAutomation.wav')]:
    y,fs=sf.read(lab/filename)
    assert fs==rate and y.shape==(2*rate,16) and np.isfinite(y).all()
    # Compare the middle of each half-second plateau, away from the gain ramps.
    blocks=y.reshape(4,rate//2,16)[:,4800:19200,:]
    levels=np.sqrt(np.mean(blocks[:,:,0]**2,axis=1))
    assert levels[0]>.001,levels
    change=20*np.log10(levels[1]/levels[0])
    assert abs(change+12)<.01 and abs(levels[0]-levels[2])<1.e-6,levels
    assert np.max(np.abs(blocks[3]))<1.e-6,levels
    if model=='Diffuse Field':
        assert abs(levels[0]-.05/np.sqrt(2))<1.e-6,levels
        assert np.max(np.abs(blocks[:,:,[1,2]]))<1.e-6
        assert np.max(np.abs(blocks[:,:,0]-blocks[:,:,3]))<1.e-6
    report[model]={'direct_rms':levels.tolist(),'gain_change_db':float(change)}
print(report)
Path('results/v12').mkdir(parents=True,exist_ok=True)
Path('results/v12/automation.json').write_text(json.dumps(report,indent=2))
