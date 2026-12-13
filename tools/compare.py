import json, subprocess, sys
from pathlib import Path
import numpy as np
from scipy.io import wavfile
lab=Path(sys.argv[1])
onset_only="--onset" in sys.argv[2:]
out=Path("results/v10" if onset_only else "results/v10/rooms")
out.mkdir(exist_ok=True,parents=True)
log=(lab/"fixture.log").read_text()
assert "width 36 36" in log and "EAR failed" not in log
for i in range(16):
    assert any(f"{i} {pin} {1<<i}" in log.splitlines() for pin in ([1] if i==0 else [0,1<<i]))
def read(name):
    rate,y=wavfile.read(lab/(name+".wav"))
    assert rate==48000
    return y/2**31 if y.dtype==np.int32 else y
result={}
rooms={"roomSend":{}, "earlyOnly":{5:1},"roomInsert":{0:2,1:50},"wetInsert":{0:2},
       "roomFull":{6:80,7:3,13:75,22:80}}
fixtures=[("third",16,0),("first",4,60),("hoa4",4,0),("hoa16",16,0),("legacy",4,60),("legacy2",16,0),("legacy3",16,0),("spatial",16,0)]
if onset_only:
    fixtures=[("third",16,0)]
    rooms={}
rooms["acoustics"]={}
for name,k,pre in fixtures+[("onset",16,0),("evolution",16,0)]+[(n,16,0) for n in rooms]:
    y=read(name)
    hoa=name.startswith("hoa")
    (read("ids"+str(k)) if hoa else read("pulse")).astype("f").tofile(lab/"ref.in")
    args=[] if name=="legacy" else ["32",".85","1.1",".65",".15",".15",str(int(hoa)),".35"]
    if not name.startswith("legacy"): args[1:4]=["1","1.1",".42"]
    if name=="evolution": args+=["--evolve","2",".25",".8","90","0","-100","60",".1"]
    if name=="onset": args+=["--onset","130",".5",".5"]
    if name in ("spatial","legacy3"): args+="80 80 90 30 25 -20 1 3 -9 45 30 -60".split()
    if name in rooms:
        room=[1,100,-12,0,0,0,0,2,25,12,9,5,67,50,32,50,50,32,25,25,25,25,15,45]
        for idx,val in rooms[name].items(): room[idx]=val
        args+="100 0 0 0 0 0 0 0 0 0 0 0".split()+list(map(str,room))
    if name=="acoustics": args+="--materials 1 4 2 6 6 3 4".split()
    subprocess.run(["build/win/Release/probe.exe",lab/"ref.in",lab/"ref.out","48000","1.8",str(pre),"-12",str(k),"127",*args],check=True)
    ref=np.fromfile(lab/"ref.out","f").reshape(-1,k)[:len(y)]
    # The direct and reverb paths now both run at unity instead of a 50/50 crossfade.
    if name=="roomInsert": ref*=2
    diff=np.max(abs(ref-y[:,:k]))
    print(name,"error",diff,"peak",np.max(abs(y)))
    assert diff<1e-6 and not np.any(y[:,k:]) and np.any(y)
    result[name]={"peak_error":float(diff),"first_sample":int(np.nonzero(y)[0][0])}
    if (lab/("ear"+name+".wav")).exists():
        assert np.array_equal(read("ear"+name),y)
        ids=read("ids"+str(k))
        test=read("sweep"+str(k))
        err=np.max(abs(test[:,:k]-ids))
        result[name]["ear_sweep_error"]=float(err)
        assert err<1e-6 and not np.any(test[:,k:])
if onset_only:
    assert not np.array_equal(read("third"),read("onset"))
    assert not np.array_equal(read("third"),read("evolution"))
    audio=read("BinauralDecoder")
    assert audio.shape==(432000,2) and np.isfinite(audio).all() and np.any(audio[:,0]!=audio[:,1])
    (out/"regression.json").write_text(json.dumps(result,indent=2))
    sys.exit(0)
for name,skip in [("BinauralDecoder",0),("iem16",0),("iem64",0),("iemOrbit",0),("iemDiffuse",0),("sparta_ambiBIN",96000)]:
    if not (lab/(name+".wav")).exists(): continue
    assert "decoder order "+("BinauralDecoder" if name.startswith("iem") else name)+" 3rd" in log
    y=read(name)[skip:]
    assert y.shape==(432000,2) and np.isfinite(y).all() and np.any(y[9600:14400]) and np.any(y[:,0]!=y[:,1])
    result[name]={"peak":float(np.max(abs(y))),"correlation":float(np.corrcoef(y.T)[0,1])}
    wet=y*.006/np.sqrt(np.mean(y*y))
    if name.startswith("iem"):
        assert np.max(abs(wet))<.9
        wavfile.write(out/(name+"-wet.wav"),48000,wet.astype("f"))
        continue
    mix=wet+read("dry")[:,None]
    assert np.max(abs(mix))<.9
    for label,data in [("wet",wet),("mix",mix)]:
        wavfile.write(out/(name+"-"+label+".wav"),48000,data.astype("f"))
assert np.array_equal(read("wetInsert"),read("roomSend"))
assert result["roomInsert"]["first_sample"]==0
assert result["roomSend"]["first_sample"]==result["earlyOnly"]["first_sample"]>0
if "BinauralDecoder" in result:
    for name in "iemRoom iemEarly iemFirst iemThird iemSourceLeft iemSourceRight iemMemory iemHard iemSoft iemSmall iemLarge".split():
        y=read(name)
        assert y.shape==(432000,2) and np.isfinite(y).all() and np.any(y)
        rms=np.sqrt(np.mean(y*y,axis=0))
        result[name]={"L_minus_R_dB":float(20*np.log10(rms[0]/rms[1])),"rms":float(np.sqrt(np.mean(y*y)))}
        wavfile.write(out/(name+".wav"),48000,y.astype("f"))
    assert result["iemSourceLeft"]["L_minus_R_dB"]>0 and result["iemSourceRight"]["L_minus_R_dB"]<0
    for name in "frontal left right upper lower horizon poles brightTop brightBase rotate orbitYaw".split():
        y=read(name)
        assert y.shape==(432000,2) and np.isfinite(y).all() and np.any(y)
        rms=np.sqrt(np.mean(y*y,axis=0))
        result[name]={"L_minus_R_dB":float(20*np.log10(rms[0]/rms[1]))}
        wet=y*.006/np.sqrt(np.mean(y*y))
        assert np.max(abs(wet))<.9
        wavfile.write(out/(name+"-wet.wav"),48000,wet.astype("f"))
    assert result["left"]["L_minus_R_dB"]>0 and result["right"]["L_minus_R_dB"]<0
    assert result["rotate"]["L_minus_R_dB"]<0
print(result)
(out/"host.json").write_text(json.dumps(result,indent=2))
(out/"fixture.log").write_text(log)

