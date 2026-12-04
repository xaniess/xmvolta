export function connectedSources(devices){return Array.isArray(devices)?devices.filter(d=>Number.isInteger(d.slot)&&d.slot>0):[];}
export function canToggle(devices){const d=connectedSources(devices);return d.length===2&&d.filter(x=>x.playback===true).length===1;}
export function formatSwitch(r){if(!r)return 'No switch result';return r.observed===true?`${r.result==='already selected'?'Already selected':'Source ownership confirmed'} · ${r.totalMs} ms`:`Ownership not confirmed (${r.result||'unknown result'}) · ${r.totalMs??'?'} ms`;}
export function boolArg(x){return x?'on':'off';}
