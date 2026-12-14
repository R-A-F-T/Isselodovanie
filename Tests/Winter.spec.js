// Run with node Tests/run.js Winter.spec.js or the embedded rules runner.
(() => {
  'use strict';
  const F=FleetRules;
  const check=(test,why)=>assert(test,'Winter: '+why);
  function fixture(kind='packed',speed=14,model='lada'){
    const c={id:'a',name:'A',x:0,z:0,heading:0,model,speed};
    const s=F.prepare({status:'playing',vehicles:[c],drive:{id:c.id},player:{x:0,z:0},elapsed:0,
      weather:kind==='dry'?'clear':'snow',season:kind==='dry'?'summer':'winter',events:[]});
    const w={halfSize:1000,boxes:[],banks:[],ice:kind==='ice'?[[0,0,180]]:[],
      roads:kind==='deep'?[]:[{x1:0,z1:900,x2:0,z2:-900,width:kind==='slush'?7:9}]};
    const tick=(dt,input={})=>{F.drive(s,w,input,dt);s.elapsed+=dt;};
    return {s,w,c,tick};
  }
  {
    const [dry,packed,slush,deep,ice]=['dry','packed','slush','deep','ice'].map(k=>fixture(k,0));
    for(const f of [dry,packed,slush,deep,ice])f.tick(4,{forward:1});
    check(dry.c.surface==='asphalt'&&packed.c.surface==='packed'&&slush.c.surface==='slush'&&
      deep.c.surface==='deep'&&ice.c.surface==='ice','snow follows the underlying road');
    check(dry.c.speed>packed.c.speed&&packed.c.speed>slush.c.speed&&slush.c.speed>deep.c.speed&&
      deep.c.speed>0&&ice.c.speed<packed.c.speed,'acceleration reflects tyre grip and snow resistance');
    check(packed.c.snowDepth<slush.c.snowDepth&&slush.c.snowDepth<deep.c.snowDepth&&!deep.c.mud,'snow depth and clean body');
    const niva=fixture('deep',0,'niva');niva.tick(4,{forward:1});
    check(niva.c.speed>deep.c.speed,'off-road vehicle has more purchase in deep snow');
  }
  {
    const dry=fixture('dry'),packed=fixture(),ice=fixture('ice'),recover=fixture('ice');
    for(const f of [dry,packed,ice,recover])f.tick(.55,{strafe:1});
    check(ice.c.slip<packed.c.slip&&packed.c.slip<dry.c.slip&&ice.c.slip< -3,'rear slides out as grip falls');
    check(ice.c.x<packed.c.x&&ice.c.heading>.2,'body turns while the path carries straight on');
    ice.tick(.3);recover.tick(.3,{strafe:-1});
    check(Math.abs(recover.c.slip)<Math.abs(ice.c.slip)*.65,'countersteer catches a slide');
    recover.w.ice=[];recover.tick(1.5);
    check(recover.c.iceFactor===0&&Math.abs(recover.c.slip)<.08,'regains traction on leaving ice');
    for(const key of ['forward','handbrake']){
      const a=fixture('dry'),b=fixture(),c=fixture('ice');
      for(const f of [a,b,c])f.tick(1,{[key]:key==='forward'?-1:true});
      check(c.c.speed>b.c.speed&&b.c.speed>a.c.speed&&c.c.z<b.c.z,'longer ice braking distance with '+key);
    }
  }
  {
    const a=fixture(),b=fixture();
    for(const [f,x] of [[a,1.35],[b,-1.35]]){
      f.w.ice.push([x,-3,1.65],[x,-5,1.65]);
      f.tick(.33,{forward:-1});
      check(f.c.iceFactor===.5&&f.c.slip*x>.4,'braking with only one wheel track on ice');
    }
    check(Math.abs(a.c.heading+b.c.heading)<1e-6,'split traction mirrors with the contact side');
  }
  {
    const f=fixture(),g=fixture(),graze=fixture(),stone=fixture();
    f.w.banks.push([0,-5,2]);g.w.banks.push([0,-5,2],[0,-5,2]);
    graze.w.banks.push([1.9,-5,2]);stone.w.solids=[{x:0,z:-5,radius:2}];
    f.tick(.15);
    check(f.c.z> -3&&f.c.snowBank>.2&&f.c.snowBank<.75,'bumper feels the edge before centre arrives');
    f.tick(.3);g.tick(.45);graze.tick(.45);stone.tick(.45);
    check(f.c.snowBank>.9&&f.c.speed>0&&f.c.speed<7&&f.c.pitch<0,'nose dips and decelerates without rebound');
    check(g.c.speed>f.c.speed-.1&&g.c.speed<f.c.speed+.1,'overlapping snow circles never double the drag');
    check(graze.c.speed>f.c.speed&&graze.c.speed<11&&graze.c.heading>.04,'off-centre contact pulls the body');
    check(stone.c.impact&&stone.c.health<100&&stone.c.speed<0,'solid obstacles retain rebound and damage');
    f.tick(1,{handbrake:true});f.tick(5,{forward:-1});
    check(f.c.speed< -1&&f.c.snowBank===0&&f.c.z> -1,'reverse out from a stop');
    check(f.c.health===100&&!f.c.damage&&!f.c.impact&&!f.s.events.length,'no permanent snow damage');
    const fast=fixture('packed',48,'skyline');fast.w.banks.push([0,-9,2]);fast.tick(.5);
    check(fast.c.speed<15&&fast.c.health===100,'no tunnelling at high speed after a frame hitch');
  }
  {
    const dry=fixture('dry'),control=fixture('dry');
    dry.w.banks.push([0,-4,2]);dry.w.ice.push([0,0,10]);
    for(const f of [dry,control])f.tick(.45,{forward:1,strafe:-1});
    assert.deepEqual(dry.c,control.c,'winter geometry has no effect on a dry world');
    const a=fixture('ice'),b=fixture('ice');
    for(const [f,n] of [[a,1],[b,30]])for(const strafe of [1,-1])
      for(let i=0;i<n;i++)f.tick(.5/n,{strafe});
    check(Math.hypot(a.c.x-b.c.x,a.c.z-b.c.z)<.04&&Math.abs(a.c.slip-b.c.slip)<.04,'stable substeps at 60 Hz and 500 ms');
    b.tick(3,{strafe:1,handbrake:true});b.tick(12,{handbrake:true});
    check(b.c.speed===0&&b.c.slip===0&&Number.isFinite(b.c.heading),'slides settle at rest');
    b.c.slip=2;b.tick(.1);
    check(b.s.player.moving&&!F.action(b.s,b.w,b.c.id,'seat').ok&&!F.action(b.s,b.w,b.c.id,'ignition').ok,
      'a sideways slide is still moving for exits and parked controls');
  }
  {
    const s=Life.create(92),w=Life.world(s),c=s.vehicles[0];
    check(w.ice.length>10&&w.banks.length>100,'shared map has both winter features');
    const map=JSON.stringify([w.ice,w.banks]);
    Life.setting(s,'snow');F.tickCabins(s,w,.02);
    check(c.snowDepth>0||c.iceFactor>0,'season switch updates parked cars too');
    Life.setting(s,'summer');F.tickCabins(s,w,.02);
    check(!c.snowDepth&&!c.snowBank&&!c.iceFactor,'thaw clears snow contact');
    for(const k of ['iceFactor','snowDepth','snowBank'])delete c[k];
    const old=Life.restore(JSON.stringify(s)),restored=Life.world(old);
    check(old.vehicles[0].snowBank===0&&old.vehicles[0].iceFactor===0,'legacy saves initialise the new fields');
    check(JSON.stringify([restored.ice,restored.banks])===map,'same snow after save and reload');
    check(!old.banks&&!old.ice,'geometry stays out of saves');
  }
  {
    const s=Life.create(92),w=Life.world(s),start=s.traffic[0];
    const simulate=(season,ice,banks)=>{
      const v={...start,slip:1.6,speed:5};
      const state={...s,season,traffic:[v],vehicles:[]};
      const map=Object.assign(Object.create(w),{ice,banks});
      for(let i=0;i<20;i++)Tract.tick(state,map,.02);
      return v;
    };
    const spot=[[start.x,start.z,15]];
    const dry=simulate('summer',spot,spot),snow=simulate('winter',[],[]),
      slick=simulate('winter',spot,[]),bank=simulate('winter',[],spot);
    check(dry.slip<snow.slip&&snow.slip<slick.slip,'traffic needs longer to recover on ice');
    check(bank.speed>0&&bank.speed<snow.speed&&snow.speed<dry.speed,'traffic slows on snow and ploughs into banks');
  }
})();
