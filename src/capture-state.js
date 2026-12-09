// Studio-only deterministic fixture. No hardware, network or private device information.
export function createCaptureState(){
 const addresses=['02:00:00:00:00:01','02:00:00:00:00:02'];
 let owner=0,pin=false,anc={mode:'ambient',level:12,voice:false},eq={preset:160,bands:[2,0,1,2,0,-1]};
 const settings={dsee:true,speak:false,wear:true,power:true,quality:true,touch:true};
 const devices=()=>addresses.map((address,i)=>({address,slot:i+1,name:i?'iPhone':'Laptop',classOfDevice:(i?2:1)<<8,playback:i===owner}));
 return async function cmd(op,...args){
  switch(op){
   case 'discover':return [{name:'WH-1000XM5',address:'02:00:00:00:00:03'}];
   case 'open':return {devices:devices(),pin,multipoint:true};
   case 'devices':return {devices:devices()};
   case 'release':return null;
   case 'battery':return {percent:76,charging:false};
   case 'toggle':case 'switch':{const next=op==='toggle'?1-owner:addresses.indexOf(args[0]);if(next<0)throw Error('Unknown sample device');const same=next===owner;owner=next;return {devices:devices(),observed:true,result:same?'already selected':'selected',totalMs:245};}
   case 'pin':if(args.length)pin=args[0]==='on';return pin;
   case 'anc':if(args.length)anc={mode:args[0],level:Number(args[1]),voice:args[2]==='on'};return {...anc};
   case 'eq':if(args.length)eq={preset:160,bands:args.map(Number)};return {...eq,bands:[...eq.bands]};
   case 'eqoff':eq={preset:0,bands:[0,0,0,0,0,0]};return {...eq,bands:[...eq.bands]};
   case 'details':return {firmware:null,codec:null,diagnostics:'Studio capture: simulated device state. No hardware connected.'};
   default:if(Object.hasOwn(settings,op)){if(args.length)settings[op]=args[0]==='on';return settings[op];}throw Error('Unknown capture command');
  }
 };
}
