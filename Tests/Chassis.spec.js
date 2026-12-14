// Simulate pedal and steering inputs. Measure displacement from two poses
// in the world, independently of the values displayed by the dashboard.
(() => {
  'use strict';
  const F=FleetRules;
  const check=(test,why)=>assert(test,'Chassis: '+why);
  function rig(model='lada',speed=14,surface='ice'){
    const c={id:'ours',name:'A',x:0,z:0,heading:0,model,speed};
    const s=F.prepare({status:'playing',vehicles:[c],drive:{id:c.id},player:{x:0,z:0},
      weather:'snow',season:'winter',elapsed:0,events:[]});
    const w={halfSize:1000,boxes:[],banks:[],lakes:surface==='ice'?[{x:0,z:0,rx:160,rz:120}]:[],
      roads:surface==='deep'?[]:[{x1:0,z1:900,x2:0,z2:-900,width:10.2}]};
    const tick=(dt,input={})=>{F.drive(s,w,input,dt);s.elapsed+=dt;};
    const use=part=>F.action(s,w,c.id,part);
    return {s,w,c,tick,use};
  }
  {
    for(const direction of [1,-1]){
      const {tick,c}=rig();
      const input={forward:1,strafe:direction};
      tick(1.3,input);
      const {x,z,heading}=c;
      tick(.1,input);
      const dx=c.x-x,dz=c.z-z;
      const forward=dx*Math.sin(heading)-dz*Math.cos(heading);
      const lateral=dx*Math.cos(heading)+dz*Math.sin(heading);
      check(x*direction>2.2&&heading*direction>1.45,'front contact actually turns the trajectory');
      check(-direction*lateral>.85&&Math.abs(forward)<.35,'moves sideways across the door by a metre in 100 ms');
      check(Math.hypot(c.speed,c.slip)<14.8,'yaw alone cannot add kinetic energy');
    }
    const caught=rig(),loose=rig();
    for(const a of [caught,loose])a.tick(.69,{forward:1,strafe:1});
    caught.tick(.33,{strafe:-1});
    loose.tick(.33);
    check(Math.abs(caught.c.yawRate)<.1&&Math.abs(loose.c.yawRate)>.25,'opposite lock arrests yaw');
    caught.tick(1.4);
    check(caught.c.speed>9&&Math.abs(caught.c.slip)<.2&&caught.c.x>8,'recovers through the bend at speed');
    const spin=rig(),hand={handbrake:true,strafe:1};
    spin.tick(1.45,hand);
    check(Math.abs(spin.c.heading-Math.PI)<.17&&spin.c.speed< -9,'180° keeps momentum when the nose faces back');
    spin.tick(2.85,hand);
    check(spin.c.heading>2*Math.PI&&spin.c.speed>5,'full handbrake spin');
    spin.tick(13,{handbrake:true});
    check(Math.hypot(spin.c.speed,spin.c.slip)<.05&&Math.abs(spin.c.yawRate)<.01,'spin settles without a runaway oscillation');
  }
  {
    const models=['lada','skyline','vaz2114'];
    const [rear,both,front]=models.map(model=>{
      const a=rig(model);
      a.tick(.85,{forward:1,strafe:1});
      return a.c;
    });
    check(rear.drivetrain==='rwd'&&both.drivetrain==='awd'&&front.drivetrain==='fwd','driven axles are assigned by model');
    check(Math.abs(rear.slip)>Math.abs(both.slip)+2&&Math.abs(both.slip)>Math.abs(front.slip)+2,
      'RWD oversteers while a FWD car pulls itself out under power');
    for(const model of models){
      const {tick,c}=rig(model,0);
      tick(1,{forward:1});
      check(c.spin>.7&&c.rpm>2900&&c.speed<1,'wheelspin and revs while the body has barely moved');
      check(!!c.frontSpin===(model!=='lada')&&!!c.rearSpin===(model!=='vaz2114'),'only driven axles spin');
    }
    const f=rig('vaz2114',0);
    f.tick(.6,{forward:1,handbrake:true});
    check(f.c.spin>.9&&f.c.frontSpin&&!f.c.rearSpin&&f.c.z===0,'FWD spins fronts against the locked rear');
  }
  {
    // At the edge of a spatial bucket a long lorry can make contact
    // almost five metres before its centre crosses into the next bucket.
    const truck={x:0,z:16.05,heading:0,d:9.6,w:2.49};
    const s={season:'winter'},w={banks:[[0,11.38,.8]],ice:[[1.13,13.17,.54]]};
    const snow=F.trafficSnow(s,w,truck);
    check(snow.bank>.36&&snow.ice>.2,'truck bumper and front tyres are sampled across index boundaries');
  }
  {
    const a=rig('lada',0,'deep');
    a.w.banks.push([0,-2.5,2.4]);
    a.tick(2,{forward:1});
    check(a.c.stuck&&a.c.spin>.9&&a.c.speed<.12,'spinning in a drift buries a car');
    a.tick(.3,{forward:-1});a.tick(.3,{forward:1});
    check(a.c.stuck,'one short reversal does not teleport the car out');
    a.tick(.3,{forward:-1});a.tick(1.5,{forward:-1});
    check(!a.c.stuck&&!a.c.snowBank&&a.c.speed< -2&&a.c.z>3,'rocking breaks the car free');
    const blade=rig('tractor',0,'deep'),up=rig('tractor',0,'deep');
    check(['switch-seat','trunk','door_fl','passenger','boot'].every(part=>!up.use(part).ok),'one open tractor seat');
    blade.c.plough=true;
    for(const f of [blade,up]){
      f.w.banks.push([0,-2.5,2.4]);f.tick(3,{forward:1});
    }
    check(blade.c.drivetrain==='awd'&&blade.c.z<up.c.z-1.6&&!blade.c.stuck,'lowered blade clears the windrow');
    check(blade.c.frontSpin!==blade.c.rearSpin,'smaller front tractor tyres rotate faster');
  }
  {
    // The guest is the trapped driver. Preserve their controls while the
    // host attaches the rope and apply the pull only once per host frame.
    const {s,c,w,tick,use}=rig('uaz',0,'packed');
    const other={id:'peer',model:'lada',x:0,z:6,heading:0,name:'B'};
    s.vehicles.push(other);F.prepare(s);
    const peer={...s,player:{x:0,z:6},drive:{id:other.id,seat:'driver'}};
    F.setPlayers(w,[s,peer]);
    w.banks.push([0,5.25,2.1]);other.stuck=true;
    check(!use('tow').ok,'occupied cars cannot be taken without permission');
    check(F.action(peer,w,other.id,'tow-ready').ok&&use('tow').ok&&other.stuck,'second driver accepts help');
    for(let i=0;i<130;i++){
      tick(1/30,{forward:1});
      F.drive(peer,w,{},1/30);
      F.tickCabins(s,w,1/30);
    }
    check(c.tow===other.id&&other.z<0&&!other.stuck&&peer.player.z===other.z,'rope pulls both body and guest clear');
    check(!F.action(peer,w,other.id,'seat').ok,'cannot jump out of a moving towed car');
    const before=other.speed;
    F.drive(peer,w,{handbrake:true},1/30);
    check(!c.tow&&!other.towReady&&other.speed>0&&other.speed<before,'guest can release rope and coast to a stop');
  }
  {
    const a=rig('lada',.1,'packed');
    a.c.slip=22;
    a.w.boxes.push({x:2,z:0,w:1,d:8,heading:0});
    a.tick(.45);
    check(a.c.flipped&&Math.abs(a.c.roll)>45&&Math.abs(a.c.roll)<140&&a.c.bounce>.7,'violent broadside impact starts a roll');
    a.tick(1);
    check(Math.abs(a.c.roll)===180&&!a.c.ignition&&!a.use('seat').ok,'overturned car remains on its roof');
    check(a.use('recover').ok&&!a.c.flipped&&a.c.roll===0&&a.c.health===100,'assistance rights and repairs the car');
    check(a.use('recline').ok&&a.s.drive.rest,'can recline while stopped');
    a.tick(1,{forward:1});
    check(!a.s.drive.rest&&!a.use('recline').ok,'driving raises the seat');
  }
  {
    const s=Life.create(92),w=Life.world(s),c=s.vehicles.find(v=>v.model==='lada');
    Object.assign(c,{x:660,z:880,heading:0,speed:14,slip:0});
    Object.assign(s.drive,{id:c.id,seat:'driver'});
    F.drive(s,w,{forward:1,strafe:1},1.3);
    check(c.surface==='ice'&&c.iceFactor===1&&c.slip< -9&&!c.impact,'real ice course is traversable');
    Life.setting(s,'summer');F.tickCabins(s,w,.05);
    check(!c.iceFactor&&!c.speed&&!c.slip&&s.player.z===c.z&&
      !w.lakes.some(l=>((c.x-l.x)/l.rx)**2+((c.z-l.z)/l.rz)**2<1),'thaw returns the driver to a free shore');
  }
})();
