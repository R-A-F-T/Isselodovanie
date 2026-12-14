// Run with node Tests/run.js Fleet.spec.js or in the embedded VM.
(() => {
  'use strict';
  function check(condition,message){if(!condition)throw Error('Fleet: '+message);}
  const F=FleetRules;
  function fixture(model='lada'){
    const c={id:'a',name:'A',x:0,z:0,heading:0,model};
    const s=F.prepare({status:'playing',vehicles:[c],drive:{id:c.id},player:{x:0,z:0,id:'solo'},
      elapsed:0,weather:'clear',season:'summer',traffic:[],events:[]});
    const w={halfSize:1000,boxes:[],lakes:[],sites:[],obstacles:[],solids:[],
      roads:[{x1:0,z1:900,x2:0,z2:-900,width:9}]};
    const tick=(dt,input={forward:1})=>{F.drive(s,w,input,dt);s.elapsed+=dt;};
    return {s,w,c,tick};
  }

  // Scope full-map fixtures to separate calls. QuickJS retains local slots
  // until a function returns, even if a nested block has ended.
  // Exercise the real spawns. In v1 the UAZ started inside the garage wall.
  for(const model of ['lada','skyline','niva','uaz']){
    const s=Life.create(92),c=s.vehicles.find(v=>v.model===model),{x,z}=c;
    const w=Life.world(s);
    check(c.x===x&&c.z===z,model+' spawn must be valid without relocation');
    check(!F.walkable(s,w,c.x,c.z),model+' cannot be walked through');
    const side=model==='skyline'?1:-1;
    Object.assign(s.player,{x:x+Math.cos(c.heading)*1.58*side,z:z+Math.sin(c.heading)*1.58*side});
    check(F.walkable(s,w,s.player.x,s.player.z),model+' has space by the door');
    check(Life.interact(s,w,'enter-car').ok,model+' can be entered');
    for(let i=0;i<4;i++)Life.step(s,w,{forward:1},.5);
    check(c.impact===0&&Math.hypot(c.x-x,c.z-z)>4,model+' can pull away');
    check(!Life.interact(s,w,'exit-car').ok,model+' cannot jump out at speed');
    for(let i=0;i<4;i++)Life.step(s,w,{handbrake:true},.5);
    check(Life.interact(s,w,'exit-car').ok&&F.walkable(s,w,s.player.x,s.player.z),model+' safe exit');
  }
  (()=>{
    const s=Life.create(92);Life.setting(s,'summer');
    const w=Life.world(s);
    Object.assign(s.player,{x:3,z:72});
    for(let i=0;i<8;i++)Life.step(s,w,{forward:1,sprint:true},.2);
    check(s.player.z>71&&s.player.z<72,'player stops before the starter Lada');
    check(!F.walkable(s,w,78,-96)&&!F.walkable(s,w,88,-77),'table and shop are solid');
    check(!F.walkable(s,w,65,105),'monument island is solid');
    check(F.walkable(s,w,-795,1049.7)&&!F.walkable(s,w,-795,1048),'shelter has an open front and a solid back');
    check(F.walkable(s,w,39,-41)&&!F.walkable(s,w,30,-41),'only the bridge crosses the water');
    check(F.walkable(s,w,-19.8,17)&&!F.walkable(s,w,-19.8,18),'western fishing dock has a walkable deck');
    check(F.walkable(s,w,62,-35.4)&&!F.walkable(s,w,63,-35.4),'eastern fishing dock has a walkable deck');
    const c=s.vehicles[0];Object.assign(c,{x:78,z:-89,heading:0,speed:14});
    s.drive.id=c.id;
    Life.step(s,w,{forward:1},.5);
    check(c.impact>0&&c.z>-94,'table also stops a moving car');
  })();

  for(const kind of ['tree','wall','car','traffic','water']){
    const {s,c,w,tick}=fixture('skyline');
    c.speed=48;
    if(kind==='tree')w.solids.push({x:.9,z:-9,radius:.05});
    if(kind==='wall')w.boxes.push({x:0,z:-9,w:50,d:.035,heading:.4});
    if(kind==='water')w.lakes.push({x:0,z:-15,rx:10,rz:6});
    if(kind==='car'){
      s.vehicles.push({id:'b',model:'niva',x:.2,z:-9,heading:.61});
      F.prepare(s);
    }
    if(kind==='traffic')s.traffic.push({x:0,z:-9,w:2,d:4.7,heading:Math.PI});
    tick(.5);
    check(c.impact===1&&c.health<100&&c.z>-8,'no high-speed tunnelling through '+kind);
    if(kind==='car')check(s.vehicles[1].health<100,'impact is shared with the parked vehicle');
  }
  {
    const {s,w,c,tick}=fixture();
    c.speed=20;c.heading=1.28;
    w.boxes.push({x:0,z:-3,w:100,d:.05});
    tick(.5);
    check(c.x>7&&c.z>-2&&c.speed>10&&c.health>80,'glancing impact retains tangential speed');
    w.boxes=[];w.solids=[{x:0,z:0,radius:.1}];
    check(!F.walkable(s,w,0,0),'new Unreal vegetation rebuilds the index');
    w.solids=[];w.boxes.push({x:0,z:0,w:2,d:2,top:.76});
    check(F.clear(s,w,0,0,.08,null,1.3)&&!F.clear(s,w,0,0,.08),'throw over, not through, a table');
  }

  {
    const {s,w,c,tick}=fixture();
    w.boxes.push({x:-1.12,z:0,w:.05,d:6});
    check(F.action(s,w,c.id,'seat').ok&&s.player.x>1,'blocked driver door uses the passenger side');
    check(F.action(s,w,c.id,'passenger').ok,'passenger seat available');
    tick(.3);
    check(c.speed===0&&c.z===0,'passenger has no throttle');
    check(F.action(s,w,c.id,'switch-seat').ok,'can take the wheel');
    tick(.3);
    check(c.speed>0&&c.z<0,'driver controls enabled');
  }
  {
    const {s,w,c,tick}=fixture();
    c.speed=18;
    s.vehicles.push({id:'b',model:'lada',x:0,z:-8,heading:Math.PI,speed:18});
    F.prepare(s);
    const other={...s,drive:{id:'b',seat:'driver'},player:{x:0,z:-8}};
    F.setPlayers(w,[s,other]);
    for(let i=0;i<30;i++){
      tick(.01,{});
      F.drive(other,w,{},.01);
      check(c.z-s.vehicles[1].z>=4.15,'moving cars must remain separated');
    }
    check(s.vehicles.every(v=>v.speed<0&&v.impact===1),'head-on collision transfers momentum to both cars');
    s.vehicles.pop();
    Object.assign(c,{speed:18,heading:0,x:0,z:0,slip:0,health:100});
    other.drive.id=null;Object.assign(other.player,{x:0,z:-8});
    for(let i=0;i<90;i++)tick(.01);
    check(c.z>-5.63&&c.health===100,'stops before another player on foot');
  }
  {
    const call=(name,...args)=>JSON.parse(alderDispatch(name,JSON.stringify(args))).value;
    const host=()=>call('lifeSnapshot').state;
    const peer=part=>call('lifePeerAction','p1','vehicle','car-lada',part);
    call('lifePreview',17);
    check(call('lifeJoin','p1'),'join shared session');
    check(call('lifeVehicleAction','car-lada','seat').ok,'host becomes driver');
    check(!peer('seat').ok&&peer('passenger').ok&&!peer('switch-seat').ok,'seat reservations are exclusive');
    call('lifeTick',0,1,0,false,false,.35,false);
    const steer=host().vehicles[0].steer;
    check(steer>.8&&peer('seat').ok&&host().vehicles[0].steer===steer,'exiting passenger does not reset steering');
    check(peer('passenger').ok&&call('lifeVehicleAction','car-lada','seat').ok,'driver can get out');
    check(peer('switch-seat').ok,'passenger can move into vacant driver seat');
    call('lifeInput','p1',1,0,0,false,false,false);
    call('lifeTick',0,0,0,false,false,.25,false);
    check(host().vehicles[0].speed>0,'guest accelerates the shared car');
    call('lifeLeave','p1');
    check(host().vehicles[0].speed===0,'disconnect parks the car');
  }
  {
    const {s,w,c}=fixture();
    w.boxes.push({x:0,z:0,w:6,d:6});
    c.cargo=['water'];c.damage=59;c.health=41;
    F.recover(s,w);
    const z=c.z;
    check(Math.abs(z)>5&&s.player.z===z,'recover invalid position on load');
    check(c.x>1&&c.heading===0,'roadside assistance respects the direction and lane');
    F.recover(s,w);
    check(z===c.z&&c.damage===59&&c.health===41,'load recovery is idempotent and preserves damage');
    check(F.action(s,w,c.id,'recover').ok&&c.damage===0&&c.health===100&&c.cargo[0]==='water','free roadside help preserves cargo');
    check(F.action(s,w,c.id,'seat').ok&&F.walkable(s,w,s.player.x,s.player.z),'assistance provides a safe exit');
  }
  {
    const dry=fixture(),wet=fixture(),off=fixture(),fast=fixture('skyline');
    wet.s.weather='rain';off.w.roads=[];
    for(const t of [dry,wet,off,fast])for(let i=0;i<5;i++)t.tick(.5);
    check(dry.c.surface==='asphalt'&&off.c.surface==='grass','surface follows road geometry');
    check(dry.c.speed>wet.c.speed&&wet.c.speed>off.c.speed&&fast.c.speed>dry.c.speed,'weather, surface and engine affect grip');
    check(off.c.bounce!==0&&dry.c.pitch>0&&dry.c.gear>1,'suspension, weight transfer and automatic gears');
    dry.tick(.3,{handbrake:true,strafe:1});
    check(dry.c.braking&&Math.abs(dry.c.slip)>.1&&Math.abs(dry.c.roll)>.1,'handbrake produces side slip and body lean');
  }

  // Drive the real lane follower into active contacts in both orders. The
  // difference from a wall is visible in each car's post-impact velocity.
  {
    function impact(model,playerSpeed,vanSpeed,offAxis=0){
      const s=Life.create(4);Life.setting(s,'summer');
      const w=Life.world(s),car=s.vehicles.find(a=>a.model===model),van=s.traffic[0];
      s.traffic=[van];
      const x=van.x,z=van.z;
      Object.assign(car,{x:x-(offAxis?3:0),z:z+(playerSpeed>vanSpeed?10:-7),speed:playerSpeed,heading:offAxis});
      van.speed=vanSpeed;s.drive.id=car.id;F.setPlayers(w,[s]);
      let first=null;
      for(let i=0;i<130;i++){
        s.elapsed+=.01;Tract.tick(s,w,.01);F.drive(s,w,{},.01);
        if(!first&&car.impact)first={own:car.speed,other:van.speed};
        if(!offAxis)check(Math.abs(car.z-van.z)>4.4,'traffic and driver stay separated');
      }
      check(first&&car.impact===1&&car.health<100&&van.shock>0&&van.dent>0,'both bodies react to a single impact');
      return {first,car,van};
    }
    const a=impact('lada',30,6),b=impact('uaz',28,6),c=impact('skyline',30,6,.22);
    check(a.first.own>8&&a.first.other>10,'rear-end does not bounce the driver backwards');
    check(b.first.other>a.first.other&&b.car.health>a.car.health,'heavier UAZ transfers more momentum');
    check(Math.abs(c.van.offset)>.1&&Math.abs(c.van.skew)>.01,'oblique impact displaces and spins the other car');
    const d=impact('lada',2,22);
    check(d.first.own>10&&d.first.other<19,'van striking the rear of a slow player also transfers momentum');
  }
  {
    const {s,c,w,tick}=fixture();
    const press=id=>F.action(s,w,c.id,id).ok;
    check(press('ignition')&&!c.ignition&&!press('blower'),'heater requires ignition');
    tick(.3);check(c.speed===0&&c.rpm===0,'no drive with engine off');
    check(press('ignition')&&c.ignition&&c.rpm===850,'restart');
    check(press('hazards')&&press('interior')&&press('tree')&&press('alloys')&&press('tint')&&press('stripe'),'cabin switches and trim');
    for(let i=1;i<=4;i++)check(press('wipers')&&c.wipers===i%4,'wiper mode');
    s.weather='storm';
    for(let i=0;i<1000;i++)F.tickCabins(s,w,.02);
    const fog=c.fog;
    check(fog>.23&&press('blower'),'windscreen fogs up in a storm');
    for(let i=0;i<210;i++)F.tickCabins(s,w,.02);
    check(c.fog<fog*.12,'blower clears the windscreen');
    w.roads=[];for(let i=0;i<8;i++)tick(.5);
    check(c.mud>0&&!press('wash')&&!press('stripe')&&!press('ignition'),'no wash, tuning or key removal at speed');
    for(let i=0;i<8;i++)tick(.5,{handbrake:true});
    check(c.speed===0&&!press('wash'),'cannot wash out on the road');
    w.sites.push({x:c.x,z:c.z,id:'tract-wash'});
    check(press('wash')&&c.mud===0,'wash bay cleans bodywork');
  }
  {
    const {s,c,w,tick}=fixture('niva');
    const camper={id:'b',model:'camper',name:'Camper',x:0,z:7,heading:0};
    s.vehicles.push(camper);F.prepare(s);
    check(F.action(s,w,c.id,'tow').ok&&c.tow==='b','can attach an aligned trailer');
    for(let i=0;i<150;i++){
      tick(.02,{forward:1,strafe:i>62?.12:0});F.tickCabins(s,w,.02);
      check(Math.hypot(c.x-camper.x,c.z-camper.z)>4,'tow rig cannot overlap');
    }
    check(camper.z<0&&camper.heading>.01&&camper.wheelAngle!==0,'caravan follows and articulates');
    for(let i=0;i<150;i++){tick(.02,{handbrake:true});F.tickCabins(s,w,.02);}
    check(F.action(s,w,c.id,'tow').ok&&!c.tow,'can disconnect stopped trailer');
    s.drive.id=null;Object.assign(s.player,{x:camper.x+1.6,z:camper.z});
    check(!F.action(s,w,camper.id,'seat').ok,'caravan cannot be driven from cargo box');
  }
  for(const model of ['bike','moped']){
    const s=Life.create(42),w=Life.world(s),c=s.vehicles.find(v=>v.model===model);
    Object.assign(s.player,{x:c.x-1,z:c.z});
    check(!F.action(s,w,c.id,'passenger').ok&&F.action(s,w,c.id,'seat').ok,'one saddle on '+model);
    check(!F.action(s,w,c.id,'switch-seat').ok,'no passenger swap');
    check(!F.action(s,w,c.id,'trunk').ok,'no car storage on '+model);
    for(let i=0;i<75;i++)Life.step(s,w,{forward:1,strafe:i<60?0:.65},.02);
    check(c.speed>1&&Math.abs(c.roll)>.2&&c.wheelAngle!==0,model+' moves, leans and spins wheels');
    for(let i=0;i<75;i++)Life.step(s,w,{handbrake:true},.02);
    check(F.action(s,w,c.id,'seat').ok,'dismount '+model);
  }

  {
    const {s,c,w}=fixture();
    const guest={...s,drive:{id:null,seat:'driver'},player:{id:'guest',x:0,z:2.86}};
    const next={...s,drive:{id:null,seat:'driver'},player:{id:'other',x:.9,z:2.97}};
    F.setPlayers(w,[s,guest,next]);
    check(!F.action(guest,w,c.id,'boot').ok,'closed trunk denies entry');
    check(F.action(s,w,c.id,'trunk').ok&&F.action(guest,w,c.id,'boot').ok,'open trunk accepts guest');
    check(guest.drive.seat==='boot'&&!F.action(next,w,c.id,'boot').ok,'single boot seat');
    check(!F.action(s,w,c.id,'trunk').ok&&!F.action(guest,w,c.id,'switch-seat').ok,'cannot close or switch');
    F.drive(guest,w,{forward:1},.5);
    check(c.speed===0&&!F.action(guest,w,c.id,'ignition').ok,'boot passenger has no controls');
    F.drive(s,w,{forward:1},.5);
    check(c.speed>1&&!F.action(guest,w,c.id,'seat').ok,'cannot dismount a moving vehicle');
    F.drive(s,w,{handbrake:true},.5);
    F.drive(guest,w,{},.01);
    check(F.action(guest,w,c.id,'seat').ok&&guest.player.z>c.z+2.5,'rear exit at rest');
    check(F.action(s,w,c.id,'trunk').ok&&!c.trunk,'trunk closes after exit');
  }


  // Effective wheel power determines the top half of each acceleration run.
  // Simulate the same clean, flat test strip with a hitch-free steering input.
  {
    function sprint(model,dt,loaded=false){
      const f=fixture(model);
      if(loaded)F.setPlayers(f.w,[f.s,{...f.s,drive:{id:'a',seat:'passenger'}}]);
      while(f.c.speed<100/3.6&&f.s.elapsed<34)f.tick(dt);
      check(f.c.speed>=100/3.6&&f.c.gear>=4&&f.c.rpm>2200,model+' reaches 100 km/h under its own power');
      return f.s.elapsed;
    }
    const a=sprint('lada',1/30);
    check(a>=14&&a<17&&Math.abs(a-sprint('lada',1/120))<.08,'VAZ acceleration and frame independence');
    check(sprint('lada',.02,true)>a+.6,'carrying a passenger makes a measurable difference');
    const order=['skyline','mark2','bmw','priora','vaz2114','volga','vaz2109','lada','niva','uaz'];
    let last=0;
    for(const model of order){
      const time=sprint(model,.03);check(time>last,model+' has independent gearing and engine output');last=time;
    }
  }
  (()=>{
    const s=Life.create(245),w=Life.world(s),desk=w.sites.find(t=>t.kind==='dealer');
    check(desk&&F.showroom.length===7+(globalThis.AutoPark?.entries.length||0),'dealer entrance and stock');
    Object.assign(s.player,{x:desk.x,z:desk.z});
    check(Life.near(s,w)===desk&&Life.actions(s,w).length===F.showroom.length,'all showroom models can be selected');
    for(const [model,,x,z] of F.showroom){
      const c=s.vehicles.find(v=>v.model===model);
      check(c.x===x&&c.z===z,model+' has a clear forecourt stall');
      check(!F.collect(s,w,'get-'+model,[{drive:{id:c.id}}]).ok,'cannot summon another player’s vehicle');
    }
    const quad=s.vehicles.find(v=>v.model==='quad');
    check(Life.interact(s,w,'get-quad').ok&&quad.z>-105,'free handover to pickup lane');
    Object.assign(s.player,{x:quad.x+1.23,z:quad.z});
    check(!F.action(s,w,quad.id,'passenger').ok&&F.action(s,w,quad.id,'seat').ok,'single-seat quad');
    Life.step(s,w,{forward:1},.5);
    check(quad.speed>1&&quad.wheelAngle!==0,'ATV drives');
  })();
  {
    const {s,c,w,tick}=fixture();
    const press=id=>F.action(s,w,c.id,id).ok;
    check(press('left-signal')&&c.signal===-1&&c.blink,'turn relay starts on the selected side');
    tick(.36);F.tickCabins(s,w,.36);
    check(!c.blink&&press('right-signal')&&c.signal===1,'opposite switch cancels previous side');
    tick(.31,{forward:1,strafe:1});tick(.41,{forward:1});F.tickCabins(s,w,.01);
    check(!c.signal&&!c.blink,'indicator cancels when wheel returns');
    tick(.5,{handbrake:true});
    check(press('windows')&&!press('arm-out'),'wait for the pane to travel');
    F.tickCabins(s,w,.3);check(c.windowOpen>.2&&c.windowOpen<.8,'window is part-open');
    F.tickCabins(s,w,.6);check(press('arm-out')&&s.drive.armOut,'arm can rest on sill');
    check(press('windows')&&!s.drive.armOut,'closing retracts arm');
    check(press('tree'),'pendant attached');tick(.35);
    check(Math.abs(c.swing)>.5,'pendant responds to acceleration');
    c.speed=22;w.boxes.push({x:c.x,z:c.z-4,w:30,d:.1});
    tick(.25);
    check(c.frontBar&&c.brokenL&&c.brokenR&&!c.rearBar,'front collision breaks lamps and dislodges bumper');
    const place={...c.frontBar};tick(.3);
    check(c.frontBar.x===place.x&&c.frontBar.z===place.z,'separated bumper has its own world pose');
    F.repair(c);check(!c.brokenL&&!c.frontBar&&!c.damage,'garage restores lamps and bumper');
  }
  {
    const f=fixture(),g=fixture();
    f.w.roads[0].ring=true;f.w.roads[0].start=0;f.w.roads[0].z1=0;
    for(const q of [f,g])Object.assign(q.c,{z:-22.8,x:1.68,speed:5});
    for(let i=0;i<8;i++){f.tick(.02,{});g.tick(.02,{});}
    check(Math.abs(f.c.roll-g.c.roll)>.02&&Math.abs(f.c.bounce-g.c.bounce)>.001,'wheelbase and offset affect suspension over road patch');
  }
  (()=>{
    const s=Life.create(9),w=Life.world(s),c=s.vehicles[0],act=id=>F.action(s,w,c.id,id);
    check(act('seat').ok,'in cabin');
    check(Things.item(s,w,'hold','water').ok&&act('place-cup').ok,'drink fits the holder');
    check(Things.item(s,w,'hold','lighter').ok&&!act('place-cup').ok&&act('place-dash').ok,'small prop fits dash only');
    const plate=c.plate;
    for(let i=0;i<7;i++){check(act('plate-next').ok&&act('plate-focus').ok,'choose character or region');}
    check(plate!==c.plate&&plate.slice(6)!==c.plate.slice(6),'custom plate and region');
    Life.step(s,w,{forward:1},.5);
    check(!act('plate-next').ok,'plate changes are blocked while moving');
    const restored=Life.restore(JSON.stringify(s));
    check(restored.vehicles[0].plate===c.plate,'plates persist');
    const shelves=restored.drops.filter(d=>d.shelf);
    check(shelves.length===2&&shelves[0].shelf==='cup'&&!shelves[0].floor&&shelves[1].shelf==='dash','shelf anchors survive save');
    check(Things.item(restored,Life.world(restored),'pickup',shelves[0].id).ok,'retrieve the same drink');
  })();

  // Validate both traffic lanes round the entire built-in loop, including
  // the monument. Ignore live cars that happen to occupy the tested lane.
  (()=>{
    const s=Life.create(5),w=Life.world(s);
    s.traffic=[];
    const van={w:2,d:4.7};
    for(const side of [-1.72,1.72])for(const r of w.ring){
      const dx=r.x2-r.x1,dz=r.z2-r.z1,len=Math.hypot(dx,dz);
      for(let d=0;d<len;d+=2){
        const p={x:r.x1+(dx*d-dz*side)/len,z:r.z1+(dz*d+dx*side)/len,heading:Math.atan2(dx,-dz)};
        check(F.canMoveTraffic(s,w,van,p),'blocked lane at '+p.x+', '+p.z);
      }
    }
    check(!F.canMoveTraffic(s,w,van,{x:s.player.x,z:s.player.z,heading:0}),'traffic respects pedestrians');
  })();

  // Eight laps through the real driving model. After placing each test car on
  // the start line the controller only sends discrete W/A/S/D commands.
  function lap(model,direction){
    const s=Life.create(92);Life.setting(s,'summer');
    const w=Life.world(s),c=s.vehicles.find(v=>v.model===model);
    s.traffic=[];s.drive.id=c.id;
    const lane=[],offset=1.72*direction;
    for(const r of w.ring){
      const dx=r.x2-r.x1,dz=r.z2-r.z1,len=Math.hypot(dx,dz),steps=Math.ceil(len);
      for(let i=0;i<steps;i++)lane.push({x:r.x1+dx*i/steps-dz/len*offset,z:r.z1+dz*i/steps+dx/len*offset});
    }
    if(direction<0)lane.reverse();
    const at=i=>lane[i%lane.length],distance=p=>Math.hypot(c.x-p.x,c.z-p.z);
    Object.assign(c,at(0),{heading:Math.atan2(at(1).x-at(0).x,at(0).z-at(1).z)});
    const dt=direction>0?1/30:1/60;
    // Brake before the new tightening bends. Estimate a safe corner speed
    // from three points on the lane, with ~4 m/s² lateral acceleration.
    const speeds=lane.map((p,i)=>{
      const a=at(i+lane.length-11),b=at(i+11);
      const turn=Math.abs((p.x-a.x)*(b.z-p.z)-(p.z-a.z)*(b.x-p.x));
      return Math.min(20,Math.sqrt(4*11**3/(turn+.01)));
    });
    let progress=0;
    while(progress<lane.length&&s.elapsed<w.ringLength/12+65){
      let nearest=progress;
      for(let i=1;i<=5;i++)if(distance(at(progress+i))<distance(at(nearest)))nearest=progress+i;
      progress=nearest;
      const aim=at(progress+Math.round(3+.55*c.speed));
      const angle=Math.atan2(aim.x-c.x,c.z-aim.z)-c.heading;
      const steer=Math.atan(5*Math.sin(angle)/distance(aim))*(1+(c.speed*.048)**2)/.54;
      let speed=Math.min(20,5+Math.max(0,Math.abs(c.x)-137,Math.abs(c.z)-137)*.26);
      for(let d=0;d<=48;d+=4)speed=Math.min(speed,Math.sqrt(speeds[(progress+d)%lane.length]**2+8*d));
      const forward=c.speed<speed?1:c.speed>speed+.8?-1:0;
      const strafe=Math.abs(steer-c.steer)>.07?Math.sign(steer-c.steer):0;
      F.drive(s,w,{forward,strafe},dt);
      s.elapsed+=dt;
      if(c.impact||c.surface!=='asphalt')throw Error(model+' '+direction+' left the lane at '+c.x+', '+c.z+' surface '+c.surface+' impact '+c.impact+' speed '+c.speed);
    }
    check(progress>=lane.length&&Math.abs(c.odometer-w.ringLength)<50,model+' completes a full lap');
  }
  for(const model of ['lada','skyline','niva','uaz'])for(const direction of [1,-1])lap(model,direction);
})();
