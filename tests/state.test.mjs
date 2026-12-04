import test from 'node:test';import assert from 'node:assert/strict';import {connectedSources,canToggle,formatSwitch} from '../src/state.js';
test('paired but disconnected devices excluded',()=>assert.deepEqual(connectedSources([{slot:0},{slot:2,playback:true}]),[{slot:2,playback:true}]));
test('toggle requires exactly two connected devices and one owner',()=>{assert.equal(canToggle([{slot:1,playback:true},{slot:2,playback:false}]),true);assert.equal(canToggle([{slot:1},{slot:2}]),false);assert.equal(canToggle(null),false);});
test('never claim unverified switch success',()=>assert.match(formatSwitch({result:'success',observed:false,totalMs:450}),/Ownership not confirmed/));
