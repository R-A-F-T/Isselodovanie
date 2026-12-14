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

(() => {
  'use strict';
  function check(condition,message){if(!condition)throw Error('Town planning: '+message);}
  const s=Life.create(74),w=Life.world(s),p=s.player;
  const marker=id=>w.sites.find(t=>t.id==='town-'+id);
  for(const id of ['square','towers','old','edge','row','wood','plant','station','busport','mall','wash','night']){
    const t=marker(id);
    check(t&&FleetRules.walkable(s,w,t.x,t.z),'reachable '+id);
  }
  check(w.blocks.filter(h=>h.kind==='slab'&&h.n===9).length>=4,'nine storey district');
  check(w.blocks.filter(h=>h.kind==='parked').length>=10,'yard and market parking');
  check(w.residents.filter(q=>q.role==='sweeper').length>=3,'maintenance crews');
  check(marker('wash').kind==='wash','fleet recognises the new wash');
  for(const h of w.blocks){
    check(!FleetRules.walkable(s,w,h.x,h.z),'solid footprint '+h.kind);
    for(const k of [...w.obstacles,...w.blocks]){
      if(h===k)continue;
      check(Math.abs(h.x-k.x)>=(h.w+k.w)/2||Math.abs(h.z-k.z)>=(h.d+k.d)/2,'overlap '+h.title+' '+k.kind);
    }
  }
  for(const [id,item] of [['night','shawarma'],['night','tarkhun'],['mall','tarkhun'],['pharmacy','water']]){
    const t=marker(id);p.x=t.x;p.z=t.z;s.hour=2;
    check(Town.near(s,w)?.id===t.id,'approach '+id);
    check(Life.interact(s,w,'town-take-'+item).ok&&s.held===item,'order '+item+' at '+id);
  }
  for(const [x,item] of [[333,'mors'],[391,'tarkhun']]){
    for(let dz=6.9;dz>=2.86;dz-=.1)check(FleetRules.walkable(s,w,x,-116+dz),'walk into lobby');
    for(let dx=0;dx<5.64;dx+=.1)check(FleetRules.walkable(s,w,x-dx,-113.67),'open side door');
    p.x=x-5.64;p.z=-113.14;
    check(Life.interact(s,w,'town-take-'+item).ok&&s.held===item,'ground floor table');
  }
  const guest=Life.create(74,'friend');Life.share(s,guest);
  const use=(id,x,z)=>{
    p.x=x;p.z=z;
    check(Life.interact(s,w,'town-'+id,[guest]).ok,'interaction '+id);
  };
  use('enter',24,60);use('up',24,57);use('light',24,52);
  use('pc',27.48,51);use('radio',25.3,50.82);use('invite',27.48,51);
  check(!guest.town.light&&guest.town.pc&&guest.town.radio,'shared appliances');
  check(guest.events.some(t=>t.includes('Мостовая, 7'))&&!guest.player.flat,'invite has address, no teleport');
  const copy=Life.restore(JSON.stringify(s));Life.world(copy);
  check(!copy.town.light&&copy.town.pc&&copy.town.radio,'appliances survive reload');
  // Both carriageways stop at the right side of the crossing. The walkers
  // have a protected period with a gap before the next vehicle phase.
  const test=Life.create(15),map=Life.world(test);
  test.traffic=[];
  const phase=elapsed=>{test.elapsed=elapsed;Town.tick(test,map,{},.01,[test]);};
  check(map.signals.length===8,'controlled crossings');
  for(const [i,q] of map.signals.entries()){
    const f=test.town.signals[i];
    for(let v=-6.42;v<6.43;v+=.1){
      const x=q.x+(q.axis?0:v),z=q.z+(q.axis?v:0);
      check(FleetRules.walkable(test,map,x,z),'continuous pedestrian path at '+[q.x,q.z]);
    }
    for(const side of [-1,1]){
      const x=q.x-(q.axis?6.55:0)*side,z=q.z-(q.axis?0:6.55)*side;
      const car={x,z,heading:q.axis?Math.PI/2*side:side>0?Math.PI:0,speed:0,d:4.4};
      phase(36-q.offset+1);
      check(f.color===0&&!f.walk&&Town.yieldSpeed(test,map,car)===Infinity,'green for traffic');
      phase(36-q.offset+18);
      check(f.color===1&&!f.walk&&Town.yieldSpeed(test,map,car)<.001,'yellow at stop line');
      phase(36-q.offset+22);check(!f.walk&&f.color===2,'all red for clearance');
      phase(36-q.offset+29);
      check(f.color===2&&f.walk&&Math.abs(f.p-.5)<.001,'pedestrian halfway');
      check(Town.yieldSpeed(test,map,car)<.001,'vehicle gives way');
      phase(36-q.offset+35);check(!f.walk&&f.color===2,'pedestrian clearance');
    }
    const blocked={x:q.x,z:q.z},before=f.p;
    phase(72-q.offset+2);test.traffic.push(blocked);
    phase(72-q.offset+22);phase(72-q.offset+26);
    check(!f.walk&&f.p===before,'wait at curb when crossing blocked');
    test.traffic.pop();
  }
  const east={x:188.38,z:-54,heading:Math.PI/2,d:4.4,speed:0};
  const north={x:201,z:-45.38,heading:0,d:4.4,speed:0};
  for(let second=0;second<36;second++){
    phase(108+second);
    const stopEast=Town.yieldSpeed(test,map,east)<.001,stopNorth=Town.yieldSpeed(test,map,north)<.001;
    check(stopEast||stopNorth,'no simultaneous green at market');
    if(second===4)check(!stopEast&&stopNorth,'eastbound road opens');
    if(second===22)check(stopEast&&!stopNorth,'northbound road opens');
    if(second===17||second===35)check(stopEast&&stopNorth,'clearance after amber');
  }
})();

(() => {
  'use strict';
  function check(condition,message){if(!condition)throw Error('Гаражная: '+message);}
  const s=Life.create(74),w=Life.world(s),p=s.player;
  const guest=Life.create(74,'other'); Life.share(s,guest);
  const at=(x,z)=>{
    check(FleetRules.walkable(s,w,x,z),'преграда в точке '+[x,z]);
    Object.assign(p,{x,z});
  };
  const use=id=>{
    const action=Life.interact(s,w,'town-'+id,[guest]);
    check(action.ok,id+' '+action.message);
  };
  at(-106.3,69);
  check(!FleetRules.walkable(s,w,-109,68),'ворота должны закрывать проём');
  use('gate');
  check(guest.town.garageOpen&&FleetRules.walkable(s,w,-109,68),'общие открытые ворота');
  const van={d:4.7,w:2.05};
  for(let z=72;z>=64;z-=.25)for(const x of [-109,-97]){
    check(FleetRules.canMoveTraffic(s,w,van,{x,z,heading:0}),'свободный заезд в бокс '+[x,z]);
  }
  Object.assign(guest.player,{x:-109,z:68});
  check(!Town.interact(s,w,'town-gate',[guest]).ok&&s.town.garageOpen,'человек в воротах');
  Object.assign(guest.player,{x:-114,z:65});
  const first=s.vehicles[0],prior={x:first.x,z:first.z};
  Object.assign(first,{x:-109,z:67.9});
  check(!Town.interact(s,w,'town-gate',[guest]).ok&&s.town.garageOpen,'машина в воротах');
  Object.assign(first,prior);
  at(-109,61.1);use('cook');use('heater');
  check(!guest.town.garageHeat&&!Town.interact(s,w,'town-cook').ok,'готовить можно на горячей печке');
  at(-104.5,62);use('tape');
  const save=Life.restore(JSON.stringify(s)),copy=Life.world(save);
  check(save.town.garageRadio&&!save.town.garageHeat&&FleetRules.walkable(save,copy,-109,68),'состояние бокса после загрузки');
  at(-102.35,64.5);check(!Town.near(s,w),'нельзя сесть сквозь стену гаража');
  at(-105,64.5);use('sit');
  Object.assign(guest.player,{x:-105,z:64.5});
  check(Town.interact(guest,w,'town-sit',[s]).ok&&guest.player.z!==p.z,'отдельные места на диване');
  check(Town.interact(guest,w,'town-rise',[s]).ok,'гость может встать');
  use('rise');
  check(!p.townSeat&&!p.leisureSeat&&FleetRules.walkable(s,w,p.x,p.z),'возврат в проход');
  at(-106.3,69);use('gate');check(!FleetRules.walkable(s,w,-109,68),'повторное закрытие');
  for(let x=19.5;x<28.9;x+=.25)at(x,345.65);
  at(28.6,345);use('take-cutlet');
  at(23,347.92);use('take-shashlik');check(s.held==='shashlik','угли в столовой');
  at(23.81,338.3);use('sit');use('rise');
  at(-421,1014.73);use('take-planks');
  for(let z=853;z>846;z-=.23)at(1632,z);
  at(1634.2,847);use('take-mors');
  for(const x of [1625.7,1638.3]){at(x,845);use('sit');use('rise');}
  for(let z=79;z>=65;z-=.1){at(386,z);Town.tick(s,w,{},.01);}
  check(p.lift>4.4,'верхняя площадка');
  at(386,79.8);Town.tick(s,w,{},.01);check(!p.lift&&!p.lookout,'спуск');
})();

(() => {
  'use strict';
  function check(condition,message){if(!condition)throw Error('№ 408: '+message);}
  const s=Life.create(74),w=Life.world(s),p=s.player;
  const coach=s.town.traffic.find(c=>c.model==='coach');
  check(coach&&w.expressRoute.run>3800,'отдельный междугородний маршрут');
  s.traffic=[];
  Object.assign(p,{x:329.5,z:-27.35});
  const guest=Life.create(74,'second');Life.share(s,guest);Object.assign(guest.player,{x:p.x,z:p.z});
  check(Life.interact(s,w,'town-board',[guest]).ok&&p.express,'посадка у автовокзала');
  check(Life.interact(guest,w,'town-board',[s]).ok&&p.bus!==guest.player.bus,'разные места в междугороднем автобусе');
  for(let i=0;i<3300;i++){
    s.elapsed+=.1;
    Town.tick(s,w,{},.1,[s,guest]);Town.tick(guest,w,{},.1,[s,guest]);
    if(i===240){
      check(coach.travel>0&&coach.wait===0,'рейс начался');
      check(Life.interact(guest,w,'town-request',[s]).ok,'заявка остановки');
      const loaded=Life.restore(JSON.stringify(s));Life.world(loaded);
      check(Math.abs(loaded.town.traffic.find(c=>c.model==='coach').path-coach.path)<.001,'прогресс рейса восстановлен');
    }
    if(coach.bay===1&&coach.wait>0)check(!guest.player.bus&&p.bus&&guest.player.z===859.5,'высадка у мотеля');
    if(i>300&&coach.bay===0)break;
  }
  check(coach.travel>4000&&coach.bay===0,'обратный путь к автовокзалу');
  check(Life.interact(s,w,'town-off',[guest]).ok&&!p.bus&&!p.express,'выход на перрон');
})();
