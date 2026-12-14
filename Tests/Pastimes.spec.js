(() => {
  'use strict';
  function check(condition,message){if(!condition)throw new Error(message);}
  function init(kind){
    const s=Life.create(478),w=Life.world(s),site=w.sites.find(v=>v.kind===kind);
    Object.assign(s.player,{x:site.x,z:site.z+3.1});
    return {s,w,site};
  }
  function act(s,w,id){
    const r=Life.interact(s,w,id);
    check(r.ok,id+' '+r.message);
  }
  (()=>{
    const {s,w,site}=init('banya');
    check(!Life.interact(s,w,'steam').ok,'Steam cannot be triggered from outside.');
    check(!FleetRules.walkable(s,w,site.x+1.5,site.z+2.64),'Solid bath walls');
    check(!FleetRules.walkable(s,w,site.x+2.07,site.z-.77),'Solid stove');
    Life.step(s,w,{forward:1},.5);
    check(s.bath.inside&&!s.bath.hot,'Walk through the outer doorway');
    Life.step(s,w,{forward:1},.5);
    check(s.bath.hot,'Walk into the steam room');
    act(s,w,'bath-sit');
    const before=s.player.x;
    act(s,w,'steam');
    check(!Life.interact(s,w,'steam').ok,'Wait for the ladle to return');
    Life.step(s,w,{strafe:1},.2);
    check(s.player.x===before&&s.bath.steam>9&&s.bath.steam<10,'Seated steam and fixed position');
    const loaded=Life.restore(JSON.stringify(s));
    check(loaded&&!loaded.bath.seated&&FleetRules.walkable(loaded,w,loaded.player.x,loaded.player.z),'Loading releases the bench');
    act(s,w,'bath-up');
    check(FleetRules.walkable(s,w,s.player.x,s.player.z),'Clear standing spot');
    Life.step(s,w,{strafe:1},.4);
    Life.step(s,w,{forward:-1},.5);
    act(s,w,'douse');
    check(s.bath.wet===2&&!s.bath.hot,'Cold bucket in the changing room');
    for(let i=0;i<5;i++)Life.step(s,w,{},.5);
    check(!s.bath.wet&&s.bath.wetFeet>0,'Damp footprints persist after the spray');
    for(let i=0;i<17;i++)Life.step(s,w,{},.5);
    check(!s.bath.wetFeet&&!s.bath.steam,'Effects expire');
  })();
  // With the same controls at different frame rates, a missed return scores
  // once and the ball waits for a new serve. No outcomes are randomized.
  for(const fps of [10,30,60,144]){
    const {s,w,site}=init('tennis');
    check(!FleetRules.walkable(s,w,site.x,site.z),'Solid tabletop');
    act(s,w,'pingpong');
    const t=s.tennis;
    check(t.phase==='ready'&&t.limit===11,'No auto-serve');
    act(s,w,'tennis-hit');
    for(let i=0;i<fps*3;i++)Pastimes.tick(s,w,{},1/fps);
    check(t.you===0&&t.bot===1&&t.phase==='ready','One point to opponent at '+fps+' fps');
    check(t.bounces>=3&&t.hits===2,'Two service bounces and one return');
    act(s,w,'tennis-quit');
    check(!s.tennis.active&&FleetRules.walkable(s,w,s.player.x,s.player.z),'Unobstructed exit');
  }
  (()=>{
    const {s,w}=init('tennis');
    act(s,w,'tennis-short');
    const t=s.tennis;
    // Alternating corners should beat a finite-speed opponent, not an invincible one.
    for(let frame=0;frame<7000&&t.phase!=='end';frame++){
      const strafe=Math.floor(t.rally/2)%2===0?-1:1;
      if(t.phase==='ready'||(t.phase==='play'&&t.ball.vx<0&&t.ball.x<-.8&&t.swing<.08))
        act(s,w,'tennis-hit');
      Pastimes.tick(s,w,{strafe},1/60);
    }
    check(t.phase==='end'&&t.you===5&&t.bot<4,'Winnable five-point match');
    act(s,w,'tennis-hit');
    check(t.phase==='ready'&&!t.you&&!t.bot,'Rematch');
    t.you=t.bot=4;
    for(let i=0;i<2;i++){
      act(s,w,'tennis-hit');
      for(let j=0;j<180;j++)Pastimes.tick(s,w,{},1/60);
      check(t.bot===5+i&&t.phase===(i?'end':'ready'),'Win by two at deuce');
    }
    act(s,w,'tennis-quit');
    act(s,w,'tennis-wall');
    act(s,w,'tennis-hit');
    for(let i=0;i<180;i++)Pastimes.tick(s,w,{},1/60);
    check(s.tennis.best===0,'Wall bounces alone are not player returns');
    act(s,w,'tennis-hit');
    for(let i=0;i<340;i++){
      const m=s.tennis;
      if(m.phase==='play'&&m.ball.vx<0&&m.ball.x<-.7&&m.swing<.08)act(s,w,'tennis-hit');
      Pastimes.tick(s,w,{},1/60);
    }
    check(s.tennis.best>=3&&!s.tennis.bot,'Wall rally with no opponent score');
    const loaded=Life.restore(JSON.stringify(s));
    check(!loaded.tennis.active&&loaded.tennis.best===s.tennis.best,'Save wall record without locking the next session');
  })();
  (()=>{
    const {s,w,site}=init('tennis'),guest=Life.create(478,'p1');
    act(s,w,'tennis-short');
    check(!Pastimes.pair(guest,s,w).ok,'Cannot join from across the map');
    Object.assign(guest.player,{x:site.x+2,z:site.z});
    check(Pastimes.pair(guest,s,w).ok,'Join nearby opponent');
    check(guest.tennis.reverse&&guest.tennis.limit===5&&guest.tennis.server===1,'Mirrored server and match length');
    check(!Life.interact(guest,w,'tennis-hit').ok,'Only the server can put a ball into play');
    act(s,w,'tennis-hit');
    for(let i=0;i<195;i++){
      if(i===46)act(guest,w,'tennis-hit');
      Life.step(s,w,{},1/60,[{state:guest,input:{strafe:1}}]);
      check(s.tennis.ball.x===guest.tennis.ball.x,'One authoritative ball');
      if(i===58)check(s.tennis.last===1&&s.tennis.ball.vz<0,'Guest returns towards their right');
    }
    check(s.tennis.bot===1&&guest.tennis.you===1,'Mirrored score');
    act(guest,w,'tennis-quit');
    check(!s.tennis.active&&!guest.tennis.active,'Both players released after exit');
  })();
  (()=>{
    // The host allocates distinct bench positions. Steam belongs to the room
    // while wet feet are local to the person who pulled the bucket.
    const {s,site}=init('banya');
    s.player.z=site.z-1.25;
    const call=(name,...args)=>JSON.parse(alderDispatch(name,JSON.stringify(args))).value;
    const guest=(id,action)=>call('lifePeerAction',id,'action','interact',action);
    call('lifeStart',JSON.stringify(s));
    for(const id of ['p1','p2','p3'])check(call('lifeJoin',id),'Join steam room');
    call('lifeTick',0,0,0,false,false,.1,false);
    check(call('lifeAction','interact','bath-sit').ok,'Host sits');
    check(guest('p1','bath-sit').ok&&guest('p2','bath-sit').ok,'Two guests sit');
    check(!guest('p3','bath-sit').ok,'Fourth guest cannot occupy a taken seat');
    check(guest('p1','steam').ok,'Any seated guest can pour water');
    const h=call('lifeSnapshot').state;
    const group=[h,...h.friends];
    check(group.every(p=>p.bath.steam===10),'Shared steam timer');
    check(new Set(group.filter(p=>p.bath.seated).map(p=>p.player.z)).size===3,'No overlapping guests');
    call('lifeLeave','p1');
    check(guest('p3','bath-sit').ok,'Freed seat can be reused');
    call('lifeLeave','p2');call('lifeLeave','p3');
  })();
  (()=>{
    // Bridge exercise: the second player joins from the radial spawn ring.
    const {s}=init('tennis');
    const call=(name,...args)=>JSON.parse(alderDispatch(name,JSON.stringify(args))).value;
    call('lifeStart',JSON.stringify(s));
    check(call('lifeAction','interact','pingpong').ok,'Start local match');
    check(call('lifeJoin','p1'),'Join session');
    check(call('lifePeerAction','p1','action','interact','tennis-duel').ok,'Join table');
    check(call('lifeSnapshot').state.tennis.mode==='duel','Server owns duel');
    call('lifeLeave','p1');
    check(!call('lifeSnapshot').state.tennis.active,'Disconnect clears the match');
  })();
  (()=>{
    function brush(x,y,fps=60){
      const {s,w}=init('tennis');
      act(s,w,'tennis-short');
      for(let i=0;i<fps*.1;i++){
        Pastimes.pointer(s,{mouseX:x/fps,mouseY:y/fps,hit:true},1/fps);
        Pastimes.tick(s,w,{},1/fps);
      }
      const wrist=s.tennis.grip;
      act(s,w,'tennis-hit');
      const initial={...s.tennis.ball};
      Pastimes.tick(s,w,{},.29);
      return {initial,wrist,after:s.tennis.ball,t:s.tennis};
    }
    const cut=brush(0,-450),drive=brush(0,450),left=brush(-450,0),right=brush(450,0);
    check(cut.initial.top<0&&drive.initial.top>0,'Opposite spin on up and down brush');
    check(cut.wrist.h<drive.wrist.h&&cut.after.vx<drive.after.vx,'Topspin kicks forward off felt, cut slows');
    check(left.after.z<0&&right.after.z>0&&left.after.vz<left.initial.vz,'Sidespin curves through the air');
    check(brush(0,0).initial.vx<drive.initial.vx,'Racket speed adds power');
    check(Math.abs(brush(0,450,30).initial.top-brush(0,450,120).initial.top)<.01,'Frame independent mouse motion');
  })();
  for(const kind of ['net','out','double','stall']){
    const {s,w}=init('tennis');
    act(s,w,'pingpong');act(s,w,'tennis-hit');
    const t=s.tennis,b=t.ball;t.ownBounce=false;t.serving=false;t.landed=kind==='double';
    if(kind==='net')Object.assign(b,{x:-.005,z:0,h:.82,vh:.12,vx:3});
    else if(kind==='out')Object.assign(b,{x:1.55,z:0,h:.79,vh:-2,vx:4});
    else if(kind==='double')Object.assign(b,{x:.9,z:0,h:.79,vh:-2,vx:.9});
    else Object.assign(b,{x:-.4,z:0,h:.79,vh:-2,vx:0,vz:0});
    Pastimes.tick(s,w,{},.016);
    check(t.phase==='fall'&&!t.you&&!t.bot&&b.h>.02,'No early point on '+kind);
    for(let i=0;i<500&&t.phase==='fall';i++){
      check(!t.you&&!t.bot,'Point deferred while above ground');
      Pastimes.tick(s,w,{},1/240);
    }
    check(b.h<=.0201&&t.you+t.bot===1&&t.you===(kind==='double'?1:0),'One point at floor on '+kind);
    Pastimes.tick(s,w,{},.45);
    check(t.you+t.bot===1,'Floor bouncing never scores twice');
  }
  for(const count of [3,4]){
    const {s,w,site}=init('tennis');
    const players=[s];
    while(players.length<count){
      const p=Life.create(478,'p'+players.length);
      Object.assign(p.player,{x:site.x+2,z:site.z});players.push(p);
    }
    act(s,w,'pingpong');
    check(Pastimes.pair(players[1],s,w).ok,'Duel first');
    for(let i=2;i<count;i++)check(Pastimes.circle(players[i],players.slice(0,i),w).ok,'Join circle');
    act(s,w,'tennis-hit');
    const turns=new Set();
    for(let i=0;i<590;i++){
      const playing=players.filter(p=>!p.tennis.waiting);
      check(playing.length===1,'One active player in a circle');
      const current=playing[0],t=current.tennis;
      if(t.phase==='play'&&t.ball.x*t.last<-.74&&t.ball.x*t.last>-.96){
        act(current,w,'tennis-hit');turns.add(current.player.id);
      }
      for(const player of players)Pastimes.tick(player,w,{},1/60);
    }
    check(turns.size===count&&s.tennis.rally>=8,'All circle players take turns');
    Pastimes.leave(players[2]);
    check(players.every(p=>!p.tennis.active),'Circle disconnect releases everyone');
  }
})();
