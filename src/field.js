// Dithered optical ribbon with optional Windows endpoint amplitude. Not a frequency spectrum.
import {iconButton} from './icons.js';
const BAYER=[0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5];
const COLORS=[[21,20,18],[37,32,25],[60,45,29],[97,66,35],[147,98,45],[198,145,70],[236,194,116],[249,228,184]];
const clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
export function fieldParameters(state={}){
  const mode=state.mode==='nc'?'nc':state.mode==='ambient'?'ambient':state.mode==='off'?'off':null;
  const active=Boolean(state.connected&&state.ownerId);
  const ambient=clamp(Number(state.ambient)||0,0,20)/20;
  const bands=Array.isArray(state.bands)&&state.bands.length===6&&state.bands.every(Number.isFinite)?state.bands.map(x=>clamp(x,-10,10)):null;
  return {active,mode,spread:mode==='ambient'?1.12+ambient*.2:mode==='nc'?.86:1.02,energy:active?1:state.connected?.63:.34,ripple:bands?1+bands.reduce((a,b)=>a+Math.abs(b),0)/120:1};
}
export function fieldLabels(state={}){
  const title=state.connected?(state.owner||'No verified source'):'Standby';
  const noise=state.mode==='nc'?'Noise cancellation':state.mode==='ambient'?'Ambient sound':state.mode==='off'?'Noise control off':'Noise mode unread';
  return {title,mode:state.connected?`${noise}${state.pinned===true?' · Locked':''}`:'Control disconnected'};
}
// Draw a dot lattice on black for screen blending over the glass surface.
// Scalar endpoint amplitude changes the envelope. Spatial shape is procedural.
export function paintField(image,t,params,transition=0,peak=null){
 const {width:w,height:h,data}=image;
 const live=typeof peak==='number'&&Number.isFinite(peak);
 const level=live?Math.sqrt(clamp(peak,0,1)):null;
 const activity=live?level:(params.active?.58:.15);
 const brightness=params.energy*(live?.4+.6*level:.75);
 const spacing=Math.max(3,Math.round(w/180));
 for(let i=0;i<data.length;i+=4){data[i]=data[i+1]=data[i+2]=0;data[i+3]=255;}
 for(let x=spacing;x<w-spacing;x+=spacing){
  const u=x/w,edge=Math.pow(Math.sin(Math.PI*u),.63);
  const crest=(.48+.25*Math.sin(u*14-t*.85)+.18*Math.cos(u*25+t*.59)+.09*Math.sin(u*39-t*.31))*edge;
  const mid=h*(.5+(.075+.085*activity)*Math.sin(u*19-t*.72)*edge+.04*Math.sin(u*31+t*.55));
  const spread=h*(.035+activity*.19)*(.32+crest*1.25)*params.spread*params.ripple;
  const halo=Math.max(.02,spread);
  for(let y=spacing;y<h-spacing;y+=spacing){
   const dist=Math.abs(y-mid),fall=Math.exp(-Math.pow(dist/halo,1.6));
   const glint=.79+.21*Math.sin(x*.12+y*.21+t*1.1);
   const sweep=transition*.18*Math.exp(-Math.pow((u-(1-transition))/.12,2));
   const l=clamp((fall*glint*brightness+sweep*fall)*edge,0,1);
   if(l<.055)continue;
   const rr=l>.55?1:0;
   for(let dy=-rr;dy<=rr;dy++)for(let dx=-rr;dx<=rr;dx++){
    if(dx*dx+dy*dy>1)continue;const i=((y+dy)*w+x+dx)*4;
    const v=l*(dx||dy?.47:1);
    data[i]=Math.round(255*v);data[i+1]=Math.round((178+55*l)*v);data[i+2]=Math.round((90+85*l)*v);
   }
  }
 }
 return image;
}
export function mountField({canvas,title,modeLabel,motion,audioToggle,audioLabel,readPeak,stopPeak}){
 const context=canvas.getContext('2d',{alpha:false});const image=context?.createImageData(canvas.width,canvas.height);
 const reduce=matchMedia('(prefers-reduced-motion: reduce)');let enabled=!reduce.matches;
 try{const saved=localStorage.getItem('xmvolta-motion');if(saved!==null)enabled=saved==='on'&&!reduce.matches;}catch{}
 let state={},params=fieldParameters(),frame=0,last=0,phase=0,transition=0,visible=true,inViewport=true,dirty=true;let audioEnabled=true,peak=null,envelope=null,sampling=false,opened=false,generation=0,lastSample=0;try{audioEnabled=localStorage.getItem('xmvolta-audio')!=='off';}catch{}
 const eligible=()=>!!readPeak&&audioEnabled&&enabled&&visible&&inViewport&&!document.hidden&&state.connected&&state.localAudio;
 function audioStatus(){if(audioToggle){const text=audioEnabled?'Disable audio response':'Enable audio response';iconButton(audioToggle,'wave',text);const pressed=String(audioEnabled);if(audioToggle.getAttribute('aria-pressed')!==pressed)audioToggle.setAttribute('aria-pressed',pressed);}if(audioLabel){const text=!enabled?'Motion paused':eligible()?(peak===null?'Windows meter unavailable':'Live Windows level'):'State visualization';if(audioLabel.textContent!==text)audioLabel.textContent=text;}}
 function stopAudio(){if(opened){generation++;opened=false;void stopPeak?.().catch(()=>{});}peak=envelope=null;lastSample=0;audioStatus();}
 function sample(now){if(!eligible()){if(opened||sampling)stopAudio();return;}if(sampling||now-lastSample<100)return;lastSample=now;sampling=true;opened=true;const token=generation;Promise.resolve(readPeak()).then(v=>{if(token===generation&&eligible()){peak=typeof v==='number'&&Number.isFinite(v)?clamp(v,0,1):null;}}).catch(()=>{if(token===generation)peak=null;}).finally(()=>{sampling=false;audioStatus();});}
 function draw(){if(context&&image)context.putImageData(paintField(image,phase,params,transition,envelope),0,0);dirty=false;}
 function stop(){if(frame)cancelAnimationFrame(frame);frame=0;last=0;}
 function tick(now){frame=0;if(!enabled||document.hidden||!visible||!inViewport)return;
  if(!last||now-last>=75){const dt=last?Math.min(.15,(now-last)/1000):.075;last=now;sample(now);envelope=peak===null?null:envelope===null?peak:envelope+(peak-envelope)*(peak>envelope ? .7 : .24);phase+=dt*(1+(envelope??0)*1.3);transition=Math.max(0,transition-dt*1.1);draw();}frame=requestAnimationFrame(tick);
 }
 function sync(){stop();if(!eligible())stopAudio();audioStatus();iconButton(motion,enabled?'pause':'play',enabled?'Pause field motion':'Resume field motion');motion.setAttribute('aria-pressed',String(enabled));if(dirty&&visible&&!document.hidden&&inViewport)draw();if(enabled&&visible&&!document.hidden&&inViewport&&context)frame=requestAnimationFrame(tick);}
 motion.onclick=()=>{enabled=!enabled;if(!enabled){transition=0;dirty=true;}try{localStorage.setItem('xmvolta-motion',enabled?'on':'off');}catch{}sync();};
 if(audioToggle){audioToggle.disabled=!readPeak;audioToggle.onclick=()=>{audioEnabled=!audioEnabled;try{localStorage.setItem('xmvolta-audio',audioEnabled?'on':'off');}catch{}if(!audioEnabled)stopAudio();audioStatus();};}reduce.addEventListener('change',e=>{if(e.matches){enabled=false;transition=0;dirty=true;}sync();});document.addEventListener('visibilitychange',sync);
 if(typeof IntersectionObserver!=='undefined')new IntersectionObserver(entries=>{inViewport=entries[0]?.isIntersecting??true;sync();}).observe(canvas);
 // Tauri may hide the window to tray while the document still reports visible.
 const setVisible=value=>{if(visible!==value){visible=value;sync();}};
 function update(next){const label=fieldLabels(next);if(title.textContent!==label.title)title.textContent=label.title;if(modeLabel.textContent!==label.mode)modeLabel.textContent=label.mode;
  const changed=JSON.stringify(state)!==JSON.stringify(next);if(!changed)return;
  if(enabled&&state.ownerId&&next.ownerId&&state.ownerId!==next.ownerId)transition=1;
  state=next;params=fieldParameters(state);if(!eligible())stopAudio();audioStatus();dirty=true;if(visible&&!document.hidden&&inViewport)draw();
 }
 sync();return {update,setVisible};
}
