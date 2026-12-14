(() => {
  const s=Life.create(35),w=Life.world(s),g=s.winterLife,p=s.player;
  const peer=Life.create(36,'guest');
  Life.share(s,peer);
  const c=s.vehicles.find(a=>a.model==='lada'),t=s.vehicles.find(a=>a.model==='tractor');
  const advance=seconds=>{for(let i=0;i<Math.round(seconds/.02);i++){
    s.elapsed+=.02;peer.elapsed=s.elapsed;WinterLife.tick(s,w,.02,[s,peer]);
  }};
  const interact=id=>{const r=Life.interact(s,w,'winter-'+id);assert(r.ok,id+' '+r.message);};
  assert.equal(s.hour,17.7);
  assert.equal(s.season,'winter');
  Life.setting(s,'clear');assert.equal(s.season,'winter');
  Object.assign(p,{x:-19,z:71});
  assert(Life.interact(s,w,'town-take-shawarma').ok);
  assert.equal(s.held,'shawarma');
  assert.equal(s.hand.left,3);
  assert(Things.item(s,w,'use').ok);assert.equal(s.hand.left,2);
  const loaded=Life.restore(JSON.stringify(s));
  assert(loaded&&loaded.held==='shawarma'&&loaded.hand.left===2);
  assert(Things.item(s,w,'use').ok);assert.equal(s.hand.left,1);
  assert(Things.item(s,w,'use').ok);assert.equal(s.inventory.shawarma,0);
  assert(Things.item(s,w,'use','tarkhun').ok&&s.hand.open);
  for(let i=3;i>=0;i--){assert(Things.item(s,w,'use').ok);assert.equal(s.hand.left,i);}
  Object.assign(p,{x:40,z:71,heading:Math.PI/2});
  Object.assign(peer.player,{x:45,z:71});
  advance(.04);
  assert.equal(Life.near(s,w).id,'winter-rink');
  assert(g.team.host!==g.team.guest);
  for(let i=0;i<3;i++){
    interact('shoot');advance(.62);
    assert.equal(g.goals[0],(i+1)%3);assert.equal(g.puck.x,40);
    assert(!Life.interact(s,w,'winter-shoot').ok);
    advance(1.7);
  }
  assert(g.call.includes('выиграли'));
  Object.assign(p,{x:c.x+.14,z:c.z+5,heading:0});
  assert(WinterLife.pack(s).ok);assert.equal(s.held,'snowball');
  assert(Things.item(s,w,'use').ok);advance(.45);
  assert.equal(c.glass.splat,1);assert.equal(g.snowballs.length,0);
  Object.assign(p,{x:c.x+1.6,z:c.z});
  interact('tie');
  const tube=g.tubes[0];Object.assign(peer.player,{x:tube.x,z:tube.z});
  assert(Life.interact(peer,w,'winter-ride').ok);
  assert.equal(peer.player.tube,c.id);
  const start=tube.z;
  for(let j=0;j<20;j++){c.z-=.06;advance(.02);}
  assert(tube.z<start&&peer.player.z===tube.z);
  const restored=Life.restore(JSON.stringify(peer));assert(restored&&!restored.player.tube);
  assert(Life.interact(peer,w,'winter-off').ok);
  assert(!tube.by);
  Object.assign(s.drive,{id:t.id,seat:'driver'});t.speed=2;
  interact('blade');advance(.1);
  assert(g.tracks.length&&WinterLife.cleared(s,g.tracks[0].x,g.tracks[0].z));
  interact('blade');assert(!t.plough);
  // Two working ploughs cannot displace the player's independent trail.
  for(let i=0;i<64;i++)for(let j=0;j<2;j++)
    WinterLife.sweep(s,w,{id:'test-'+j,x:500+j*8,z:i*1.5,heading:0,speed:5});
  assert.equal(g.tracks.length,53);assert(WinterLife.cleared(s,500,91));
  assert(!JSON.stringify(g).includes('sweeps'));
  s.drive.id=c.id;Object.assign(c,{x:660,z:880,slip:6,speed:5});
  interact('lap');
  for(let i=0;i<24;i++){
    const a=i*Math.PI/4;c.x=660+46*Math.cos(a);c.z=880+46*Math.sin(a);
    advance(.04);
    assert.equal(g.race[0].gate,i+1);
  }
  assert(g.best.points>0);
  s.walkie=peer.walkie=true;peer.drive.id=t.id;
  assert(Outing.overRadio(s,peer)&&Outing.gain(s,peer)>.7);
  const data={item:'shawarma',uid:'picnic',left:3};c.cargo.push(data.item);c.cargoData.push(data);
  Things.drops(s,w,.02);c.speed=0;Things.drops(s,w,.02);
  assert(c.cargoX>0&&c.cargoX<=.055);
  Life.setting(s,'summer');advance(.1);
  assert(!g.tracks.length&&!g.tubes.length&&!g.race.length);
  assert(!WinterLife.pack(s).ok);
})();

// Use the same command/snapshot bridge as a four-person listen server.
(() => {
  const request=(name,...args)=>JSON.parse(alderDispatch(name,JSON.stringify(args))).value;
  request('lifePreview',932);
  for(const id of ['p1','p2','p3'])assert(request('lifeJoin',id));
  assert(request('lifePeerAction','p1','action','phone','snowball').ok);
  assert(request('lifePeerAction','p1','item','use','').ok);
  assert(request('lifePeerAction','p2','action','phone','vhs').ok);
  assert(!request('lifePeerAction','p1','action','setting','summer').ok);
  let snapshot=request('lifeSnapshot').state;
  assert.equal(snapshot.winterLife.snowballs.length,1);
  assert(!snapshot.vhs&&JSON.parse(request('lifePeerSnapshot','p2')).state.vhs);
  assert(request('lifeAction','setting','busy').ok);
  assert(request('lifeAction','setting','blizzard').ok);
  request('lifeTick',0,0,0,false,false,.1,false);
  const payload=request('lifePeerSnapshot','p3');
  assert(payload.length<128*1024,'room payload stays below 512 KiB even at four bytes per character');
  snapshot=JSON.parse(payload).state;
  assert.equal(snapshot.traffic.length,60);
  assert.equal(snapshot.weather,'blizzard');
  const raw=request('lifeSave');
  assert(request('lifeCanContinue',raw));
  assert(!JSON.parse(raw).winterLife);
  for(const id of ['p1','p2','p3'])request('lifeLeave',id);
})();
