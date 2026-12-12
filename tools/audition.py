"""Build the local headphone comparison page from validated 0.2 renders."""
from pathlib import Path
import json
import numpy as np
from scipy.io import wavfile

out=Path("results/v2")
def pcm(name,x):
    assert x.shape[1]==2 and np.max(abs(x))<.98 and np.all(np.isfinite(x))
    wavfile.write(out/(name+".wav"),48000,np.rint(x*32767).astype("<i2"))

frozen=np.fromfile(out/"freeze.f32","f").reshape(-1,2)
pcm("freeze",frozen*.006/np.sqrt(np.mean(frozen**2)))
for tag in ["BinauralDecoder-mix","BinauralDecoder-wet","sparta_ambiBIN-mix","sparta_ambiBIN-wet",
            "iem16-wet","iem64-wet","iemOrbit-wet","iemDiffuse-wet"]:
    sr,y=wavfile.read(out/(tag+".wav"))
    assert sr==48000 and len(y)==432000
    pcm(tag+"-phones",y)
groups=[
 ("The shared room","Headphones · third order","Listen for the space between the notes. Compare the two binaural decoders, then isolate the return.",
  [("IEM mix","BinauralDecoder-mix-phones"),("IEM wet","BinauralDecoder-wet-phones"),("SPARTA mix","sparta_ambiBIN-mix-phones"),("SPARTA wet","sparta_ambiBIN-wet-phones")]),
 ("Network comparison","Headphones · IEM · wet only","Same phrase, tone and decay. Which tail sounds least grainy as the final notes fade? Order changes on reload.",
  [("16 lines","iem16-wet-phones"),("32 lines","BinauralDecoder-wet-phones"),("64 lines","iem64-wet-phones")]),
 ("Orbiting source","Headphones · IEM · wet only","A third-order field rotates horizontally. Listen to each attack with the directional onset added or removed.",
  [("35% onset","iemOrbit-wet-phones"),("0% onset","iemDiffuse-wet-phones")]),
 ("Inside the engine","Stereo · wet only","Each variation changes one setting from the default room. Listen for brighter upper partials, separated taps or lingering pitches.",
  [("Default","network32"),("No diffusion","sparse"),("Flat decay","flat-tone"),("No movement","no-motion")]),
 ("Freeze","Stereo · wet only","A chord excites the room for one second. Freeze holds the sound until 8 s, then releases it.",[("Hold and release","freeze")]),
 ("Suspended Field","Stereo · wet only","The phrase ends around 6 s. Follow the 30-second decay into silence.",[("64 lines","suspended")])]
for *_,tracks in groups:
    lengths=set()
    for label,file in tracks:
        sr,x=wavfile.read(out/(file+".wav"))
        assert sr==48000 and x.shape[1]==2 and x.dtype==np.int16
        lengths.add(len(x))
    assert len(lengths)==1
stats=json.loads((out/"quality.json").read_text())
rows=""
for n in (16,32,64):
    a,b=stats["flat"+str(n)],stats["room"+str(n)]
    rows+=f'<tr><td>{n}<td>{a["broad"]:.3f} s<td>{b["density100"]:.2f}<td>{b["125"]:.2f} s<td>{b["1000"]:.2f} s<td>{b["8000"]:.2f} s</tr>'
page="""<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>SpatVerb 0.2 · Listening room</title>
<style>
*{box-sizing:border-box}body{margin:0 auto;max-width:860px;padding:54px 5% 80px;background:#10191d;color:#eaf4f1;font:16px/1.5 system-ui}
h1,h2{line-height:1.15;letter-spacing:-.035em;margin:10px 0}h1{font-size:clamp(38px,6vw,60px)}h2{font-size:26px}
p{color:#bbccca;max-width:65ch;margin:12px 0 22px}small,a{color:#91e6d1}small{letter-spacing:.11em;text-transform:uppercase;font-weight:650}
article{border-top:1px solid #3a4f55;padding:30px 0}button{cursor:pointer;color:#d5eae4;background:#22343a;border:1px solid #3b535a;padding:10px 16px;border-radius:8px;margin:0 7px 9px 0;font:inherit}
button[aria-pressed=true]{background:#97e6cb;color:#0d2724}audio{width:100%;margin-top:10px}button:focus-visible{outline:3px solid #ffd68c}
table{border-collapse:collapse;width:100%;font-variant-numeric:tabular-nums;font-size:14px}td,th{padding:10px 7px;text-align:right;border-bottom:1px solid #34494d}
</style><body><small>SpatVerb &nbsp; / &nbsp; 0.2.0</small><h1>Listening room</h1>
<p>Start at low headphone volume. Choose a take, press play, then switch takes at the same point. Wet comparisons use matched RMS within each set. The last three studies use stereo cardioids.</p>
<main></main><script>
const groups=GROUPS;
groups.forEach(([title,format,note,list],i)=>{
 const section=document.createElement('article');
 section.innerHTML='<small>0'+(i+1)+' &nbsp; / &nbsp; '+format+'</small><h2>'+title+'</h2><p>'+note+'</p>';
 const player=document.createElement('audio');player.controls=true;player.preload='metadata';
 const blind=i===1;
 if(blind)for(let n=list.length-1;n>0;n--){let j=Math.floor(Math.random()*(n+1));[list[n],list[j]]=[list[j],list[n]]}
 const buttons=list.map(([label,file],j)=>{
   const b=document.createElement('button');b.textContent=blind?'ABC'[j]:label;
   b.setAttribute('aria-pressed',j===0);section.append(b);
   b.onclick=()=>{
     if(b.getAttribute('aria-pressed')==='true')return;
     const time=player.ended?0:player.currentTime,playing=!player.paused;
     buttons.forEach(el=>el.setAttribute('aria-pressed',el===b));
     player.src=file+'.wav';player.currentTime=time;
     if(playing)player.play().catch(()=>{});
   };
   return b;
 });
 if(blind){const key=document.createElement('button');key.textContent='Reveal settings';
 key.onclick=()=>{buttons.forEach((b,j)=>b.textContent='ABC'[j]+' · '+list[j][0]);key.remove()};section.append(key)}
 player.src=list[0][1]+'.wav';section.append(player);document.querySelector('main').append(section);
});
document.addEventListener('play',e=>document.querySelectorAll('audio').forEach(a=>{if(a!==e.target)a.pause()}),true);
</script><article><small>Measurements &nbsp; / &nbsp; 48 kHz</small><h2>Decay and density</h2>
<p>Flat targets 2 seconds. Density uses a 20 ms stereo window beginning at 100 ms. The octave columns show the default room with frequency-dependent decay.</p>
<div style="overflow:auto"><table><tr><th>Lines<th>Flat<th>Density<th>125 Hz<th>1 kHz<th>8 kHz</tr>ROWS</table></div>
<p><a href="quality.json">DSP results</a> · <a href="host.json">REAPER tests</a> · <a href="profile.csv">CPU data</a></p></article></body></html>"""
(out/"listen.html").write_text(page.replace("GROUPS",json.dumps(groups)).replace("ROWS",rows),encoding="utf8")
