'use strict';
// The three views share one set of values and the editor's parameter catalogue.
const $=selector=>document.querySelector(selector);
const plugin=$('#plugin');
const designs=['studio','spatial','instrument'];
const original=Object.freeze({...Object.fromEntries(Object.entries(params).map(([id,p])=>[id,p.d])),
  roomMode:1,rt:2.4,pre:24,buildup:80,low:1.25,high:.5,diffuse:86,directDb:-6});
const parts=['direct','early','late'];
const names=['Direct sound','Early reflections','Late reverb'];
let state={...original}, theme='studio', fullSize=false, dragging=null, undo=[], selected='pre';
const paths={
 down:'m5 8 5 5 5-5', right:'m8 5 5 5-5 5', undo:'M8 4 3 9l5 5M3 9h9a5 5 0 0 1 0 10',
 find:'M14.5 8.5a6 6 0 1 1-12 0 6 6 0 0 1 12 0ZM13 13l5 5',
 folder:'M2 16V4h6l2 2h8v10zM2 9h16',
 changes:'M3 5h14M3 10h14M3 15h14M7 3v4m6 1v4m-6 1v4',
 mix:'M4 2v16M10 2v16M16 2v16M2 7h4m2 6h4m2-8h4',
 ice:'M10 1v18M2 5l16 10M2 15 18 5M7 3l3 3 3-3M7 17l3-3 3 3M2 8l4-1-1-4m10 14-1-4 4-1M2 12l4 1-1 4M15 3l-1 4 4 1',
 clear:'M4 7a7 7 0 1 1 0 7M4 3v5h5',
 acoustic:'M2 15V6l8-4 8 4v9l-8 4zM2 6l8 4 8-4m-8 4v9',
 creative:'M1 10h3q3-15 6 0t6 0h3',
 input:'M2 10h10m-4-4 4 4-4 4M13 3h4v14h-4',
 output:'M11 3H3v14h8M8 10h10m-4-4 4 4-4 4',
 direct:'M3 8h3l5-4v12l-5-4H3zM14 7q3 3 0 6M16 5q5 5 0 10',
 early:'M2 16V4m4 12V7m4 9V3m4 13V9m4 7v-4',
 late:'M1 10h2l2-7 3 14 3-12 2 9 2-7 2 3h2',
 curve:'M2 3v14h16M4 5c4 0 3 8 13 9M4 5c4 0 7 3 13 4',
 clock:'M18 10a8 8 0 1 1-16 0 8 8 0 0 1 16 0ZM10 5v5l3 2',
 help:'M18.5 10a8.5 8.5 0 1 1-17 0 8.5 8.5 0 0 1 17 0ZM7.5 7a2.5 2.5 0 1 1 4 2c-1 .6-1.5 1-1.5 2.2M10 14v.3',
};
const icon=id=>`<svg aria-hidden="true" class="icon" viewBox="0 0 20 20"><path d="${paths[id]}"/></svg>`;
const logo=()=>`<svg aria-hidden="true" class="logo" viewBox="0 0 44 38">${
 theme==='spatial'?[-48,0,48].map(a=>`<ellipse cx="22" cy="19" rx="19" ry="7.4" transform="rotate(${a} 22 19)"/>`).join(''):
 theme==='instrument'?[7,16,26,32,20,11,17,23,15,8].map((h,i)=>`<path d="M${3+i*4} ${19-h/2}v${h}"/>`).join(''):
 [0,1,2,3,4].map(i=>`<path d="M${3+6*i} ${12-2*i}q15 7 0 ${14+4*i}" opacity="${1-i*.12}"/>`).join('')}</svg>`;
function header(){
 return `<section class="top"><div class="brand">${logo()}SpatVerb</div>
 <div class="toolbar"><button data-static>${icon('folder')}Presets ${icon('down')}</button>
 <button id="undo" aria-label="Undo" disabled>${icon('undo')}</button>
 <div class="ab"><button class="on" data-static>A</button><button data-static>B</button><button data-static>A → B</button></div>
 <button data-static>${icon('find')}Find a control</button></div></section>
 <section class="route">${[['Input','Channel 1','input'],['Reverb model','Room Simulation','acoustic'],['Output','16 ch · ACN / SN3D','output'],['Sound components','All three','mix']].map(([title,v,ic],i)=>
 `<button data-static>${icon(ic)}<span><small>${title}</small><strong ${i===3?'id="summary"':''}>${v}</strong></span>${icon(i<2?'down':'right')}</button>`).join('')}</section>`;
}
const clamp=(x,lo,hi)=>Math.max(lo,Math.min(hi,x));
const fixed=n=>Number(n).toFixed(2);
const number=n=>String(Math.round(n*100)/100).replace('-','−');
function format(id,v=state[id]){
 const p=params[id];
 if(p.toggle)return v?'On':'Off';
 if(p.fader&&v===p.min)return '−∞ dB';
 return (id==='rt'?fixed(v):number(v))+(p.unit==='×'?'':' ')+p.unit;
}
function taper(id,value,inverse=false){
 const p=params[id];
 if(!p.fader){
   const skew=Math.log(.5)/Math.log((p.centre-p.min)/(p.max-p.min));
   return inverse?p.min+(p.max-p.min)*value**(1/skew):((value-p.min)/(p.max-p.min))**skew;
 }
 let from=[p.min,-24,-12,0,p.max],to=[0,.24,.45,.78,1];
 if(inverse)[from,to]=[to,from];
 let i=0;
 while(i<3 && value>from[i+1])i++;
 return to[i]+(to[i+1]-to[i])*(value-from[i])/(from[i+1]-from[i]);
}
const label=(id,title=params[id].label)=>`<button class="name" data-help="${id}">${title}</button>`;
const value=id=>`<output data-read="${id}"></output>`;
function control(id,kind='rail'){
 const p=params[id];
 return `<div class="${kind}" data-control="${id}" role="slider" aria-label="${p.label}" tabindex="0" aria-valuemin="${p.min}" aria-valuemax="${p.max}">${kind==='dial'?
 `<svg viewBox="0 0 100 100"><circle cx="50" cy="50" r="44" pathLength="360"/><circle class="sweep" cx="50" cy="50" r="44" pathLength="360"/></svg><b><i></i></b>`:
 `<div><i></i>${p.fader?'<em></em>':''}<b></b></div>`}</div>`;
}
function mixer(){
 return `<section class="channels">${parts.map((k,i)=>`<div class="channel" data-part="${k}">
 <div class="part-head">${icon(k)}${label(k+'Db',names[i])} <span class="status"></span>
 ${['Mute','Solo'].map(action=>`<button data-action="${k+action}" aria-label="${action} ${names[i]}">${theme==='instrument'?action:action[0]}</button>`).join('')}</div>
 <div class="gain">${control(k+'Db')}${value(k+'Db')}</div></div>`).join('')}</section>`;
}
function navigation(){
 return `<section class="workspace"><div class="switch"><button class="on" aria-current="true">${icon('acoustic')}Acoustic</button><button data-static>${icon('creative')}Creative</button></div>
 <button class="changes" data-static>${icon('changes')}No creative changes</button></section>
 <div class="tabs">${['Decay','Room','Materials','Position','Reflections'].map((v,i)=>`<button ${i?'data-static':'class="on" aria-current="page"'}>${v}</button>`).join('')}</div>`;
}
const multiplier=()=>`<button class="multiple" data-action="long" aria-label="Multiply time by four">×4</button>`;
function controls(){
 const source=`<div class="row source">${label('tailModel')}<button class="select" data-static>Manual ${icon('down')}</button></div>`;
 const row=(id)=>`<div class="row ${id}">${label(id)}${control(id)}${value(id)}</div>`;
 const extend=`<div class="row extend">${label('long','Multiply time ×4')}<button class="toggle" data-action="long"><i></i><span></span></button></div>`;
 if(theme==='instrument'){
  return `<section class="controls">${source}<div class="big">${control('rt','dial')}<div>${label('rt')}${value('rt')}${multiplier()}</div></div>
   <div class="knobs">${['pre','buildup','low','high','diffuse'].map(id=>`<div>${label(id)}${control(id,'dial')}${value(id)}</div>`).join('')}</div></section>`;
 }
 return `<section class="controls">${source}${row('rt')}${extend}${['pre','buildup','low','high','diffuse'].map(row).join('')}</section>`;
}
function footer(){
 const meter=(name,level)=>`<div class="meter"><b>${name}</b><div><i style="width:${(60+level)/.6}%"></i></div><span>${number(level)}</span></div>`;
 return `<div class="bottom"><div class="shortcuts">
 <button data-static>Input <b>0 dB</b></button><button data-static>Reverb <b>−12 dB</b></button><button data-static>${icon('mix')} Mix</button></div>
 <button data-action="freeze">${icon('ice')}<span>Freeze tail</span></button><button data-static>${icon('clear')}Clear tail</button></div>
 <div class="foot"><div class="help">${icon('help')}<div aria-live="polite" id="hint"></div></div>
 <div class="meters" aria-label="Illustrative peak levels">${meter('IN',-9.6)}${meter('OUT',-12.3)}
 <div class="scale">${[60,48,36,24,12,6,0].map(n=>`<i style="left:${(60-n)/.6}%">${n?'−'+n:0}</i>`).join('')}<b>dBFS</b></div></div></div>`;
}
function render(){
 document.body.dataset.theme=theme;
 document.querySelectorAll('nav button').forEach(b=>b.setAttribute('aria-pressed',b.dataset.theme===theme));
 plugin.innerHTML=header()+mixer()+navigation()+`<div class="edit">${controls()}<section class="graph"></section></div>`+footer();
 update();help(selected);
}
function help(id){
 selected=id;
 const p=params[id];
 const d=p.options?p.options[p.d]:format(id,p.d);
 $('#hint').innerHTML=`<b>${p.label}</b> ${p.help} <span>Default · ${d}</span>`;
}
function update(){
 const solo=parts.filter(k=>state[k+'Solo']);
 let mask=0;
 parts.forEach((k,i)=>{
   const box=$('[data-part="'+k+'"]'),muted=state[k+'Mute'],off=state[k+'Db']===params[k+'Db'].min;
   const live=!off&&!muted&&(!solo.length||solo.includes(k));
   if(live)mask|=1<<i;
   box.classList.toggle('quiet',!live);
   box.querySelector('.status').textContent=muted?'Muted':off?'Off':!live?'Excluded':solo.length?'Solo':'';
   box.querySelector('[data-action$="Solo"]').disabled=!!muted||off;
 });
 $('#summary').textContent=['All silent','Direct only','Early only','Direct + early','Late only','Direct + late','Early + late','All three'][mask];
 plugin.querySelectorAll('[data-control]').forEach(el=>{
  const id=el.dataset.control, pos=taper(id,state[id]);
  el.style.setProperty('--pos',pos);
  el.setAttribute('aria-valuenow',state[id]);
  el.setAttribute('aria-valuetext',format(id));
 });
 plugin.querySelectorAll('[data-read]').forEach(el=>el.textContent=format(el.dataset.read));
 plugin.querySelectorAll('[data-help]').forEach(el=>el.classList.toggle('modified',state[el.dataset.help]!==params[el.dataset.help].d));
 plugin.querySelectorAll('[data-action]').forEach(el=>{
  const id=el.dataset.action;
  el.setAttribute('aria-pressed',!!state[id]);
  if(el.classList.contains('toggle'))el.querySelector('span').textContent=state.long?'On':'Off';
  if(id==='freeze')el.querySelector('span').textContent=state.freeze?'Tail frozen':'Freeze tail';
 });
 $('#undo').disabled=!undo.length;
 $('.graph').innerHTML=graph();
}

// Illustrations of nominal band targets. No impulse response or audio is sampled.
function graph(){
 const mid=state.rt*(state.long?4:1);
 const times=[mid*state.low,mid,mid*state.high].map(t=>clamp(t,.15,80));
 const end=Math.max(...times),pre=state.pre/1000,build=state.buildup/1000;
 const extent=end+pre+build;
 const step=[.025,.05,.1,.2,.25,.5,1,2,2.5,5,10,15].find(n=>extent/n<7);
 const ticks=Array.from({length:1+Math.floor(extent/step)},(_,i)=>i*step/extent);
 const tickLabel=(t,i)=>number(t*extent)+(i===ticks.length-1?' s':'');
 const at=(t,rt)=>{
  if(t<pre)return 0;
  if(t<pre+build)return Math.sin((t-pre)/build*Math.PI/2);
  const q=(t-pre-build)/rt;
  return q>1?0:(Math.exp(-2.3*q)-Math.exp(-2.3))/(1-Math.exp(-2.3));
 };
 const range=n=>Array.from({length:n},(_,i)=>i);
 const line=(x,y,x1,y1,c='grid')=>`<path class="${c}" d="M${x} ${y}L${x1} ${y1}"/>`;
 const text=(x,y,t,anchor='middle')=>`<text x="${x}" y="${y}" text-anchor="${anchor}">${t}</text>`;
 const path=(d,style)=>`<path d="${d}" style="${style}"/>`;
 const points=(n,point)=>range(n+1).map(i=>point(i/n).map(v=>v.toFixed(2)).join(',')).join(' L');
 const svg=(w,h,body)=>`<svg class="plot" viewBox="0 0 ${w} ${h}" aria-label="Illustrative decay profiles">${body}</svg>`;
 let art='';
 if(theme==='studio'){
  const x=t=>39+t*375,y=db=>12+151*(1-Math.exp(-2.3*db/60))/(1-Math.exp(-2.3));
  art=svg(428,190,`<defs>${times.map((_,i)=>`<linearGradient id="fade${i}" x2="0" y2="1"><stop stop-color="var(--c${i})" stop-opacity=".24"/><stop offset="1" stop-color="var(--c${i})" stop-opacity=".01"/></linearGradient>`).join('')}</defs>`+
   ticks.map((t,i)=>line(x(t),12,x(t),163)+text(x(t),182,tickLabel(t,i))).join('')+
   [0,6,12,24,36,60].map(d=>line(39,y(d),414,y(d))+text(30,y(d)+4,d?'−'+d:'0 dB','end')).join('')+
   times.map((rt,i)=>{
     const start=pre/extent,peak=(pre+build)/extent,finish=(rt+pre+build)/extent;
     const d='M'+points(28,q=>[x(start+(peak-start)*q),163-151*Math.sin(q*Math.PI/2)])+' L'+points(120,q=>[x(peak+q*rt/extent),y(q*60)]);
     return path(d+'Z',`fill:url(#fade${i})`)+path(d,`stroke:var(--c${i});stroke-width:2;fill:none`)+
      `<circle cx="${x(finish)}" cy="163" r="3" fill="var(--c${i})"/>`;
   }).join(''));
 }else if(theme==='spatial'){
  // Three ridges represent bass, mid and treble. Intermediate lines interpolate the targets.
  const x=(t,z)=>32+344*t+84*z,y=(v,z)=>207-z*72-v*116;
  art=svg(480,240,ticks.map(t=>line(x(t,0),207,x(t,1),135)).join('')+
   range(7).map(i=>line(x(0,i/6),y(0,i/6),x(1,i/6),y(0,i/6))).join('')+
   [0,.5,1].map(z=>line(x(0,z),y(0,z),x(0,z),y(1,z),'dashed')).join('')+
   range(45).map(i=>{
     const z=1-i/44,k=z>.5?1:0;
     const rt=times[k]+(times[k+1]-times[k])*(2*z-k);
     const d='M'+points(160,q=>{
       const t=q*extent;
       const a=at(t,rt);
       const texture=.058*Math.sin(52*q+z*7)*Math.sin(35*q-z*10)+.022*Math.sin(123*q-z*5);
       return [x(q,z),y(a*(1+texture*state.diffuse*.01),z)];
     });
     const color=`color-mix(in srgb,var(--c${k+1}) ${(2*z-k)*100}%,var(--c${k}))`;
     return path(d+'Z','fill:#081827;fill-opacity:.52')+path(d,`stroke:${color};stroke-width:${i%22===0?1.9:1};opacity:${i%22===0?1:.59};fill:none`);
   }).join('')+ticks.map((q,i)=>line(x(q,0),210,x(q,0),214)+text(x(q,0),231,tickLabel(q,i))).join('')+
   [0,.5,1].map((z,i)=>text(x(1,z)+7,y(0,z)+3,['LO','MID','HI'][i],'start')).join(''));
 }else{
  art=svg(404,202,ticks.map(t=>line(14+t*372,10,14+t*372,173)).join('')+
   range(7).map(i=>line(14,10+i*27,386,10+i*27)).join('')+
   range(296).map(i=>{
    const q=i/295,x=14+q*372;
    const height=at(q*extent,mid)*69;
    const wave=j=>height*(.32+.63*Math.abs(Math.sin(i*341.17+j)*Math.sin(i*.89+j*.34)));
    return line(x,91-wave(1),x,91+wave(2),'signal');
   }).join('')+
   times.map((rt,i)=>[-1,1].map(dir=>path('M'+points(300,q=>[14+372*q,91+dir*76*at(q*extent,rt)]),`stroke:var(--c${i});stroke-width:1.65;fill:none`)).join('')).join('')+
   ticks.map((t,i)=>text(14+t*372,195,tickLabel(t,i))).join(''));
 }
 return `<div class="graph-head">${icon('curve')}<strong>Decay targets</strong><small>${state.freeze?'Frozen':'RT60 · Manual'}</small></div>
 <div class="screen">${art}</div>
 <div class="legend">${times.map((time,i)=>`<div style="--band:var(--c${i})"><small>${['Bass','Mid','Treble'][i]}</small><strong>${fixed(time)} <i>s</i></strong></div>`).join('')}</div>`;
}
function remember(){
 if(undo.length>=100)undo.shift();
 undo.push({...state});
}
function edit(id,v){
 const p=params[id];
 state[id]=Math.round(clamp(v,p.min,p.max)*100)/100;
 if(p.fader&&state[id]===p.min)state[id.slice(0,-2)+'Solo']=0;
 update();help(id);
}
plugin.addEventListener('click',e=>{
 const b=e.target.closest('button');
 if(!b)return;
 const {action,help:id}=b.dataset;
 if(id)help(id);
 if(b.id==='undo'&&undo.length){state=undo.pop();update();help(selected);}
 if(action){
  remember();state[action]=1-state[action];
  if(action.endsWith('Mute')&&state[action])state[action.replace('Mute','Solo')]=0;
  update();help(action);
 }
 if(b.hasAttribute('data-static'))$('#hint').textContent='This study covers Acoustic / Decay. Try the faders, Mute, Solo, ×4 and underlined labels. Other views are reserved for the selected design.';
});
plugin.addEventListener('pointerdown',e=>{
 const c=e.target.closest('[data-control]');
 if(!c||e.button!==0||dragging)return;
 const id=c.dataset.control;
 c.focus({preventScroll:true});c.setPointerCapture(e.pointerId);
 dragging={id,c,x:e.clientX,y:e.clientY,p:taper(id,state[id]),pointer:e.pointerId,moved:false};
});
plugin.addEventListener('pointermove',e=>{
 if(!dragging||dragging.pointer!==e.pointerId)return;
 const d=dragging,dx=e.clientX-d.x,dy=d.y-e.clientY;
 const delta=d.c.classList.contains('dial')?(dy+dx)/190*980/plugin.getBoundingClientRect().width:dx/d.c.getBoundingClientRect().width;
 if(!delta)return;
 if(!d.moved){remember();d.moved=true;}
 d.p=clamp(d.p+delta*(e.shiftKey?.1:1),0,1);d.x=e.clientX;d.y=e.clientY;
 edit(d.id,taper(d.id,d.p,true));
});
for(const event of ['pointerup','pointercancel','lostpointercapture'])
 plugin.addEventListener(event,e=>{if(dragging?.pointer===e.pointerId)dragging=null;});
plugin.addEventListener('dblclick',e=>{
 const id=e.target.closest('[data-control]')?.dataset.control;
 if(id){remember();edit(id,params[id].d);}
});
function show(name){
 if(dragging)return;
 theme=designs.includes(name)?name:'studio';render();
 if(location.hash!=='#'+theme)location.hash=theme;
}
document.querySelectorAll('nav button').forEach(el=>el.onclick=()=>show(el.dataset.theme));
window.addEventListener('hashchange',()=>{if(location.hash!=='#'+theme)show(location.hash.slice(1));});
window.addEventListener('keydown',e=>{
 if(e.metaKey||e.ctrlKey||e.altKey||dragging)return;
 const id=e.target.dataset?.control;
 const direction={ArrowLeft:-1,ArrowRight:1,ArrowUp:1,ArrowDown:-1}[e.key];
 if(id&&direction){
  const p=params[id];
  const step=p.fader?(e.shiftKey?.1:.5):Math.max(.01,(p.max-p.min)*(e.shiftKey?.001:.01));
  e.preventDefault();if(!e.repeat)remember();edit(id,state[id]+step*direction);
 }else if(['1','2','3'].includes(e.key))show(designs[Number(e.key)-1]);
 else if(direction){e.preventDefault();show(designs[(designs.indexOf(theme)+direction+3)%3]);}
});
$('#reset').onclick=()=>{remember();state={...original};update();help('pre');};
const single=location.search.includes('capture');
function fit(){
 const scale=single||fullSize?1:Math.min(1,(innerWidth-32)/980,(innerHeight-123)/780);
 const zoom=Math.max(.32,scale);
 $('#stage').style.width=980*zoom+'px';$('#stage').style.height=780*zoom+'px';
 plugin.style.transform=`scale(${zoom})`;
 $('#scale').textContent=fullSize?'Fit':'100%';
}
$('#scale').onclick=()=>{fullSize=!fullSize;fit();};
if(single)document.body.classList.add('capture');
window.addEventListener('resize',fit);
show(location.hash.slice(1));fit();
