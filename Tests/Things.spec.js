// Run with node Tests/run.js Things.spec.js
(() => {
  'use strict';
  function session() {
    const s=Life.create(84), w=Life.world(s);
    function act(command,id) {
      const result=Things.item(s,w,command,id);
      assert(result.ok,command+' '+(id||'')+': '+result.message);
    }
    function run(seconds) {
      for(let i=0;i<seconds*4;i++) Life.step(s,w,{},.25);
    }
    return {s,w,act,run};
  }
  function sameInventory(s) {
    for(const [id,n] of Object.entries(s.inventory))
      if(id!=='cash') assert.equal(s.bag.filter(o=>o.item===id).length,n,'count drift: '+id);
    const all=[...s.bag,...s.drops];
    for(const car of s.vehicles) for(const key of ['cargo','glovebox']) {
      assert.deepEqual(car[key+'Data'].map(o=>o.item),car[key]);
      all.push(...car[key+'Data']);
    }
    assert.equal(new Set(all.map(o=>o.uid)).size,all.length,'duplicate object ID');
    if(s.held) assert(s.bag.includes(s.hand),'hand must point to an actual inventory item');
  }

  // Give each scenario its own frame. QuickJS otherwise retains all 15 full
  // road networks until this suite returns, beyond the game’s 64 MiB limit.
  // Lighting, taking a puff and extinguishing are separate actions.
  (() => {
    const {s,w,act,run}=session();
    act('pickup','spawn-smokes');
    act('bind','1'); act('stash'); act('slot','1');
    assert.equal(s.hand.left,20); assert.equal(s.held,'cigarettes');
    act('use'); assert(s.smoke.lit); assert.equal(s.hand.left,19);
    run(1.5); assert(s.smoke.exhale>0 && s.smoke.ash>0 && s.smoke.left<1);
    act('puff'); assert.equal(s.hand.left,19);
    act('ash'); assert.equal(s.smoke.ash,0);
    act('toggle-smoke'); assert(!s.smoke.visible);
    const saved=Life.restore(JSON.stringify(s));
    assert(saved.smoke.lit && !saved.smoke.visible && saved.smoke.left===s.smoke.left);
    assert.equal(saved.hand.left,19);
    act('stub'); assert.equal(s.smoke.stubs,1);
    for(let i=0;i<19;i++){act('use'); if(i<18)act('stub');}
    assert.equal(s.held,''); assert.equal(s.inventory.cigarettes,0); assert.equal(s.quick[0],'');
    assert.equal(Life.restore(JSON.stringify(s)).held,'');
    assert(!Things.item(s,w,'single').ok);
    run(66); assert.equal(s.smoke.stubs,20); assert(!s.smoke.lit);
    sameInventory(s);
  })();

  // A passenger can receive a single cigarette. Passing an opened pack
  // transfers its remaining count and cannot be replayed by the giver.
  (() => {
    const {s,w,act}=session();
    const peer=Life.create(s.seed,'guest');
    Life.share(s,peer);
    act('pickup','spawn-smokes');act('single');
    assert.equal(s.hand.item,'cigarette');
    assert(Things.give(s,w,peer).ok);
    assert(!Things.give(s,w,peer).ok);
    assert.equal(peer.inventory.cigarette,1);
    assert(Things.item(peer,w,'use').ok);
    assert(peer.smoke.lit && !s.smoke.lit);
    act('hold','cigarettes'); act('use');
    peer.player.x+=10;
    assert(!Things.give(s,w,peer).ok);
    peer.player.x=s.player.x;
    assert(Things.give(s,w,peer).ok);
    assert.equal(s.inventory.cigarettes,0);
    assert.equal(peer.hand.left,18);
    assert.equal(Life.restore(JSON.stringify(peer)).hand.left,18);
    sameInventory(s);sameInventory(peer);
  })();

  // Open and closed windows have visibly different smoke decay rates.
  (() => {
    const {s,w,act,run}=session();
    act('pickup','spawn-smokes');
    assert(FleetRules.action(s,w,'car-lada','seat').ok);
    act('use'); run(4);
    const closed=s.smoke.air;
    assert(closed>.05);
    assert(FleetRules.action(s,w,'car-lada','windows').ok);
    run(4);
    assert(s.smoke.air<closed*.5);
  })();

  // Moving items through arbitrary car slots preserves both identity and contents.
  (() => {
    const {s,w,act,run}=session();
    const car=s.vehicles[0];
    act('pickup','spawn-crate'); act('use');
    assert.equal(s.inventory.okhota,1);
    assert.equal(s.bag.find(o=>o.item==='beer_crate').left,11);
    const bottle=s.hand.uid;
    act('use'); assert(s.hand.open); assert.equal(s.hand.left,4);
    act('use'); act('use'); assert.equal(s.hand.left,2);
    assert.equal(s.stats.intoxication,Life.items.okhota.alcohol/2);
    Object.assign(s.player,{x:car.x,z:car.z+2.9,heading:Math.PI});
    assert(!Things.item(s,w,'put',car.id+'/cargo').ok);
    assert(FleetRules.action(s,w,car.id,'trunk').ok);
    act('put',car.id+'/cargo');
    act('hold','beer_crate');act('put',car.id+'/cargo');
    assert.deepEqual(car.cargo,['okhota','beer_crate']);
    assert.equal(Life.restore(JSON.stringify(s)).vehicles[0].cargoData[0].left,2);
    act('take',car.id+'/cargo/'+bottle); assert.equal(s.hand.left,2);
    assert(!Things.item(s,w,'take',car.id+'/cargo/'+bottle).ok);
    act('drop'); run(2);
    assert.deepEqual(car.cargo,['beer_crate'],'throwing near trunk must not stow the bottle');
    const dropped=s.drops.find(o=>o.uid===bottle); assert(dropped.rest && dropped.h===0);
    Object.assign(s.player,{x:dropped.x,z:dropped.z});
    act('pickup',dropped.id); assert.equal(s.hand.left,2);
    act('use');act('use');assert.equal(s.hand.left,0);
    assert(!Things.item(s,w,'use').ok);
    assert.equal(Life.restore(JSON.stringify(s)).hand.left,0);
    Object.assign(s.player,{x:car.x-1.6,z:car.z});
    assert(FleetRules.action(s,w,car.id,'seat').ok);
    assert(FleetRules.action(s,w,car.id,'glove').ok);
    act('put',car.id+'/glovebox'); act('take',car.id+'/glovebox/0');
    assert.equal(s.hand.uid,bottle);
    sameInventory(s);
  })();
  (() => {
    const {s,w,act}=session();
    act('pickup','spawn-crate');
    for(let i=0;i<12;i++) act('use','spawn-crate');
    assert.equal(s.inventory.okhota,12);
    assert(!Things.item(s,w,'use','spawn-crate').ok);
    assert.equal(s.inventory.okhota,12);
    assert(!Things.add(s,'okhota',88));
    act('hold','lighter');act('bind','5');act('stash');act('slot','5');
    assert.equal(s.held,'lighter');assert(!Things.item(s,w,'bind','6').ok);
    sameInventory(s);
  })();

  (() => {
    const {s,w,act}=session();
    assert(Things.add(s,'fish'));
    const water=s.inventory.water;
    act('craft','soup');
    assert.equal(s.inventory.water,water-1);
    assert.equal(s.inventory.fish,0);assert.equal(s.held,'soup');
    assert(!Things.item(s,w,'craft','soup').ok);
    assert(!Things.item(s,w,'craft','constructor').ok);
    assert(!Things.consume(s,'soup',2));
    assert.equal(s.inventory.water,water-1);
    assert.equal(Life.restore(JSON.stringify(s)).held,'soup');
    act('use');assert.equal(s.inventory.soup,0);
    sameInventory(s);
  })();

  (() => {
    const {s,w,act}=session();
    const car=s.vehicles[0];
    act('pickup','spawn-crate');act('use');act('use');
    assert(FleetRules.action(s,w,car.id,'seat').ok);
    car.speed=13;act('place');act('place','beer_crate');act('place','lamp');
    assert(!Things.item(s,w,'place','water').ok);
    car.speed=0;
    for(let i=0;i<60;i++) Things.drops(s,w,.02);
    const loose=s.drops.filter(o=>o.cabin===car.id);
    assert.equal(loose.length,3);
    assert.equal(new Set(loose.map(o=>o.place)).size,3);
    assert.equal(loose[0].left,3); assert.equal(loose[1].left,11);
    assert.equal(Math.abs(loose[0].rollDegrees),90);
    assert.equal(Math.abs(loose[1].rollDegrees),90);
    const copy=Life.restore(JSON.stringify(s));
    assert.equal(Math.abs(copy.drops.find(o=>o.id===loose[0].id).rollDegrees),90);
    sameInventory(copy);
  })();

  for(const model of ['bike','moped']) (() => {
    const {s,w,act}=session();
    const vehicle=s.vehicles.find(v=>v.model===model);
    Object.assign(s.player,{x:vehicle.x+.9,z:vehicle.z});
    assert(FleetRules.action(s,w,vehicle.id,'seat').ok);
    act('hold','lighter');
    assert(!Things.item(s,w,'place').ok);
    act('drop');assert.equal(s.held,'');
    sameInventory(s);
  })();

  // The slot skips empty bottles. A cargo transfer cannot be performed from
  // a closed/remote glovebox, and an unavailable lighter never spends a cigarette.
  (() => {
    const {s,w,act}=session();
    assert(Things.add(s,'baltika9',2));
    act('hold','baltika9'); act('bind','4');
    const first=s.hand.uid;
    for(let i=0;i<5;i++) act('use');
    act('slot','4'); assert(s.hand.uid!==first); assert.equal(s.hand.left,4);
    assert(!Things.item(s,w,'put','car-lada/glovebox').ok);
    act('place','lighter');
    act('pickup','spawn-smokes');
    assert(!Things.item(s,w,'use').ok);
    assert.equal(s.hand.left,20);
    sameInventory(s);
  })();

  // Drag-to-bind keeps the hand untouched and remembers which bottle was selected.
  (() => {
    const {s,w,act}=session();
    assert(Things.add(s,'garage_lemon',2));
    const uid=s.bag[s.bag.length-1].uid;
    act('hold','lighter');
    act('bind','1/'+uid);
    assert.equal(s.held,'lighter');
    assert(!Things.item(s,w,'bind','1/nonexistent').ok);
    const restored=Life.restore(JSON.stringify(s));
    assert(Things.item(restored,w,'slot','1').ok);
    assert.equal(restored.hand.uid,uid);
    sameInventory(restored);
  })();

  // Inside each car the object respects the local seat and floor. Opening the
  // window allows a throw from the driver's actual side, including RHD.
  for(const model of ['lada','skyline','niva','uaz']) (() => {
    const {s,w,act}=session();
    const car=s.vehicles.find(c=>c.model===model);
    act('pickup','spawn-vodka');
    Object.assign(s.player,{x:car.x+1.5,z:car.z-1.6});
    assert(FleetRules.action(s,w,car.id,'seat').ok);
    assert(!Things.item(s,w,'drop').ok);
    car.speed=9;
    act('place');
    const d=s.drops.find(o=>o.cabin===car.id);
    assert(d); assert.equal(Math.sign(d.across),model==='skyline'?-1:1);
    const seat=d.h;
    car.speed=0;
    for(let i=0;i<20;i++) Things.drops(s,w,.02);
    assert(d.floor && d.h<seat);
    const reloaded=Life.restore(JSON.stringify(s));
    assert(reloaded.drops.some(o=>o.id===d.id && o.cabin===car.id && o.floor));
    act('pickup',d.id);
    assert(FleetRules.action(s,w,car.id,'windows').ok);
    car.speed=9;
    act('drop');
    const flying=s.drops.find(o=>o.id===d.id);
    assert.equal(flying.cabin,undefined);
    assert.equal(Math.sign(flying.across),model==='skyline'?1:-1);
    const forward=flying.vx*Math.sin(car.heading)-flying.vz*Math.cos(car.heading);
    assert(Math.abs(forward-car.speed)<1e-6);
    sameInventory(s);
  })();

  // T, G and inventory buttons share the same host-side check. A rejected
  // command must leave the exact item and the current gesture intact.
  (() => {
    const {s,w,act,run}=session();
    act('slot','4');
    const lamp=s.hand;
    function blocked(){
      const before=JSON.stringify([s.drops,s.bag,s.quick,s.gesture]);
      for(const command of ['place','drop']){
        for(const target of ['',lamp.uid]){
          const answer=Things.item(s,w,command,target);
          assert(!answer.ok && answer.message);
        }
      }
      assert.equal(s.hand,lamp);
      assert.equal(JSON.stringify([s.drops,s.bag,s.quick,s.gesture]),before);
      sameInventory(s);
    }
    Object.assign(s.player,{x:109,z:-92.1});
    assert(Life.interact(s,w,'estate-climb').ok);
    run(.5);assert(s.player.transit);blocked();
    run(1.5);assert(s.player.upstairs);blocked();
    assert(Life.interact(s,w,'estate-descend').ok);run(2);
    Object.assign(s.player,{x:107.9,z:-109.6});
    assert(Life.interact(s,w,'estate-enter').ok);run(1);
    assert(s.player.swimming);blocked();
    assert(Life.interact(s,w,'estate-outside').ok);run(1);
    Life.setting(s,'summer');
    const boat=s.boats[0];
    Object.assign(s.player,{x:boat.dx,z:boat.dz});
    assert(Life.interact(s,w,'boat-enter').ok);blocked();
    assert(Life.interact(s,w,'boat-exit').ok);
    const friend=Life.create(s.seed,'guest');
    Life.share(s,friend);
    Object.assign(s.player,{x:0,z:73});
    assert(Outing.action(friend,w,'lift',[s]).ok);
    assert(Outing.action(s,w,'accept',[friend]).ok);
    blocked(); // Immediately after the invitation, before the next tick.
    Life.step(s,w,{},.1,[{state:friend,input:{}}]);
    assert(s.player.riding);blocked();
    assert(!Things.item(s,w,'pickup','spawn-smokes').ok);
    assert(Outing.action(s,w,'down',[friend]).ok);
    act('place');act('pickup',lamp.uid);
    act('drop');sameInventory(s);
  })();

  // A placed object stays on a table, a thrown object cannot cross a wall,
  // and a roof load follows the car until inertia overcomes static friction.
  (() => {
    const {s,w,act,run}=session();
    act('pickup','spawn-vodka');
    Object.assign(s.player,{x:76,z:-96,heading:Math.PI/2});
    act('place'); run(1);
    const bottle=s.drops.find(o=>o.id==='spawn-vodka');
    assert.equal(bottle.h,.76);
    act('pickup',bottle.id);
    Object.assign(s.player,{x:4,z:20,heading:0});
    w.boxes.push({x:4,z:19,w:4,d:.10});
    act('drop'); run(2);
    const hit=s.drops.find(o=>o.id==='spawn-vodka');
    assert(hit.z>19 && hit.rest);
    Object.assign(s.player,{x:4,z:18.5});
    assert(!Things.item(s,w,'pickup',hit.id).ok,'cannot pick up through a wall');
    sameInventory(s);
  })();
  (() => {
    const {s,w,act}=session();
    act('pickup','spawn-crate');
    const car=s.vehicles[0];
    Object.assign(s.player,{x:car.x-1.55,z:car.z,heading:Math.PI/2});
    act('place');
    const crate=s.drops.find(o=>o.id==='spawn-crate');
    assert.equal(crate.roof,car.id);
    assert.equal(Life.restore(JSON.stringify(s)).drops.find(o=>o.id===crate.id).roof,car.id);
    const start=crate.z;
    for(let i=0;i<80;i++) {
      car.speed+=.06;car.z-=car.speed*.02;
      Things.drops(s,w,.02);
    }
    assert.equal(crate.roof,car.id);assert(crate.z<start-1);
    car.speed=0;
    for(let i=0;i<120;i++) Things.drops(s,w,.02);
    assert.equal(crate.roof,'');assert(crate.rest);
  })();
  (() => {
    const {s}=session();
    const old=JSON.parse(JSON.stringify(s));
    delete old.bag; delete old.smoke; delete old.quick; delete old.itemSerial;
    old.version=1;old.inventory.cigarettes=1;old.held='cigarettes';
    old.vehicles[0].cargo=['okhota'];
    const restored=Life.restore(old);
    assert.equal(restored.hand.left,20);
    assert.equal(restored.vehicles[0].cargoData[0].left,4);
    sameInventory(restored);
  })();
})();
