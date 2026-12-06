// Run by the native rules_runner with the very same library Unreal loads.
(function(){
function assert(ok, message){ if(!ok) throw new Error((message || 'assertion failed')+'\n'+new Error().stack); }
assert.equal = (a,b,m) => assert(Object.is(a,b),m || JSON.stringify([a,b]));
assert.deepEqual = (a,b) => assert(JSON.stringify(a)===JSON.stringify(b),'different saved objects');
const L=window.Life;
const target=(w,id)=>w.sites.find(v=>v.id===id);
const tick=(s,w,n,input={})=>{for(let i=0;i<Math.floor(n*4);i++)L.step(s,w,input,.25);};
const near=(s,w,id)=>Math.hypot(s.player.x-target(w,id).x,s.player.z-target(w,id).z);
function walk(s,w,x,z){
  const before=s.elapsed;
  while(Math.hypot(x-s.player.x,z-s.player.z)>.4&&s.elapsed-before<72&&s.status==='playing'){
    const yaw=Math.atan2(x-s.player.x,-(z-s.player.z));
    L.step(s,w,{forward:1,yaw},.04);
  }
  assert(Math.hypot(x-s.player.x,z-s.player.z)<.5,'Маршрут заблокирован: '+JSON.stringify({x,z,player:s.player}));
}
function visit(s,w,id,action){
  const t=target(w,id);walk(s,w,t.x,t.z);
  assert.equal(L.near(s,w)?.id,id, 'Неверный объект '+id);
  if(action)perform(s,w,action);
}
function perform(s,w,id){const r=L.interact(s,w,id);assert(r.ok,'Ошибка '+id+': '+r.message);}
function resources(s,items){for(const [id,n] of Object.entries(items))s.inventory[id]=n;}
function warp(s,w,id){const t=target(w,id);Object.assign(s.player,{x:t.x,z:t.z});}
function route(seed,choice='plot-pine'){
  const s=L.create(seed),w=L.world(s);
  assert.equal(L.restore(JSON.stringify(s)).seed,seed);
  assert.equal(L.objective(s,w).targetId,null);
  visit(s,w,'logs','gather');assert(!L.interact(s,w,'gather').ok);
  visit(s,w,'stack','gather');assert(L.craft(s,w,'cord').ok);
  if(choice==='plot-shore'){walk(s,w,-45,42);walk(s,w,-94,51);walk(s,w,-94,28);}
  if(choice==='plot-town'){walk(s,w,-10,-9);walk(s,w,-30,-24);walk(s,w,10,-66);walk(s,w,39,-54);walk(s,w,68,-68);}
  visit(s,w,choice,'build');assert.equal(s.home.siteId,choice);
  if(choice==='plot-shore'){walk(s,w,-88,3);walk(s,w,-88,-6);walk(s,w,-84,-11);walk(s,w,-64,-13);visit(s,w,'quarry','gather');visit(s,w,'millstock','gather');walk(s,w,-81,-11);walk(s,w,-80,3);}
  else if(choice==='plot-town'){visit(s,w,'gravel','gather');walk(s,w,69,-71);walk(s,w,39,-55);walk(s,w,10,-65);walk(s,w,8,-9);visit(s,w,'bridgepile','gather');walk(s,w,8,-9);walk(s,w,10,-65);walk(s,w,39,-55);walk(s,w,69,-71);}
  else {walk(s,w,-10,25);visit(s,w,'bank','gather');walk(s,w,-11,-10);visit(s,w,'millstock','gather');walk(s,w,-11,-10);walk(s,w,-9,24);}
  visit(s,w,choice,'cellar');assert(s.completed);
  perform(s,w,'store');const orig=s.home.stock[0];assert(orig);const prev=s.inventory[orig];perform(s,w,'retrieve');assert.equal(s.inventory[orig],prev+1);
  assert.deepEqual(L.restore(JSON.stringify(s)).home,s.home);
  return [s,w];
}
// The three rendered cabins are closed shells. The marker on their veranda remains usable.
for(const plotId of ['plot-pine','plot-shore','plot-town']){
  const s=L.create(719),w=L.world(s),plot=target(w,plotId);
  const cx=plot.x,cz=plot.z-w.homeShell.setback;
  assert.equal(w.homeShell.width,4.7);assert.equal(w.homeShell.depth,4.9);
  // A vacant lot is passable. Building from inside the future wall moves the player to the porch.
  warp(s,w,plotId);
  tick(s,w,.25,{forward:1,yaw:0});
  assert(s.player.z<plot.z-.8);
  resources(s,{log:5,board:8,cord:1,stone:3,clay:2});
  perform(s,w,'build');
  assert.equal(s.player.x,plot.x);assert.equal(s.player.z,plot.z);
  perform(s,w,'cellar');
  // Walk into all four walls from outside. The camera must stop before crossing the exterior.
  for(const [dx,dz] of [[1,0],[-1,0],[0,1],[0,-1]]){
    const half=dx?w.homeShell.width/2:w.homeShell.depth/2;
    s.player.x=cx+dx*(half+1.05); s.player.z=cz+dz*(half+1.05);
    tick(s,w,1,{forward:1,yaw:Math.atan2(-dx,dz)});
    const distance=(s.player.x-cx)*dx+(s.player.z-cz)*dz;
    assert(distance>=half && distance<half+.64,'Неверная граница дома '+plotId);
  }
  // Existing saves may contain an indoor player; normal outdoor positions must survive exactly.
  s.player.x=cx; s.player.z=cz;
  const restored=L.restore(JSON.stringify(s));
  assert.equal(restored.player.x,plot.x); assert.equal(restored.player.z,plot.z);
  assert(L.actions(restored,w).some(a=>a.id==='sleep' && a.enabled));
  walk(restored,w,plot.x+1.55,plot.z);walk(restored,w,plot.x-1.55,plot.z);
  const exterior=L.restore(JSON.stringify(restored));
  assert.equal(exterior.player.x,restored.player.x);assert.equal(exterior.player.z,restored.player.z);
}
for(const seed of [0,1,42,1971]){const [s]=route(seed);assert(s.completed);}
for(const choice of ['plot-shore','plot-town']){const [s]=route(55,choice);assert(s.completed);}
const s=L.create(12345),w=L.world(s);
function noteResult(id){const r=L.interact(s,w,id);assert(r.ok,r.message);return r;}
warp(s,w,'camp');const hour=s.hour;tick(s,w,420);assert(Math.abs(s.hour-hour)<.00001);assert.equal(s.day,2);
assert(!L.craftable(s,w,'cassette').ok);
for(let i=0;i<8;i++){resources(s,{water:5,berry:5});perform(s,w,'sleep');}
assert.equal(s.season,'winter');warp(s,w,'water');perform(s,w,'ice');resources(s,{can:2,salt:2,resin:2});
warp(s,w,'bench');assert(L.craft(s,w,'cassette').ok);
resources(s,{log:5,board:8,cord:1,stone:3,clay:2});warp(s,w,'plot-pine');perform(s,w,'build');perform(s,w,'cellar');perform(s,w,'install');assert(s.achievements.includes('january'));
for(let i=0;i<3;i++){resources(s,{water:5,berry:5});perform(s,w,'sleep');}
assert.equal(s.season,'spring');assert(s.achievements.includes('year'));assert.equal(s.inventory.ice,0);
warp(s,w,'mill');resources(s,{belt:2,bolt:1,log:5});perform(s,w,'fix');perform(s,w,'cut');perform(s,w,'cut');assert(!L.interact(s,w,'cut').ok);
warp(s,w,'gate');assert.equal(s.gate,'open');assert(!L.actions(s,w).some(a=>['give','insist','code'].includes(a.id)));
const initial=L.create(42),iw=L.world(initial);assert.equal(initial.gate,'open');initial.stats.health=100;
assert(!iw.sites.some(v=>v.kind==='lore'));assert(initial.secret);warp(initial,iw,'secret');perform(initial,iw,'gather');
initial.points=6;for(const k of L.skills)assert(L.learn(initial,k.id).ok);
warp(initial,iw,'gate');assert(!L.skills.some(k=>k.id==='vouch'));assert.equal(initial.gate,'open');assert(L.skill(initial,iw,'forecast').ok);assert(L.skill(initial,iw,'track').ok);assert(L.skill(initial,iw,'stealth').ok);
initial.inventory.can=1;assert(L.skill(initial,iw,'strip').ok);assert(L.skill(initial,iw,'mobile').ok);
resources(initial,{reed:4,cord:2,wire:2});assert(L.craft(initial,iw,'rod').ok);warp(initial,iw,'dock');initial.fishUntil=100;perform(initial,iw,'fish');assert(initial.achievements.includes('run'));assert(!L.interact(initial,iw,'fish').ok);
for(const kind of Object.keys(L.animalNames)){const a=initial.animals.find(v=>v.kind===kind);Object.assign(initial.player,{x:a.x,z:a.z});assert.equal(L.near(initial,iw)?.species,kind,JSON.stringify({kind,x:a.x,z:a.z,near:L.near(initial,iw)}));perform(initial,iw,'observe');if(kind==='deer')perform(initial,iw,'hunt');if(kind==='dog')perform(initial,iw,'feed');}
assert(initial.achievements.includes('fieldguide'));assert(initial.achievements.includes('dogmeal'));
const checkpoint=L.restore(JSON.stringify(initial));assert(checkpoint);assert.deepEqual(checkpoint.observed,initial.observed);assert.equal(checkpoint.secretTaken,true);
for(const raw of ['{',{},null,{...initial,inventory:{}},{...initial,animals:[1]}])assert.equal(L.restore(raw),null);
const dead=L.create(6),dw=L.world(dead);dead.stats.health=.01;dead.stats.water=0;dead.stats.food=0;tick(dead,dw,.5);assert.equal(dead.status,'lost');
const full=L.create(398),fw=L.world(full);tick(full,fw,55);assert.equal(full.activeEvent,null);assert.equal(L.objective(full,fw).targetId,null);
// The imported wheel and vehicle dynamics consume the same saved steering value.
const driver=L.create(62),road=L.world(driver),car=driver.vehicles[0];
assert(near(driver,road,'car-lada')<=5.2,'Starter Lada must be within reach');
warp(driver,road,'car-lada');perform(driver,road,'enter-car');
const parkedHeading=car.heading;tick(driver,road,.5,{strafe:1});
assert(car.steer>.9&&car.steer<1,'D turns the steering wheel smoothly');
assert.equal(car.heading,parkedHeading,'A parked car must not spin on the spot');
tick(driver,road,.5);assert(Math.abs(car.steer)<.04,'Steering returns to centre');
tick(driver,road,.5,{strafe:-1});assert(car.steer<-.9,'A turns left');
tick(driver,road,1,{forward:1,strafe:1});assert(car.speed>0&&car.heading>parkedHeading,'Steering drives vehicle yaw');
const savedDriver=L.restore(JSON.stringify(driver));assert.equal(savedDriver.vehicles[0].steer,car.steer);
const legacy=JSON.parse(JSON.stringify(driver));delete legacy.vehicles[0].steer;legacy.gate='hostile';
const migrated=L.restore(JSON.stringify(legacy));assert.equal(migrated.vehicles[0].steer,0);assert.equal(migrated.gate,'open');
car.health=30;resources(driver,{scrap:10,bolt:10});assert(!L.interact(driver,road,'repair-car').ok,'No roadside repair');
const garage=target(road,'garage');car.x=garage.x;car.z=garage.z;driver.player.x=car.x;driver.player.z=car.z;
perform(driver,road,'repair-car');assert.equal(car.health,100);
perform(driver,road,'exit-car');tick(driver,road,1);assert(Math.abs(car.steer)<.002,'Unoccupied wheel recentres');
// Road sweep: the centre cannot tunnel through a narrow tree between simulation frames.
const crash=L.create(92),cw=L.world(crash),cc=crash.vehicles[0];Object.assign(cc,{x:124,z:80,speed:18});
Object.assign(crash.player,{x:124,z:80});crash.drive.id=cc.id;cw.solids=[{x:124,z:74,radius:.2}];
tick(crash,cw,.5,{forward:1});assert(cc.health<100&&cc.impact>0,'Tree collision damages car');assert(cc.z>74,'Car stopped before tree');
cw.solids=[];Object.assign(cc,{x:124,z:90,speed:20,health:100});Object.assign(crash.player,{x:124,z:90});
tick(crash,cw,.5,{forward:1});assert(cc.gear>=3&&cc.rpm>850,'Automatic gearbox and engine RPM');
tick(crash,cw,.5,{forward:1,strafe:1,handbrake:true});assert(Math.abs(cc.slip)>.1,'Handbrake permits lateral slip');
cc.speed=0;assert(FleetRules.action(crash,cw,cc.id,'trunk').ok);assert(cc.trunk);
crash.inventory.five_lakes=2;assert(FleetRules.item(crash,cw,'hold','five_lakes').ok);
assert(FleetRules.action(crash,cw,cc.id,'cargo').ok);assert.equal(cc.cargo[0],'five_lakes');assert.equal(crash.inventory.five_lakes,1);
crash.held='';assert(FleetRules.action(crash,cw,cc.id,'cargo').ok);assert.equal(crash.inventory.five_lakes,2);
assert(FleetRules.action(crash,cw,cc.id,'glove').ok);assert(FleetRules.action(crash,cw,cc.id,'glovebox').ok);
const legacyThree=JSON.parse(JSON.stringify(crash));legacyThree.vehicles=legacyThree.vehicles.slice(0,3);
const upgraded=L.restore(JSON.stringify(legacyThree));assert.equal(upgraded.vehicles.length,4);assert(upgraded.vehicles.find(c=>c.id==='car-skyline'));
assert.equal(upgraded.vehicles[0].glovebox[0],'five_lakes');
const pickup=L.create(8),pw=L.world(pickup);assert(FleetRules.item(pickup,pw,'pickup','spawn-vodka').ok);assert.equal(pickup.inventory.five_lakes,1);
assert(FleetRules.item(pickup,pw,'use').ok);assert(pickup.stats.intoxication>0);
assert(FleetRules.item(pickup,pw,'pickup','spawn-crate').ok);assert(FleetRules.item(pickup,pw,'use').ok);assert.equal(pickup.inventory.okhota,12);
assert(FleetRules.item(pickup,pw,'hold','okhota').ok);assert(FleetRules.item(pickup,pw,'drop').ok);tick(pickup,pw,3);
assert(pickup.drops.some(d=>d.item==='okhota'&&d.h===0),'Thrown bottle lands on ground');
const wreck=L.create(27),ww=L.world(wreck),broken=wreck.vehicles[0];broken.health=0;
resources(wreck,{cash:5,scrap:2,bolt:2});warp(wreck,ww,broken.id);perform(wreck,ww,'tow-car');
warp(wreck,ww,broken.id);assert(!ww.obstacles.some(b=>Math.abs(broken.x-b.x)<b.w/2+.8&&Math.abs(broken.z-b.z)<b.d/2+.8),'Tow bay is outside buildings');
perform(wreck,ww,'repair-car');assert.equal(broken.health,100,'A completely broken parked car can be repaired');
})();
