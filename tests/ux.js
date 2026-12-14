// Runs against a disposable copy of the local review page. No DAW is needed.
try {
    function check(ok,why){if(!ok)throw Error(why)}
    function click(selector){
        const node=document.querySelector(selector);
        check(node&&!node.disabled,selector);
        node.click();
    }
    function edit(key,v){
        const node=key==='example'?$('example'):(dialog.open?dialog:document.querySelector('main'))
            .querySelector('select[data-id="'+key+'"],input[type=number][data-id="'+key+'"]');
        check(node&&!node.disabled,key);
        node.value=v;
        node.dispatchEvent(new Event('change',{bubbles:true}));
    }
    const tabTo=t=>click('[data-tab="'+t+'"]');
    const switchTo=v=>click('[data-view="'+v+'"]');
    const press=id=>click('button[data-id="'+id+'"]');
    function noWarning(why){check(!$('notice').textContent.trim(),why)}
    const geometry=()=>['#edit','[data-id=earlySolo]','[data-id=freeze]'].map(sel=>{
        const {x,y}=document.querySelector(sel).getBoundingClientRect();
        return [x,y];
    }).flat().join(',');
    function verifyHelpTriggers(scope){
        for(const control of scope.querySelectorAll('[data-help],[data-id]')){
            check(!control.closest('[title]'),'Unexpected parameter tooltip on '+(control.dataset.help||control.dataset.id));
            if(control.dataset.help){
                const style=getComputedStyle(control);
                check(style.cursor==='help'&&style.textDecorationLine.includes('underline'),'Missing help cue on '+control.dataset.help);
            }
        }
    }
    function verifyPanelHelp(){
        verifyHelpTriggers(document);
        const detail=$('detail'),foot=$('panelFeedback'),mainText=$('feedback').textContent;
        check(!foot.hidden&&!foot.textContent,'Reserve empty panel help');
        detail.scrollTop=detail.scrollHeight;
        const positions=()=>[dialog.offsetTop,dialog.offsetHeight,detail.scrollTop,
            detail.querySelector('.help').getBoundingClientRect().top,foot.getBoundingClientRect().top].join();
        const start=positions();
        for(const label of detail.querySelectorAll('[data-help]')){
            label.click();
            check(foot.textContent.startsWith(params[label.dataset.help].help+' Default · '),'Panel help content');
            check(positions()===start&&foot.scrollHeight<=foot.clientHeight,'Panel help moved controls or overflowed');
            check(foot.getBoundingClientRect().top>=detail.getBoundingClientRect().bottom,'Help below scrolling controls');
            check($('feedback').textContent===mainText,'Panel help replaced main help');
        }
    }
    function verifyVisibleControls(){
        check(!document.querySelector('[data-action=details]'),'Unexpected visibility toggle');
        for(const id of activeTab()){
            const node=$('edit').querySelector('[data-id="'+id+'"]');
            check(node&&node.getClientRects().length&&node.disabled===!available(id,s),'Visibility and availability of '+id);
        }
    }
    function verifyDiffuseTabs(){
        verifyVisibleControls();
        const tabs=[...$('tabs').querySelectorAll('button')];
        check(tabs.map(b=>b.dataset.tab).join(',')==='Decay,Room,Materials,Position,Reflections','Acoustic tab order');
        check(!hasRoom(s)&&tab==='Decay'&&!tabs[0].disabled&&tabs[0].getAttribute('aria-pressed')==='true','Select Decay');
        check(tabs.slice(1).every(b=>b.disabled&&b.getAttribute('aria-pressed')==='false'),'Disable room tabs');
        check($('edit').querySelector('[data-id=rt]:enabled')&&!$('map'),'Manual decay replaces the room');
    }
    check(JSON.stringify(s)===JSON.stringify(defaults)&&!undo.length,'Start from factory defaults');
    verifyDiffuseTabs();
    const decayContent=()=>$('edit').innerHTML+$('insight').innerHTML;
    const manualDecay=decayContent();
    switchTo('Creative');
    check([...$('tabs').children].map(b=>b.dataset.tab).join(',')==='Decay,Texture,Tone,Space,Evolution','Creative tab order');
    check(tab==='Decay'&&decayContent()===manualDecay,'Identical manual Decay on first visit');
    switchTo('Acoustic');
    click('[data-help=pre]');
    check($('feedback').textContent.includes('19 ms')&&$('feedback').querySelector('.helpDefault').textContent==='Default · 0 ms','Pre-delay timing and default');
    click('[data-panel=index]');click('#hits [data-jump=sx]');
    verifyDiffuseTabs();
    check(document.activeElement.dataset.id==='roomMode'&&!undo.length,'Room search points to model without editing it');
    for(const section of ['Room','Materials','Position','Reflections']){
        edit('roomMode',1);
        check(!$('tabs').querySelector(':disabled'),'Room tabs restored');
        tabTo(section);
        if(section==='Position')edit('sx',71);
        edit('roomMode',0);
        verifyDiffuseTabs();
    }
    edit('roomMode',1);tabTo('Position');
    check(s.sx===71,'Position preserved across model changes');
    switchTo('Creative');tabTo('Tone');edit('roomMode',0);
    check(tab==='Tone'&&!$('tabs').querySelector(':disabled'),'Creative tabs work in Diffuse Field');
    switchTo('Acoustic');verifyDiffuseTabs();
    edit('example','dialogue');
    verifyVisibleControls();
    const physicalDecay=decayContent();
    check(linked(s)&&tab==='Decay','Room example opens on Physical decay');
    switchTo('Creative');
    check(tab==='Decay'&&decayContent()===physicalDecay,'Identical Physical decay on first visit');
    edit('diffuse',72);tabTo('Texture');
    check(document.querySelector('[data-id=diffuse]').value==='72','Shared Texture shortcut');
    edit('texture',35);click('#mods');click('[data-reset=creative]');
    check(s.diffuse===72&&s.texture===defaults.texture,'Creative reset preserves shared Diffusion');
    click('[data-panel=index]');click('#hits [data-jump=diffuse]');
    check(view==='Creative'&&tab==='Decay','Find Diffusion in current workspace');
    switchTo('Acoustic');
    check(tab==='Decay'&&document.querySelector('[data-id=diffuse]').value==='72','Creative diffusion reaches Acoustic');
    edit('diffuse',100);switchTo('Creative');
    check(decayContent()===physicalDecay,'Acoustic diffusion reaches Creative');
    switchTo('Acoustic');tabTo('Room');
    verifyHelpTriggers(document);
    const layout=geometry();
    const mainHeight=document.querySelector('main').offsetHeight;
    click('[data-help=length]');
    check($('feedback').textContent.includes(params.length.help)&&document.querySelector('main').offsetHeight===mainHeight,'Main help area');
    click('[data-panel=mix]');verifyPanelHelp();
    click('#detail [data-panel=routing]');verifyPanelHelp();
    check(dialog.querySelector('[data-id=size]:enabled')&&dialog.querySelector('[data-id=memory]:disabled'),'Routing controls on mono input');
    click('#close');
    press('freeze');
    check(document.querySelector('[data-id=freeze][aria-pressed=true]').textContent==='Tail frozen','Freeze feedback');
    noWarning('Freeze warning');
    check(geometry()===layout,'Freeze moved controls');
    press('freeze');
    press('earlyMute');noWarning('Component mute warning');
    check(geometry()===layout,'Mute moved controls');
    press('earlyMute');press('earlySolo');noWarning('Solo warning');
    check(geometry()===layout,'Solo moved controls');
    click('#route [data-action=clearSolo]');
    click('[data-panel=mix]');press('mute');press('silence');click('#close');
    noWarning('Master mute warning');
    check(document.querySelectorAll('#bottom .muted').length===2&&geometry()===layout,'Master mute feedback');
    press('earlySolo');
    check(!$('notice').querySelector('[data-panel]'),'Generic shortcuts in warning');
    click('#notice [data-jump=silence]');
    check(document.activeElement.dataset.id==='silence','Reveal conflicting reverb mute');
    press('silence');press('mute');click('#close');noWarning('Resolved solo conflict');
    click('[data-action=clearSolo]');
    tabTo('Materials');
    for(const f of faces){edit(f+'Mat',0);edit(f+'Wall',100)}
    tabTo('Room');click('#notice [data-jump=rearMat]');
    check(tab==='Materials'&&document.activeElement.dataset.id==='rearMat','Review absorbing surfaces');
    edit('directDb',-12);noWarning('Direct still audible');
    edit('example','dialogue');
    const before=JSON.stringify(s),undoCount=undo.length;
    const target=estimate(s).bands[1];
    check(Math.abs(target-.881755)<.00001,'Material model');
    for(const ws of ['Creative','Acoustic']) {
        switchTo(ws);
        for(const t of Object.keys(groups[ws])){tabTo(t);verifyVisibleControls()}
    }
    check(before===JSON.stringify(s)&&undo.length===undoCount,'Navigation changed parameter state');
    tabTo('Materials');edit('leftMat',4);edit('rightMat',4);
    check(estimate(s).bands[1]>2.69,'Curtains to plaster');
    tabTo('Position');
    const dist=estimate(s).distance,rt0=estimate(s).bands[1];
    edit('sy',90);
    check(estimate(s).distance>dist&&estimate(s).bands[1]===rt0,'Position and RT');
    click('[data-action="axis"]');
    const marker=document.querySelector('[data-marker=s]');
    const pt=new DOMPoint(180,108).matrixTransform($('map').getScreenCTM());
    marker.dispatchEvent(new PointerEvent('pointerdown',{bubbles:true}));
    window.dispatchEvent(new PointerEvent('pointermove',{clientX:pt.x,clientY:pt.y}));
    window.dispatchEvent(new PointerEvent('pointerup'));
    check(s.sy===90&&Math.abs(s.sz-50)<1&&Math.abs(s.sx-50)<1,'Source drag in elevation');
    switchTo('Creative');
    check(tab==='Evolution','Remember last Creative section');
    const creativeLayout=geometry();
    press('freeze');noWarning('Creative freeze warning');
    check(geometry()===creativeLayout,'Creative freeze moved controls');
    press('freeze');
    tabTo('Decay');
    edit('tailModel',0);verifyVisibleControls();
    check(!linked(s),'Manual link');
    edit('rt',10);click('[data-id=long]');
    check(estimate(s).bands[1]===40,'Long manual decay');
    const extendedDecay=decayContent();
    switchTo('Acoustic');
    check(tab==='Position','Remember Position after Creative decay edits');
    tabTo('Decay');
    check(decayContent()===extendedDecay,'Shared extended decay and preview');
    tabTo('Position');switchTo('Creative');
    check(tab==='Decay','Creative remembers Decay');
    tabTo('Evolution');
    check(!available('startAz',s)&&!available('swayRate',s),'Evolution dependencies');
    edit('upperTime',1.5);edit('sway',40);edit('expansion',50);
    check($('insight').textContent.includes('Expansion · 30.00 s'),'Expansion follows the longer extended decay');
    verifyVisibleControls();
    check(available('startAz',s)&&available('swayRate',s),'Evolution availability');
    switchTo('Acoustic');
    check(tab==='Position','Remember last Acoustic section');
    check(s.upperTime===1.5&&mods(s).length>=3,'Retained Creative changes');
    click('#mods');click('[data-reset=creative]');
    check(s.upperTime===1&&s.rt===10&&s.leftMat===4&&mods(s).length===0,'Reset scope');
    click('#undo');check(s.upperTime===1.5,'Undo reset');
    click('[data-panel=routing]');edit('input',3);edit('order',4);
    verifyPanelHelp();
    verifyDiffuseTabs();
    check(!hasRoom(s)&&s.roomMode===1&&lines(s)===64&&channels(s)===36,'Spatial bypass');
    noWarning('Spatial input or network warning');
    check($('route').textContent.includes('Fixed by input')&&document.querySelector('[data-id=roomMode]').disabled,'Model explanation');
    check($('networkTarget').textContent.includes('64 lines (automatically raised from 32 for order 5)'),'Network explanation');
    edit('input',0);click('#close');tabTo('Position');click('[data-panel=routing]');
    edit('input',2);check(!hasRoom(s)&&!s.hoa,'Stereo');verifyDiffuseTabs();
    edit('input',0);check(hasRoom(s)&&s.leftMat===4,'Restore mono room');
    click('#close');
    const summary=()=>monitor(s).summary;
    check(summary()==='Early + late'&&!s.directMute&&s.directDb===-60&&!available('directSolo',s),'Direct fader starts at silence');
    check(!/Room Send|Room Insert|Shared return|From room/i.test(document.body.innerText),'Legacy vocabulary');
    const oldLate=s.lateDb,oldWet=s.wet;
    edit('directDb',-9);edit('earlyDb',-8);
    check(summary()==='All three'&&s.lateDb===oldLate&&s.wet===oldWet,'Independent gains');
    press('earlySolo');check(summary()==='Early only','Solo early');
    press('lateSolo');check(summary()==='Early + late','Combined solos');
    press('earlyMute');check(summary()==='Late only'&&!s.earlySolo,'Mute cancels own solo');
    click('[data-action=clearSolo]');press('earlyMute');
    press('directSolo');check(summary()==='Direct only','Solo direct');
    switchTo('Creative');switchTo('Acoustic');
    check(summary()==='Direct only','Workspace preserved solo');
    edit('roomMode',0);
    check(!hasRoom(s)&&summary()==='Direct + late'&&!s.directSolo,'Diffuse Field clears solos and keeps direct sound');
    check(document.querySelector('[data-id=directDb]:enabled')&&!document.querySelector('[data-id=earlyDb]'),'Only early reflections require a room');
    const slider=document.querySelector('input[type=range][data-id=lateDb]');
    slider.value=-4;
    slider.dispatchEvent(new Event('input',{bubbles:true}));
    check(slider.isConnected&&s.lateDb===-4,'Gain slider survives drag');
    slider.dispatchEvent(new Event('change',{bubbles:true}));
    press('directSolo');check(summary()==='Direct only','Diffuse direct solo');
    press('lateSolo');check(summary()==='Direct + late','Diffuse combined solos');
    press('directMute');check(!s.directSolo&&summary()==='Late only','Diffuse mute cancels direct solo');
    press('lateMute');check(summary()==='All silent','Diffuse mute');noWarning('Intentional diffuse mute');
    press('lateMute');press('directMute');edit('roomMode',1);
    check(s.directDb===-9&&s.earlyDb===-8&&s.lateDb===-4&&summary()==='All three','Model preserves gains');
    click('[data-panel=mix]');press('silence');check(summary()==='Direct only','Master reverb mute');
    press('silence');click('#close');
    tabTo('Room');edit('tailModel',1);
    check(linked(s)&&s.rt===10,'Physical preserves manual settings');
    press('earlySolo');
    click('[data-panel=routing]');edit('input',3);
    check(!linked(s)&&summary()==='Direct + late'&&!s.earlySolo,'Spatial mode ignores saved room');
    edit('input',0);click('#close');
    check(linked(s)&&summary()==='All three','Spatial override restores room');
    edit('tailModel',0);
    check(estimate(s).bands[1]===40,'Manual timing restored');
    click('[data-bank=B]');check(s.upperTime===1&&s.directDb===-9&&s.order===4,'Shared routing in B');
    click('[data-bank=A]');check(s.upperTime===1.5,'Recall A');
    click('#copy');click('[data-bank=B]');check(s.upperTime===1.5,'Copy A to B');
    click('[data-panel=index]');check($('hits').children.length===76,'Search coverage');
    check($('panelFeedback').hidden,'No help margin in search');
    $('query').value='Network';$('query').dispatchEvent(new Event('input',{bubbles:true}));
    click('#hits [data-jump=size]');check(document.activeElement.dataset.id==='size','Focus preferred network');
    click('#close');
    // Verify every proposed control with its dependencies enabled.
    for(const id of ids){
        s={...defaults,roomMode:1,directMute:0,directDb:-6,bias:50,colour:1,sway:30,expansion:1,hoa:id==='memory'?1:0};
        go(id);
        const scope=dialog.open?dialog:document.querySelector('main');
        verifyHelpTriggers(scope);
        const target=['hoa','source'].includes(id)?'input':id;
        check(scope.querySelector('[data-id="'+target+'"]:not(:disabled)'),'Unreachable '+id);
    }
    closePanel();
    edit('example','dialogue');
    function checkFloor(id){
        edit(id,-60);
        const box=document.querySelector('input[type=number][data-id="'+id+'"]');
        check(box.value===''&&box.placeholder==='−∞'&&valueOf(id)==='−∞ dB','Silent value for '+id);
        edit(id,-59.99);
        check(valueOf(id)==='-59.99 dB','First finite step for '+id);
        edit(id,-60);
    }
    for(const part of ['direct','early','late']){
        checkFloor(part+'Db');
        check(!available(part+'Solo',s)&&monitor(s).status[part]==='Off','Silent component '+part);
    }
    check(summary()==='All silent','All component gains down');
    click('[data-panel=mix]');
    checkFloor('trim');checkFloor('wet');
    check([...$('bottom').querySelectorAll('.gain b')].every(b=>b.textContent==='−∞ dB'),'Mix shortcuts');
    click('#close');
    edit('example','defaults');
    check(JSON.stringify(s)===JSON.stringify(defaults),'Factory defaults');
    verifyDiffuseTabs();
    edit('example','orbit');check(!hasRoom(s)&&isSpatial(s),'Ambisonic example');
    edit('example','hybrid');check(linked(s)&&mods(s).length===7,'Hybrid example');
    document.title='PASS 76 design controls';
} catch(error) {document.title='FAIL '+error.message}
