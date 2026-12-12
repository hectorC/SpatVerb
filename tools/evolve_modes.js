const modes=[
 ['Vertical decay','Listen for the tail settling above or below you after each hit. Try Jump to tail with piano or speech.',['reference','above','below']],
 ['Expansion','Both focused takes begin 65° to your left. Does each attack open out smoothly, even when the previous note is still ringing?',['reference','quick','slow']],
 ['Focus tone','Try percussion. Listen for which part starts on your left and which part surrounds you from the beginning.',['slow','bass','air']],
 ['Motion','Try the drone. Compare a fixed starting direction, a slow horizontal swing and a tail that rises from the lower right.',['slow','sway','arc']]
];
const names={
 reference:['Reference','0.6 · full field'],
 above:['Longer above','Upper 1.6× · lower 0.55×'],
 below:['Longer below','Upper 0.55× · lower 1.6×'],
 quick:['Quick expansion','0.28 s · left'],
 slow:['Slow expansion','1.60 s · left'],
 bass:['Focus low tones','1.60 s · left'],
 air:['Focus high tones','1.60 s · left'],
 sway:['Sway','±90° · 0.17 Hz'],
 arc:['Rising arc','1.10 s · ±75° · 0.12 Hz']
};
const fields=%MAPS%,canvas=$('panorama'),screen=canvas.getContext('2d');
const temp=document.createElement('canvas');temp.width=49;temp.height=25;
const brush=temp.getContext('2d'),pixels=brush.createImageData(49,25);
let lastKey='';
function showField(v){
 const panel=$('field');
 panel.hidden=hidden||!$('show').checked;
 $('showMap').hidden=hidden;
 if(panel.hidden)return;
 const take=order[selected],row=fields[clip],index=Math.min(Math.floor(v*20),clips[clip][1]*20-1);
 const key=clip+':'+take+':'+index;
 if(lastKey===key)return;
 lastKey=key;
 if(!row[take].decoded)row[take]={decoded:atob(row[take])};
 const data=row[take].decoded;
 for(let i=0;i<1225;i++){
  const a=data.charCodeAt(index*1225+i)/255;
  const bright=a**3;
  pixels.data.set([13+20*a+158*bright,28+57*a+158*bright,40+80*a+78*bright,255],i*4)
 }
 brush.putImageData(pixels,0,0);
 screen.imageSmoothingEnabled=true;screen.imageSmoothingQuality='high';
 screen.drawImage(temp,0,0,canvas.width,canvas.height);
 screen.strokeStyle='#cfebff50';screen.lineWidth=1.7;
 screen.beginPath();
 for(let x of [400,800,1200]){screen.moveTo(x,0);screen.lineTo(x,240)}
 screen.moveTo(0,120);screen.lineTo(1600,120);screen.stroke()
}
