const modes=[
 ['Room size','Try percussion. The source stays 2 m away and every surface absorbs 14%. Listen for the change in timing and the length of the ring.',['small','middle','large']],
 ['Materials','Same 12 × 9 × 5 m room. Switch from plaster to side curtains, then to panels and carpet. Try speech with the dry signal on.',['hard','draped','studio']],
 ['Early and late','The room with curtains, split into two parts. Compare the first reflections with the diffuse tail, then listen for the transition in the full return. Each take is level matched.',['early','late','draped']],
 ['Manual control','The first two takes have different early reflections and the same manual tail. The third uses the large room to set the tail. Try Jump to tail.',['manualSmall','manualLarge','large']]
];
const names={
 small:['Small','6 × 5 × 3 m'],
 middle:['Medium','12 × 9 × 5 m'],
 large:['Large','24 × 18 × 10 m · linked'],
 hard:['Reflective','Plaster · glass · wood'],
 draped:['Curtains','Both side walls'],
 studio:['Treated','Panels · glass · carpet'],
 early:['Early only','Curtains · reflections'],
 late:['Late only','Curtains · diffuse tail'],
 manualSmall:['Small · manual','6 × 5 × 3 m'],
 manualLarge:['Large · manual','24 × 18 × 10 m']
};
const estimates=%ROOMS%;
let lastKey='';
function showField(){
 const panel=$('field'),key=order[selected];
 panel.hidden=hidden;
 if(hidden||lastKey===key)return;
 lastKey=key;
 const active=key!=='early';
 $('decayTitle').textContent=active?'Target RT60':'Early reflections only';
 $('decayBands').hidden=!active;
 estimates[key].bands.forEach((seconds,i)=>{
  $('band'+i).textContent=seconds.toFixed(2)+' s';
  $('bar'+i).style.width=Math.min(seconds/3,1)*100+'%';
 });
}
