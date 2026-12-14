// Drive the same host-side functions used by local and LAN input.
(() => {
  'use strict';
  const F=FleetRules;
  function rig(model='lada',speed=0,kind='packed'){
    const c={id:'a',name:'A',x:0,z:0,heading:0,model,speed};
    const s=F.prepare({status:'playing',vehicles:[c],drive:{id:c.id},player:{x:0,z:0,heading:0},elapsed:0,
      weather:'snow',season:'winter',events:[]});
    const w={halfSize:1000,boxes:[],banks:[],ice:kind==='ice'?[[0,0,180]]:[],sites:[{kind:'garage',x:0,z:0}],
      roads:kind==='deep'?[]:[{x1:0,z1:900,x2:0,z2:-900,width:10}]};
    const tick=(dt,input={forward:1})=>{F.drive(s,w,input,dt);s.elapsed+=dt;};
    return {s,w,c,tick};
  }
  {
    const {s,c,w,tick}=rig('lada',0,'ice');
    assert.equal(c.tyres,'summer');
    assert(!F.changeTyres(s,w,c,'invented').ok);
    assert(F.changeTyres(s,w,c,'winter').ok);
    tick(.6);
    assert(c.speed>.35&&!F.changeTyres(s,w,c,'summer').ok&&!F.chains(s,w,c).ok,'moving car cannot change wheels');
    const brake=tyres=>{
      const a=rig('lada',14,'ice');
      a.c.tyres=tyres;a.tick(.9,{forward:-1});
      return a.c.speed;
    };
    assert(brake('studded')<brake('winter')&&brake('winter')<brake('summer'),'studs give best ice braking');
    for(const surface of ['ice','packed','deep']){
      const summer=rig('lada',14,surface),winter=rig('lada',14,surface);
      winter.c.tyres='winter';
      for(const a of [summer,winter])a.tick(.9,{forward:1,strafe:1});
      assert(Math.abs(winter.c.slip)<Math.abs(summer.c.slip)*.89,'winter tyres reduce lateral speed on '+surface);
    }
    const save=Life.create(328);
    save.vehicles[0].tyres='studded';
    save.vehicles[1].tyres='unsupported';
    const restored=Life.restore(JSON.stringify(save));
    assert.equal(restored.vehicles[0].tyres,'studded');
    assert.equal(restored.vehicles[1].tyres,'summer');
    Object.assign(save.vehicles[0],{ignition:true,battery:0,rpm:4700});
    const flat=Life.restore(JSON.stringify(save)).vehicles[0];
    assert(!flat.ignition&&!flat.rpm,'loading does not restart a flat battery');
  }
  {
    const {s,c,w,tick}=rig('lada',0,'deep');
    tick(2,{forward:1,strafe:1});
    assert(c.stuck&&!c.snowBank&&c.spin>.85,'full steering lock digs through loose snow without a bank');
    const peer={...s,drive:{id:null},player:{x:0,z:c.z+3,heading:0}};
    const ruts=F.snowView(s,w);
    assert(ruts.some(t=>t[2]>13)&&ruts.some(t=>t[2]<0),'wheels leave both deep cuts and side ridges');
    assert.deepEqual(F.snowView({...peer,player:s.player},w),ruts,'two clients see identical server cuts');
    assert(!F.snowView({...peer,player:{x:120,z:0}},w).length,'distant observers do not receive those cells');
    F.setPlayers(w,[s,peer]);
    assert(F.push(peer,w,c).ok);
    tick(.64);
    assert(!c.stuck&&c.speed>.65,'a helper pushes the trapped car from the rear');
    assert(!F.push(peer,w,c).ok,'cannot boost moving car');
    s.weather='blizzard';s.elapsed+=90;
    assert.equal(F.snowView(s,w).length,0,'snowfall fills old depressions');
  }
  {
    const {s,c,w,tick}=rig('lada',12,'deep');
    w.banks.push([0,-5,2.4]);
    tick(3);
    assert(c.stuck&&c.speed<.12&&c.health===100,'soft bank stops the car without impact damage');
    assert(F.action(s,w,c.id,'seat').ok&&c.stuck&&F.action(s,w,c.id,'seat').ok&&c.stuck,
      'exiting and re-entering cannot lift the car from a bank');
    const peer={...s,drive:{id:null},player:{x:0,z:c.z+3,heading:0}};
    assert(F.dig(peer,w,c).ok);
    assert(F.snowView(s,w).some(t=>t[2]>100),'shovel removes the high part of a bank');
    assert(F.boards(peer,w,c).ok&&!F.boards(peer,w,c).ok);
    tick(1,{forward:-1});
    assert(c.speed< -1.5&&c.boards>0&&c.boards<4,'reverse onto boards consumes actual distance');
    tick(2,{forward:-1});
    assert(!c.stuck&&!c.boards&&c.z>0,'reverse out of dug bank');
    s.season='summer';F.tickCabins(s,w,.02);s.season='winter';
    assert(!F.snowView(s,w).length,'thaw removes old tracks');
  }
  {
    // A following car samples the previous vehicle's compaction at each
    // wheel, and does not inherit tracks from a different host world.
    const a=rig('niva',5,'deep');
    a.tick(2);
    const follower=rig('lada',0,'deep'),clean=rig('lada',0,'deep');
    follower.c.z=clean.c.z=-4;
    F.drive(follower.s,a.w,{},.06);
    clean.tick(.06,{});
    assert(follower.c.rut>.2&&clean.c.rut===0&&follower.c.snowDepth<clean.c.snowDepth,'compacted path changes next car');
    const tractor=rig('tractor',3,'deep');
    tractor.c.plough=true;tractor.tick(2);
    const cuts=F.snowView(tractor.s,tractor.w);
    assert(cuts.some(t=>!t[0]&&t[2]>16)&&cuts.some(t=>t[2]< -9),'blade pushes a broad lane with raised edges');
  }
  {
    const {s,w}=rig();
    s.drive.id=null;
    s.player.moving=true;
    for(let i=0;i<32;i++){s.player.z-=.1;F.tickCabins(s,w,.02);}
    const rows=F.snowView(s,w);
    assert(rows.length>=4&&rows.length<=5&&rows.some(t=>t[0]<0)&&rows.some(t=>t[0]>0),'left and right boot alternate');
    for(let i=0;i<40;i++)F.tickCabins(s,w,.02);
    assert.deepEqual(rows,F.snowView(s,w),'standing does not dig holes');
  }
  {
    const {s,w}=rig();
    s.weather='blizzard';
    for(let x=-25;x<=25;x++)for(let z=-26;z<=26;z++)F.sledTrace(s,w,{x:x*.25,z:z*.25},0,1);
    for(let i=0;i<4;i++){
      const state={...s,player:{x:i*3,z:0}};
      const cuts=F.packedSnow(state,w);
      assert.equal(cuts.length,1100*7,'bounded per-viewer snow packet');
      assert.equal(cuts,Rescue.pack(F.snowView(state,w)),'shared tiles match the local physical field');
    }
    assert(!F.packedSnow({...s,player:{x:200,z:0}},w),'distant viewers get no data');
    s.elapsed+=20;
    assert(!F.packedSnow(s,w),'old cached rows do not survive a fresh snowfall');
  }
  function rescue(from=-1,heading=Math.PI){
    const {s,c,w,tick}=rig('niva');
    c.tyres='winter';
    const other={id:'peer',model:'lada',x:0,z:-6*from,heading,name:'B'};
    s.vehicles.push(other);F.prepare(s);
    const peer={...s,player:{x:0,z:other.z},drive:{id:other.id,seat:'driver'}};
    F.setPlayers(w,[s,peer]);
    w.banks.push([0,other.z-.85*from,2.4]);other.stuck=true;
    assert(!F.action(s,w,c.id,'tow').ok,'consent is mandatory');
    assert(F.action(peer,w,other.id,'tow-ready').ok);
    assert(F.action(s,w,c.id,'tow').ok);
    const run=(assist={})=>{
      tick(.02,{forward:-from*.9});peer.elapsed=s.elapsed;
      F.drive(peer,w,assist,.02);
      F.tickCabins(s,w,.02);
    };
    return {s,c,w,other,peer,run};
  }
  {
    for(const from of [-1,1])for(const heading of [0,Math.PI]){
      const {c,other,run,peer}=rescue(from,heading);
      assert.equal(c.towEnd,from);
      assert.equal(c.targetEnd,heading?from:-from);
      let taut=false;
      for(let i=0;i<220;i++){
        run();
        taut||=c.tension>0&&other.tension===c.tension;
      }
      assert(taut&&c.tow===other.id&&!other.stuck&&other.z*from>0,'two-ended rope transmits tension');
      assert.equal(peer.player.z,other.z);
    }
    const idle=rescue(),active=rescue();
    for(let i=0;i<190;i++){idle.run();active.run({forward:-1,strafe:.15});}
    assert(active.other.steer>.1&&active.other.z<idle.other.z-2,'rear driver can assist with steering and reverse');
    const jerk=rescue();
    jerk.c.speed=17;
    for(let i=0;i<8;i++)jerk.run();
    assert(!jerk.c.tow&&jerk.c.towBroken>0&&!jerk.other.towReady,'violent jerk parts the cable');
  }
  {
    const {s,w,c}=rig('niva');
    c.anchor={x:0,z:-10};
    w.boxes.push({x:0,z:-3.4,w:5,d:.2});
    for(let i=0;i<220;i++)F.winchStep(s,w,c,.02);
    assert(c.z< -1&&c.z> -1.32&&!c.impact&&s.player.z===c.z,'winch cannot tunnel through a wall');
    c.ignition=false;c.battery=0;
    assert(!F.action(s,w,c.id,'ignition').ok&&!c.ignition,'flat battery blocks start');
  }
  {
    const {s,w,c,tick}=rig('lada',19);
    const npc={x:.4,z:-7,w:2,d:4.7,heading:Math.PI,speed:14,slip:0,mass:1500};
    s.traffic=[npc];tick(.3);
    assert(c.impactEnd===1&&c.impactSide===1&&c.impactSpeed>12&&c.frontDamage>35&&c.rightDamage>0,'struck corner localised');
    assert(c.cracked&&c.hazards&&npc.dent>.3&&npc.shock>0&&npc.impactEnd===1,'accident affects both cars');
    F.repair(c);
    assert(!c.cracked&&!c.rightDamage&&!c.frontDamage&&!c.impactSpeed,'repair restores accident damage');
  }
})();
