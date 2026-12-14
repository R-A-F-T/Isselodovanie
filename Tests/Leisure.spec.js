(() => {
  'use strict';
  function session(){
    const s=Life.create(17),w=Life.world(s),g=s.leisure.shared;Life.setting(s,'summer');
    const at=(x,z,heading=0)=>Object.assign(s.player,{x,z,heading});
    const use=(id,others=[])=>{
      const r=Life.interact(s,w,'le-'+id,others);
      assert(r.ok,'le-'+id+' · '+r.message+' · '+Life.near(s,w)?.id);
    };
    const wait=(seconds,input={})=>{
      for(let i=0;i<seconds-1e-6;i+=.5)Life.step(s,w,input,Math.min(.5,seconds-i));
    };
    return {s,w,g,at,use,wait};
  }
  (()=>{
    const {s,w,g,at,use,wait}=session();
    assert.equal(w.sites.filter(t=>t.kind==='leisure').length,7);
    at(11.66,82.08);use('fridge');assert(g.fridge);use('mors');assert.equal(s.inventory.mors,1);use('fridge');
    at(11.94,84.86);use('sofa');wait(.5,{forward:1});assert.equal(s.player.leisureSeat,'sofa');
    use('radio');assert.equal(g.radio,1);use('leave');assert(!s.player.leisureSeat);
    at(12,88.44);use('radio');assert.equal(g.radio,2);
    at(15.23,88.65);use('pit');wait(.6,{forward:1});
    assert(s.player.lift<-1.3&&s.player.z<87.5);
    assert(!Life.interact(s,w,'le-check').ok);
    Object.assign(s.vehicles[0],{x:15.23,z:85.7});use('check');use('leave');
    assert(s.player.lift===0&&FleetRules.walkable(s,w,s.player.x,s.player.z));
    at(1.95,-83.3);use('decor');use('flowers');use('lights');use('table');
    const guest=Life.create(17,'p1');Life.share(s,guest);
    Object.assign(guest.player,{x:-2,z:-83});
    assert(Life.interact(guest,w,'le-table',[s]).ok&&guest.player.x!==s.player.x);
    assert(g===guest.leisure.shared);
    const copy=Life.restore(JSON.stringify(s));Life.world(copy);
    assert(copy.leisure.shared.decor===1&&!copy.leisure.shared.flowers&&!copy.leisure.shared.lights);
    assert(!copy.player.leisure&&copy.player.x===1.95);
  })();
  (()=>{
    const {s,w,g,at,use,wait}=session();
    const before=w.boxes.length;at(1067,417);
    assert(Outing.view(s,w,[]).phone.rows.some(q=>q.id==='camp'&&q.enabled));
    assert(Outing.action(s,w,'camp',[]).ok);
    assert(!Leisure.interact(s,w,'le-camp').ok);
    const c=g.camps[0];assert(c&&w.boxes.length===before+4);
    at(c.x-1.42,c.z+.35);use('tent');assert.equal(s.player.leisureSeat,'tent');
    use('leave');at(c.x+.93,c.z+.61);use('chair');use('leave');
    at(c.x+1.65,c.z-.45);use('meat');
    assert(!Life.interact(s,w,'le-turn').ok&&!Life.interact(s,w,'le-pack').ok);
    wait(5);use('turn');
    const interrupted=Life.restore(JSON.stringify(s));Life.world(interrupted);
    assert(interrupted.leisure.shared.camps[0].turned&&interrupted.leisure.shared.camps[0].dish==='shashlik');
    wait(5);use('serve');assert.equal(s.inventory.shashlik,1);
    const copy=Life.restore(JSON.stringify(s));Life.world(copy);assert.equal(copy.leisure.shared.camps.length,1);
    use('pack');assert(w.boxes.length===before&&!g.camps.length);
    at(1067,417);Things.add(s,'folding_grill');
    assert(Things.item(s,w,'use','folding_grill').ok);
    assert.equal(g.camps.length,1);
    at(g.camps[0].x+.7,g.camps[0].z+.88);use('pack');assert(!g.camps.length);
    at(-48,15);assert(!Leisure.interact(s,w,'le-camp').ok);
  })();
  (()=>{
    const {s,w,g,at,use,wait}=session();
    at(-42,39.6);use('jet');wait(.8,{forward:1});
    assert(s.player.z<30&&s.player.jetSpeed>5&&s.player.onLake);
    const copy=Life.restore(JSON.stringify(s));Life.world(copy);
    assert(!copy.player.onLake&&copy.player.z===39.6);
    wait(4,{forward:1});assert(s.player.z>=-8.5&&s.player.jetSpeed===0);use('leave');
    use('raft');wait(.7,{forward:1,strafe:1});assert(s.player.x>-43&&s.player.jetSpeed<1.6);
    Life.setting(s,'snow');wait(.08);assert(!s.player.onLake&&!Life.interact(s,w,'le-jet').ok);
    Life.setting(s,'summer');at(-48,39.96);use('climb');wait(2.6);
    assert.equal(s.player.leisure,'top');use('jump');wait(.23);assert(s.player.lift>5);
    wait(1.5);assert(g.splash>0&&s.player.leisure==='dip');use('leave');assert.equal(s.player.z,39.96);
  })();
  (()=>{
    const {s,w,g,at,use,wait}=session();
    at(39.3,71,Math.PI/2);use('kick');wait(.23);assert(g.foot.x>43&&g.foot.h>.3);
    wait(.76);assert.deepEqual(g.goals,[1,0]);wait(2);assert.equal(g.foot.x,40);
    at(40,70.3,Math.PI);use('kick');wait(.54);assert(g.foot.vz<0);
    at(37,86,Math.PI/2);use('grab');wait(.25,{yaw:Math.PI/2});assert(g.basket.h>.71);
    use('throw');wait(1.55);assert.equal(g.points,2);
    wait(4);at(g.basket.x,g.basket.z);use('grab');at(35,86,Math.PI/2);use('throw');wait(1.6);
    assert.equal(g.points,5);assert(!Life.interact(s,w,'le-throw').ok);
  })();
  (()=>{
    const {s,w,g,at,use,wait}=session();
    at(15,-116.4);use('bowl');use('roll');wait(1.35);
    assert(g.alley.rack.some(k=>k.tilt>0));wait(1.4);assert(g.alley.last>0&&g.alley.last<10);
    wait(.4,{strafe:1});use('roll');wait(2.5);
    assert(g.alley.score>0&&g.alley.frame===2);
    for(let i=0;i<8&&!g.alley.over;i++){use('roll');wait(2.4);}
    assert(g.alley.over&&g.alley.score<=50);use('again');assert.equal(g.alley.score,0);use('leave');
    at(20,-126);use('arc');wait(.52);use('tap');assert.equal(s.leisure.play.score,1);use('leave');
    at(22,-126);use('rhythm');wait(.1,{strafe:-1});assert.equal(s.leisure.play.score,1);use('leave');
    at(30,-122);use('dance');assert(g.disco&&s.gesture.kind==='dance');use('disco');assert(!g.disco);
    const guest=Life.create(17,'p1');Life.share(s,guest);
    Object.assign(guest.player,{x:15,z:-116.5});assert(Life.interact(guest,w,'le-bowl',[s]).ok);
    wait(.1);assert(!g.alley.owner);
    const rejoined=Life.create(17,'p1');Life.share(s,rejoined);
    Object.assign(rejoined.player,{x:20,z:-126});assert(Life.interact(rejoined,w,'le-arc',[s]).ok);
    wait(.1);assert(!g.machine);
  })();
  (()=>{
    // At 30 and 60 Hz a shot which hits the upright must stay outside the net.
    for(const hz of [30,60]){
      const {s,w,g,at,use}=session();
      Object.assign(g.foot,{z:72.65});at(39.3,72.65,Math.PI/2);use('kick');
      for(let j=0;j<hz;j++)Life.step(s,w,{},1/hz);
      assert(g.foot.vx<0&&g.goals[0]===0);
    }
  })();
  (()=>{
    const {s,w,g,at,use,wait}=session();
    const car=s.vehicles.find(v=>v.model==='skyline');s.drive.id=car.id;
    Object.assign(car,{x:173,z:-145.4,heading:Math.PI/2});at(car.x,car.z,car.heading);
    use('run');wait(.5,{forward:1});assert.equal(g.race.runners[0].result,'Фальстарт');use('cancel');
    Object.assign(car,{x:173,speed:0});wait(.1);use('run');
    const guest=Life.create(17,'p1');Life.share(s,guest);
    const rival=s.vehicles[0];guest.drive.id=rival.id;
    Object.assign(rival,{x:173,z:-150.7,heading:Math.PI/2});
    Object.assign(guest.player,{x:rival.x,z:rival.z,heading:rival.heading});
    assert(Life.interact(guest,w,'le-run',[s]).ok);
    for(let i=0;i<140&&!g.race.runners[1].result;i++){
      const input={forward:i>=21?1:0};
      Life.step(s,w,input,.25,[{state:guest,input}]);
    }
    assert(g.race.best>7000&&g.race.best<30000&&car.x>=577&&rival.x>=577);
    assert.equal(g.race.best,g.race.runners[0].ms);
    assert(Life.actions(s,w)[0].label.includes('Победа'));
    assert(Life.interact(guest,w,'le-cancel',[s]).ok);
    use('cancel');assert(!g.race.runners.length);
  })();
})();
