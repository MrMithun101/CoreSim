import assert from 'node:assert/strict';
import {pathToFileURL} from 'node:url';
import {resolve} from 'node:path';
const {default:create}=await import(pathToFileURL(resolve(process.argv[2]||'build-web/coresim.mjs')));
const sim=await create();
const act=(name,...args)=>assert.equal(sim.action(name,...[...args,0,0,0].slice(0,3)),'');
assert.equal(sim.state().phase,0);
assert.equal(sim.pick(0,0),null);
assert.equal(sim.camera(NaN,0,0,20),null);
assert.equal(sim.camera(1.5,-.68,.48,23).length,16);
assert.equal(sim.pick(Infinity,0),null);
let target;
for(let y=-.8;y<.8&&!target;y+=.05)for(let x=-.8;x<.8&&!target;x+=.05){const p=sim.pick(x,y);if(p?.valid)target=p;}
assert.ok(target,'Camera rays must reach the foundation');
act('add',target.x,target.z);assert.equal(sim.state().blocks,1);
act('undo');assert.equal(sim.state().blocks,0);
assert.notEqual(sim.action('attack',0,0,0),'');
assert.notEqual(sim.action('add',NaN,0,0),'');
assert.notEqual(sim.action('add',0,0,0),'');
assert.ok(sim.instances().some((v,i)=>i%20===19&&v===2),'Glowing core render instance');
const advance=(max=1000)=>{let n=0;while([1,3].includes(sim.state().phase)&&n++<max)sim.tick(1/60);assert.ok(n<max,'Phase must finish');};
for(let round=0;round<2;round++){
  act('starter');assert.equal(sim.state().blocks,20);
  act('attack');
  const ticks=sim.state().ticks;sim.tick(60);assert.ok(sim.state().ticks-ticks<=12);
  sim.tick(NaN);sim.tick(-1);advance();assert.equal(sim.state().phase,2);
  const paused=sim.state().ticks;sim.tick(.1);assert.equal(sim.state().ticks,paused);
  assert.notEqual(sim.action('fire',0,0,99),'');
  for(let shot=0;shot<3&&sim.state().phase===2;shot++){
    act('fire',0,8,16);advance();assert.equal(sim.state().shots,shot+1);
    assert.ok([2,4].includes(sim.state().phase));
    const data=sim.instances();assert.equal(data.length%20,0);assert.ok(data.every(Number.isFinite));
  }
  assert.equal(sim.state().phase,4);
  assert.equal(sim.state().score1+sim.state().score2,round+1);
  assert.ok([1,2].includes(sim.state().roundWinner));
  if(round===0)act('swap');
}
assert.ok(sim.state().score1>=0&&sim.state().score1<=20);
assert.ok(sim.state().score2>=0&&sim.state().score2<=20);
console.log('Protect the Core WebAssembly match passed:',sim.state());
const scoreBefore=sim.state().score1+sim.state().score2;act('retry');assert.equal(sim.state().blocks,20);assert.equal(sim.state().score1+sim.state().score2,scoreBefore-1);assert.equal(sim.state().coreLost,false);
act('restart');assert.equal(sim.state().blocks,0);assert.equal(sim.state().score1,0);assert.equal(sim.state().score2,0);
