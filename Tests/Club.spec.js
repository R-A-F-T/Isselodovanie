(() => {
  const seat=(s,x)=>Object.assign(s.player,{x,z:-97.66,upstairs:true,lift:2.72});
  const setup=()=>{
    const s=Life.create(74),w=Life.world(s),p=Life.create(74,'other');
    Life.share(s,p);return {s,w,p};
  };
  const act=(s,w,id,others=[])=>{
    const v=Life.interact(s,w,'club-'+id,others);
    assert(v.ok,id+' '+v.message);
  };
  {
    const {s,w,p}=setup();
    assert(!Club.interact(s,w,'club-pool').ok,'Table interaction requires upstairs');
    seat(s,105);seat(p,105.4);
    act(s,w,'pool');act(p,w,'pool',[s]);
    const t=s.club.table;
    assert.equal(t,p.club.table,'One authoritative table');
    assert.equal(t.balls.length,11);
    assert(!Club.interact(p,w,'club-shoot').ok,'One turn at a time');
    Club.tick(s,w,{forward:1,strafe:1},.1);
    assert(t.power>.78&&t.angle>0,'Directional and power controls');
    t.angle=0;
    act(s,w,'shoot');
    assert(!Club.interact(s,w,'club-shoot').ok,'Cannot strike a moving ball');
    for(let i=0;i<550&&t.moving;i++)Club.tick(s,w,{},1/60);
    assert(!t.moving&&t.balls[1].x!==.55,'Break scatters the rack and settles');
    assert(t.balls.every(b=>Number.isFinite(b.x)&&Number.isFinite(b.z)));
    assert.equal(t.goals[0]+t.goals[1],t.balls.filter(b=>b.out).length);
    act(s,w,'quit');assert(p.club.active&&!s.club,'Local bot takes over after disconnect');
    act(p,w,'quit');
  }
  {
    const {s,w,p}=setup();
    seat(s,105);seat(p,105.4);act(s,w,'pool');act(p,w,'pool',[s]);
    const t=s.club.table;
    Object.assign(t.balls[0],{x:.97,z:-.59});
    Object.assign(t.balls[1],{x:1.15,z:-.59});
    act(s,w,'shoot');
    for(let i=0;i<550&&t.moving;i++)Club.tick(s,w,{},1/60);
    assert(t.balls[1].out&&t.goals[0]===1,'Object ball pocketed');
    assert(!t.balls[0].out,'Cue remains available');
  }
  for(const kind of ['cards','bones']){
    for(const paired of [true,false]){
      const {s,w,p}=setup();
      seat(s,108.1);seat(p,108.6);
      act(s,w,kind);
      if(paired){
        assert(!Club.interact(p,w,'club-'+(kind==='bones'?'cards':'bones'),[s]).ok,'Shared physical table');
        act(p,w,kind,[s]);
      }
      assert(!Club.interact(s,w,'club-card-87').ok);
      assert(!s.club.stock&&!s.club.hands,'Private hands never serialized');
      const players=paired?[s,p]:[s];
      let ended=false;
      for(let turn=0;turn<1500&&!ended;turn++){
        const actions=players.map(player=>Club.actions(player).find(a=>a.enabled));
        const winner=actions.findIndex(a=>a.id==='club-again');
        if(winner>=0){ended=true;break;}
        const active=actions.findIndex(a=>a.id!=='club-quit');
        assert(active>=0,'There is always a legal move');
        assert(actions.filter(a=>a.id!=='club-quit').length===1,'Exactly one player acts');
        act(players[active],w,actions[active].id.slice(5));
      }
      assert(ended,'Full '+kind+' game');
      act(s,w,'again');assert(Club.actions(s)[0].id!=='club-again');
      if(paired){Club.leave(p);assert(s.club.active);}
      act(s,w,'quit');assert(!s.club);
    }
  }
})();
