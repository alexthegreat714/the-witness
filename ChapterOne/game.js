'use strict';
const $ = id => document.getElementById(id), stage = document.querySelector('main');
let s, audio, gain, last;
const key = 'galilee.witness.1';
const initial = () => ({place:'shore', log:[], thread:false, mended:false, fish:false, delivered:false, drink:false, loaf:false, heard:false, side:'', ending:''});
function save(){try{localStorage.setItem(key,JSON.stringify(s))}catch{}}
function jot(msg){if(!s.log.includes(msg))s.log.push(msg);save()}
function tone(freq,duration=.4){
 if(!audio)return;
 let o=audio.createOscillator(),v=audio.createGain(),t=audio.currentTime;
 o.frequency.value=freq;v.gain.setValueAtTime(.001,t);v.gain.exponentialRampToValueAtTime(.075,t+.03);
 v.gain.exponentialRampToValueAtTime(.0001,t+duration);o.connect(v).connect(gain);o.start();o.stop(t+duration)
}
$('sound').onclick=async()=>{
 if(!audio){
  audio=new AudioContext();gain=audio.createGain();gain.connect(audio.destination);
  const rate=audio.sampleRate,buffer=audio.createBuffer(1,rate*12,rate),wave=buffer.getChannelData(0);
  let smooth=0;
  for(let i=0;i<wave.length;i++){
   smooth=.978*smooth+.022*(Math.random()*2-1);
   wave[i]=smooth*(.25+.12*Math.sin(2*Math.PI*i/(rate*6))+.09*Math.sin(2*Math.PI*i/(rate*4)))
  }
  let surf=audio.createBufferSource();surf.buffer=buffer;surf.loop=true;surf.connect(gain);surf.start();
  tone(220,2);tone(329.63,3)
 }else if(audio.state==='running')await audio.suspend();else await audio.resume();
 $('sound').textContent=audio.state==='running'?'Sound on':'Sound off'
};
$('full').onclick=async()=>{try{if(document.fullscreenElement)await document.exitFullscreen();else await document.documentElement.requestFullscreen()}catch{$('full').hidden=true}};
if(!document.fullscreenEnabled)$('full').hidden=true;
function button(name,fn,parent,css=''){
 const b=document.createElement('button'); b.textContent=name;b.className=css;b.onclick=()=>{tone(293.66);fn()};parent.append(b);return b
}
const locales={hill:'Galilee  ·  First century',shore:'Capernaum  /  Morning',court:'The courtyard  /  Noon',lane:'The lower street  /  Afternoon'};
function show(img,tag,title,body,actions=[],explore=false){
 last=img;
 $('scene').src='art/'+img+'.png';$('where').textContent=locales[img];
 $('targets').replaceChildren();stage.className=explore?'explore':'';
 $('hint').textContent=explore?'Choose a place to look':'';
 $('bag').textContent=s&&explore?[s.thread&&!s.mended?'Twine':'',s.fish&&!s.delivered?'Fish basket':'',s.loaf?'Bread':''].filter(Boolean).join('  •  '):'';
 $('panel').innerHTML='<small>'+tag+'</small>'+(title?'<h2>'+title+'</h2>':'')+(body?'<p>'+body+'</p>':'')+'<div class="actions"></div>';
 actions.forEach(([label,fn],i)=>button(label,fn,$('panel').lastChild,i?'':'primary'));
 $('panel').scrollTop=0;
}
function tell(who,words,next=play,label='Continue'){show(last,who,'',words,[[label,next]])}
function pin(x,y,label,fn){let b=button(label,fn,$('targets'),'pin');b.style.left=x+'%';b.style.top=y+'%'}
function title(){
 $('notes').hidden=true;
 try{s=JSON.parse(localStorage.getItem(key))}catch{s=null}
 show('hill','Chapter I   /   The weight of a net','', '',[[s?'Resume chapter  →':'Begin chapter  →',()=>{if(s){$('notes').hidden=false;play()}else start()}]]);
 $('panel').querySelector('small').insertAdjacentHTML('afterend','<h1><i>The</i>Witness</h1><p>At fifteen, Eli knows every boat on the lake.<br>Today he’ll hear a name he doesn’t know.</p>');
 $('hint').textContent='Capernaum   ·   Sea of Galilee'
}
function start(){
 s=initial();$('notes').hidden=false;jot('Uncle needs his net by sunset. Take the catch to Hannah and bring back our bread.');
 tell('Mother  /  Before sunrise','“Eli, mind the strap on that basket. It took me half the night to mend it. And if Hannah asks where her fish were yesterday, tell her the truth.”',()=>tell('Eli','“We ate them.”',play,'Walk down to the water'),'Answer Mother')
}
function play(){
 save();if(s.ending)return ending();
 if(s.place==='shore'){
  show('shore','I  /  The weight of a net',!s.thread?'Find twine for the torn net.':!s.mended?'Mend the net on the boat.':!s.fish?'Collect Hannah’s fish.':'Take the catch up to the village.','',[],true);
  pin(83,50,'Uncle',()=>{if(s.thread)return tell('Uncle',s.mended?'“Good. That’ll hold through a whole night’s work.”':'“You’ve got the twine. Follow the old knots.”');
   s.thread=true;jot('Uncle gave me a length of flax twine.');tell('Uncle','“Here. Pull the loose ends together, then work across the tear. Those two out there have scarcely touched their nets since morning.”')});
  if(!s.mended)pin(16,56,'Torn net',()=>s.thread?weave():tell('Eli','I could pull the edges together, but I need fresh twine. Uncle always keeps some beside him.'));
  if(!s.fish)pin(49,76,'The catch',()=>{if(!s.mended)return tell('Eli','Uncle held up his end of the bargain. I still owe him a repair.');
   s.fish=true;jot('The fish are packed. The basket strap is holding.');tell('Eli','The fish are still cold. I slip the strap over my shoulder. One silver tail keeps tapping against my knee.')});
  pin(59,31,'Fishermen',()=>{s.heard=true;jot('At the boats I heard that a fever left a woman in Simon’s house.');tell('Two men in the shallows','“She was burning up when I left.”<br>“Simon’s mother-in-law?”<br>“By evening she was up and serving them. They say the teacher took her hand.”')});
  pin(19,23,'Village ↑',()=>{if(!s.fish)return tell('Eli','Mother would send me straight back for the fish.');s.place='court';play()});
 }else if(s.place==='court'){
  show('court','II  /  The exchange',!s.delivered?'Give Hannah the catch.':!s.loaf?'Collect the bread for home.':'Follow the voices into the lane.','',[],true);
  pin(80,38,'Hannah',()=>{if(s.delivered)return tell('Hannah','“Take the bread by the oven. Keep it wrapped.”');
   s.delivered=true;jot('Hannah took the fish. The crowd is gathering around a house near the shore.');
   tell('Hannah','“Yesterday’s fish? Your mother already told me.” She laughs, then nods toward the gate. “They’ve brought another sick man. Four of them carrying him. The lane is so tight they can’t get him through.”',()=>tell('Eli',s.heard?'“Is it the teacher who helped the woman in Simon’s house?”':'“Who are they all coming to see?”',()=>tell('Hannah','“Jesus of Nazareth. Here, take your bread before it burns.”')))});
  pin(17,69,'Water jar',()=>{if(s.drink)return tell('Eli','The dipper is back on the rim. Beyond the gate, feet scrape on stone.');
   s.drink=true;jot('I gave a tired traveler water. His place by the steps is open to me.');tell('Traveler at the gate','I hand him the dipper. He drinks twice before he speaks. “Come stand with my family by the steps if you want a better look.”')});
  if(!s.loaf)pin(85,66,'Bread',()=>{if(!s.delivered)return tell('Eli','First the fish. Then the bread.');s.loaf=true;jot('Two warm loaves for home.');tell('Eli','I fold the warm cloth around two loaves. A shout goes up outside. Even Hannah stops kneading.')});
  pin(38,43,'Gate ↑',()=>{if(!s.loaf)return tell('Eli','I promised to bring home bread.');s.place='lane';play()});
 }else if(s.side)return report();
 else {
  show('lane','III  /  Among the crowd','Where will you stand?','',[],true);
  pin(18,43,'By the teachers',()=>listen('teachers'));pin(51,39,'In the lane',()=>listen('lane'));
  pin(79,48,'With the families',()=>listen('family'));
  if(s.drink)pin(79,22,'The steps',()=>listen('steps'));
 }
}
function weave(){
 show('shore','Mend the net','Join the loose ends.','Choose matching knots in opposite rows. Each pair closes a tear.');
 let grid=document.createElement('div');grid.className='puzzle';$('panel').append(grid);
 let first=null,count=0;
 const tips=['The wet twine tightens.','Someone calls from the shallows.','One last gap.','The tear is closed.'];
 ['◇','○','△','✳','△','✳','○','◇'].forEach((mark,i)=>{
  let b=button(mark,()=>{
   if(!first){first={b,i,mark};b.classList.add('thread');return}
   first.b.classList.remove('thread');
   if(first.mark===mark&&Math.floor(i/4)!==Math.floor(first.i/4)){
    first.b.disabled=b.disabled=true;$('panel').querySelector('p').textContent=tips[count++];tone(330+count*49);
   }else $('panel').querySelector('p').textContent='The knot slips. Try a matching pair, one in each row.';
   first=null;
   if(count===4){s.mended=true;jot('I mended four breaks in Uncle’s net.');tell('Uncle','“Give it a pull.” The knots bite into my fingers. The line holds. “Now get those fish to Hannah.”')}
  },grid);b.setAttribute('aria-label',(i<4?'Upper ':'Lower ')+['diamond','circle','triangle','star'][i<4?i:[2,3,1,0][i-4]])
 })
}
const accounts={
 teachers:['Beside the teachers','A neighbor whispers, “Some Pharisees and teachers of the law are here. They’re troubled by what he said about forgiveness. Who can forgive sins but God?”','A neighbor told me why some teachers questioned Jesus’ authority to forgive sins.'],
 family:['Among the families','A woman clutches her sister’s sleeve. “You see the man with the mat? His friends carried him here. I saw them turn back from the door. There wasn’t room for one more foot.”','A woman told me four friends carried him here and couldn’t get through the door.'],
 lane:['In the lane','“Give him room!” A shoulder presses into mine. The man steps past me on his own feet, a rolled mat against his neck. Dust falls from its edge onto my bread.','I stood close enough to see the dust fall from his mat.'],
 steps:['Above the crowd','The traveler makes space for me. From the steps I can see the gap in the roof, broken reeds and four men looking down. In the lane below, a man carries his own mat away.','From the steps I saw an opening in the roof and the man walking below.']
};
function listen(k){
 s.side=k;const [place,line,note]=accounts[k];jot(note);
 tell(place,line,()=>tell('Eli',k==='teachers'?'I can’t see inside the house. But I can see the man walking away with his mat.':'A boy beside me says some Pharisees are asking how Jesus can forgive sins. I can’t hear the teachers from here. I can see the man walking.',report,'Take the bread home'),'Stay with the crowd')
}
function report(){
 show('hill','At home  /  Mother','“What did you see?”','She sets one loaf aside for tomorrow. “The whole village is talking. Tell me what happened.”',[
 ['Tell her what I saw',()=>finish('seen')],['Pass on what I heard',()=>finish('heard')],['Say I saw the healing',()=>tell('Eli','I stop. I was outside. I saw him walking, but I never saw what happened in the house.',report,'Choose my words again')]
 ])
}
function finish(v){s.ending=v;save();ending()}
function ending(){
 const first=s.ending==='seen'?'“I saw a man carrying his mat. He walked right past us. I didn’t see him stand up.”':s.side==='teachers'?'“A neighbor said some teachers were troubled that Jesus forgave sins. I only heard it from him.”':s.side==='family'?'“A woman told me his friends carried him there. I saw him leave on foot.”':s.side==='steps'?'“They say his friends lowered him through the roof. I saw the opening myself.”':'“A boy told me the teachers were asking who could forgive sins. I was too far away to hear them.”';
 show('hill','Chapter I complete','The walk home',first+'<br><br>'+(s.heard?'I tell her about the woman at Simon’s house, too. ':'')+'Mother passes me half a loaf. “Tomorrow, take the long road. Your cousin’s coming from the toll booth. I want you to walk with him.”',[['Read journal',journal],['Play again',start],['Title',title]]);
 $('hint').textContent='Next chapter  /  At the toll booth'
}
function journal(){
 $('entries').replaceChildren();for(const m of s.log){let p=document.createElement('p');p.textContent=m;$('entries').append(p)}
 $('book').showModal()
}
$('notes').onclick=journal;$('close').onclick=()=>$('book').close();
$('restart').onclick=()=>{if(confirm('Replace this chapter’s progress?')){$('book').close();last='hill';start()}};
document.addEventListener('keydown',e=>{if(e.key.toLowerCase()==='j'&&!$('notes').hidden)$('book').open?$('book').close():journal()});
title();
