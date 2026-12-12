from pathlib import Path
from scipy.io import wavfile
import numpy as np

out=Path("results")
page=['''<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>SpatVerb · Listening room</title>
<style>
body{background:#101a22;color:#eff6fc;max-width:810px;margin:5vh auto;padding:0 20px 64px;font:16px/1.5 system-ui}
a,small{color:#80e3c8}h1{font-size:44px;margin:0}h2{margin-top:2em}
article{background:#1a2a35;border-radius:12px;padding:16px;margin:12px 0;display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:10px}
audio{max-width:100%}button{padding:12px;border:none;border-radius:6px;background:#86e2cb;color:#141c26;font-weight:bold}
</style><small>SPATVERB &nbsp; / &nbsp; 0.1.0</small><h1>Listening room</h1>
<p>Start at low headphone volume. The synthetic phrase combines struck tones and short noise bursts. Wet clips are matched to −44.4 dBFS RMS. Mixes include the same centered dry phrase. These are audition levels.</p>
<a href="report.html">Measurement report</a>''']
def clip(name,label):
    sr,y=wavfile.read(out/(name+".wav"))
    assert y.ndim==2 and y.shape[1]==2 and np.max(abs(y))<1
    wavfile.write(out/(name+"-preview.wav"),sr,np.rint(y*32767).astype("<i2"))
    page.append(f'<article>{label}<audio controls preload="none" src="{name}-preview.wav"></audio></article>')

if (out/"host.json").exists():
    page.append("<h2>Headphones · REAPER renders</h2><p>Third order, 1.8 s decay. Check the first attack and the silence between notes.</p>")
    for name,label in [("BinauralDecoder","IEM"),("sparta_ambiBIN","SPARTA")]:
        if (out/(name+"-mix.wav")).exists():
            clip(name+"-mix",label+" · dry + wet")
            clip(name+"-wet",label+" · wet only")
page.append("<h2>Onset comparison · stereo</h2><p>One return has extra diffusion. Listen for separate taps, colour and loss of attack. The pair is shuffled on each visit.</p><section>")
clip("A-static-stereo","")
clip("B-diffused-stereo","")
page.append('''</section><button id="show">Reveal settings</button><p id="key"></p>
<script>
const section=document.querySelector('section');
const swap=Math.random()<.5;
if(swap)section.prepend(section.lastElementChild);
Array.from(section.children).forEach((el,i)=>el.prepend(i?'B':'A'));
document.querySelector('#show').onclick=()=>document.querySelector('#key').textContent=swap?'A is diffused. B is static.':'A is static. B is diffused.';
document.addEventListener('play',e=>document.querySelectorAll('audio').forEach(a=>{if(a!==e.target)a.pause()}),true);
</script><h2>Preset sketches · stereo</h2>''')
for name in ("Neutral","Hall"):
    clip(name+"-mix-stereo",name+" · dry + wet")
    clip(name+"-wet-stereo",name+" · wet only")
page.append("<h2>Ambisonic input · offline experiment</h2><p>A rotating source with a short directional response and a diffuse tail. These stereo cardioid previews do not reproduce height.</p>")
for k in (4,16): clip(f"Orbit-{k}-wet-stereo",f"{k} channels · wet only")
(out/"listen.html").write_text("\n".join(page)+"</html>",encoding="utf8")
