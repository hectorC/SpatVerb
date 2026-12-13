// Exercised in a disposable headless review page by tools/check_visual.py.
try {
 function check(ok,why){if(!ok)throw Error(theme+' '+why);}
 const click=selector=>$(selector).click();
 const values=()=>[...plugin.querySelectorAll('[data-control]')].map(e=>e.dataset.control+'='+e.getAttribute('aria-valuenow')).sort().join();
 const initial=values();
 function layout(){
  const r=plugin.getBoundingClientRect();
  for(const el of plugin.querySelectorAll('button,output,.help,.meter,.legend,.plot,[data-control]')){
   const b=el.getBoundingClientRect();
   check(b.width>0&&b.height>0&&b.top>=r.top-1&&b.left>=r.left-1&&b.right<=r.right+1&&b.bottom<=r.bottom+1,
    'out of bounds '+(el.dataset.control||el.innerText||el.className));
  }
  check(!/NaN|undefined|Infinity/.test($('.graph').innerHTML),'invalid plot');
  check($('.help').offsetHeight<=$('.foot').offsetHeight,'help overflow');
 }
 check(initial.split(',').length===9,'missing controls');
 for(const design of designs){
  click('nav [data-theme="'+design+'"]');
  check(theme===design && values()===initial,'inconsistent values');
  check([...plugin.querySelectorAll('.legend strong')].map(e=>e.textContent).join()==='3.00 s,2.40 s,1.20 s','decay targets');
  layout();
  for(const label of plugin.querySelectorAll('[data-help]')){
   label.click();
   check($('#hint').textContent.includes(params[label.dataset.help].help),'missing help');
   check($('.help').offsetHeight<=$('.foot').offsetHeight,'help overflow '+label.dataset.help);
  }
  click('[data-action="directSolo"]');check($('#summary').textContent==='Direct only','solo');
  click('[data-action="directMute"]');check(!state.directSolo && $('#summary').textContent==='Early + late','mute');
  click('[data-action="long"]');check($('.legend').textContent.includes('9.60'),'multiplier');
  click('[data-action="freeze"]');check($('.graph-head').textContent.includes('Frozen'),'freeze');
  click('#reset');
  for(const id of ['rt','pre','buildup','low','high','diffuse','directDb','earlyDb','lateDb']){
   for(const value of [params[id].min,original[id],params[id].max])
     check(Math.abs(taper(id,taper(id,value),true)-value)<.001,'range '+id);
  }
  edit('rt',20);click('[data-action="long"]');edit('buildup',500);edit('pre',250);layout();
  click('#reset');
 }
 const rt=$('[data-control=rt]');
 rt.dispatchEvent(new KeyboardEvent('keydown',{key:'ArrowRight',bubbles:true}));
 check(state.rt>2.4,'keyboard adjustment');
 const edited=values();
 for(const design of designs){
  click('nav [data-theme="'+design+'"]');check(values()===edited,'edit was lost');
 }
 click('#undo');check(values()===initial,'undo');
 document.title='PASS 3 visual concepts';
}catch(e){document.title='FAIL '+e.message;}
