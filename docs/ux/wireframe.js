'use strict';
const $=id=>document.getElementById(id);
let s={...defaults}, view='Acoustic', tab='Decay', panel='', bank='A', other=snapshot(s);
let lastSection={};
let sideView=false, undo=[], message='Click an underlined parameter name for help.';
const dialog=$('dialog');
const names={routing:'Routing',mix:'Mix',presets:'Presets & resets',mods:'Creative changes',index:'Find a control',guide:'Review guide'};
const fmt=x=>String(rnd(x));
const secs=x=>x.toFixed(2)+' s';
const btn=(label,props)=>`<button ${props}>${label}</button>`;
const link=(name,text)=>btn(text,`data-panel="${name}"`);
const jump=(target,text)=>btn(text,`data-jump="${target}"`);
const h=text=>`<h3>${text}</h3>`;
const p=text=>`<p>${text}</p>`;
const chip=(k,v)=>`<div><small>${k}</small><b>${v}</b></div>`;
const activeTab=()=>groups[view][tab];
const tabEnabled=t=>view!=='Acoustic'||t==='Decay'||hasRoom(s);
const roomHint=()=>isSpatial(s)?'Choose Channel 1 or Mono sum to use Room Simulation.':'Choose Room Simulation to enable the room tabs.';
const options=(labels,value)=>labels.map((name,i)=>`<option value="${i}" ${i===value?'selected':''}>${name}</option>`).join('');
function valueOf(id,value=s[id]){
  const q=params[id];
  if(atFloor(id,value))return '−∞ dB';
  if(id==='roomMode'&&isSpatial(s))return modelName(s);
  if(id==='tailModel'&&!hasRoom(s))return 'Manual';
  return q.options?q.options[value]:q.toggle?value?'On':'Off':fmt(value)+' '+q.unit;
}
function showHelp(id){
  const q=params[id],area=$(panel?'panelFeedback':'feedback');
  const badge=document.createElement('span');
  badge.className='helpDefault';
  badge.textContent='Default · '+valueOf(id,q.d);
  area.replaceChildren(q.help+' ',badge);
}
function stash(){
  undo.push({s:{...s},bank,other:{...other}});
  if(undo.length>100)undo.shift();
}
function change(patch,text){
  stash();
  Object.assign(s,patch);
  message=text;
  render();
}
function row(id){
  const q=params[id],on=available(id,s);
  const off=on?'':'disabled',label=q.label;
  const key=`data-id="${id}" aria-label="${label}" ${off}`;
  const input=q.options?`<select ${key}>${options(q.options,id==='tailModel'&&!hasRoom(s)?0:s[id])}</select>`:
    q.toggle?`<button class="toggle" ${key} aria-pressed="${!!s[id]}">${s[id]?'On':'Off'}</button>`:
    `<input type="range" ${key} min="${q.min}" max="${q.max}" step=".01" value="${s[id]}">
     <input type="number" ${key} min="${q.min}" max="${q.max}" step=".01" value="${s[id]}"><span class="unit">${q.unit}</span>`;
  const hint=({horizontal:'Move Elevation away from ±90°',motion:'Raise Diffusion motion',colour:'Enable Vertical tone',
    expansion:'Raise Expansion',sway:'Raise Sway angle',early:'Unmute early reflections',spatial:'Stereo or Ambisonic only'})[q.rule];
  return `<div class="control ${on?'':'off'}">
    <div class="label"><button class="help" data-help="${id}" aria-label="Help for ${label}">${label}</button>
      ${hint?`<small class="requires">${hint}</small>`:''}</div>
    <div class="input">${input}</div></div>`;
}
function fields(list){return list.map(row).join('')}
function decayDescription(){
  if(linked(s))return `The room sets the timing. Grayed values are saved for Manual (${secs(s.rt*(s.long?4:1))} decay).`;
  if(!hasRoom(s))return isSpatial(s)?'Stereo and Ambisonic inputs use manual decay.':'Switch to Room Simulation to let room size and materials set the decay.';
  return 'Set when the tail begins, how it builds and how long it lasts.';
}
function controls(){
  const list=activeTab();
  const descriptions={
    Room:'Size the room in metres. Source and listener positions scale with it.',
    Position:'Set positions as a percentage of each dimension. Drag S or L in the drawing.',
    Materials:'Choose a material for each surface. Grayed sliders show saved Custom values.',
    Reflections:'Choose how many times sound can bounce. Use the Early reflections fader to balance the reflections against the tail.',
    Decay:decayDescription(),
    Tone:linked(s)?'Physical decay follows the room. Grayed decay controls show your saved manual settings.':'Adjust bass and treble decay, then balance the brightness above and below the listener.',
    Space:'Move the reflections and tail around the listener. The direct sound stays in place.',
    Texture:'Make the tail smoother or grainier and add movement or pitch changes.',
    Evolution:'Expansion follows the longer decay above or below. Raise it to make Sway easier to hear.'
  };
  let inner='';
  if(tab==='Room')inner=fields(list)+`<div class="actions">${jump('rearMat','Choose materials')}${jump('rt','Edit decay')}</div>`;
  else if(tab==='Materials'){
    inner=faces.map(f=>{
      const key=f+'Mat',band=coeff(s,f);
      const summary=s[key]?'Low / mid / high &nbsp; '+band.map(v=>fmt(v*100)+'%').join(' · '):'Same absorption across all bands.';
      return `<div class="face">${row(key)}${row(f+'Wall')}<small>${summary}</small></div>`;
    }).join('')+row('wallHF')+`<div class="actions">${link('presets','Surface presets')}</div>`;
  } else if(tab==='Tone')inner=fields(list)+(linked(s)?jump('tailModel','Edit decay source'):'');
  else inner=fields(list);
  $('edit').dataset.section=tab;
  $('edit').innerHTML=`${h(tab)}${p(descriptions[tab])}${inner}`;
}
function map(m){
  const [horizontal,vertical]=sideView?[0,2]:[1,0];
  const scale=Math.min(304/m.dims[horizontal],174/m.dims[vertical]);
  const w=scale*m.dims[horizontal],d=scale*m.dims[vertical],x=(360-w)/2,y=(216-d)/2;
  const pos=a=>[sideView?x+a[0]*scale:x+w-a[1]*scale,y+d-a[vertical]*scale];
  const [sx,sy]=pos(m.src),[lx,ly]=pos(m.ear);
  const dot=(a,b,who)=>`<g data-marker="${who}" transform="translate(${a} ${b})"><circle r="12" fill="${who==='s'?'var(--accent)':'#243639'}" stroke="white" stroke-width="2"/><text y="4" fill="white">${who.toUpperCase()}</text></g>`;
  return `<div class="flex"><strong>Room plan</strong>${btn(sideView?'Show floor plan':'Show height','data-action="axis"')}</div>
    <svg id="map" viewBox="0 0 360 220" aria-label="Source S and listener L. Edit coordinates in Position." role="img">
    <defs><pattern id="grid" width="${scale}" height="${scale}" patternUnits="userSpaceOnUse" x="${x}" y="${y}"><path d="M0 ${scale} V0 H${scale}" stroke="#d3dfdc" stroke-width="1" fill="none"/></pattern></defs>
    <rect x="${x}" y="${y}" width="${w}" height="${d}" fill="url(#grid)" stroke="#64827c" stroke-width="1.8"/>
    <text x="180" y="13">${sideView?'CEILING':'FRONT'}</text><text x="180" y="215">${sideView?'FLOOR':'REAR'}</text>
    <text transform="translate(13 109) rotate(-90)">${sideView?'REAR':'LEFT'}</text>
    <text transform="translate(354 109) rotate(90)">${sideView?'FRONT':'RIGHT'}</text>
    <path d="M${sx} ${sy}L${lx} ${ly}" stroke="#344f52" stroke-width="1.4" stroke-dasharray="4 3"/>
    ${dot(sx,sy,'s')}${dot(lx,ly,'l')}</svg>
    <div class="flex legend"><span>S &nbsp; Source</span><span>L &nbsp; Listener</span>${jump('sx','Position')}</div>
    <div class="readouts">${chip('Distance',m.distance.toFixed(2)+' m')}${chip('First reflection',s.earlyMute?'Muted':m.silent?'None':Math.max(1/48,m.first).toFixed(2)+' ms')}</div>`;
}
function preview(){
  const m=estimate(s),mid=m.bands[1];
  const expansion=clamp(mid*Math.max(s.upperTime,s.lowerTime),.15,80)*s.expansion/100;
  const diagram=hasRoom(s)&&view==='Acoustic'&&tab!=='Decay';
  const source=linked(s)?'Physical':'Manual';
  const silent=linked(s)&&m.silent;
  const status=s.freeze?'Frozen':silent?'Fully absorbed':s.lateMute?'Tail muted':source;
  const bars=m.bands.map((t,i)=>`<div class="bar"><span>${['Bass','Mid','Treble'][i]}</span><div><i style="width:${100*Math.log1p(10*t)/Math.log1p(800)}%"></i></div><b>${secs(t)}</b></div>`).join('');
  const bands=`<div class="flex"><strong>Decay targets</strong>${jump('rt',status)}</div>${bars}<small>Log scale · 0–80 s</small>`;
  $('insight').innerHTML=diagram?map(m)+`<hr>${bands}`:
    `${bands}<div class="readouts">${chip('Pre-delay',fmt(m.pre)+' ms')}${chip('Buildup',fmt(m.buildup)+' ms')}</div><hr>
    <div class="flex"><strong>Mid-band targets</strong>${jump('upperTime','Evolution')}</div>
    <div class="readouts">${chip('Above',secs(clamp(mid*s.upperTime,.15,80)))}${chip('Below',secs(clamp(mid*s.lowerTime,.15,80)))}</div>
    ${tab==='Evolution'?p('Expansion · '+(expansion?secs(expansion):'Off')):p('These times include the upper and lower decay ratios.')}
    ${hasRoom(s)?jump('length',modelName(s)+' · '+fmt(m.volume)+' m³'):link('routing','Edit routing')}`;
}
function drawComponents(m){
  $('components').innerHTML=Object.entries(parts).map(([k,name])=>{
    const gain=k+'Db',q=params[gain],allowed=available(gain,s);
    const control=`data-id="${gain}" aria-label="${name} gain in dB" min="${q.min}" max="${q.max}" step=".01" value="${s[gain]}"`;
    const button=action=>{
      const id=k+action;
      const blocked=!available(id,s);
      const description=action==='Solo'&&s[k+'Mute']?'Unmute this component to solo it.':params[id].help;
      return btn(action,`data-id="${id}" aria-label="${params[id].label}" class="${action.toLowerCase()}" aria-description="${description}" aria-pressed="${!!s[id]}" ${blocked?'disabled':''}`);
    };
    return `<div class="part ${allowed?'':'unavailable'}" role="group" aria-label="${name}">
      <div class="flex"><button class="help" data-help="${gain}">${name}</button>
      <small class="partState" data-state="${m.status[k]}">${m.status[k]}</small></div>
      ${allowed?`<div class="fader"><input type="range" ${control}><input type="number" ${control}><span>dB</span></div>
        <div class="partButtons">${button('Mute')}${button('Solo')}</div>`:
        `<small>Requires Room Simulation<br>with channel 1 or a mono sum.</small>`}
    </div>`;
  }).join('');
}
function outputWarning(m){
  if(m.summary!=='All silent')return '';
  if(Object.values(m.status).includes('Absorbed')){
    return `No output. All six surfaces absorb 100% of the sound. ${jump('rearMat','Review materials')}`;
  }
  if(m.solo.length){
    const input=m.status.direct==='Input off';
    const reverb=Object.values(m.status).includes('Reverb off');
    if(input&&reverb)return `Input and reverb are off for this solo. ${jump('mute','Review mutes')}`;
    if(input)return `Check input gain and mute for the soloed direct sound. ${jump('mute','Review input mute')}`;
    if(reverb)return `Check reverb gain and mute for the soloed sound. ${jump('silence','Review reverb mute')}`;
  }
  return '';
}
function displayGainFloors(scope){
  for(const box of scope.querySelectorAll('input[type=number][data-id]')){
    const id=box.dataset.id;
    if(!params[id].fader)continue;
    box.placeholder='−∞';
    if(atFloor(id,s[id]))box.value='';
  }
}
function gainShortcut(name,id,muted){
  return btn(`${name} <b>${muted?'Muted':valueOf(id)}</b>`,`data-panel="mix" class="gain ${muted?'muted':''}"`);
}
function mainState(dragging=false){
  document.body.dataset.view=view;
  document.querySelectorAll('[data-view]').forEach(b=>b.setAttribute('aria-pressed',b.dataset.view===view));
  document.querySelectorAll('[data-bank]').forEach(b=>b.setAttribute('aria-pressed',b.dataset.bank===bank));
  $('copy').textContent=bank==='A'?'A → B':'B → A';
  $('undo').disabled=!undo.length;
  const n=mods(s).length;
  $('mods').textContent=n?`Creative changes · ${n}`:'No creative changes';
  $('mods').classList.toggle('changed',n>0);
  const m=monitor(s);
  const spatial=isSpatial(s);
  $('route').innerHTML=`${link('routing',chip('Input',inputName(s)))}<span>→</span>
    <label>
    <small>${spatial?'Fixed by input':'Reverb model'}</small>
    <select aria-label="Reverb model" data-id="roomMode" ${spatial?'disabled aria-description="'+roomHint()+'"':''}>${options(params.roomMode.options,Number(hasRoom(s)))}</select></label><span>→</span>
    ${link('routing',chip('Output',channels(s)+' ch · ACN / '+valueOf('norm')))}
    <div class="monitor">${m.solo.length?btn('Clear solos','data-action="clearSolo"'):'<small>Sound components</small>'}
      ${link('mix',`<b>${m.summary}</b>`)}</div>`;
  if(!dragging)drawComponents(m);
  displayGainFloors($('components'));
  $('tabs').innerHTML=Object.keys(groups[view]).map(t=>{
    const lock=tabEnabled(t)?'':`disabled title="${roomHint()}"`;
    return btn(t,`data-tab="${t}" aria-pressed="${tab===t}" ${lock}`);
  }).join('');
  const warning=outputWarning(m);
  const notice=$('notice');
  if(notice.innerHTML!==warning)notice.innerHTML=warning;
  $('bottom').innerHTML=`${gainShortcut('Input','trim',s.mute)}${gainShortcut('Reverb','wet',s.silence)}
    ${link('mix','Open mix')}${btn(s.freeze?'Tail frozen':'Freeze tail',`data-id="freeze" class="toggle" aria-description="${s.freeze?'Release to resume decay and apply the targets':'Hold the current tail'}" aria-pressed="${!!s.freeze}"`)}
    <button disabled title="Audio commands require the real plugin">Clear tail</button>`;
  $('feedback').textContent=message;
}
function render(){
  if(!tabEnabled(tab))tab='Decay';
  lastSection[view]=tab;
  mainState();controls();preview();
  if(panel)showPanel(panel);
}
function search(){
  const q=$('query').value.toLowerCase().trim();
  const hits=ids.filter(id=>[id,...Object.values(params[id])].join(' ').toLowerCase().includes(q));
  $('count').textContent=hits.length+' of '+ids.length+' design controls';
  $('hits').innerHTML=hits.map(id=>{
    const a=params[id];
    return `<button class="hit" data-jump="${id}"><span><b>${a.label}</b> · ${valueOf(id)}<small>${a.old} &nbsp; / &nbsp; ${id}</small></span>
    <span>${a.where}<small>${available(id,s)?'Available':a.when}</small></span></button>`;
  }).join('')||p('Try a current name such as Network or the host ID rt.');
}
function showPanel(key){
  panel=key;
  $('panelTitle').textContent=names[key];
  const content=$('detail');
  if(key==='routing'){
    content.innerHTML=`<div class="control"><button class="help" data-help="${s.hoa?'hoa':'source'}">Input signal</button>
      <select aria-label="Input signal" data-id="input">${options(inputNames,s.hoa?3:s.source)}</select></div>
      ${isSpatial(s)?p('Stereo pair and Ambisonic input use Diffuse Field. Your mono model is saved as '+params.roomMode.options[s.roomMode]+'.'):''}
      ${s.hoa?p('Match ACN order and normalization on input and output.'):s.source===2?p('Check both input pins. The pair is placed 30° left and right.'):s.source===1?p('Opposite polarities cancel in the mono sum.') :''}
      ${row('memory')}${h('Ambisonic output')}${fields(['order','norm'])}
      ${p('Route pins 1–'+channels(s)+' in order to a matching decoder. The prototype assumes a 36-channel bus.')}
      ${row('size')}
      <p id="networkTarget">Network target · ${lines(s)} lines${lines(s)>(16<<s.size)?' (automatically raised from '+(16<<s.size)+' for order '+(s.order+1)+')':''}.${s.freeze?' Release Freeze to apply network changes.':''}</p>
      <button disabled>Run ACN test · audio required</button>`;
  } else if(key==='mix'){
    content.innerHTML=h('Sound components')+p(monitor(s).summary+' · '+modelName(s))+
      p('Use the component faders beneath the model selector to set the balance. Reverb gain affects early reflections and late reverb together. Direct sound has its own level.')+
      fields(mix)+link('routing','Input and output');
  } else if(key==='mods'){
    const list=mods(s);
    content.innerHTML=p('These Creative settings differ from the factory defaults. Shared time, routing, room and mix settings are excluded. Stored values can be inactive.')+
      (list.length?list.map(id=>`<button class="hit" data-jump="${id}"><b>${params[id].label}</b><span>${valueOf(id)}${available(id,s)?'':' · stored'}</span></button>`).join('')+
        btn('Reset listed settings','data-reset="creative"'):h('No creative changes'));
  } else if(key==='presets'){
    const buttons=(keys,type)=>`<div class="actions">${keys.map(k=>btn(k,'data-'+type+'="'+k+'"')).join('')}</div>`;
    content.innerHTML=h('Tail presets')+p('Replace manual decay, texture, motion and network settings. Release Freeze. Geometry, mix and spatial shaping stay as set.')+
      (linked(s)?p('Physical decay stays active. Manual values are stored until you switch to Manual.'):'')+
      buttons(Object.keys(tailPresets),'preset')+h('Surface presets')+p('Reset all faces to Custom and replace absorption and treble loss.')+
      (hasRoom(s)?buttons(['Reflective','Mixed','Absorbent'],'treatment'):p('Available in Room Simulation.'))+
      h('Scoped reset')+p('Space preserves vertical tone. Evolution includes decay above and below. Undo restores the previous values.')+
      buttons(['Space','Evolution'],'reset');
  } else if(key==='index'){
    content.innerHTML=`<input type="search" id="query" placeholder="Search names, IDs or descriptions" aria-label="Find a control">
      <p id="count"></p><div id="hits"></div>`;
    search();
  } else if(key==='guide'){
    content.innerHTML=h('Two views of one sound')+p('Workspace and section buttons only change what you see. All gains, times and routing are shared. Select any control name for help. Type exact values in the number boxes.')+
      h('Try the transition')+p('Load the Dialogue room example. In Acoustic, choose Materials and replace both curtains with plaster. Watch the decay targets. In Creative, open Evolution and raise Decay above. Switch back. Creative changes lets you inspect or reset the edits.')+
      h('Build the sound')+p('Raise Direct sound to mix the original signal with the tail in either model. Room Simulation also adds early reflections. Solo more than one component to hear that combination. Changing models clears solos.')+
      h('Choose decay')+p('Both workspaces share the same Decay tab. Physical follows room dimensions and materials. Manual lets you set the tail independently, even in Room Simulation.')+
      h('Try a spatial input')+p('With Room Simulation active, open Input and choose Ambisonic. Acoustic switches to Decay. Choose Channel 1 to restore the room tabs.')+
      h('Compare two settings')+p('A and B start identical. The arrow copies the current sound to the other slot. Routing, mix and Freeze remain common. Load example replaces both slots. Undo reverses edits.')+
      p('This local study does not process sound, change your plugin or save settings. Reload to start over.');
  }
  displayGainFloors(content);
  const feedback=$('panelFeedback');
  feedback.hidden=!content.querySelector('[data-help]');
  feedback.textContent='';
  if(!dialog.open)dialog.showModal();
  if(key==='index')$('query').focus();
}
function closePanel(){panel='';dialog.close()}
function go(id){
  closePanel();
  if(routing.includes(id))showPanel('routing');
  else if(mix.includes(id))showPanel('mix');
  else if(!shared.has(id)){
    const home=params[id].where.split(' / ');
    if(home[0]==='Decay')tab='Decay';
    else [view,tab]=home;
    const needsRoom=!tabEnabled(tab);
    render();
    if(needsRoom){
      $('route').querySelector(isSpatial(s)?'[data-panel=routing]':'[data-id=roomMode]').focus();
      $('feedback').textContent=params[id].label+' · '+roomHint();
      return;
    }
  }
  const scope=panel?dialog:document.querySelector('main');
  const target=scope.querySelector(`[data-id="${['hoa','source'].includes(id)?'input':id}"]`);
  if(target&&!target.disabled)target.focus();
  else if(target)target.closest('.control,.part')?.querySelector('.help')?.focus();
  if(!available(id,s))$('feedback').textContent=params[id].label+' · '+params[id].when;
}
function patchParameter(id,value){
  const next=nextSetting(s,id,value);
  let text=id==='input'?'Input changed · Saved room settings retained.':params[id].label+' · '+valueOf(id,value);
  if(hasRoom(s)!==hasRoom(next)&&soloed(s).length)text+=' · Solos cleared.';
  change(next,text);
}
document.addEventListener('click',e=>{
  const b=e.target.closest('button');
  if(!b||b.disabled)return;
  const d=b.dataset;
  if(b.id==='close')return closePanel();
  if(d.panel)return showPanel(d.panel);
  if(d.jump)return go(d.jump);
  if(d.help)return showHelp(d.help);
  if(d.id){
    patchParameter(d.id,1-s[d.id]);
    (panel?dialog:document).querySelector('button[data-id="'+d.id+'"]')?.focus({preventScroll:true});
    return;
  }
  if(d.view){
    if(view===d.view)return;
    view=d.view;
    tab=lastSection[view]||'Decay';
    message='View changed · All sound settings retained.';
  } else if(d.tab)tab=d.tab;
  else if(d.action==='axis')sideView=!sideView;
  else if(d.action==='clearSolo')return change({directSolo:0,earlySolo:0,lateSolo:0},'Solos cleared.');
  else if(d.preset||d.treatment){
    closePanel();return change(d.preset?applyTail(d.preset):treatment(d.treatment),'Applied '+(d.preset||d.treatment)+' · Undo available.');
  }else if(d.reset){
    const list=d.reset==='creative'?mods(s):groups.Creative[d.reset];
    closePanel();return change(Object.fromEntries(list.map(id=>[id,defaults[id]])),'Reset '+d.reset+' settings · Undo available.');
  }else if(b.id==='undo'){
    const state=undo.pop();
    if(!state)return;
    ({s,bank,other}=state);
    message='Previous settings restored.';
  }else if(d.bank){
    if(d.bank===bank)return;
    stash();bank=d.bank;
    const next=snapshot(s);Object.assign(s,other);other=next;
    message='Comparing '+bank+' · Routing, mix and Freeze unchanged.';
  }else if(b.id==='copy'){
    stash();other=snapshot(s);message='Copied '+bank+' to '+(bank==='A'?'B':'A')+'.';
  }
  render();
});
dialog.addEventListener('close',()=>{if(!dialog.open)panel=''});
document.addEventListener('change',e=>{
  const t=e.target,id=t.dataset.id;
  if(t.id==='example'&&t.value){
    stash();s={...examples[t.value]};bank='A';other=snapshot(s);
    message=t.selectedOptions[0].textContent+' example loaded · Both slots reset.';
    t.value='';lastSection={};
    tab='Decay';render();
  }else if(id&&t.type!=='range'){
    if(t.value===''){t.value=atFloor(id,s[id])?'':s[id];return}
    const q=params[id];
    const val=t.type==='number'?rnd(clamp(Number(t.value),q.min,q.max)):Number(t.value);
    patchParameter(id,val);
    const scope=panel?dialog:document.querySelector('main');
    scope.querySelector(`[data-id="${id}"]${t.type==='number'?'[type=number]':''}`)?.focus({preventScroll:true});
  }else if(id){
    const keepKeyboardFocus=document.activeElement===t;
    render();
    if(keepKeyboardFocus)(panel?dialog:document.querySelector('main')).querySelector(`[data-id="${id}"][type=range]`)?.focus({preventScroll:true});
  }
});
document.addEventListener('input',e=>{
  const t=e.target;
  if(t.id==='query')return search();
  if(t.type!=='range')return;
  if(!t.dataset.started){stash();t.dataset.started='1'}
  const id=t.dataset.id;
  s[id]=Number(t.value);t.nextElementSibling.value=t.value;
  if(atFloor(id,s[id])){
    t.nextElementSibling.value='';
    if(id.endsWith('Db'))s[id.slice(0,-2)+'Solo']=0;
  }
  message=params[id].label+' · '+valueOf(id);
  mainState(true);preview();
});
$('insight').addEventListener('pointerdown',e=>{
  const who=e.target.closest('[data-marker]')?.dataset.marker;
  if(!who)return;
  e.preventDefault();
  const svg=$('map'),inverse=svg.getScreenCTM().inverse();
  const dims=estimate(s).dims,[horizontal,vertical]=sideView?[0,2]:[1,0];
  const scale=Math.min(304/dims[horizontal],174/dims[vertical]);
  let moved=false;
  function move(event){
    if(!moved){stash();moved=true}
    const pt=new DOMPoint(event.clientX,event.clientY).matrixTransform(inverse);
    s[who+'xyz'[vertical]]=rnd(clamp(50-100*(pt.y-108)/(dims[vertical]*scale),0,100));
    s[who+'xyz'[horizontal]]=rnd(clamp(50+(sideView?1:-1)*100*(pt.x-180)/(dims[horizontal]*scale),0,100));
    message='Position updated · Decay times stay fixed at this room size.';
    render();
  }
  function end(){
    window.removeEventListener('pointermove',move);
    window.removeEventListener('pointercancel',end);
    window.removeEventListener('pointerup',end);
  }
  window.addEventListener('pointermove',move);
  window.addEventListener('pointercancel',end);
  window.addEventListener('pointerup',end);
});
render();
