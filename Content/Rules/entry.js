// Only the listen host advances the shared world. A guest can request actions and
// send input for its own controller, never a new position, save, score or peer id.
(() => {
  'use strict';
  let host,world;
  const peers=new Map(),offers=new Map();
  const fail=message=>({ok:false,message}),ok=message=>({ok:true,message});
  const guestStates=()=>[...peers.values()].map(peer=>peer.state);
  const others=s=>[host,...guestStates()].filter(q=>q!==s);
  const distance=(s,q)=>Math.hypot(s.player.x-q.player.x,s.player.z-q.player.z);
  const notify=(s,msg)=>{s.events.push(msg);if(s.events.length>12)s.events.shift();};
  function boot(s){
    host=s;peers.clear();offers.clear();
    world=Life.world(s);
    return world;
  }
  function occupied(s,id,seat){
    return others(s).some(p=>p.drive.id===id&&p.drive.seat===seat);
  }
  function vehicle(s,id,part){
    if(s.player.tube||s.player.flat||s.player.bus||s.player.leisure||s.player.perch||s.player.boat||s.player.riding||s.player.transit||s.player.upstairs||s.player.relax||s.player.swimming||s.fishing?.active)
      return fail('Сначала завершите занятие.');
    if(s.player.pit)return fail('Сначала поднимитесь из ямы.');
    const partyBlock=globalThis.Party?.canUse(s,id,part);
    if(partyBlock)return fail(partyBlock);
    if(part==='winter-blade'&&s.drive.id===id)return Life.interact(s,world,part,others(s));
    const targetSeat=part==='switch-seat'?(s.drive.seat==='driver'?'passenger':'driver'):
      !s.drive.id&&part==='seat'?'driver':!s.drive.id&&part==='passenger'?'passenger':'';
    if(part==='boot'&&occupied(s,id,'boot'))return fail('Место уже занято.');
    if(part==='trunk'&&occupied(s,id,'boot'))return fail('В багажнике сидит друг.');
    if(targetSeat&&occupied(s,id,targetSeat))return fail('Это место занято.');
    if(part==='recover'&&occupied(s,id,'driver'))return fail('За рулём другой игрок.');
    if(part.startsWith('rescue-'))return Rescue.action(s,world,s.vehicles.find(v=>v.id===id),part);
    const answer=FleetRules.action(s,world,id,part);
    if(answer.ok&&targetSeat)s.crouched=false;
    return answer;
  }
  function table(s){
    return others(s).find(q=>q.tennis.active);
  }
  function actions(s,site){
    if(site?.kind==='tennis'&&!s.tennis.active&&table(s)){
      const count=others(s).filter(q=>q.tennis.active).length;
      if(count===2||count===3)return [{id:'tennis-sun',label:'Солнышко · играть по кругу',enabled:true,reason:''}];
      const free=count===1;
      return [{id:'tennis-duel',label:free?'Играть вдвоём':'Стол занят',enabled:free,reason:free?'':'Дождитесь окончания партии.'}];
    }
    const list=Life.actions(s,world,site);
    if(site?.kind==='vehicle'){
      const car=s.vehicles.find(v=>v.id===site.id);
      const moving=car&&Math.hypot(car.speed,car.slip)>.55;
      const intended=s.drive.id?'exit-car':FleetRules.openSeat(car,s.player);
      const seats={'enter-car':'driver',passenger:'passenger',boot:'boot',
        'switch-seat':s.drive.seat==='driver'?'passenger':'driver'};
      for(const row of list){
        const seat=seats[row.id];
        if(moving&&(seat||row.id==='exit-car')){
          row.moving=true;
          row.enabled=false;
          row.reason='Сначала остановитесь.';
        }else if(seat&&occupied(s,site.id,seat)){
          row.enabled=false;
          row.reason='Место уже занято.';
        }
      }
      // A tap can take the free seat. Never fall through to opening the
      // boot or moving the car just because both front seats are taken.
      const preferred=list.findIndex(a=>a.id===intended&&a.enabled);
      if(preferred>=0){
        if(preferred>0)list.unshift(...list.splice(preferred,1));
        list[0].priority=true;
      }else if(list[0]?.id==='enter-car'&&!list[0].enabled){
        const rider=list.findIndex(a=>a.id==='passenger'&&a.enabled);
        if(rider>0)list.unshift(...list.splice(rider,1));
      }
    }
    return list;
  }
  function interact(s,id){
    const site=Life.near(s,world),list=actions(s,site);
    if(!id)id=list[0]?.id;
    const match=list.find(a=>a.id===id);
    if(!match?.enabled)return fail(match?.reason||'Подойдите ближе.');
    if(site.kind==='vehicle'&&id!=='horn'&&!id.startsWith('winter-'))return vehicle(s,site.id,({ 'exit-car':'seat','enter-car':'seat' })[id]||id);
    if(id==='tennis-sun')return Pastimes.circle(s,others(s).filter(q=>q.tennis.active),world);
    if(id==='tennis-duel')return Pastimes.pair(s,table(s),world);
    if(id==='bath-sit'&&others(s).some(q=>q.bath.seated)){
      // Separate spots along the same bench.
      const occupiedSeats=others(s).filter(q=>q.bath.seated);
      const b=world.sites.find(t=>t.kind==='banya');
      const place=[-.45,.22,-1.05].find(z=>occupiedSeats.every(q=>Math.abs(q.player.z-b.z-z)>.5));
      if(place===undefined)return fail('На полке нет места.');
      const answer=Life.interact(s,world,id,others(s));
      if(answer.ok)s.player.z=b.z+place;
      return answer;
    }
    const answer=Life.interact(s,world,id,others(s));
    if(answer.ok&&id==='steam')for(const q of others(s))q.bath.steam=s.bath.steam;
    if(answer.ok&&id==='horn'){
      const car=s.vehicles.find(v=>v.id===s.drive.id);
      if(car)car.hornAt=s.elapsed;
    }
    return answer;
  }
  function handover(s){
    const offer=offers.get(s);
    offers.delete(s);
    if(offer&&offer.until>=s.elapsed&&offer.sender.hand.uid===offer.uid){
      const res=Things.give(offer.sender,world,s);
      if(res.ok)notify(offer.sender,res.message);
      return res.ok?ok('Получено · '+Life.items[s.held].name):res;
    }
    if(!s.hand.uid)return fail('Возьмите вещь в руку.');
    const to=others(s).filter(q=>distance(s,q)<=2.5).sort((a,b)=>distance(s,a)-distance(s,b))[0];
    if(!to)return fail('Рядом нет других игроков.');
    offers.set(to,{sender:s,uid:s.hand.uid,until:s.elapsed+8});
    notify(to,'Вам предлагают «'+Life.items[s.held].name+'» · B — взять');
    return ok('Предмет у вас в руке, пока друг не нажмёт B.');
  }
  function command(s,kind,a,b){
    if(!s||typeof a!=='string'||typeof b!=='string'||a.length>48||b.length>(kind==='action'&&a==='instant'?960:180))return fail('Неизвестная команда.');
    if(kind==='vehicle')return vehicle(s,a,b);
    if(kind==='item')return a==='give'?handover(s):Things.item(s,world,a,b,a==='use'?others(s):[]);
    if(kind==='action'&&a==='interact')return interact(s,b);
    if(kind==='action'&&a==='outfit'&&/^[0-3]$/.test(b)){
      s.player.outfit=Number(b);return ok('Куртка выбрана.');
    }
    if(kind==='action'&&a==='pager')return Evening.action(s,world,b,others(s));
    if(kind==='action'&&a==='instant')return Evening.print(s,b,others(s));
    if(kind==='action'&&a==='phone')return Outing.action(s,world,b,others(s));
    if(kind==='action'&&a==='field')return Outing.field(s,world,Number(b));
    if(kind==='action'&&a==='setting'&&s===host)return Life.setting(s,b);
    return fail('Действие недоступно.');
  }
  function pose(s){
    const {player,drive,crouched,held,hand,smoke,gesture,bath,tennis}=s;
    return {player,drive,crouched,held,hand,smoke,gesture,bath,carryCone:s.carryCone,fishing:s.fishing,pool:s.club?.kind==='pool'&&s.club.active?s.club.table:undefined,tennis:{active:tennis.active,grip:tennis.grip}};
  }
  function snapshot(s){
    const near=Life.near(s,world);
    const state={...s,returns:undefined,friends:others(s).map(pose)};
    state.snowCuts=FleetRules.packedSnow(s,world);
    if(globalThis.WinterLife)WinterLife.view(s,state);
    if(!state.winterHint&&s.drive.id)state.cabinHint=Rescue.hint(s,world);
    Object.assign(state,Nature.view(s),Outing.view(s,world,others(s)));
    Evening.view(s,state,world);
    state.vehicles=FleetRules.viewVehicles(s,world);
    state.bath={...s.bath,wet:Math.max(s.bath.wet,...others(s).map(q=>q.bath.wet))};
    if(!s.tennis.active&&table(s))state.spectate=table(s).tennis;
    return {state,objective:{},near,actions:actions(s,near)};
  }
  // Only personal starting gear is recreated at login. Items picked up, unpacked
  // or received from another player can be collected at the garage or store.
  function belongings(peer){
    return peer.state.bag.filter(o=>!peer.starter.has(o.uid));
  }
  const api={
    lifeMeta:()=>({items:Life.items,recipes:Things.recipes,seasons:Life.seasonNames,weather:Life.weatherNames}),
    lifeStart(raw){return boot((raw&&Life.restore(raw))||Life.create());},
    lifePreview(seed){return boot(Life.create(seed));},
    lifeCanContinue:raw=>!!Life.restore(raw),
    lifeSave(){
      const tug=host.winterLife?.tug;
      const vehicles=tug?.start?host.vehicles.map(c=>c.id===tug.a||c.id===tug.b?
        {...c,tow:'',towReady:false,tension:0}:c):host.vehicles;
      return JSON.stringify({...host,vehicles,pager:{tone:host.pager.tone,band:host.pager.band},winterLife:undefined,returns:host.returns.concat(...[...peers.values()].map(belongings))});
    },
    lifeSetSolids(solids){world.solids=solids;FleetRules.recover(host,world);},
    lifeTick(forward,strafe,yaw,sprint,crouch,seconds,handbrake=false,mouseX=0,mouseY=0,hit=false,pitch=0){
      if(seconds===undefined){seconds=crouch;crouch=false;}
      const active=[...peers.values()];
      for(const peer of active)if(host.elapsed-peer.last>.35)peer.input={yaw:peer.input.yaw};
      Life.step(host,world,{forward,strafe,yaw,sprint,crouch,handbrake,mouseX,mouseY,hit,pitch},seconds,active);
      for(const p of active)p.input.mouseX=p.input.mouseY=0;
    },
    lifeSnapshot:()=>snapshot(host),
    lifeVehicleAction:(id,part)=>command(host,'vehicle',id,part),
    lifeItemAction:(cmd,id='')=>command(host,'item',cmd,id),
    lifeAction:(kind,id='')=>command(host,'action',kind,id),
    lifeJoin(id){
      if(typeof id!=='string'||!/^p[0-9]+$/.test(id)||peers.has(id)||peers.size>=3)return false;
      const s=Life.create(host.seed,id+'_'+(++host.itemSerial));
      s.player.id=id;s.itemNamespace=id+'_'+host.itemSerial;
      Life.share(host,s);
      s.bath.steam=host.bath.steam;
      for(const anchor of [host.player,{x:0,z:73}]){
        let found=false;
        for(let i=0;i<24;i++){
          const r=1.6+Math.floor(i/8),x=anchor.x+r*Math.cos(i*.79),z=anchor.z+r*Math.sin(i*.79);
          if(FleetRules.walkable(s,world,x,z)&&others(s).every(q=>Math.hypot(q.player.x-x,q.player.z-z)>.7)){
            Object.assign(s.player,{x,z});found=true;break;
          }
        }
        if(found)break;
      }
      peers.set(id,{state:s,starter:new Set(s.bag.map(o=>o.uid)),input:{yaw:s.player.heading},last:s.elapsed});
      notify(host,'Друг в игре · игроков '+(peers.size+1)+'/4');
      return true;
    },
    lifeLeave(id){
      const s=peers.get(id)?.state;
      if(!s)return;
      FleetRules.disconnectDriver(s);
      if(s.tennis.active)Pastimes.leave(s);
      if(s.club?.active)Club.leave(s);
      for(const [to,offer] of offers)if(to===s||offer.sender===s)offers.delete(to);
      WinterLife.leave(s);
      Outing.leave(s,others(s),world);
      Boat.leave(s,world);
      Yard.release(s);
      host.returns.push(...belongings(peers.get(id)));
      peers.delete(id);
      notify(host,'Игрок вышел · в игре '+(peers.size+1)+'/4');
    },
    lifeInput(id,forward,strafe,yaw,sprint,crouch,handbrake,mouseX=0,mouseY=0,hit=false,pitch=0){
      const p=peers.get(id);
      if(!p||![forward,strafe,yaw,mouseX,mouseY,pitch].every(Number.isFinite))return;
      p.input={forward:Math.sign(forward),strafe:Math.sign(strafe),yaw:yaw%(Math.PI*2),sprint:!!sprint,crouch:!!crouch,handbrake:!!handbrake,
        hit:!!hit,pitch:Math.max(-80,Math.min(80,pitch)),
        mouseX:Math.max(-600,Math.min(600,(p.input.mouseX||0)+mouseX)),
        mouseY:Math.max(-600,Math.min(600,(p.input.mouseY||0)+mouseY))};
      p.last=host.elapsed;
    },
    lifeVoice(id){
      const people=[host,...guestStates()],sender=people.find(p=>p.player.id===id);
      const levels={};
      if(sender)for(const receiver of people){
        const otherBand=Outing.overRadio(sender,receiver)&&!Evening.sameBand(sender,receiver);
        levels[receiver.player.id]=otherBand?0:Outing.gain(sender,receiver);
        if(!otherBand&&Outing.overRadio(sender,receiver))(levels.vhf??={})[receiver.player.id]=true;
      }
      return levels;
    },
    lifePeerAction:(id,kind,a,b)=>command(peers.get(id)?.state,kind,a,b),
    lifePeerSnapshot(id){
      const p=peers.get(id);
      if(!p)return '';
      const view=snapshot(p.state);
      view.state.drops=view.state.drops.map(({id,item,x,z,h,heading,roof,cabin,floor,along,across,left,open,shelf,rollDegrees})=>
        ({id,item,x,z,h,heading,roof,cabin,floor,along,across,left,open,shelf,rollDegrees}));
      return JSON.stringify(view);
    }
  };
  globalThis.alderDispatch=function(name,raw){
    if(!Object.hasOwn(api,name))throw new Error('Unknown game rule: '+name);
    return JSON.stringify({value:api[name](...JSON.parse(raw))??null});
  };
})();
