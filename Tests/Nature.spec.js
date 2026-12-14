(() => {
  'use strict';
  const create=(seed=917)=>{
    const s=Life.create(seed),w=Life.world(s);Life.setting(s,'summer');
    return {s,w};
  };
  const set=(s,p)=>Object.assign(s.player,{x:p.x,z:p.z});
  const wait=(s,w,n,hit=false)=>{
    for(let i=0;i<n;i++)Life.step(s,w,{yaw:s.fishing.yaw||0,hit},.05);
  };
  const {s,w}=create();
  const hostAnimals=Nature.creatures(s);
  for(const kind of ['cat','dog','rabbit','hare','wolf','bear','boar','deer'])
    assert(hostAnimals.some(a=>a.kind===kind),'Missing '+kind);
  assert(Nature.view(s).animals.length<hostAnimals.length);
  assert(!Nature.view(s).natureSave);
  const animal=hostAnimals.find(a=>a.kind==='dog');
  set(s,animal);
  assert(Life.interact(s,w,'pet').ok);
  assert.equal(s.natureSound.kind,'bark');
  assert(Life.interact(s,w,'follow').ok);
  assert.equal(animal.pet,s.player.id);
  const other=Life.create(917,'p19');Life.share(s,other);
  set(other,animal);
  assert(!Life.interact(other,w,'follow').ok);
  assert(Nature.view(other).animals.some(a=>a.id===animal.id&&a.pet));
  const resumed=Life.restore(JSON.stringify(s));
  Life.world(resumed);
  assert(Nature.creatures(resumed).some(b=>b.pet==='host'&&b.id===animal.id));
  s.drive.id='car-lada';
  wait(s,w,4);assert(Nature.view(s).animals.some(a=>a.id===animal.id&&a.ride===s.drive.id));
  s.drive.id=null;
  wait(s,w,4);assert(Nature.view(s).animals.some(a=>a.id===animal.id&&!a.ride));
  set(s,animal);
  assert(Life.interact(s,w,'stay').ok);
  assert(!animal.pet);
  set(s,{x:-17,z:53});
  const first=Nature.view(s).forage.find(t=>t.key==='mushroom');
  assert(first);
  set(s,first);set(other,first);
  const collect='gather-'+first.id;
  assert(Life.interact(s,w,collect).ok);
  assert(!Life.interact(other,w,collect).ok);
  assert.equal(s.inventory.mushroom,1);
  assert(!Nature.view(other).forage.some(o=>o.id===first.id));
  const keep=Life.restore(JSON.stringify(s));Life.world(keep);
  assert(!Nature.view(keep).forage.some(o=>o.id===first.id));
  keep.elapsed+=91;
  assert(Nature.view(keep).forage.some(o=>o.id===first.id));
  const deer=hostAnimals.find(a=>a.kind==='deer');
  set(s,{x:deer.x+8,z:deer.z});
  wait(s,w,15);assert(deer.speed>0);
  assert(!Nature.retire(s,animal.id));
  assert(Nature.retire(s,deer.id));
  assert(!Nature.retire(s,deer.id));
  assert(!Nature.view(s).animals.some(a=>a.id===deer.id));
  s.elapsed+=Life.RULES.daySeconds+.1;
  wait(s,w,4);assert(Nature.view(s).animals.some(a=>a.id===deer.id));
  const places=w.sites.filter(t=>t.kind==='fish');
  assert(places.length>=5);
  for(let i=0;i<places.length;i++){
    const t=places[i];set(s,t);
    assert(Life.interact(s,w,'cast-start').ok,'Cannot use pier '+t.id);
    assert.equal(s.fishing.phase,'aim');
    wait(s,w,11);
    assert(s.fishing.power>.5);
    if(i%2)wait(s,w,1,true);
    else assert(Life.interact(s,w,'cast-hit').ok);
    const f=s.fishing,l=w.lakes[f.lake];
    assert.equal(f.phase,'cast');
    assert(Math.hypot((f.x-l.x)/l.rx,(f.z-l.z)/l.rz)<1);
    for(let n=0;n<200&&s.fishing.phase!=='bite';n++)wait(s,w,1);
    assert.equal(s.fishing.phase,'bite');
    if(i%2)wait(s,w,1,true);
    else assert(Life.interact(s,w,'cast-hit').ok);
    assert.equal(s.fishing.phase,'reel');
    let hold=true;
    for(let n=0;n<300&&s.fishing.active;n++){
      if(s.fishing.tension>.72)hold=false;
      if(s.fishing.tension<.19)hold=true;
      wait(s,w,1,hold);
    }
    assert.equal(s.inventory.fish,i+1);
    assert(!s.fishing.active);
  }
  assert(Object.keys(Nature.view(s).fishingRecords).length>0);
  const reload=Life.restore(JSON.stringify(s));Life.world(reload);
  assert.deepEqual(Object.entries(Nature.view(reload).fishingRecords).sort(),Object.entries(Nature.view(s).fishingRecords).sort());
  // Missing the strike, overloading the line and stepping away cannot create loot.
  const before=s.inventory.fish;
  for(const fault of ['walk','late','tension']){
    set(s,places[0]);
    assert(Life.interact(s,w,'cast-start').ok);
    wait(s,w,8);
    assert(Life.interact(s,w,'cast-hit').ok);
    if(fault==='walk'){s.player.x+=2;wait(s,w,1);}
    if(fault==='late')wait(s,w,220);
    if(fault==='tension'){
      for(let n=0;n<200&&s.fishing.phase!=='bite';n++)wait(s,w,1);
      assert(Life.interact(s,w,'cast-hit').ok);
      wait(s,w,140,true);
    }
    assert(!s.fishing.active);
    assert.equal(s.inventory.fish,before);
  }
  assert(!Life.interact(s,w,'cast-hit').ok);
  assert(!Life.interact(s,w,'fish').ok);
  Life.setting(s,'snow');
  assert(!Life.interact(s,w,'cast-start').ok);
})();
