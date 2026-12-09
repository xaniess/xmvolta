import test from 'node:test';
import assert from 'node:assert/strict';
import {fieldParameters,fieldLabels,paintField} from '../src/field.js';
test('unverified source never becomes active',()=>{
 assert.equal(fieldParameters({connected:true}).active,false);
 assert.equal(fieldLabels({connected:true}).title,'No verified source');
 assert.equal(fieldLabels({connected:false,owner:'Phone'}).title,'Standby');
});
test('noise and verified source drive visual parameters',()=>{
 const nc=fieldParameters({connected:true,ownerId:'a',mode:'nc'});
 const ambient=fieldParameters({connected:true,ownerId:'a',mode:'ambient',ambient:20});
 assert.equal(nc.active,true);assert.ok(ambient.spread>nc.spread);assert.equal(fieldLabels({connected:true,mode:'nc',pinned:true}).mode,'Noise cancellation · Locked');
 assert.equal(fieldParameters({connected:true,ownerId:'a',bands:[-5,0,0,0,0,0]}).ripple,1+5/120);
 assert.equal(fieldParameters({bands:[NaN,0,0,0,0,0]}).ripple,1);
});
test('dither field produces deterministic transparent pixels and visibly changes with time',()=>{
 const mk=()=>({width:120,height:62,data:new Uint8ClampedArray(120*62*4)});
 const p=fieldParameters({connected:true,ownerId:'a'});
 const a=paintField(mk(),1,p).data,b=paintField(mk(),1,p).data,c=paintField(mk(),2,p).data;
 assert.deepEqual(a,b);assert.notDeepEqual(a,c);assert.equal(a[3],0);assert.ok(a.some((v,i)=>i%4===3&&v>0));assert.ok(a.some((v,i)=>i%4===3&&v>0&&v<255));
});
