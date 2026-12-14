// These activities share one listen-server world. Exercise the real menus
// and player poses, then advance only winter and driving rules per substep.
(() => {
  'use strict';
  function room(){
    const s=Life.create(92),w=Life.world(s),peer=Life.create(92,'peer'),F=FleetRules;
    Life.share(s,peer);F.setPlayers(w,[s,peer]);
    const sled=s.vehicles.find(a=>a.model==='sled');
    function step(first={},second={},count=1){
      for(let i=0;i<count;i++){
        s.elapsed+=.02;peer.elapsed=s.elapsed;
        for(const [who,input] of [[s,first],[peer,second]]){
          if(!WinterLife.stepPlayer(who,w,input,.02)&&who.drive.id)F.drive(who,w,input,.02);
        }
        F.tickCabins(s,w,.02);WinterLife.tick(s,w,.02,[s,peer]);
      }
    }
    const use=(who,id)=>Life.interact(who,w,id,[who===s?peer:s]).ok;
    return {s,w,peer,sled,step,use};
  }
  // Return each full world to QuickJS before constructing the next fixture.
  (()=>{
    const {s,w,sled,step,use}=room();
    assert(sled&&sled.x===9.25&&sled.z===63,'snowmobile spawns without intersecting the garage or moped');
    Object.assign(s.player,{x:10.35,z:63});
    assert.equal(Life.near(s,w).id,sled.id);
    assert(use(s,'enter-car')&&!use(s,'passenger'),'single riding position');
    step({forward:1},{},74);
    assert(sled.speed>5&&!sled.impact&&sled.z<59,'snowmobile leaves the yard');
    const marks=FleetRules.snowView(s,w);
    assert(marks.some(t=>t[0]===37&&t[2]>0)&&marks.some(t=>t[0]===39&&t[2]>0),'belt and ski impressions');
    step({handbrake:true},{},130);
    assert(use(s,'exit-car'),'can dismount safely');
    const restore=Life.restore(JSON.stringify(s)),copy=restore.vehicles.find(c=>c.id===sled.id);
    assert(copy&&copy.model==='sled'&&copy.z===sled.z,'model and location survive reload');
  })();
  for(const direction of [-1,1]){
    const {s,w,peer,sled,step,use}=room();
    Object.assign(s.player,{x:10.35,z:63});
    assert(use(s,'winter-hood')&&!use(s,'winter-tie'),'one sled on a hitch');
    const hood=s.winterLife.tubes[0];
    assert(hood.hood&&hood.car===sled.id);
    Object.assign(peer.player,{x:hood.x,z:hood.z});
    assert(use(peer,'winter-ride')&&use(s,'enter-car'));
    const x=hood.x,z=hood.z;
    step({forward:1},{strafe:direction*.72},84);
    assert(hood.z<z-3&&direction*(hood.x-x)>.4&&peer.player.x===hood.x,'rider shifts weight and steers');
    const snapshot={};
    WinterLife.view(peer,snapshot);
    assert(snapshot.winterHint.includes('A / D'));
    assert(use(peer,'winter-off')&&!peer.player.tube&&!hood.by,'rider can get off');
    Life.setting(s,'summer');Life.share(s,peer);step();
    assert(!s.winterLife.tubes.length,'thaw removes sled');
  }
  function challenge(){
    const r=room();
    const {s,w,peer,step,use}=r;
    const a=s.vehicles.find(c=>c.model==='niva'),b=s.vehicles[0];
    Object.assign(a,{heading:0,x:0,z:64,tyres:'winter'});
    Object.assign(b,{heading:Math.PI,x:0,z:70});
    s.drive.id=a.id;peer.drive.id=b.id;
    step();
    assert(use(s,'winter-invite-tug')&&!a.tow&&!b.towReady,'an invitation alone cannot move the other driver');
    assert(!use(s,'winter-start-tug')&&use(peer,'winter-start-tug'),'recipient consents to start');
    assert(a.tow===b.id&&a.towEnd===-1&&a.targetEnd===-1,'rear to rear');
    return {...r,a,b};
  }
  (()=>{
    const {s,a,b,step}=challenge();
    const pedal={forward:1};
    step(pedal,pedal,125);
    assert(a.z===64&&b.z===70&&!a.spin&&!b.spin,'no early start');
    step(pedal,pedal,92);
    assert(a.tension>0&&b.tension===a.tension&&b.spin>0,'both sets of wheels pull against the rope');
    for(let i=0;i<320&&!s.winterLife.tug.result;i++)step(pedal,pedal);
    assert(s.winterLife.tug.result.includes(a.name)&&!a.tow&&!b.towReady,'winner releases both cars');
  })();
  (()=>{
    const {s,w,a,b}=challenge();
    WinterLife.tick(s,w,.02,[s]);
    assert(!a.tow&&!b.towReady&&s.winterLife.tug.result,'closing a peer session clears the challenge');
  })();
  (()=>{
    const {s,w,a,b,peer}=challenge();
    Life.setting(s,'summer');
    WinterLife.tick(s,w,.02,[s,peer]);
    assert(!s.winterLife.tug&&!a.tow&&!b.towReady,'no rope or countdown after thaw');
  })();
  {
    // Drop a real peer during the countdown, before the next host tick.
    const call=(name,...args)=>JSON.parse(alderDispatch(name,JSON.stringify(args))).value;
    const s=Life.create(92),a=s.vehicles.find(c=>c.model==='niva'),b=s.vehicles[0];
    Object.assign(a,{heading:0,x:0,z:64});
    Object.assign(b,{heading:Math.PI,x:0,z:69.15});
    s.drive.id=a.id;Object.assign(s.player,{x:a.x,z:a.z});
    call('lifeStart',JSON.stringify(s));assert(call('lifeJoin','p1'));
    for(let i=0;i<5;i++){
      call('lifeInput','p1',1,0,Math.PI,false,false,false);
      call('lifeTick',0,0,0,false,false,.295);
    }
    assert(call('lifePeerAction','p1','vehicle',b.id,'seat').ok);
    assert(call('lifeAction','interact','winter-invite-tug').ok);
    assert(call('lifePeerAction','p1','action','interact','winter-start-tug').ok);
    const query=state=>state.vehicles.find(c=>c.id===a.id).tow;
    assert.equal(query(JSON.parse(call('lifeSave'))),'','do not persist a temporary contest rope');
    assert.equal(query(call('lifeSnapshot').state),b.id,'save cannot detach live cars');
    call('lifeLeave','p1');
    const now=call('lifeSnapshot').state;
    assert(!query(now)&&now.winterLife.tug.result,'release immediately on disconnect');
  }
})();
