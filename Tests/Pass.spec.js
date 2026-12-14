// Lay-bys and P-17. All tests are exercised by both Node and QuickJS.
(() => {
  'use strict';
  const s=Life.create(74),w=Life.world(s),p=s.player;
  const check=(v,why)=>{if(!v)throw Error('Р-17 · '+why);};
  const go=key=>{
    const point=w.sites.find(t=>t.id==='tract-'+key);
    check(point&&FleetRules.walkable(s,w,point.x,point.z),'inaccessible '+key);
    Object.assign(p,{x:point.x,z:point.z});
    check(Life.near(s,w)?.id==='road-'+key,'wrong focus at '+key);
  };
  const act=id=>{
    const answer=Life.interact(s,w,'road-'+id);
    check(answer.ok,id+' '+answer.message);
  };
  Life.setting(s,'summer');
  const loop=w.loops[2],road=loop.road;
  check(loop.length>24000&&loop.length<25000,'measured length');
  check(road.every((r,i)=>{
    const next=road[(i+1)%road.length];
    return r.x2===next.x1&&r.z2===next.z1&&r.width===9.75&&r.length>.1;
  }),'closed path');
  const clear={...s,traffic:[],town:null,drive:{id:'probe'}};
  const lorry={d:9.6,w:2.49};
  // Both carriageways over every metre, including the actual signed
  // cross-over ramp at the repairs. Centreline is swept in Tract.spec.
  for(const r of road){
    const dx=r.x2-r.x1,dz=r.z2-r.z1,heading=Math.atan2(dx,-dz),steps=Math.ceil(r.length);
    for(const dir of [-1,1])for(let i=0;i<=steps;i++){
      const X=r.x1+dx*i/steps,Z=r.z1+dz*i/steps;
      const u=Math.max(0,Math.min(1,(64-Math.abs(X-816))/28));
      const side=dir*1.72-(dir===1&&Z>1744?3.44*u*u*(3-2*u):0);
      const car={x:X+Math.cos(heading)*side,z:Z+Math.sin(heading)*side,heading};
      if(!FleetRules.canMoveTraffic(clear,w,lorry,car))throw Error('Р-17 · lorry blocked '+[X,Z,dir]);
    }
  }
  go('canteen');act('take-pelmeni');check(s.held==='pelmeni','hot counter');
  go('farm');act('take-berries');check(s.held==='berries','farm basket');
  go('pump');act('take-jump_leads');check(s.held==='jump_leads','old forecourt');
  go('hide');act('take-planks');check(s.held==='planks','forest stash');
  go('weekend');s.hour=12;s.day=5;
  check(!Life.interact(s,w,'road-take-camera').ok,'closed on Friday');
  s.day=6;act('take-camera');check(s.held==='camera','Saturday flea market');
  go('home');act('take-tarkhun');
  go('steam');check(!Life.interact(s,w,'road-steam').ok,'cold stove');
  act('boil');act('steam');check(!Life.interact(s,w,'road-steam').ok,'steam cooldown');
  go('dock');act('dock');check(Life.interact(s,w,'boat-enter').ok&&p.boat,'summer launch');
  check(Life.interact(s,w,'boat-exit').ok&&!p.boat,'summer return');
  Object.assign(p,{x:-1460,z:-75});
  act('return');check(Life.interact(s,w,'boat-enter').ok&&p.boat,'western dock restored');
  check(Life.interact(s,w,'boat-exit').ok&&!p.boat,'western return');
  go('log');act('tour');
  const car=s.vehicles.find(v=>v.model==='lada');
  s.drive={id:car.id,seat:'driver'};
  const stage=(at,time)=>{
    p.x=at.x;p.z=at.z;car.x=p.x;car.z=p.z;s.elapsed+=time;
    Tract.tick(s,w,.02);
  };
  const start=w.mileposts[24];
  stage({x:start.x,z:start.z-9},.1);check(p.roadBook.start<0,'timer does not start in parking lot');
  stage(start,.1);
  check(p.roadBook.start>=0,'timing starts at white line');
  stage(w.mileposts[3],.1);check(!p.roadBook.next,'no skipped timing stations');
  for(const gate of w.mileposts)stage(gate,52);
  check(!p.roadBook&&s.highway.best>1299,'time recorded');
  const fresh=Life.restore(JSON.stringify(s));Life.world(fresh);
  check(fresh.highway.fire&&fresh.highway.best===s.highway.best,'dacha stove and trip record saved');
})();
(() => {
  'use strict';
  const s=Life.create(74),w=Life.world(s);
  s.hour=20;
  Tract.tick(s,w,.02);
  assert.equal(s.traffic.filter(v=>v.visit).length,3);
  const c=s.traffic.find(v=>v.assist),helper=s.traffic.find(v=>v.helper);
  assert(c&&helper&&s.highway.stalled);
  assert(!Life.interact(s,w,'road-push').ok);
  Object.assign(s.player,{x:c.x+1.6,z:c.z});
  assert(Life.interact(s,w,'road-push').ok);
  const prior=c.path;
  for(let i=0;i<200;i++){s.elapsed+=.02;Tract.tick(s,w,.02);}
  assert(c.path>prior+5&&!helper.helper&&s.highway.rescueCount===1);
  // Opposite trucks used to deadlock at the end of the contraflow.
  const r=w.loops[2].road.find(q=>q.length>870);
  const cars=[1,-1].map((dir,i)=>({...s.traffic[30],id:'haul-'+i,direction:dir,hills:true,local:false,
    x:816+dir*127,z:1763.73-1.72*dir,path:r.start+r.x1-816-dir*127,heading:-Math.PI/2*dir,
    speed:14,slip:0,waiting:0,offset:0,skew:0}));
  s.traffic=cars;s.elapsed=0;
  let stopped=false;
  for(let i=0;i<1900;i++){
    s.elapsed+=.04;Tract.tick(s,w,.04);
    if(cars[1].speed<.2)stopped=true;
    assert(!cars.every(v=>Math.abs(v.x-816)<42),'one direction at a time');
  }
  assert(stopped&&cars[0].x<700&&cars[1].x>910,'both trucks leave roadworks');
  const npc=cars[0],player=s.vehicles.find(t=>t.model==='lada');
  Object.assign(npc,{model:'lada',d:4.16,w:1.62,speed:14});
  s.drive={id:player.id,seat:'driver'};
  Object.assign(player,{x:npc.x,z:npc.z+4.4,heading:npc.heading,ignition:true,lights:false});
  for(const lit of [false,true,false,true]){
    s.elapsed+=.04;player.lights=lit;Tract.tick(s,w,.04);
  }
  assert(npc.challenge>s.elapsed&&npc.flash>s.elapsed,'flash a passing driver twice');
})();
(() => {
  'use strict';
  // A hard rear impact at the last clear pose. Both partner cars receive
  // longitudinal impulse and display damage on opposite ends.
  const s=Life.create(74),w=Life.world(s);
  s.traffic=s.traffic.slice(0,2);
  const [chaser,slow]=s.traffic;
  const place=(car,speed,z)=>Object.assign(car,{x:1.72,z,speed,heading:Math.PI,slip:0,spin:0,d:4.7});
  place(chaser,20,259);place(slow,5,264);
  const momentum=()=>chaser.mass*chaser.speed+slow.mass*slow.speed;
  const start=momentum();
  assert(!FleetRules.advanceTraffic(s,w,chaser,{...chaser,z:259.42}));
  assert(chaser.dent>0&&slow.dent>0&&chaser.shock>0&&slow.shock>0);
  assert(chaser.impactEnd===1&&slow.impactEnd===-1&&slow.speed>5&&chaser.speed<20);
  assert(Math.abs(momentum()-start)<.1,'longitudinal momentum across NPC collision');
})();
