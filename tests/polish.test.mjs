import test from 'node:test';import assert from 'node:assert/strict';import {paintField,fieldParameters} from '../src/field.js';
const img=()=>({width:96,height:48,data:new Uint8ClampedArray(96*48*4)});
test('real amplitude modifies the field without changing opacity',()=>{const p=fieldParameters({connected:true,ownerId:'pc'});const quiet=paintField(img(),1,p,0,0),loud=paintField(img(),1,p,0,1);assert.notDeepEqual(quiet.data,loud.data);for(let i=3;i<loud.data.length;i+=4)assert.equal(loud.data[i],255);});
test('unavailable amplitude preserves procedural rendering',()=>{const p=fieldParameters({});assert.deepEqual(paintField(img(),1,p,0,null).data,paintField(img(),1,p).data);});
