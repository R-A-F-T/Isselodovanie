(() => {
  'use strict';
  function fixture(x,z){
    const s=Life.create(1573),w=Life.world(s);
    Object.assign(s.player,{x,z});
    assert(FleetRules.walkable(s,w,x,z),'No walkable approach at '+x+','+z);
    function travel(time,input={}){
      for(let t=time;t>1e-8;t-=.25)Life.step(s,w,input,Math.min(t,.25));
    }
    function act(id){
      const answer=Life.interact(s,w,id);
      assert(answer.ok,(id||'E')+' · '+answer.message+' @ '+s.player.x+','+s.player.z);
    }
    return {s,p:s.player,w,travel,act};
  }
  {
    const {s,w,p,travel,act}=fixture(103,-88.9);
    assert(FleetRules.walkable(s,w,103,-90));
    act('estate-gate');
    assert(!FleetRules.walkable(s,w,103,-90));
    travel(.6,{forward:1});
    assert(p.z> -90,'Solid sliding gate');
    act('estate-gate');
    assert(FleetRules.walkable(s,w,103,-90));
    p.z=-90;
    assert(!Life.interact(s,w,'estate-gate').ok,'Do not close over a guest');
    p.z=-88.9;
    const visitor=Life.create(1573,'p2');
    Object.assign(visitor.player,{x:103,z:-90.16});
    assert(!Life.interact(s,w,'estate-gate',[visitor]).ok);
    travel(2.42,{forward:1});
    assert(s.bath.inside&&!s.bath.hot,'Walk continuously from the gate to the changing room');
    travel(.64,{strafe:1});
    assert.equal(Life.actions(s,w)[0].id,'estate-enter');
    act();
    travel(1);
    assert(p.swimming&&p.lift<0&&s.bath.inside);
    travel(6.6,{forward:1});
    assert(!s.bath.inside&&p.z>=-108.41&&p.z< -108.1);
    act('estate-splash');
    assert(!Life.interact(s,w,'estate-splash').ok);
    act('estate-outside');travel(1);
    assert(!p.swimming&&p.lift===0&&s.bath.wetFeet>0&&FleetRules.walkable(s,w,p.x,p.z));
    act('estate-enter');travel(1);travel(6.7,{forward:-1});
    act('estate-inside');travel(1);
    assert(s.bath.inside&&!p.swimming&&FleetRules.walkable(s,w,p.x,p.z));
  }
  {
    const {s,p,w,travel,act}=fixture(109,-92.1);
    act('estate-climb');travel(.8);
    assert(p.transit&&p.lift>0&&p.lift<2.72);
    assert(!Life.interact(s,w,'estate-climb').ok);
    travel(1);
    assert(p.upstairs&&p.lift===2.72);
    act('estate-descend');travel(2);
    assert(!p.upstairs&&FleetRules.walkable(s,w,p.x,p.z));
    act('estate-climb');travel(2);
    travel(1,{forward:1});
    assert(p.z> -98,'Cannot walk through the upper table');
    travel(.665,{strafe:-1});
    travel(.8,{forward:1});
    assert(Life.actions(s,w).some(o=>o.id==='club-pool'));
    travel(.33,{strafe:1});
    travel(1,{forward:1});
    assert(p.z<=-102.18&&p.z>=-102.30,'Balcony rail stops normal walking');
    act('estate-dive');travel(.95);
    assert(p.swimming&&!p.upstairs&&p.z<-103&&s.estate.splash>0);
    const saved=Life.restore(JSON.stringify(s));
    assert(!saved.player.swimming&&FleetRules.walkable(saved,w,saved.player.x,saved.player.z));
  }
  {
    const {s,p,w,travel,act}=fixture(109,-92.1);
    act('estate-climb');travel(2);
    travel(2.5,{strafe:-1});
    travel(.56,{forward:1});
    assert.equal(Life.actions(s,w)[0].id,'estate-tv');
    act('estate-tv');
    const guest=Life.create(1573,'p3');Life.share(s,guest);
    assert(guest.estate.tv&&guest.estate.tvStart===s.elapsed);
    act('estate-sit');act('estate-watch');
    assert(p.tvZoom&&p.relax==='sofa');
    act('estate-tv');assert(!guest.estate.tv&&!p.tvZoom);
    act('estate-watch');act('estate-stand');
    assert(!p.tvZoom&&p.upstairs&&guest.estate.tv);
    const saved=Life.restore(JSON.stringify(s));
    Life.world(saved);
    assert(saved.estate.tv&&saved.estate.tvStart===s.estate.tvStart&&!saved.player.upstairs);
  }
  {
    const {s,w,p,travel,act}=fixture(97.8,-103.08);
    const guest=Life.create(1573,'p2');Life.share(s,guest);
    Object.assign(guest.player,{x:98.74,z:-103.12});
    act('estate-grill');
    assert(!Life.interact(guest,w,'estate-grill').ok);
    assert(!Life.interact(s,w,'estate-serve').ok);
    travel(7);Life.share(s,guest);
    assert(Life.interact(guest,w,'estate-turn').ok);
    assert(s.estate.flipped);
    assert(!Life.interact(s,w,'estate-serve').ok);
    travel(7);Life.share(s,guest);
    act('estate-serve');
    assert.equal(s.inventory.shashlik,1);
    assert(!Life.interact(guest,w,'estate-serve').ok);
    assert(Things.add(s,'fish'));
    act('estate-fish');
    assert.equal(s.inventory.fish,0);
    travel(5);act('estate-turn');travel(5);
    const loaded=Life.restore(JSON.stringify(s));
    assert(Life.interact(loaded,Life.world(loaded),'estate-serve').ok);
    assert.equal(loaded.inventory.grilled_fish,1);
    Object.assign(p,{x:94,z:-103.46});
    act('estate-sit');assert.equal(p.relax,'dining');
    act('estate-stand');
    assert(FleetRules.walkable(s,w,p.x,p.z));
    Object.assign(p,{x:101.75,z:-97.44});
    act('estate-cool');act('estate-beer');act('estate-cool');
    assert.equal(s.inventory.okhota,1);
  }
})();
