// Both the embedded runtime and the Node runner exercise the game dispatch path.
(() => {
  const call=(name,...args)=>JSON.parse(alderDispatch(name,JSON.stringify(args))).value;
  const snapshot=()=>call('lifeSnapshot').state;
  for(const model of ['lada','skyline','niva','uaz','vaz2109','vaz2114','priora','volga','bmw','mark2']){
    for(const side of [-1,1]){
      const s=Life.create(92),c=s.vehicles.find(v=>v.model===model);
      const door=side===1?'door_fr':'door_fl';
      const driver=(side===1)===(model==='skyline'||model==='mark2');
      const use=part=>assert(call('lifeVehicleAction',c.id,part).ok,model+' '+door+' '+part);
      Object.assign(s.player,{x:c.x+side*1.52*Math.cos(c.heading),z:c.z+side*1.52*Math.sin(c.heading)});
      call('lifeStart',JSON.stringify(s));
      const car=()=>snapshot().vehicles.find(v=>v.id===c.id);
      use(door);
      assert(car()[door]&&!snapshot().drive.id);
      const nearby=call('lifeSnapshot');
      if(nearby.near?.id===c.id){
        assert(nearby.actions[0].priority);
        assert.equal(nearby.actions[0].id,driver?'enter-car':'passenger');
      }
      use(driver?'seat':'passenger');
      assert.equal(snapshot().drive.seat,driver?'driver':'passenger');
      assert.equal(snapshot().drive.id,c.id);
      assert(call('lifeSnapshot').actions[0].priority);
      assert(!car().door_fl&&!car().door_fr);
      use('seat');
      assert(!snapshot().drive.id);
      use(door);
      use('close-'+door);
      use('close-'+door); // A friend's stale menu must not reopen it.
      assert(!car()[door]);
      use(door);
      use(door);
      assert(!car()[door]&&!snapshot().drive.id);
    }
  }

  // The host standing beside the starter car sees a free passenger seat
  // first while a friend drives. A stale seat prompt must still be rejected.
  const s=Life.create(73);
  Object.assign(s.player,{x:1.55,z:69});
  call('lifeStart',JSON.stringify(s));
  assert(call('lifeJoin','p5'));
  assert(call('lifePeerAction','p5','vehicle','car-lada','seat').ok);
  const nearby=call('lifeSnapshot');
  assert.equal(nearby.near.id,'car-lada');
  assert.equal(nearby.actions[0].id,'passenger');
  assert(nearby.actions[0].enabled);
  assert(!nearby.actions.find(a=>a.id==='enter-car').enabled);
  assert(!call('lifeVehicleAction','car-lada','seat').ok);
  assert(call('lifeAction','interact','').ok);
  assert.equal(snapshot().drive.seat,'passenger');
  assert(!call('lifeSnapshot').actions.find(a=>a.id==='switch-seat').enabled);
  assert(call('lifeJoin','p6'));
  const visitor=JSON.parse(call('lifePeerSnapshot','p6'));
  assert.equal(visitor.near.id,'car-lada');
  assert(!visitor.actions[0].enabled&&!visitor.actions[1].enabled);
  assert(!call('lifePeerAction','p6','action','interact','').ok);
  assert(!snapshot().vehicles.find(v=>v.id==='car-lada').trunk);
  call('lifeLeave','p6');
  assert.equal(call('lifeSnapshot').actions[0].id,'exit-car');
  assert(call('lifeAction','interact','').ok);
  assert(!snapshot().drive.id);
  call('lifeLeave','p5');
  assert.equal(call('lifeSnapshot').actions[0].id,'enter-car');
})();
