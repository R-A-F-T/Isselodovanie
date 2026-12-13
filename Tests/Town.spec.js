(() => {
  'use strict';
  function check(condition,message){if(!condition)throw Error('Town: '+message);}
  const s=Life.create(74),w=Life.world(s),p=s.player;
  const at=(x,z)=>Object.assign(p,{x,z});
  const use=id=>{
    const action=Life.interact(s,w,'town-'+id);
    check(action.ok,id+' '+action.message);
  };
  check(w.sites.filter(a=>a.id.startsWith('town-stop')).length===4,'four service stops');
  check(w.roads.some(r=>r.name==='Промышленная')&&w.roads.some(r=>r.name==='Посадская'),'district streets');
  check(w.residents.filter(q=>q.role==='dog'&&q.end<q.again&&q.again<q.until).length>=3,'morning and evening dog walks');
  check(w.residents.some(q=>q.role==='shopper'&&Math.abs(q.x-156)<1&&q.z+q.dz> -82),'shopper enters the market');
  at(24,60);use('enter');
  check(p.flat==='hall'&&p.lift>0,'intercom admits occupant to a separate lobby');
  at(23,56.7);use('post');use('up');
  check(p.flat==='room'&&p.lift>6,'third floor');
  const walk=(yaw,dt)=>{
    for(let i=0;i<Math.round(dt/.02);i++)Town.tick(s,w,{forward:1,yaw},.02,[s]);
  };
  walk(Math.PI,3.8);check(p.z<58.1,'solid wall at the side of balcony');
  walk(Math.PI/2,.94);walk(Math.PI,3);
  check(p.z>59&&p.z<60,'real doorway and balcony railing');
  walk(0,2.1);walk(Math.PI/2,.6);
  use('tv');use('channel');
  const guest=Life.create(74,'friend');Life.share(s,guest);
  check(guest.town.channel===1&&guest.town.tv&&!guest.player.flat,'shared television, independent pose');
  walk(0,.68);walk(-Math.PI/2,2.8);walk(Math.PI,.68);
  use('open');use('take-water');
  check(s.held==='water'&&s.town.fridge,'working fridge');
  walk(Math.PI,.97);use('cook');check(s.held==='pelmeni','kitchen');
  walk(0,2);use('down');use('exit');
  check(!p.flat&&!p.lift&&FleetRules.walkable(s,w,p.x,p.z),'returned to courtyard');
  for(const [x,z,id] of [[-19,71,'shawarma'],[173,-75,'pelmeni'],[20,345,'cutlet'],[151.65,-77,'water'],[160.13,-77,'grilled_fish'],[157.17,-77,'lamp']]){
    check(FleetRules.walkable(s,w,x,z),'counter blocked at '+[x,z]);at(x,z);use('take-'+id);
    check(s.held===id,'order '+id);
  }
  for(const x of [152.45,159.55])for(let z=-81;z<=-73;z+=.2)check(FleetRules.walkable(s,w,x,z),'open aisle');
  for(let z=-72;z<=-69;z+=.2)check(FleetRules.walkable(s,w,156,z),'store entrance');
  const bus=s.town.traffic[0];at(156,-61.5);use('board');
  check(!FleetRules.walkable(guest,w,bus.x,bus.z),'a bus is a solid body');
  Object.assign(guest.player,{x:156,z:-61.5});
  check(Town.interact(guest,w,'town-board',[s]).ok&&guest.player.bus!==p.bus,'distinct seats');
  const peers=[{state:guest,input:{}}];
  for(let i=0;i<15;i++)Life.step(s,w,{},.5,peers);
  check(bus.path>0&&bus.wait===0&&Math.hypot(p.x-bus.x,p.z-bus.z)<1,'travelling on service 7');
  use('request');
  const arrived=new Set();
  for(let i=0;i<140;i++){
    Life.step(s,w,{},.5,peers);
    if(bus.wait>0)arrived.add(bus.bay);
  }
  check(!p.bus&&p.x===142.5&&p.z===-96,'requested exit');
  check(guest.player.bus>0&&arrived.size===4,'complete circuit with guest');
  const restored=Life.restore(JSON.stringify(s));check(restored,'save imports');Life.world(restored);
  check(restored.town.tv&&restored.town.fridge&&Math.abs(restored.town.traffic[0].path-bus.path)<.001,'home and route persist');
  const kinds=new Set();
  for(let i=0;i<3;i++){
    s.elapsed=i*84+1;Town.tick(s,w,{},.02,[s]);kinds.add(s.town.traffic[1].model);
  }
  check(kinds.size===3,'seeded roadside events');
  const stalled=Life.create(920),lane=Life.world(stalled);
  Object.assign(stalled.player,{x:156,z:-61.5});
  check(Life.interact(stalled,lane,'town-board').ok,'second bus boarding');
  Object.assign(stalled.vehicles[0],{x:148,z:-57.75,heading:Math.PI/2});
  for(let i=0;i<24;i++)Life.step(stalled,lane,{},.5);
  check(stalled.town.traffic[0].blocked>1.5,'bus stops for parked car');
  check(Life.interact(stalled,lane,'town-curb').ok&&!stalled.player.bus,'passenger can leave a blocked bus');

})();
