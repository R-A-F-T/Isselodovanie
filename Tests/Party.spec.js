// Inputs take the same E, K and held-item routes as the Unreal controller.
(() => {
  'use strict';
  function session(){
    const s=Life.create(74),w=Life.world(s),g=s.winterLife.party;
    const guest=Life.create(74,'other');
    Life.share(s,guest);
    function at(x,z,who=s,yaw=0){
      assert(FleetRules.walkable(who,w,x,z),'blocked '+x+' '+z);
      Object.assign(who.player,{x,z,heading:yaw});
    }
    const input=(key,who=s)=>Life.interact(who,w,key,[who===s?guest:s]);
    const play=(key,who=s)=>input('winter-night-'+key,who);
    const phone=(key,who=s)=>Outing.action(who,w,'play-'+key,[who===s?guest:s]);
    const step=(dt,control={},other={})=>Life.step(s,w,control,dt,[{state:guest,input:other}]);
    return {s,w,g,guest,at,input,play,phone,step};
  }
  {
    const {s,w,g,guest,at,play,step}=session();
    at(451,-99.5);at(451,-102.5,guest,Math.PI);
    assert(play('air').ok);assert(play('air',guest).ok);
    step(.12,{strafe:1},{strafe:1});
    assert(g.air.red.x>0&&g.air.blue.x<0);
    Object.assign(g.air.ball,{x:0,z:-1.01,vx:0,vz:-1});
    g.air.score[0]=4;
    step(.04);
    assert(!g.air&&!s.player.party&&!guest.player.party);
    assert(!play('snake').ok);
    at(454,-103.6);assert(play('snake').ok);
    g.snake.food=43;
    step(.02,{forward:1});
    assert(g.snake.body.length===4&&g.snake.score===1);
    step(.34,{forward:-1});assert.equal(g.snake.dir,-12);
    assert(play('end').ok);assert(!g.snake);
    at(456,-101.4);assert(play('karaoke').ok&&s.social.singing);
    assert(play('karaoke').ok&&!s.social.singing);
    at(-109.3,66.75,s,-Math.PI/2);assert(play('dart').ok&&g.dart);
    at(-121,68);assert(play('roll').ok);
    step(.5);step(.5);
    assert(g.pins!==0&&!g.ball);
    assert(play('reset').ok&&!g.pins);
    at(-129.8,66.95);at(-129.8,65,guest);
    assert(play('spray').ok);step(.05);assert(guest.bath.wet>1);
    const dusty=s.vehicles.find(v=>v.model==='oka');
    Object.assign(dusty,{x:-129.8,z:63.6,mud:.83,doodle:2});
    Party.tick(s,w,.05,[s,guest]);assert(dusty.mud<.83&&dusty.wetBody===1&&!dusty.doodle);
    assert(g===guest.winterLife.party);
  }
  {
    const {s,w,guest,at,phone,step,input}=session();
    at(11.66,82.08);assert(input("le-fridge").ok&&input("le-pelmeni").ok&&input("le-cutlet").ok);
    at(11.9,84.6);at(11.9,85.3,guest);
    assert(input('le-nap').ok);assert(!input('le-sofa',guest).ok);
    assert(input('le-leave').ok);
    at(11.7,88.12);assert(input('le-tea').ok&&s.held==='tea');
    assert(Things.item(s,w,'use').ok);assert(input('le-noodles').ok&&s.held==='noodles');
    assert(Things.item(s,w,'use').ok);
    at(104.2,-97.2);assert(input('bath-shoes').ok&&s.bath.bare);
    at(103,-99.5);step(.45);assert(s.bath.warmth>.05);
    at(101.7,-95.5,s,Math.PI);assert(phone('plunge').ok);step(.3);assert(s.player.lift>0);
    step(.45);assert(!s.player.party&&!s.player.lift);
  }
  {
    const {s,w,g,guest,at,play,phone,step}=session();
    at(680,861);assert(phone('hole').ok&&g.holes.length===1);
    assert(!phone('hole').ok);
    assert(play('bite').ok);assert(play('fish').ok&&!s.inventory.fish);
    s.player.party.when=s.elapsed;
    assert(play('fish').ok&&s.inventory.fish===1);
    at(175,-147);at(189,-147,guest);
    assert(phone('hide').ok);
    const v={};WinterLife.view(s,v);assert(v.partyHidden);
    g.hide.start=s.elapsed;at(175.2,-147,guest);step(.02);assert(!g.hide);at(213,-147,guest);
    for(const x of [175,187,209]){at(x,-147,s,Math.PI/2);assert(phone('gate').ok);}
    assert(phone('open').ok);
    const c=s.vehicles.find(a=>a.model==='lada');
    Object.assign(c,{x:174,z:-147,heading:Math.PI/2});
    s.drive={id:c.id,seat:'driver'};assert(phone('route').ok);
    g.jobs[0].begin=0;
    for(const t of g.tags)for(const d of [-.35,.35]){
      c.x=t.x+d;Party.tick(s,w,.02,[s,guest]);
    }
    assert(!g.jobs.length);
    assert(phone('reverse').ok);
    g.jobs[0].begin=0;c.speed=2;
    Party.tick(s,w,.02,[s,guest]);assert(!g.jobs.length);
    c.speed=0;
    assert(phone('park').ok);
    g.jobs[0].begin=0;Object.assign(c,g.jobs[0].finish);
    for(let i=0;i<64;i++)Party.tick(s,w,.02,[s,guest]);
    assert(!g.jobs.length);
    assert(phone('cake').ok);g.jobs[0].begin=0;c.speed=12;
    Party.tick(s,w,.02,[s,guest]);
    assert(g.jobs[0].score<100&&Party.hint(s,{}).includes("торт"));
    c.speed=0;assert(phone('stop').ok);
    assert(phone('beer').ok);g.jobs[0].begin=0;
    guest.drive={id:c.id,seat:'passenger'};
    for(let i=0;i<6;i++){c.speed=i%2?0:8;Party.tick(s,w,.02,[s,guest]);}
    assert(g.jobs[0].score<12&&g.jobs[0].roof);
    guest.drive={id:null,seat:'driver'};Party.tick(s,w,.02,[s,guest]);assert(!g.jobs[0].roof);
    assert(phone('stop').ok);
    assert(phone('jump').ok);g.jobs[0].begin=0;
    Object.assign(c,{x:296,z:-147,speed:19});
    Party.tick(s,w,.02,[s,guest]);assert(c.partyLift>.8);
    c.x=297.2;Party.tick(s,w,.02,[s,guest]);assert(c.partyLift>=1);
    c.x=322;s.elapsed+=1.3;Party.tick(s,w,.02,[s,guest]);
    assert(!c.partyLift&&!g.jobs.length);
    const [a,b]=s.vehicles.filter(v=>v.model==='oka');
    Object.assign(a,{heading:0,x:330,z:-148});
    Object.assign(b,{heading:0,x:330,z:-151.5});
    s.drive.id=a.id;guest.drive.id=b.id;
    assert(phone('derby').ok);g.jobs[0].begin=s.elapsed-1;
    a.speed=3;Party.tick(s,w,.02,[s,guest]);assert(g.jobs[0].score===6);
    a.speed=0;assert(phone('stop').ok&&phone('pair').ok);g.jobs[0].begin=0;
    a.slip=b.slip=2.2;a.speed=b.speed=11;
    Party.tick(s,w,.02,[s,guest]);assert(g.jobs[0].score>0);
    assert(phone('stop').ok);
    s.drive.id=guest.drive.id=null;
    Object.assign(c,{x:1120,z:1160,heading:0,ignition:false,speed:0,slip:0});
    step(.02);at(1120,1162.9);
    assert(Life.interact(s,w,'winter-night-coast',[guest]).ok);
    step(.44);assert(c.z<1159.7&&g.coast.travel>.3);
    guest.drive.id=c.id;step(.02);assert(!g.coast);
  }
  {
    const {s,w,g,guest,at,input,play,step}=session();
    const c=s.vehicles.find(v=>v.model==='gazelle'),bike=s.vehicles.find(v=>v.model==='moped');
    Object.assign(c,{x:301,z:-147,heading:0,ignition:false});
    Object.assign(bike,{x:305,z:-147,heading:0});
    step(.02);at(302.86,-147);assert(play('remove').ok&&c.missingWheel&&s.inventory.spare);
    assert(play('refit').ok&&!c.missingWheel);
    assert(play('load').ok&&bike.bedRide===c.id);
    assert(Party.canUse(s,bike.id,'seat'));
    assert(play('unload').ok&&!bike.bedRide);
    Object.assign(bike,{x:306,z:-147});
    assert(play('bed').ok);step(.02);assert.equal(s.player.lift,.94);
    assert(play('end').ok);at(302.86,-147);
    assert(play('key').ok&&Party.canUse(guest,c.id,'ignition'));
    assert(play('return').ok&&!Party.canUse(guest,c.id,'ignition'));
    assert(play('draw').ok&&c.doodle===1);
    assert(play('sketch').ok);step(.4,{strafe:1});step(.44,{forward:1});
    assert(c.doodle===3&&c.sketch.length>4&&play('end').ok);
    assert(input('winter-sofa').ok&&s.winterLife.tubes[0].sofa);
    assert(input('winter-untie').ok);
    assert(input('winter-tie').ok);
    assert(input('winter-chain').ok);
    const train=s.winterLife.tubes;assert.equal(train.length,2);
    at(train[1].x,train[1].z,guest);
    assert(input('winter-ride',guest).ok);step(.02);
    assert.equal(train[1].by,'other');assert(input('winter-off',guest).ok);
    s.drive={id:c.id,seat:'driver'};
    assert(play('lock').ok&&Party.canUse(guest,c.id,'seat'));
    assert(play('lock').ok&&!Party.canUse(guest,c.id,'seat'));
    guest.drive={id:c.id,seat:'passenger'};c.windowOpen=1;c.ignition=true;
    assert(play('snow',guest).ok&&s.winterLife.snowballs.length);
    assert(play('stall',guest).ok&&!c.ignition);
    assert(Things.add(guest,'cigarette')&&Things.item(guest,w,'hold','cigarette').ok);
    assert(play('light',guest).ok&&guest.smoke.lit);
    c.windows=false;assert(Things.item(guest,w,'ash').ok&&c.ashStains);
    guest.drive.id=null;
    assert(Things.add(s,'okhota'));Things.item(s,w,'hold','okhota');
    c.trunk=true;s.drive={id:null,seat:'driver'};
    assert(Things.storage(s,w,c,'cargo').ok);
    Things.drops(s,w,.02);c.speed=10;Things.drops(s,w,.02);
    c.speed=0;assert(Things.storage(s,w,c,'cargo').ok);
    assert(Things.item(s,w,'use').ok&&s.hand.foamUntil>s.elapsed);
    Things.tickPlayer(s,w,.05);assert(s.hand.chilled);
    s.drive.id=c.id;Things.tickPlayer(s,w,.05);
    assert(s.hand.dewUntil>s.elapsed&&!s.hand.chilled);
    assert(g===guest.winterLife.party);
  }
})();
