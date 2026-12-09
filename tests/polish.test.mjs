import test from 'node:test';import assert from 'node:assert/strict';import {paintField,fieldParameters} from '../src/field.js';
const img=()=>({width:96,height:48,data:new Uint8ClampedArray(96*48*4)});
test('real amplitude modifies luminous dots while background remains transparent',()=>{const p=fieldParameters({connected:true,ownerId:'pc'});const quiet=paintField(img(),1,p,0,0),loud=paintField(img(),1,p,0,1);assert.notDeepEqual(quiet.data,loud.data);assert.equal(quiet.data[3],0);assert.equal(loud.data[3],0);assert.ok(loud.data.some((v,i)=>i%4===3&&v>0));});
test('unavailable amplitude preserves procedural rendering',()=>{const p=fieldParameters({});assert.deepEqual(paintField(img(),1,p,0,null).data,paintField(img(),1,p).data);});
