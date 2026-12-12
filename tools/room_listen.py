"""Assemble the REAPER/IEM binaural studies with independently calculated image arrivals."""
import base64,io,json,itertools,math
from pathlib import Path
import numpy as np
from scipy.io import wavfile

out=Path("results/v5")
groups=[
 ("Signal paths",[
  ("BinauralDecoder-wet","Late only","The existing shared return. No directional early reflections.",0),
  ("iemEarly","Early only","The six first-order reflections and 18 second-order reflections. The late gain is muted.",2),
  ("iemRoom","Combined","The same early reflections with the original 1.8 second tail. The direct source is off.",2),
  ("iemMemory","Memory","Early reflections plus a short, decaying sequence from the source direction. Late is muted.",2)]),
 ("Reflection order",[
  ("iemFirst","First","One reflection per surface. Listen for the individual taps.",1),
  ("iemEarly","Second","Adds two-bounce paths, including pairs of opposite walls.",2),
  ("iemThird","Third","Adds another 38 paths. Listen to the buildup after each note.",3)]),
 ("Room size",[
  ("iemSmall","Small","Shorter distances produce closer arrivals. Positions scale with the room.",2),
  ("iemEarly","Medium","The default room dimensions. Listen to the gap between attacks and reflections.",2),
  ("iemLarge","Large","Larger dimensions spread the reflections over a longer time. Late remains muted.",2)]),
 ("Materials",[
  ("iemHard","Reflective","8% energy absorption and 8% additional high-frequency loss per hit.",3),
  ("iemSoft","Absorbent","80% absorption and 80% high loss. Levels are matched to highlight the change in colour.",3)]),
 ("Room Insert",[
  ("iemSourceLeft","Source left","Source toward the left wall, with a positioned direct signal and 85% wet mix.",2),
  ("iemSourceRight","Source right","The same distance on the other side of the listener. Compare the first attack.",2)])]

def dims(name):
    u={"iemSmall":[.22,.20,.14],"iemLarge":[.72,.64,.54]}.get(name)
    if u is None:return [12,9,5]
    return [round(2+98*v**(math.log((mid-2)/98)/math.log(.5)),2) for mid,v in zip((15,15,8),u)]

def scene(name,order):
    size=np.array(dims(name))
    source=np.array([.67,{"iemSourceLeft":.75,"iemSourceRight":.25}.get(name,.5),.32])
    listener=np.array([.5,.5,.32])
    direct=np.linalg.norm((source-listener)*size)
    alpha={"iemHard":[.08]*6,"iemSoft":[.8]*6}.get(name,[.25,.25,.25,.25,.15,.45])
    arrivals=[]
    for tile in itertools.product(range(-order,order+1),repeat=3):
        hits=sum(map(abs,tile))
        if not 1<=hits<=order:continue
        image=source.copy()
        coeff=1
        for i,t in enumerate(tile):
            for j in range(abs(t)):
                # Reflect from the most distant tile back toward the receiver.
                side=int(t>0)^((abs(t)-j-1)%2)
                image[i]=2*side-image[i]
                coeff*=1-alpha[i*2+side]
        dist=np.linalg.norm((image-listener)*size)
        arrivals.append([round(1000*(dist-direct)/343,4),round(math.sqrt(coeff)/max(1,dist),6),hits])
    return dict(size=size.tolist(),source=source.tolist(),listener=listener.tolist(),arrivals=sorted(arrivals))

clips={}
scenes={}
for group,items in groups:
    for tag,label,note,n in items:
        if tag in clips:continue
        rate,y=wavfile.read(out/(tag+".wav"))
        assert rate==48000 and y.shape==(432000,2)
        y*=.006/np.sqrt(np.mean(y*y))
        assert np.isfinite(y).all() and np.max(abs(y))<.98
        stream=io.BytesIO()
        wavfile.write(stream,rate,np.rint(y*32767).astype("<i2"))
        clips[tag]=base64.b64encode(stream.getvalue()).decode("ascii")
        scenes[tag]=scene(tag,n)
        assert len(scenes[tag]["arrivals"])==[0,6,24,62][n]
host=json.loads((out/"host.json").read_text())
assert int(scenes["iemEarly"]["arrivals"][0][0]*48)==host["earlyOnly"]["first_sample"]
(out/"paths.json").write_text(json.dumps(scenes,indent=1))

page="""<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>SpatVerb 0.5 · Room studies</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#10191d;color:#ebf2f1;font:16px/1.45 system-ui}
main{max-width:1100px;margin:auto;padding:36px 5%}
h1,h2{letter-spacing:-.035em;margin:8px 0;line-height:1.1}h1{font-size:clamp(34px,5vw,54px)}
h2{font-size:26px}p{color:#bdd0d3;margin:12px 0}small{color:#89e8d3;letter-spacing:.12em;font-weight:600}
header{border-bottom:1px solid #3c5056;padding-bottom:12px}
.grid{display:grid;grid-template-columns:30% 1fr;gap:30px;padding-top:22px}
nav div{margin:10px 0 6px;color:#aac2ca;font-size:14px}
button{background:#22353d;color:inherit;border:1px solid #38525e;border-radius:8px;font:inherit;padding:8px 12px;cursor:pointer;margin:0 5px 5px 0}
button[aria-pressed=true]{background:#91e8d1;color:#122229}button:focus-visible{outline:3px solid #ffc880}
article{min-width:0;background:#18272e;padding:22px;border-radius:16px;align-self:start;position:sticky;top:12px}
audio{width:100%;margin:14px 0;display:block}svg{width:100%;overflow:visible}#details{min-height:48px}
#caption{font-size:14px;margin-bottom:0}#stats{font-weight:600;color:#91e8d1}
@media(max-width:730px){main{padding:20px 4%}.grid{display:flex;flex-direction:column;gap:10px}article{position:static;order:-1;padding:16px}nav div{display:inline-block;margin-right:8px}button{font-size:14px}#details{min-height:0}}
</style>
<main>
<header><small>SPATVERB &nbsp; / &nbsp; 0.5.0 &nbsp; / &nbsp; HEADPHONES</small>
<h1>Room studies</h1>
<p>Start at low volume. Switch examples during playback to compare the same moment. All clips are level-matched third-order IEM binaural renders from REAPER. Only Room Insert includes direct sound.</p></header>
<div class="grid"><nav aria-label="Listening examples"></nav>
<article><small id="group"></small><h2 id="title"></h2><p id="details"></p>
<audio controls loop preload="metadata"></audio>
<p id="stats"></p><div id="plots"></div><p id="caption"></p></article></div>
</main>
<script>
const rooms=SCENES,groups=GROUPS,files=FILES;
const $=s=>document.querySelector(s),audio=$('audio');
function plot(s){
 const [x,y,z]=s.size,sc=Math.min(168/x,182/y),w=y*sc,h=x*sc;
 const pt=(v)=>[112+(.5-v[1])*w,108+(.5-v[0])*h];
 const text=(x,y,t,col='#bed2d8',a='middle')=>'<text x="'+x+'" y="'+y+'" text-anchor="'+a+'" fill="'+col+'" font-size="13">'+t+'</text>';
 const circle=(v,c)=>'<circle cx="'+pt(v)[0]+'" cy="'+pt(v)[1]+'" r="5" fill="'+c+'"/>';
 const colours=['','#8cead1','#ffbe71','#b9a6fd'],a=s.arrivals;
 let g='<svg viewBox="0 0 600 260" role="img" aria-label="Plan view and modelled arrival times">'+text(112,13,'Front')+
 '<rect x="'+(112-w/2)+'" y="'+(108-h/2)+'" width="'+w+'" height="'+h+'" fill="#132129" stroke="#6e94a1" stroke-width="2"/>'+
 '<polyline points="'+pt(s.source).join(',')+' '+pt(s.listener).join(',')+'" fill="none" stroke="#617981"/>'+
 circle(s.listener,'#8cead1')+circle(s.source,'#ffbe71')+text(112,216,'Rear')+
 text(62,246,'● Source','#ffbe71')+text(155,246,'● Listener','#8cead1');
 g+=text(417,13,'Reflection arrivals · ms');
 const last=Math.max(20,Math.ceil(a.at(-1)[0]/20)*20);
 const peak=Math.max(...a.map(row=>row[1]));
 for(let j=0;j<=4;j++){let t=254+82*j;g+='<path d="M'+t+' 30v157" stroke="#344e59"/>'+text(t,208,last*j/4)}
 for(const [t,amp,n] of [...a].reverse()){
 const pos=254+328*t/last;
 g+='<path d="M'+pos+' 187v-'+(146*amp/peak)+'" stroke="'+colours[n]+'" stroke-width="2.5"/>';}
 for(let j=1;j<=3;j++)g+=text(202+j*108,246,j+(j===1?' hit':' hits'),colours[j]);
 return g+'</svg>';
}
function choose(button,group,id,label,note){
 const play=!audio.paused,t=audio.currentTime||0;
 document.querySelectorAll('button').forEach(b=>b.setAttribute('aria-pressed',b===button));
 $('#group').textContent=group.toUpperCase();$('#title').textContent=label;$('#details').textContent=note;
 audio.src='data:audio/wav;base64,'+files[id];audio.currentTime=t;if(play)audio.play().catch(()=>{});
 const s=rooms[id],n=s.arrivals.length;
 $('#plots').innerHTML=n?plot(s):'';
 $('#stats').textContent=n?s.size.join(' × ')+' m   /   '+n+' paths   /   first at '+s.arrivals[0][0].toFixed(2)+' ms':'Shared return · geometry off';
 $('#caption').textContent=n?'Time is relative to an immediate direct source. Bar heights show modelled pressure relative to the strongest reflection. Coincident arrivals overlap. The plot excludes the late tail and directional memory.':'The shared room begins at the shortest network delay of 19 ms.';
}
for(const [group,tracks] of groups){
 const row=document.createElement('div');row.textContent=group;$('nav').append(row);
 for(const [id,label,note] of tracks){
 const button=document.createElement('button');button.textContent=label;button.setAttribute('aria-pressed','false');
 button.onclick=()=>choose(button,group,id,label,note);$('nav').append(button);}
}
document.querySelectorAll('button')[2].click();
</script></html>"""
(out/"listen.html").write_text(page.replace("SCENES",json.dumps(scenes)).replace("GROUPS",json.dumps(groups)).replace("FILES",json.dumps(clips)),encoding="utf8")
