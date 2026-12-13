(() => {
  'use strict';
  function check(condition,message){if(!condition)throw Error('Yard: '+message);}
  const state=Life.create(92),world=Life.world(state);
  check(state.cones.length===6,'six training cones');
  for(const c of state.cones)check(FleetRules.walkable(state,world,c.x,c.z),'no solid obstacle on cone');
  Object.assign(state.player,{x:42,z:-79,heading:0});
  check(Life.interact(state,world,'move-cone').ok,'pick up a cone');
  const held=state.cones[0];
  const guest=Life.create(92,'p1');
  Life.share(state,guest);
  Object.assign(guest.player,{x:42,z:-79,heading:0});
  check(!Yard.action(guest,world,'move-cone').ok,'cannot pick up another player’s cone');
  Life.step(state,world,{forward:1},.5);
  check(state.carryCone===held.id&&held.h>.5&&held.z<-80,'cone follows the carrier');
  check(Life.interact(state,world,'move-cone').ok&&!held.holder&&held.h===0,'place cone');
  const saved=Life.restore(JSON.stringify(state));Life.world(saved);
  check(saved.cones[0].z===held.z&&!saved.carryCone,'restore cone placement without stale holders');
  Object.assign(guest.player,{x:42,z:held.z+1});
  check(Yard.action(guest,world,'move-cone').ok,'guest takes placed cone');
  Yard.release(guest);
  check(!held.holder&&!guest.carryCone,'disconnect safely releases cone');

  {
    const p=Life.create(5),lot=Life.world(p),v=p.vehicles[0],post=p.cones[0];
    Object.assign(v,{x:42,z:-77.75,heading:0,speed:.9});
    p.drive.id=v.id;
    Life.step(p,lot,{},.1);
    check(post.tip>.03&&!post.flat,'parking contact rocks the cone');
    for(let i=0;i<5;i++)Life.step(p,lot,{forward:-1},.5);
    check(post.tip===0&&!post.flat,'small nudge springs back to upright');
  }

  const s=Life.create(1),w=Life.world(s),car=s.vehicles[0],cone=s.cones[0];
  Object.assign(car,{x:42,z:-76,heading:0,speed:14});
  s.drive.id=car.id;
  Life.step(s,w,{},.3);
  check(cone.flat&&cone.tip>.1&&cone.h>.1,'impact sends the cone into the air');
  for(let i=0;i<5;i++)Life.step(s,w,{},.5);
  check(!car.impact&&car.health===100&&car.z<-90,'a loose cone does not stop or damage the car');
  check(Math.abs(cone.tip-1.42)<.01&&cone.h===0&&Math.abs(cone.z+80)>1,'cone lands at a new position');
  s.drive.id=null;
  Object.assign(s.player,{x:cone.x,z:cone.z+1,heading:0});
  check(Yard.action(s,w,'move-cone').ok&&!cone.flat,'fallen cone can be picked back up');
  w.boxes.push({x:s.player.x,z:s.player.z-1,w:.35,d:.12});
  check(!Yard.action(s,w,'move-cone').ok&&s.carryCone===cone.id,'blocked placement preserves held cone');
})();
