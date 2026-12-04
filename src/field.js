// Procedural listening-state artwork with optional Windows endpoint amplitude.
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
// A tilted, rippled annulus. Ordered dithering is calculated in physical pixel space.
export function paintField(image,t,params,transition=0,peak=null){
 const {width:w,height:h,data}=image;const {spread,ripple}=params;const pulse=peak===null?0:Math.sqrt(clamp(peak,0,1));const energy=params.energy*(peak===null?1:.79+.49*pulse);
 const angle=-.19;const ca=Math.cos(angle),sa=Math.sin(angle);
 const wave=t*.9;const shift=transition*.055;
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
  const u=(x-w*.5)/(w*.5),v=(y-h*.5)/(h*.5);const xx=u*ca-v*sa,yy=u*sa+v*ca;
  const ax=xx/(.69*spread),ay=yy/(.62*spread);const a=Math.atan2(ay,ax),r=Math.sqrt(ax*ax+ay*ay);
  const deformation=.075*Math.sin(a*4+wave)*ripple+.042*Math.cos(a*7-wave*.7)+.026*Math.sin(a*13+wave*.6);
  const rr=r-1-deformation-shift-.065*pulse*(.65+.35*Math.sin(a*5+wave));
  const ribbon=Math.exp(-Math.pow(rr/.205,2));
  const folds=.5+.5*Math.sin(rr*57+a*3+wave*1.25+2*Math.sin(a*5-wave));
  const strands=Math.pow(.5+.5*Math.cos(a*43+rr*29+2*Math.sin(a*6+wave)),4);
  const shade=.68+.23*Math.cos(a-1.9)+.12*Math.cos(a*2+wave*.25);
  const halo=.17*Math.exp(-Math.pow(rr/.48,2));
  const inner=.10*Math.exp(-Math.pow((r-.61)/.09,2))*(.5+.5*Math.sin(a*11+wave));
  const sweep=transition*.26*Math.exp(-Math.pow((xx-(1-transition*2))/.22,2))*ribbon;
  let lum=(halo+ribbon*(.21+.62*folds+.20*strands)*shade+inner+sweep)*energy;
  lum*=Math.max(0,1-Math.pow(Math.abs(u),8)*.55-Math.pow(Math.abs(v),8)*.5);
  const q=clamp(lum*8.4+(BAYER[(y&3)*4+(x&3)]+.5)/16-.5,0,7);
  const c=COLORS[Math.round(q)],i=(y*w+x)*4;data[i]=c[0];data[i+1]=c[1];data[i+2]=c[2];data[i+3]=255;
 }
 return image;
}
export function mountField({canvas,title,modeLabel,motion,audioToggle,audioLabel,readPeak,stopPeak}){
 const context=canvas.getContext('2d',{alpha:false});const image=context?.createImageData(canvas.width,canvas.height);
 const reduce=matchMedia('(prefers-reduced-motion: reduce)');let enabled=!reduce.matches;
 try{const saved=localStorage.getItem('xmvolta-motion');if(saved!==null)enabled=saved==='on'&&!reduce.matches;}catch{}
 let state={},params=fieldParameters(),frame=0,last=0,phase=0,transition=0,visible=true,inViewport=true,dirty=true;let audioEnabled=true,peak=null,envelope=null,sampling=false,opened=false,generation=0,lastSample=0;try{audioEnabled=localStorage.getItem('xmvolta-audio')!=='off';}catch{}
 const eligible=()=>!!readPeak&&audioEnabled&&enabled&&visible&&inViewport&&!document.hidden&&state.connected&&state.localAudio;
 function audioStatus(){if(audioToggle){const text=audioEnabled?'Audio on':'Audio off';if(audioToggle.textContent!==text)audioToggle.textContent=text;const pressed=String(audioEnabled);if(audioToggle.getAttribute('aria-pressed')!==pressed)audioToggle.setAttribute('aria-pressed',pressed);}if(audioLabel){const text=eligible()?(peak===null?'Windows meter unavailable':'Live Windows level'):'State visualization';if(audioLabel.textContent!==text)audioLabel.textContent=text;}}
 function stopAudio(){if(opened){generation++;opened=false;void stopPeak?.().catch(()=>{});}peak=envelope=null;lastSample=0;audioStatus();}
 function sample(now){if(!eligible()){if(opened||sampling)stopAudio();return;}if(sampling||now-lastSample<100)return;lastSample=now;sampling=true;opened=true;const token=generation;Promise.resolve(readPeak()).then(v=>{if(token===generation&&eligible()){peak=typeof v==='number'&&Number.isFinite(v)?clamp(v,0,1):null;}}).catch(()=>{if(token===generation)peak=null;}).finally(()=>{sampling=false;audioStatus();});}
 function draw(){if(context&&image)context.putImageData(paintField(image,phase,params,transition,envelope),0,0);dirty=false;}
 function stop(){if(frame)cancelAnimationFrame(frame);frame=0;last=0;}
 function tick(now){frame=0;if(!enabled||document.hidden||!visible||!inViewport)return;
  if(!last||now-last>=75){const dt=last?Math.min(.15,(now-last)/1000):.075;last=now;sample(now);envelope=peak===null?null:envelope===null?peak:envelope+(peak-envelope)*(peak>envelope ? .7 : .24);phase+=dt*(1+(envelope??0)*1.3);transition=Math.max(0,transition-dt*1.1);draw();}frame=requestAnimationFrame(tick);
 }
 function sync(){stop();if(!eligible())stopAudio();audioStatus();motion.textContent=enabled?'Pause motion':'Animate';motion.setAttribute('aria-pressed',String(enabled));if(dirty&&visible&&!document.hidden&&inViewport)draw();if(enabled&&visible&&!document.hidden&&inViewport&&context)frame=requestAnimationFrame(tick);}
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
