// Design model only. A workspace is view state and never enters this object.
const ids=Object.keys(params), faces=['rear','front','right','left','floor','ceiling'];
const defaults=Object.fromEntries(ids.map(id=>[id,params[id].d]));
const examples={
  dialogue:{...defaults,roomMode:1,tailModel:1,wallHF:8,sy:66,ly:43,
    rearMat:4,frontMat:2,rightMat:6,leftMat:6,floorMat:3,ceilingMat:4},
  defaults,
  orbit:{...defaults,hoa:1,memory:90,rt:2.4},
  hybrid:{...defaults,roomMode:1,tailModel:1,upperTime:1.6,lowerTime:.55,
    expansion:30,startAz:-55,startEl:-30,sway:75,swayRate:.12}
};
const decayControls=['tailModel','rt','long','pre','buildup','low','high','diffuse'];
const groups={
  Acoustic:{Decay:decayControls,
    Room:['length','width','heightM','tailModel'],
    Materials:[...faces.flatMap(f=>[f+'Mat',f+'Wall']),'wallHF'],
    Position:['sx','sy','sz','lx','ly','lz'],
    Reflections:['bounces','roomMemory']},
  Creative:{Decay:decayControls,
    Texture:['diffuse','texture','modulation','motion','speed'],
    Tone:['low','high','colour','upper','lower'],
    Evolution:['upperTime','lowerTime','expansion','startAz','startEl','focusTone','sway','swayRate'],
    Space:['bias','azimuth','elevation','height','spread','yaw','pitch','roll']}
};
const routing=['source','hoa','memory','order','norm','size'];
const mix=['trim','mute','wet','silence'];
const parts={direct:'Direct sound',early:'Early reflections',late:'Late reverb'};
const components=ids.filter(id=>params[id].where==='Sound components');
const shared=new Set([...routing,...mix,...components,'roomMode','freeze']);
const creativeIds=ids.filter(id=>params[id].where.startsWith('Creative'));
const clamp=(v,min,max)=>Math.max(min,Math.min(max,v));
const rnd=x=>Math.round(x*100)/100;
const isSpatial=s=>Boolean(s.hoa || s.source===2);
const hasRoom=s=>!isSpatial(s) && s.roomMode===1;
const linked=s=>hasRoom(s) && s.tailModel===1;
const atFloor=(id,value)=>params[id].fader && value===params[id].min;
function available(id,s){
  const r=hasRoom(s);
  return Boolean(({always:true,mono:!isSpatial(s),spatial:isSpatial(s),room:r,
    solo:(id!=='earlySolo'||r)&&!atFloor(id.replace('Solo','Db'),s[id.replace('Solo','Db')])&&!s[id.replace('Solo','Mute')],
    manual:!linked(s),custom:r&&!s[id.replace('Wall','Mat')],early:r&&!s.earlyMute,
    horizontal:Math.abs(s.elevation)<90,motion:s.motion,colour:s.colour,expansion:s.expansion,sway:s.sway})[params[id].rule]);
}
const mods=s=>creativeIds.filter(id=>s[id]!==defaults[id]);
const lines=s=>Math.max(16<<s.size,s.order===4?64:s.order===3?32:16);
const channels=s=>(s.order+2)**2;
const inputNames=['Channel 1','Mono sum (L + R) / 2','Stereo pair ±30°','Ambisonic'];
const inputName=s=>inputNames[s.hoa?3:s.source];
const modelName=s=>params.roomMode.options[Number(hasRoom(s))];
const soloed=s=>Object.keys(parts).filter(k=>s[k+'Solo']&&available(k+'Solo',s));
// Resolve the monitor selection without changing any stored gain or mute.
function monitor(s){
  const room=hasRoom(s),solo=soloed(s);
  const absorbed=room&&estimate(s).silent;
  const status={};
  for(const key of Object.keys(parts)){
    const direct=key==='direct';
    if(!room&&key==='early')status[key]='Unavailable';
    else if(s[key+'Mute'])status[key]='Muted';
    else if(atFloor(key+'Db',s[key+'Db']))status[key]='Off';
    else if(solo.length&&!solo.includes(key))status[key]='Excluded by solo';
    else if(direct&&(s.mute||atFloor('trim',s.trim)))status[key]='Input off';
    else if(!direct&&(s.silence||atFloor('wet',s.wet)))status[key]='Reverb off';
    else if(!direct&&absorbed&&(linked(s)||(key==='early'&&!s.roomMemory)))status[key]='Absorbed';
    else status[key]=solo.length?'Solo':'On';
  }
  const active=Object.keys(parts).filter(k=>['On','Solo'].includes(status[k]));
  const summary=['All silent','Direct only','Early only','Direct + early','Late only','Direct + late','Early + late','All three'];
  const mask=(active.includes('direct')?1:0)+(active.includes('early')?2:0)+(active.includes('late')?4:0);
  return {status,solo,summary:summary[mask]};
}
function nextSetting(s,id,value){
  const next=id==='input'?changeInput(s,value):{...s,[id]:value};
  // Auditions are local to the model. Never let a hidden solo suppress the tail.
  if(hasRoom(s)!==hasRoom(next))for(const k of Object.keys(parts))next[k+'Solo']=0;
  for(const k of Object.keys(parts))if(!available(k+'Solo',next))next[k+'Solo']=0;
  return next;
}
const coeff=(s,f)=>Object.values(materials)[s[f+'Mat']].length?
  Object.values(materials)[s[f+'Mat']]:Array(3).fill(s[f+'Wall']/100);
function estimate(s){
  // Mirrors acoustic/Materials.h. The wireframe never synthesizes a response.
  const dims=[s.length,s.width,s.heightM],volume=dims.reduce((a,b)=>a*b);
  const point=p=>dims.map((d,i)=>clamp(d*s[p+'xyz'[i]]/100,.05,d-.05));
  const src=point('s'),ear=point('l');
  const distance=Math.hypot(...src.map((x,i)=>x-ear[i]));
  let area=0,extra=Infinity;
  const energy=[0,0,0];
  faces.forEach((f,i)=>{
    const axis=i>>1,face=volume/dims[axis],wall=i%2?dims[axis]:0;
    area+=face;
    const a=coeff(s,f);
    a.forEach((v,j)=>energy[j]+=face*(1-v));
    if(a[1]<1)extra=Math.min(extra,4*(src[axis]-wall)*(ear[axis]-wall));
  });
  const path=4*volume/area,silent=energy[1]===0;
  const first=silent?0:1000*(Math.sqrt(distance**2+extra)-distance)/343;
  energy[2]*=(1-s.wallHF/100)**2*Math.exp(-.006*path);
  const manual=s.rt*(s.long?4:1);
  const bands=linked(s)?energy.map(v=>clamp(-.161*volume/(area*Math.log(clamp(v/area,1e-12,1-1e-12))),.15,20)):
    [manual*s.low,manual,manual*s.high].map(x=>clamp(x,.15,80));
  return {bands,distance,src,ear,dims,volume,silent,first,
    pre:linked(s)?clamp(first+500*path/343-19,0,700):s.pre,
    buildup:linked(s)?1000*path/343:s.buildup};
}
// A/B compares sound design while routing, monitoring and safety controls remain common.
function snapshot(s){return Object.fromEntries(ids.filter(id=>!shared.has(id)).map(id=>[id,s[id]]))}
function changeInput(s,index){
  if(index===3)return {...s,hoa:1};
  return {...s,hoa:0,source:index};
}
const tailPresets={
  'Neutral Test':{rt:2,pre:0,low:1,high:1,diffuse:0,motion:0,size:0},
  'Surround Hall':{rt:1.9,pre:18,low:1.1,high:.65,diffuse:100,motion:15,size:1},
  'Suspended Field':{rt:7.5,pre:45,low:1,high:.8,diffuse:100,motion:40,size:2,long:1,buildup:210,texture:32,modulation:18}
};
function applyTail(name){return {speed:.15,freeze:0,long:0,buildup:0,texture:0,modulation:0,...tailPresets[name]}}
function treatment(name){
  return Object.fromEntries([...faces.map(f=>[f+'Mat',0]),...[...faces.map(f=>f+'Wall'),'wallHF'].map(id=>
    [id,name==='Mixed'?defaults[id]:name==='Reflective'?8:80])]);
}
