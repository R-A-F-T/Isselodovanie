// The local and LAN front ends ultimately use the same car and action handlers.
(() => {
  'use strict';
  const F=FleetRules;
  function rig(model='lada',where='packed'){
    const c={id:'primary',name:'ВАЗ',x:0,z:0,heading:0,model};
    const s=F.prepare({status:'playing',vehicles:[c],drive:{id:c.id,seat:'driver'},player:{id:'test',x:0,z:0,heading:0},
      elapsed:0,temperature:-20,season:'winter',weather:'snow',events:[],bag:[]});
    const w={halfSize:1800,boxes:[],lakes:[],banks:[],sites:[],ice:[],roads:where==='deep'?[]:[{x1:0,z1:500,x2:0,z2:-500,width:14}]};
    const tick=(seconds,pedal=0,turn=0)=>{
      const n=Math.ceil(seconds/.02);
      for(let j=0;j<n;j++){
        s.elapsed+=seconds/n;
        F.drive(s,w,{forward:pedal,strafe:turn},seconds/n);
        F.tickCabins(s,w,seconds/n);
      }
    };
    Glass.prepare(s);F.setPlayers(w,[s]);
    const press=id=>F.action(s,w,c.id,id).ok,select=id=>Rescue.action(s,w,c,'rescue-'+id).ok;
    return {s,w,c,tick,press,select};
  }
  {
    const {s,c,press,select,tick}=rig();
    assert(press('ignition')&&!c.ignition&&press('ignition'));
    assert(c.starter>.5&&c.rpm<400,'starter spins before crank catches');
    tick(.24,1);assert.equal(c.speed,0);
    tick(1.05);assert(!c.starter&&c.rpm>1100);
    const cold=c.rpm;tick(24);
    assert(c.rpm<cold-145&&c.engineHeat>.26,'warm idle drops');
    assert(select('mirror-left')&&select('mirror-up'));
    assert(c.mirrorYaw>0&&c.mirrorPitch>0);
    for(let i=0;i<42;i++)select('mirror-up');
    assert.equal(c.mirrorPitch,.21);
    assert(select('mirror-reset')&&!c.mirrorPitch&&!c.mirrorYaw);
    assert(select('manual')&&c.manual);
    tick(.3,1);assert(!c.speed&&c.rpm>3800,'rev in neutral');
    assert(!select('up')&&select('clutch')&&select('up')&&select('unclutch'));
    tick(.65);assert(!c.ignition&&s.events.some(t=>t.includes('Заглохли')),'a dropped clutch can stall');
    assert(!press('ignition')&&select('clutch')&&press('ignition'));tick(1.3,1);
    assert(c.speed===0&&c.gear===1,'clutch separates the drivetrain');
    assert(select('unclutch'));
    tick(4.5,1);assert(c.speed>5&&c.speed<10.1,'first gear reaches limiter');
    const rev=c.rpm;
    assert(select('clutch')&&select('up')&&select('unclutch'));
    tick(.1,1);assert(c.gear===2&&c.rpm<rev-650,'upshift drops revs');
    assert(!select('manual'),'do not switch gearbox at speed');
    tick(4,-1);assert(!c.speed,'S cannot accidentally engage reverse on a manual');
    assert(select('clutch')&&select('down')&&select('down')&&select('down')&&press('ignition'));
    tick(1.5,1);assert(select('unclutch'));tick(.8,1);
    assert(c.speed<-.6&&c.gear===-1,'select reverse and accelerate with W');
  }
  {
    const a=rig(),b=rig();
    const passenger={...a.s,drive:{id:a.c.id,seat:'passenger'},player:{id:'p',x:0,z:0}};
    F.setPlayers(a.w,[a.s,passenger]);
    a.c.speed=b.c.speed=13;
    a.tick(1.6);b.tick(1.6);
    assert(a.c.fog>b.c.fog+.018,'a passenger breathes on the window too');
    assert(!Rescue.action(passenger,a.w,a.c,'rescue-clutch').ok);
    assert(!a.select('copilot')&&Rescue.action(passenger,a.w,a.c,'rescue-copilot').ok);
    a.tick(.48);b.tick(.48);assert(a.c.speed<b.c.speed-1);
    a.tick(.55);assert(!a.c.copilotBrake,'the prank cannot latch the brake');
  }
  {
    const {c,s,w,press,tick}=rig();
    s.drive.id=null;s.weather='blizzard';
    for(let i=0;i<320;i++){F.tickCabins(s,w,.25);s.elapsed+=.25;}
    const g=c.glass;
    assert(g.roof>.95&&g.parked>.95&&g.handle>.89&&c.mirrorIce>.84);
    assert(press('door_fl')&&!c.door_fl&&press('door_fl')&&c.door_fl,'frozen handle opens on second pull');
    assert(press('seat'));
    c.speed=12;g.screen=.08;
    tick(.08,-1);
    assert(g.slide>.75&&g.roof<.3&&g.screen>.7,'braking drops snow over the windshield');
    assert(press('windows'));tick(3);
    assert(c.windowSnow>.03&&g.arches[0]>0);
    assert(press('blower'));tick(24);
    assert(!c.windowSnow&&c.mirrorIce<.02,'heated cabin clears side mirrors');
  }
  {
    const {s,w,c,tick,press,select}=rig('lada','deep');
    const friend={...s,player:{x:1.55,z:1.22,id:'p'},drive:{id:null}};
    F.setPlayers(w,[s,friend]);
    tick(3,1,1);
    assert(c.stuck&&friend.player.splashedSnow>.1,'rear wheel sprays a nearby friend');
    assert(c.glass.arches[3]>.025);
    F.setPlayers(w,[s]);
    assert(press('seat'));
    const wheel=F.wheelTarget(s,c);
    const index=(wheel.end<0?2:0)+(wheel.side>0?1:0);
    assert(select('kick-ice')&&c.glass.arches[index]===0&&c.glass.arches[3-index]>0);
    assert(F.digWheel(s,w,c).ok,'scoop out a single wheel');
    const cuts=F.snowView(s,w);
    assert(cuts.some(q=>Math.abs(q[0]*.25-wheel.at.x)<.4&&Math.abs(q[1]*.25-wheel.at.z)<.4&&q[2]>=21));
  }
  {
    const a=rig('lada','deep');
    a.s.weather='blizzard';a.tick(.04);
    const initial=a.c.coverCm;
    a.s.elapsed+=80;a.tick(.1);
    assert(a.c.coverCm>initial+10,'storm raises unploughed snow');
    const b=rig();
    // In a narrow lane fresh tyres can polish the same wheel line over
    // successive passes. A road just outside the grooves retains grip.
    for(let i=0;i<14;i++){
      Object.assign(b.c,{x:0,z:6,speed:5,heading:0,slip:0});
      b.tick(2.4,.15);
    }
    Object.assign(b.c,{x:0,z:0,speed:0,heading:0});b.tick(.02);
    assert(b.c.iceFactor>.2,'repeated passes polish compacted snow');
    Object.assign(b.c,{x:3,z:0});b.tick(.02);
    assert.equal(b.c.iceFactor,0);
  }
  {
    const {c,s,w,tick,press}=rig();
    Object.assign(c,{x:1230,z:-669});
    w.lakes.push({x:1230,z:-690,rx:148,rz:122});
    tick(1);
    assert(c.lakeStress>.1&&!c.submersion&&Rescue.hint(s,w).includes('Трещины'));
    tick(6);
    assert(c.submersion===1&&c.bounce<-.55&&!c.ignition&&!press('ignition'),'car breaks through a weak spot');
    w.roads.push({x1:1230,z1:-510,x2:1250,z2:-510,width:7});
    assert(press('recover')&&!c.submersion&&c.ignition&&c.z> -565,'roadside assistance remains available');
  }
  {
    const {s,w,c}=rig();
    s.drive.id=null;
    c.z=-600;c.mirrorPitch=.13;c.health=70;c.leftDamage=30;
    c.cargo=['tea'];c.alloys=true;c.plate='Е 302 ХХ 74';
    const original=JSON.stringify(s);
    const proxy=F.viewVehicles(s,w)[0];
    assert(JSON.stringify(proxy).length<JSON.stringify(c).length*.65);
    assert(proxy.z===-600&&proxy.mirrorPitch===.13&&proxy.leftDamage===30&&proxy.health===70&&proxy.plate===c.plate);
    assert(proxy.glass===c.glass&&proxy.cargo[0]==='tea'&&proxy.alloys&&proxy.speed===0&&proxy.rpm===850);
    assert(original===JSON.stringify(s),'the renderer cannot thin a save');
    const helper={...s,drive:{id:c.id,seat:'passenger'}};
    F.setPlayers(w,[s,helper]);
    assert(F.viewVehicles(s,w)[0]===c,'distant vehicles occupied by guests remain complete');
    F.setPlayers(w,[s]);c.speed=.001;
    assert(F.viewVehicles(s,w)[0]===c,'every moving car remains complete');
    c.speed=0;c.z=40;
    assert(F.viewVehicles(s,w)[0]===c,'all nearby cars remain complete');
  }
  {
    const {s,w}=rig('lada','deep');
    s.drive.id=null;Object.assign(s.player,{moving:true,x:103,z:-90});
    const step=()=>{s.player.z-=.8;F.tickCabins(s,w,.2);};
    step();step();assert(s.player.snowSink<.055,'sauna paths are trampled');
    s.player.x=1150;step();step();
    assert(s.player.snowSink>.055,'deep virgin snow resists each stride');
    s.player.pit=true;step();assert(!s.player.snowSink,'no sinking indoors');
  }
  {
    const {s,w,c}=rig();
    s.drive.id=null;s.player.x=9;
    w.sites.push({kind:'vehicle',id:c.id});
    w.boxes.push({x:0,z:-5,w:8,d:.04});
    const travel=F.rollStep(s,w,c,.75,5);
    assert(travel>2.7&&travel<3&&c.speed===0&&c.slip===0,'an unattended car stops at a thin wall');
    assert(w.sites[0].z===c.z&&c.wheelAngle!==0&&F.snowView(s,w).length>0,'wheels, marks and map follow a coasting car');
    assert(F.rollStep(s,w,c,.2,-.4)>.39,'reverse push');
  }
  {
    const a=rig(),b=rig();
    for(const test of [a,b]){
      test.s.drive.id=null;test.s.player.x=100;test.s.hour=test===a?2:12;
      for(let i=0;i<200;i++){test.s.elapsed+=.02;F.tickCabins(test.s,test.w,.02);}
    }
    assert(a.c.glass.parked>b.c.glass.parked*1.25,'unheated cars accumulate snow faster after dark');
    a.s.season='summer';F.tickCabins(a.s,a.w,.02);
    assert(!a.c.glass&&!a.c.mirrorIce,'distant vehicles thaw immediately');
  }
  {
    const {s,w,c,tick,press}=rig();
    Object.assign(c,{x:1230,z:-669,heading:Math.PI});
    w.lakes.push({x:1230,z:-690,rx:148,rz:122});
    tick(7);assert(c.submersion===1,'sunk');
    const tug={id:'niva',model:'niva',name:'Нива',x:1230,z:-662,heading:Math.PI,tyres:'studded'};
    F.prepare({vehicles:[tug]});
    s.vehicles.push(tug);
    const helper={...s,player:{id:'friend',x:tug.x,z:tug.z},drive:{id:tug.id,seat:'driver'}};
    F.setPlayers(w,[s,helper]);
    assert(press('tow-ready')&&F.action(helper,w,tug.id,'tow').ok,'consent and hitch on firm ice');
    for(let i=0;i<285;i++){
      s.elapsed+=.02;helper.elapsed=s.elapsed;
      F.drive(s,w,{},.02);
      F.drive(helper,w,{forward:1},.02);
      F.tickCabins(s,w,.02);
    }
    assert(c.z> -660&&!c.submersion&&!tug.submersion&&tug.tow===c.id,'tow a seated driver out of the hole at 50 Hz');
    assert(s.player.z===c.z&&!c.ignition,'driver follows the car but must restart it');
  }
  {
    function help(n){
      const {s,c,w,tick}=rig();
      const others=[];
      for(let i=0;i<n;i++)others.push({...s,drive:{id:null},player:{x:i-.5,z:2.51,id:'ally'+i}});
      F.setPlayers(w,[s,...others]);
      for(const helper of others)assert(F.push(helper,w,c).ok);
      assert(F.push(others[0],w,c).ok,'repeat click renews only one person');
      tick(1.35);
      return -c.z;
    }
    const one=help(1),two=help(2);
    assert(one>.28&&two>1.8*one,'two helpers contribute separate impulses at the rear bumper');
  }
  {
    const {s,c,w,tick,select}=rig();
    w.boxes.push({x:0,z:-5,w:8,d:.04});
    c.speed=16;tick(.55);
    Object.assign(c,{speed:0,slip:0});
    assert(c.dents.length===1&&c.frontDamage>35);
    const text=Rescue.action(s,w,c,'rescue-inspect');
    assert(text.ok&&text.message.includes('спереди')&&text.message.includes(c.frontDamage+'%'));
    F.repair(c);assert(!select('inspect'),'repair clears the impact report');
  }
  {
    const s=Life.create(410),w=Life.world(s),c=s.vehicles.find(v=>v.model==='lada');
    c.dents=[[1,1,47,10],[-1,-1,38,25],[8,0,9,0]];
    c.rearDamage=51;c.health=31;c.mirrorYaw=.08;c.manual=true;
    const back=Life.restore(JSON.stringify(s)),restored=back.vehicles.find(v=>v.id===c.id);
    assert(restored.dents.length===2&&restored.rearDamage===51&&restored.health===31&&restored.mirrorYaw===.08&&restored.manual);
    assert(w.sites.some(t=>t.id==='out-ice-hole'));
    F.repair(restored);
    assert(!restored.dents&&restored.health===100&&restored.rearDamage===0);
  }
})();
