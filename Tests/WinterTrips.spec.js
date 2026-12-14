(() => {
  'use strict';
  const s=Life.create(5103),w=Life.world(s);
  for(const id of ['out-pad','out-logging','out-camp','out-ford']){
    const point=w.sites.find(t=>t.id===id);
    assert(point&&point.hint,'available in directory '+id);
    assert(FleetRules.walkable(s,w,point.x,point.z),'reachable '+id);
  }
  for(const z of [-201,-198,-196,-190,-183,-179])
    assert(FleetRules.walkable(s,w,-325,z),'camp gate');
  for(const z of [-178,-170,-159,-150])
    assert(FleetRules.walkable(s,w,312,z),'airfield gate');
  for(let z=1010;z<=1070;z+=2)assert(FleetRules.walkable(s,w,-404,z),'drift pad lane');
  for(let z=786;z<=829;z++)assert(FleetRules.walkable(s,w,-610,z),'winter ford');
  for(const r of w.roads.filter(t=>t.name==='Еловый лог'))
    for(let i=0;i<20;i++)assert(FleetRules.clear(s,w,r.x1+(r.x2-r.x1)*i/20,r.z1+(r.z2-r.z1)*i/20,1.15),'logging trail clearance');
  Object.assign(s.player,{x:-404,z:1058,heading:0});
  assert(Outing.action(s,w,'sculpt-wall',[]).ok);
  assert(!Outing.action(s,w,'sculpt-man',[]).ok);
  const piece=s.winterLife.figures[0];
  assert(!FleetRules.walkable(s,w,piece.x,piece.z));
  const ball={x:piece.x,z:piece.z,h:.71,vx:0,vz:3,vh:0,by:s.player.id};
  s.winterLife.snowballs.push(ball);
  Life.step(s,w,{},.06);
  assert(!s.winterLife.snowballs.length,'wall stops snowballs');
  s.player.x+=2;
  assert(Outing.action(s,w,'sculpt-man',[]).ok);
  const c=s.vehicles.find(v=>v.model==='niva');
  Object.assign(c,{x:piece.x,z:piece.z,heading:0,speed:9});
  Rescue.tick(s,w,.02,[s]);
  assert(c.speed<9&&piece.hit&&s.winterLife.figures.length===2);
  s.elapsed+=2;
  Rescue.tick(s,w,.02,[s]);
  assert.equal(s.winterLife.figures.length,1);
  Life.setting(s,'summer');
  Life.step(s,w,{},.04);
  assert(!FleetRules.walkable(s,w,-610,805),'summer ford closed');
  assert(!s.winterLife.figures.length);
  assert(!Outing.action(s,w,'sculpt-man',[]).ok);
})();
