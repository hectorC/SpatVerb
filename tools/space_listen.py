"""Build a self-contained local listening room from the isolated REAPER renders."""
import base64,io,json,sys
from pathlib import Path
import numpy as np
from scipy.io import wavfile

out=Path("results/v3")
renders=Path(sys.argv[1]) if len(sys.argv)>1 else out
field=json.loads((out/"field.json").read_text())["16"]
clips={}
for key in list(field)+["iemOrbit","orbitYaw"]:
    tag="BinauralDecoder" if key=="neutral" else key
    rate,y=wavfile.read(renders/(tag+"-wet.wav"))
    assert rate==48000 and y.shape==(432000,2) and np.max(abs(y))<.95
    assert abs(np.sqrt(np.mean(y*y))-.006)<1.e-6
    stream=io.BytesIO()
    wavfile.write(stream,rate,np.rint(32767*y).astype("<i2"))
    clips[key]=base64.b64encode(stream.getvalue()).decode("ascii")

page="""<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>SpatVerb 0.3 · Spatial listening room</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#10191d;color:#ebf2f1;font:16px/1.45 system-ui}
main{max-width:1050px;margin:auto;padding:40px 5%}
h1,h2{letter-spacing:-.035em;margin:8px 0;line-height:1.1}h1{font-size:clamp(34px,5vw,55px)}
h2{font-size:26px}p{color:#bfd1d2;margin:12px 0}small{color:#89e8d3;letter-spacing:.12em;font-weight:600}
header{border-bottom:1px solid #3c5056;padding-bottom:12px}
.grid{display:grid;grid-template-columns:31% 1fr;gap:30px;padding-top:20px}
nav div{margin:12px 0 6px;color:#98b6c1;font-size:14px}
button{background:#22353d;color:inherit;border:1px solid #38525e;border-radius:8px;font:inherit;padding:8px 12px;cursor:pointer;margin:0 5px 5px 0}
button[aria-pressed=true]{background:#91e8d1;color:#122229}button:focus-visible{outline:3px solid #ffc880}
article{min-width:0;background:#18272e;padding:22px;border-radius:16px;align-self:start;position:sticky;top:12px}
audio{width:100%;margin:8px 0;display:block}svg{width:50%;overflow:visible}
#plots{display:flex;margin:12px 0}#caption{font-size:14px;margin-bottom:0}#details{min-height:48px}
@media(max-width:730px){main{padding:20px 4%}.grid{display:flex;flex-direction:column;gap:10px}article{position:static;order:-1;padding:16px}nav div{display:inline-block;margin-right:8px}button{font-size:14px}#details{min-height:0}}
</style>
<main>
<header><small>SPATVERB &nbsp; / &nbsp; 0.3.0 &nbsp; / &nbsp; HEADPHONES</small>
<h1>Spatial listening room</h1>
<p>Start at low volume. Press play and switch takes to compare the same moment. Each take is a level-matched, wet-only third-order render through IEM BinauralDecoder in REAPER.</p></header>
<div class="grid"><nav aria-label="Listening examples"></nav>
<article><small id="group"></small><h2 id="title"></h2><p id="details"></p>
<audio controls loop preload="metadata"></audio>
<div id="plots"></div><p id="caption"></p></article></div>
</main>
<script>
const traces=TRACEDATA;
const files=CLIPDATA;
const groups=[
 ['Spatial Focus',[['neutral','Full sphere','Default return with spatial shaping off. Use this as your reference.'],['frontal','Front','Spatial Focus at 100%. Listen for the field narrowing toward the front.']]],
 ['Direction',[['left','Left','Full focus at +90° azimuth. The wet field leans left.'],['right','Right','Full focus at −90° azimuth. The wet field leans right.'],['rotate','Left + 180°','A left-focused return rotated halfway around the listener. Compare with Right.']]],
 ['Vertical distribution',[['upper','Above','Upper weighting at +100%. Listen for a shift toward the ceiling.'],['lower','Below','Lower weighting at −100%. Compare the perceived height with Above.'],['horizon','Horizon','A horizontal band around the listener.'],['poles','Poles','Emphasis above and below, away from the horizon.']]],
 ['Vertical colour',[['brightTop','Bright above','High frequencies gain 6 dB above and lose 12 dB below. Listen to the noise at each attack.'],['brightBase','Bright below','The opposite high-frequency tilt. Perceived height depends on the headphone rendering.']]],
 ['Moving HOA input',[['iemOrbit','Orbit','A third-order input circles horizontally with a 35% directional onset.'],['orbitYaw','Orbit + 90°','The same moving field with 90° of leftward rotation applied to the wet return.']]]
];
const $=s=>document.querySelector(s);
const audio=$('audio');
function plot(data,vertical){
 const label=(x,y,text)=>'<text x="'+x+'" y="'+y+'" fill="#c5d9dc" font-size="12" text-anchor="middle">'+text+'</text>';
 const points=data.map((db,i)=>{
   const r=Math.max(3,68+db*3.7),a=i*Math.PI/90;
   const x=vertical?Math.cos(a):-Math.sin(a),y=vertical?-Math.sin(a):-Math.cos(a);
   return (110+r*x).toFixed(1)+','+(110+r*y).toFixed(1)
 }).join(' ');
 return '<svg viewBox="0 0 220 220" role="img" aria-label="'+(vertical?'Vertical':'Horizontal')+' energy"><path stroke="#405760" d="M20 110h180 M110 20v180"/>'+
 [24,46,68,90].map(r=>'<circle cx="110" cy="110" r="'+r+'" stroke="'+(r==68?'#829aa4':'#39515b')+'" fill="none"/>').join('')+
 '<polygon points="'+points+'" fill="#6be2c733" stroke="#83ecd4" stroke-width="2"/>'+
 label(110,14,vertical?'Up':'Front')+label(110,216,vertical?'Down':'Rear')+
 label(12,114,vertical?'Rear':'L')+label(208,114,vertical?'Front':'R')+'</svg>';
}
function select(button,group,id,label,note){
 const play=!audio.paused, t=audio.currentTime||0;
 document.querySelectorAll('button').forEach(b=>b.setAttribute('aria-pressed',b===button));
 $('#group').textContent=group.toUpperCase();
 $('#title').textContent=label;$('#details').textContent=note;
 audio.src='data:audio/wav;base64,'+files[id];
 audio.currentTime=t;if(play)audio.play().catch(()=>{});
 const f=traces[id];
 $('#plots').innerHTML=f?plot(f.horizontal,false)+plot(f.vertical,true):'';
 $('#caption').textContent=f?'Measured impulse energy from 100 to 1,000 ms before binaural decoding. The brighter ring marks mean spherical power. Rings are spaced 6 dB apart.':'The source moves over time. Compare its starting direction and its position on the last note.';
}
for(const [group,tracks] of groups){
 const row=document.createElement('div');row.textContent=group;$('nav').append(row);
 for(const [id,label,note] of tracks){
  const button=document.createElement('button');button.textContent=label;button.setAttribute('aria-pressed','false');
  button.onclick=()=>select(button,group,id,label,note);$('nav').append(button);
 }
}
$('button').click();
</script></html>"""
(out/"listen.html").write_text(page.replace("TRACEDATA",json.dumps(field)).replace("CLIPDATA",json.dumps(clips)),encoding="utf8")
