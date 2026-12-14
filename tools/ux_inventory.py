"""Generate native editor text and the review catalogue from the JUCE layout."""
from pathlib import Path
import re, json, sys

root=Path(__file__).resolve().parents[1]
out=root/'docs/ux'
src=(root/'plugin/Processor.cpp').read_text(encoding='utf8').split('        return list;')[0]
mat=(root/'acoustic/Materials.h').read_text().split('materials[]={')[1].split('};')[0]
def number(value):
    return float(value.strip().rstrip('f'))
materials={name:list(map(number,v.split(','))) if v else [] for name,v in re.findall(r'{"([^"]+)",{([^}]*)}}',mat)}
assert len(materials)==8
host={}
for call in re.findall(r'^\s*(number\(.*?\);|list\.add\(.*?\);)',src,re.S|re.M):
    if 'ParameterID{id,' in call: continue
    if call.startswith('number'):
        i,name,lo,hi,d,centre=call[7:-2].replace('"','').split(',')
        host[i]=dict(old=name,min=number(lo),max=number(hi),d=number(d),centre=number(centre))
    elif 'materialIds[' in call:
        ids=re.findall(r'"(\w+)"',src.split('materialIds[]={')[1].split('}')[0])
        for i in ids:
            host[i]=dict(old=i[:-3].title()+' material',options=list(materials),d=0)
    else:
        i,name=re.search(r'ParameterID{"(\w+)",\d+},"([^"]+)"',call).groups()
        if 'AudioParameterBool' in call:
            host[i]=dict(old=name,d=int(',true)' in call),toggle=True)
        else:
            choices,d=re.search(r'StringArray{([^}]*)},(\d+)',call).groups()
            host[i]=dict(old=name,options=re.findall(r'"([^"]+)"',choices),d=int(d))
    if 'withAutomatable(false)' in call: host[i]['fixed']=True
assert len(host)==76 and list(host)[65]=='tailModel'
assert {i for i,p in host.items() if p.get('fixed')}=={'size','roomMode'}

# Availability rules drive both the wireframe and the inventory.
rules=dict(always='Always',mono='Channel 1 or mono sum',spatial='Stereo pair or Ambisonic',
    room='Room Simulation with mono input',physical='Room Simulation with Physical decay',
    manual='Manual decay, including when Room is bypassed',custom='Active room and Custom on this face',
    early='Active room with early reflections on',horizontal='Elevation between −90° and +90°, excluding the endpoints',
    motion='Diffusion motion above zero',colour='Vertical tone on',
    expansion='Expansion above zero',sway='Sway angle above zero')
def group(where,rows):
    for row in rows.strip().splitlines():
        i,label,rule,helptext=row.split('|')
        assert 'label' not in host[i],i
        host[i].update(label=label,where=where,rule=rule,
                       when=rules[rule],help=helptext)
group('Routing',"""
source|Input signal|always|Choose mono, stereo or Ambisonic audio. Mono sum combines left and right, so sounds with opposite polarity can cancel.
hoa|Input signal · Ambisonic|always|Use an Ambisonic mix as the input to Diffuse Field. Match the order and normalization to your mix and decoder.
roomMode|Reverb model|mono|Both models let you mix direct sound with the reverb tail. Room Simulation adds early reflections and lets you position the source.
order|Ambisonic order|always|Higher orders give you finer control over direction and use more channels. Match the order to your decoder.
norm|Normalization|always|Match SN3D or N3D to the Ambisonic input and decoder. A mismatch changes the balance between channels.
size|Preferred network|always|Higher settings can make the tail denser and use more CPU. Changing this setting fades out the current tail.
memory|Input direction in onset|spatial|Raise this to preserve more of the original direction as the reverb begins. High settings can produce a distinct echo.
""")
group('Bottom toolbar',"""
trim|Input gain|always|Adjust the level going into SpatVerb. This affects the direct sound, early reflections and reverb tail together.
wet|Reverb gain|always|Adjust the early reflections and reverb tail together. The direct sound stays at the same level.
mute|Mute input|always|Mute the incoming sound, including the direct signal. Use this to hear the existing tail decay on its own.
silence|Mute reverb|always|Mute the early reflections and tail while the reverb keeps running. You can still hear the direct sound.
""")
group('Sound components',"""
directDb|Direct sound gain|always|Raise this fader to add the original sound. In Diffuse Field, mono is centred in front, stereo is at ±30° and Ambisonic input keeps its directions.
directMute|Mute direct sound|always|Mute the original sound without changing its level. Use this when you already have the dry signal in your mix.
earlyDb|Early reflection gain|room|Adjust the level of the first reflections and the source direction cue. Raise it to hear more of the room around the source.
earlyMute|Mute early reflections|room|Mute the early reflections and the source direction cue. The room can still determine how long the tail lasts.
lateDb|Late reverb gain|always|Adjust the level of the reverb tail. In Room Simulation, use it to balance the tail against the early reflections.
lateMute|Mute late reverb|always|Mute the tail while it continues to decay. Unmute to hear what remains.
""")
group('Decay',"""
tailModel|Decay source|room|Physical uses room size and materials to shape the tail. Manual restores your decay and timing controls. Materials still affect early reflections in both settings.
rt|Decay time|manual|Set the time it takes the midrange of the tail to drop by 60 dB. Longer times let sounds overlap more.
long|Multiply time ×4|manual|Make the reverb last four times as long, up to 80 seconds. A 5 s decay becomes 20 s.
pre|Pre-delay|manual|Delay the tail to separate it from the original sound. At 0 ms, the tail typically starts about 19 ms after the input.
buildup|Buildup|manual|Set how gradually the reverb builds after each sound. Longer times give the tail a softer start.
low|Bass decay|manual|Set bass decay relative to the midrange. Values below 1× shorten the bass and values above 1× let it last longer.
high|Treble decay|manual|Set how long the treble lasts relative to the midrange. Lower values make the tail darken more quickly.
diffuse|Diffusion|always|Control the density at the start of the tail. Increase diffusion for a smoother sound with fewer distinct echoes.
freeze|Freeze tail|always|Sustain the current tail and keep new sounds out of it. Release Freeze to let the tail fade again.
""")
group('Acoustic / Room',"""
reference|Reference distance|room|Set the distance where the direct sound and each reflection start to lose level. Beyond this point, doubling the path length reduces its level by 6 dB.
travel|Sound travel time|room|Delay the whole room by about 2.9 ms per metre between source and listener. Leave off to keep the direct sound in sync with the original.
modes|Bass resonances|physical|Emphasize low notes that resonate between opposite surfaces. Room size sets the pitches. Moving the source or listener changes their strength. Set to 0% to turn off.
""")
group('Acoustic / Reflections',"""
bounces|Reflection depth|early|Choose how many times sound can bounce on its way to the listener. More bounces give a denser pattern of reflections.
roomMemory|Source direction cue|early|Add short reflections from the direction of the source. Raise this to make the source easier to locate in the reverb.
""")
group('Acoustic / Materials',"""
wallHF|Treble loss per hit|room|Reduce the treble each time sound reflects off a surface. Higher settings also shorten treble decay in Physical mode.
""")
for axis,i,label,ends in [('X','length','Length','rear to front'),('Y','width','Width','right to left'),('Z','heightM','Height','floor to ceiling')]:
    group('Acoustic / Room',f'{i}|{label}|room|Set the distance from {ends}. Larger rooms tend to have later reflections and longer tails in Physical mode.')
    for prefix,who in [('s','Source'),('l','Listener')]:
        group('Acoustic / Position',f'{prefix}{axis.lower()}|{who} · {axis}|room|Move the {who.lower()} from {ends}. This changes when the early reflections arrive and where you hear them.')
for wall in ('rear','front','right','left','floor','ceiling'):
    surface=wall if wall in ('floor','ceiling') else wall+' wall'
    group('Acoustic / Materials',f"""
{wall}Mat|{wall.title()} material|room|Choose a material for the {surface}. Softer finishes usually reflect less treble and can shorten the tail in Physical mode.
{wall}Wall|{wall.title()} absorption|custom|Raise this to reduce reflections from the {surface} equally at all frequencies. At 100% the surface reflects no sound.
""")
group('Creative / Texture',"""
texture|Grain|always|Make individual echoes in the tail more distinct. High settings can produce audible repeats on speech and percussion.
modulation|Pitch drift|always|Add gradual pitch changes to the tail. Higher settings make the pitch bend more obvious on sustained notes.
motion|Diffusion motion|always|Vary the texture of the tail over time without bending the pitch. Freeze pauses this movement.
speed|Motion rate|motion|Set how quickly the texture of the tail changes. At 0.2 Hz each cycle takes five seconds.
""")
group('Creative / Tone',"""
colour|Vertical tone|always|Adjust the brightness of the reverb above and below the listener separately. The decay times stay the same.
upper|Treble above|colour|Boost or cut the treble in the reverb above the listener. Reduce it for a darker sound overhead.
lower|Treble below|colour|Boost or cut the treble in the reverb below the listener. Raise it to make reflections from below sound brighter.
""")
group('Creative / Space',"""
bias|Spatial Focus|always|Concentrate the reverb in the direction set by Azimuth and Elevation. At 0% the field keeps its natural spread. At 100% most of the reverb comes from one direction.
azimuth|Azimuth|horizontal|Aim Spatial Focus before rotation. 0° is in front, +90° is left and −90° is right. At 0% focus you can set the direction without changing the sound.
elevation|Elevation|always|Aim Spatial Focus above or below ear level. At +90° the focus is overhead and at −90° it is directly below. Azimuth has no effect at either extreme.
height|Below ↔ above|always|Shift the balance of the surrounding reverb vertically. Positive values favour sound from above and negative values favour sound from below.
spread|Horizon ↔ poles|always|Shape the surrounding reverb. Negative values favour ear level, positive values favour both overhead and directly below.
yaw|Rotation|always|Turn the reflections and tail around the listener. Positive angles turn the sound to the left, negative angles to the right.
pitch|Tilt|always|Tilt the reflections and tail up or down. Positive angles raise the sound in front of the listener and lower it behind.
roll|Roll|always|Tilt the reflections and tail from side to side. Positive angles raise the left side and lower the right.
""")
group('Creative / Evolution',"""
upperTime|Decay above|always|Adjust how long the tail lasts above the listener. At 2× it lasts twice as long as the main decay setting.
lowerTime|Decay below|always|Adjust how long the tail lasts below the listener. At 0.5× it fades in half the main decay time.
expansion|Expansion|always|Set how long each sound takes to spread as a percentage of the longer decay above or below. At 0% there is no initial focus. Try 75% to hear Sway.
startAz|Start azimuth|expansion|Set the direction of the tail before it spreads or rotates. 0° is in front, +90° is left and −90° is right.
startEl|Start elevation|expansion|Aim the start of the tail before it spreads. Positive angles place it above the listener and negative angles below.
focusTone|Focus bass ↔ treble|expansion|Choose which frequencies sound most focused as the tail begins. Negative values favour bass and positive values favour treble.
sway|Sway angle|always|Swing the tail left and right by up to this angle. Sway can be subtle on diffuse reverb. Raise Expansion to make it clearer.
swayRate|Sway rate|sway|Set the speed of the swing. At 0.1 Hz a full cycle takes 10 seconds. Freeze pauses the movement.
""")
def fmt(x): return f'{x:g}'
def desc(p):
    if 'options' in p: return ' / '.join(p['options']),p['options'][p['d']]
    if 'toggle' in p: return 'Off / On',('Off','On')[p['d']]
    return fmt(p['min'])+' to '+fmt(p['max'])+' '+p['unit'],fmt(p['d'])+' '+p['unit']
md=['# SpatVerb 0.13 · Parameter inventory','',
    '[Open the interactive wireframe](index.html) · [Read the design decisions](README.md)','',
    'These are the 76 controls in the v0.13 host layout, in host order. The two input rows share one selector. Reverb model and Preferred network correspond to non-automatable choices. Availability describes the editor. Muting and Freeze can also suspend audible changes.','']
for n,(i,p) in enumerate(host.items()):
    assert 'label' in p,i
    if 'min' in p:
        unit=re.search(r'\(([^)]+)\)$',p['old'])
        p['unit']=unit[1].replace('deg','°') if unit else '×'
    if n in (0,19,30,39,54,65,66,73):
        md+=['## '+{0:'Input, output and network',19:'Wet field',30:'Room and balance',39:'Geometry and absorption',54:'Texture and evolution',65:'Decay source',66:'Materials',73:'Room response'}[n],'',
            '| Host ID | Host label | Editor label | Location | Range or choices | Default | Available when | Purpose |',
            '|---|---|---|---|---|---|---|---|']
    limits,d=desc(p)
    if p.get('unit')=='dB' and p['min']==-60:
        p['fader']=True
        limits=f"−60 to +{fmt(p['max'])} dB (minimum is silence)"
        if p['d']==p['min']: d='−∞ dB'
    md+=['| '+' | '.join([f'\x60{i}\x60',p['old'],p['label'],p['where'],limits,d,p['when'],p['help']])+' |']
    if n+1 in (19,30,39,54,65,66,73):md+=['']
prototype={i:p.copy() for i,p in host.items()}
prototype['roomMode'].update(where='Signal path')
md+=['','## Monitoring controls','',
     'The three solo buttons are temporary and are excluded from host automation and saved sessions.','',
     '| Working ID | Label | Range | Default | Availability | Purpose |','|---|---|---|---|---|---|']
for i,label,helptext in [
    ('directSolo','Solo direct sound','Listen to the direct sound on its own to check the source position and level.'),
    ('earlySolo','Solo early reflections','Listen to the early reflections on their own to check their timing, direction and tone.'),
    ('lateSolo','Solo late reverb','Listen to the reverb tail on its own to judge its length and texture.')]:
    p=dict(label=label,old='Monitor only',where='Sound components',rule='solo',
           when={'directSolo':'Direct sound raised and unmuted','earlySolo':'Room Simulation, early reflections raised and unmuted',
                 'lateSolo':'Late reverb raised and unmuted'}[i],help=helptext,toggle=True,d=0)
    prototype[i]=p
    md.append('| '+' | '.join([i,label,*desc(p),p['when'],helptext])+' |')
def output(name,body):
    path=out/name
    if '--check' in sys.argv:
        if path.read_text(encoding='utf8')!=body: raise SystemExit(f'Out of date: {name}')
    else: path.write_text(body,encoding='utf8')
# Compile the same labels, help and dependencies into the standalone VST3.
native=['// Generated by tools/ux_inventory.py. Do not edit.','#pragma once',
        'struct ParameterInfo { const char *id, *label, *section, *rule, *help, *unit, *hostName, *when; };',
        'inline constexpr ParameterInfo catalogue[] = {']
for i,p in prototype.items():
    values=[i,p['label'],p['where'],p['rule'],p['help'],p.get('unit',''),p['old'],p['when']]
    native.append('    {'+', '.join(json.dumps(v,ensure_ascii=False) for v in values)+'},')
output('../../plugin/ParameterInfo.h','\n'.join(native+['};','']))
output('inventory.md','\n'.join(md)+'\n')
# The archived wireframe predates the native room controls.
for key in ('reference','travel','modes'): del prototype[key]
for key in ('trim','wet','mute','silence'): prototype[key]['where']='Mix'
output('parameters.js','// Generated by tools/ux_inventory.py from the v0.10 layout.\nconst params = {\n'+',\n'.join('  '+json.dumps(i)+': '+json.dumps(p,ensure_ascii=False) for i,p in prototype.items())+'\n};\nconst materials = '+json.dumps(materials)+';\n')
print(f'Verified {len(host)} host IDs, {len(materials)} profiles and {len(prototype)} wireframe controls')
