const modes=[
 ['Room reflections','Try percussion or speech. The source is above and to your left. Listen for changes in the apparent position and width of the first reflections.',['room1','room3','room5']],
 ['Moving Ambisonics','Try a sustained note. The source circles left from the front every four seconds, rising and falling along the way. Listen for how closely the reverb follows.',['orbit2','orbit3','orbit4']],
 ['Stereo input','The same signal pans between left and right. Compare taking only the left channel, folding both to mono and keeping the pair as two spatial sources.',['left','fold','pair']]
];
const names={
 room1:['First order','4 channels'],
 room3:['Third order','16 channels'],
 room5:['Fifth order','36 channels'],
 orbit2:['Second order','9 channels'],
 orbit3:['Third order','16 channels'],
 orbit4:['Fourth order','25 channels'],
 left:['Channel 1','Left only'],
 fold:['Mono sum','(L + R) / 2'],
 pair:['Stereo pair','Left and right at ±30°']
};
const band=$('channels');
for(let n=0;n<36;n++) band.append(document.createElement('i'));
let previous='';
function showField(){
 const key=order[selected];
 $('field').hidden=hidden;
 if(hidden||key===previous)return;
 previous=key;
 const n=Number(key.slice(-1))||3,k=(n+1)**2;
 $('channelText').textContent='ACN 0–'+(k-1)+'  ·  '+k+' channels';
 $('signal').textContent=[ 'Mono → Room Send','Ambisonics → Ambisonics',names[key][0]+' → Shared return' ][test];
 [...band.children].forEach((bar,i)=>bar.classList.toggle('active',i<k))
}
