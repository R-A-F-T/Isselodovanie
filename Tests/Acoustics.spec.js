(() => {
  // A listener joining the middle of a broadcast should hear the same cue.
  const state=Life.create(4),world=Life.world(state),view=()=>Outing.view(state,world,[]);
  const forecasts={clear:3,rain:4,storm:5,fog:6,snow:7,overcast:6,blizzard:7};
  Life.setting(state,'auto-weather');
  for(let cycle=0;cycle<6;cycle++){
    state.elapsed=105*cycle;
    assert.equal(view().radioCue,cycle%3);
    assert(view().bulletin.includes('Серёга'));
    state.elapsed+=35.01;
    const predicted=view().radioCue;
    assert(view().bulletin.length>15);
    state.elapsed+=6;
    assert.equal(view().bulletin,'');
    assert.equal(view().radioCue,predicted);
    state.elapsed=105*cycle+70;
    assert.equal(view().radioCue,8+cycle%4);
    state.elapsed=105*(cycle+1);
    Life.step(state,world,{},.01);
    assert.equal(predicted,forecasts[state.weather]);
  }
  for(const name of Object.keys(forecasts)){
    Life.setting(state,name);
    state.elapsed=36;
    Life.step(state,world,{},.01);
    assert.equal(view().radioCue,forecasts[name]);
  }
  const p=state.player;
  const speaker={uid:'speaker-test',item:'speaker',x:p.x+5,z:p.z};
  world.outing.speakers.push(speaker.uid);
  state.drops.push(speaker);
  assert.equal(view().speakerAt.x,speaker.x);
  assert(Math.abs(view().speakerGain-(1-5/22))<.00001);
  speaker.x+=20;
  assert.equal(view().speakerGain,0);
  const peer=Life.create(4,'visitor');
  Life.world(peer);
  Object.assign(peer.player,{x:p.x+2,z:p.z});
  const car=state.vehicles[0];state.drive.id=car.id;
  const closed=Outing.gain(state,peer);
  car.door_rr=true;
  assert(Outing.gain(state,peer)>2*closed);
})();
