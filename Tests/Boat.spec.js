(() => {
  const seat=(s,b)=>Object.assign(s.player,{x:b.dx,z:b.dz});
  const act=(s,w,id,others=[])=>{
    const v=Life.interact(s,w,id,others);
    assert(v.ok,id+' '+v.message);
  };
  const time=(s,w,frames,input={},peers=[])=>{
    for(let i=0;i<frames;i++)Life.step(s,w,input,.025,peers);
  };
  const s=Life.create(318),w=Life.world(s);Life.setting(s,'summer');
  assert.equal(s.boats.length,5,'Each lake has a launch');
  assert(!Life.interact(s,w,'boat-enter').ok,'Cannot board remotely');
  for(const b of s.boats){
    seat(s,b);
    assert(FleetRules.walkable(s,w,b.dx,b.dz),'Landing reachable · '+b.id);
    act(s,w,'boat-enter');
    assert.equal(s.player.boat,b.id);
    assert.equal(b.driver,s.player.id);
    time(s,w,115,{forward:1,yaw:b.heading});
    assert(Math.hypot(b.x-b.bx,b.z-b.bz)>6,'Thrust at '+b.id);
    assert(!Life.interact(s,w,'boat-exit').ok,'Cannot disembark in water');
    act(s,w,'boat-hold');
    assert.equal(b.speed,0);
    const at={x:b.x,z:b.z};
    act(s,w,'cast-start');
    assert.equal(s.fishing.lake,b.lake);
    const l=w.lakes[b.lake];
    time(s,w,18,{forward:1,yaw:Math.atan2(l.x-s.player.x,s.player.z-l.z)});
    act(s,w,'cast-hit');
    assert.equal(s.fishing.phase,'cast');
    time(s,w,56,{forward:1,yaw:b.heading});
    assert.equal(b.x,at.x);assert.equal(b.z,at.z);
    act(s,w,'cast-end');
    assert.equal(Life.restore(JSON.stringify(s)).player.x,b.dx);
    act(s,w,'boat-back');
    time(s,w,340);
    assert.equal(b.x,b.bx);assert.equal(b.z,b.bz);
    act(s,w,'boat-exit');
    assert(!s.player.boat&&!s.player.lift);
    assert(FleetRules.walkable(s,w,s.player.x,s.player.z));
  }
  const b=s.boats[2],p=Life.create(318,'p5'),extra=Life.create(318,'p6');
  Life.share(s,p);Life.share(s,extra);
  for(const q of [s,p,extra])seat(q,b);
  act(s,w,'boat-enter');act(p,w,'boat-enter',[s]);
  assert(!Life.interact(extra,w,'boat-enter',[s,p]).ok,'Two separate occupied seats');
  const peers=[{state:p,input:{}}];
  time(s,w,100,{forward:1,strafe:1},peers);
  assert(Math.abs(Math.hypot(p.player.x-s.player.x,p.player.z-s.player.z)-1.3)<1e-5,'Two linked seats');
  Boat.leave(s,w);
  assert.equal(b.driver,p.player.id);
  assert(!b.speed,'Control transferred at idle');
  Boat.leave(p,w);
  assert(!b.driver&&!b.guest&&b.z===b.bz,'Abandoned hull returns');
  seat(s,b);act(s,w,'boat-enter');time(s,w,68,{forward:1});
  Life.setting(s,'snow');time(s,w,1);
  assert(!s.player.boat&&!Life.interact(s,w,'boat-enter').ok,'Safe exit when lakes freeze');
})();
