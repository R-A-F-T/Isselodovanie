// Snow games belong to the listen server. Runtime objects (a puck, tow
// line, flying snow and the current heat) are never restored as occupied.
(() => {
  'use strict';
  const ok=message=>({ok:true,message}),fail=message=>({ok:false,message});
  const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
  const clip=(v,r)=>Math.max(-r,Math.min(v,r));
  const opt=(id,label,reason='')=>({id:'winter-'+id,label,enabled:!reason,reason});
  const spot=(id,x,z,name,hint='')=>({kind:'winter',id:'winter-'+id,x,z,name,hint});
  const rink=spot('rink',40,71,'Ледовая коробка','Зимой играем до трёх. E — удар по направлению взгляда, удержание E — пас.');
  const track=spot('drift',660,880,'Песчаное · ледовый круг','Зимой заезжайте с берега. Проезжайте через ворота боком. Второй водитель может вступить в заезд.');
  const centre=()=>({x:40,z:71,vx:0,vz:0});
  const onRink=p=>Math.abs(p.x-40)<10.3&&Math.abs(p.z-71)<6.13;
  const onTrack=p=>dist(p,track)<83;
  const available=s=>!s.drive.id&&!s.bath?.seated&&!s.tennis?.active&&!s.fishing?.active&&!s.club?.active&&
    !s.carryCone&&!s.social?.carry&&!s.social?.follow&&
    !['flat','boat','bus','upstairs','swimming','transit','relax','riding','perch','leisure','tube','onLake'].some(k=>s.player[k]);
  const driver=(s,id)=>s.vehicles.find(v=>v.id===id);
  const stopped=c=>Math.hypot(c.speed,c.slip)<.55;
  function build(s,w){
    s.winterLife={puck:centre(),goals:[0,0],draw:0,snowballs:[],tracks:[],team:{},race:[],tubes:[]};
    w.sites.push(rink,track,spot('tube',3,72,'Ватрушка у гаражей','У автомобиля удерживайте E. Прицепите ватрушку и сядьте в неё, когда друг за рулём.'));
    // Integrator history stays on the server and out of LAN snapshots.
    Object.defineProperty(s.winterLife,'sweeps',{value:[{id:'owner',next:0,capacity:80,strips:[]}]});
    for(const c of s.vehicles)c.plough=false;
  }
  function near(s,w){
    const g=s.winterLife,p=s.player;
    if(!g||s.season!=='winter')return null;
    if(p.tube)return spot('tube',p.x,p.z,'Ватрушка');
    if(!available(s))return null;
    if(onRink(p))return rink;
    const tube=g.tubes.find(a=>!a.by&&dist(a,p)<1.9);
    return tube?{...spot('tube',tube.x,tube.z,'Ватрушка'),car:tube.car}:null;
  }
  function actions(s,w,t){
    const g=s.winterLife;
    if(t.id==='winter-tube')return s.player.tube?[opt('off','Слезть с ватрушки')]:
      [opt('ride','Сесть на ватрушку'),opt('untie','Убрать ватрушку')];
    const reason=g.draw>s.elapsed?'Вбрасывание':dist(s.player,g.puck)>1.87?'Подойдите к шайбе':'';
    return [opt('shoot','Ударить клюшкой',reason),opt('pass','Пас низом',reason),opt('reset','Новое вбрасывание')];
  }
  function vehicle(s,w,t){
    if(s.season!=='winter'||!s.winterLife)return [];
    const c=driver(s,t.id);
    if(!c||s.drive.id&&s.drive.seat!=='driver')return [];
    const list=[],g=s.winterLife;
    if(s.drive.id&&c.model==='tractor')list.push(opt('blade',c.plough?'Поднять отвал':'Опустить отвал'));
    if(s.drive.id&&onTrack(c)){
      const signed=g.race.some(a=>a.id===c.id);
      list.push(opt('lap',signed?'Завершить заезд':'Дрифт · три круга по льду'));
    }
    const tow=g.tubes.find(a=>a.car===c.id);
    if(!s.drive.id&&available(s)&&c.model!=='tractor'){
      if(!tow)list.push(opt('tie','Прицепить ватрушку',stopped(c)&&!c.tow?'':'Остановите машину без прицепа.'));
      else if(!tow.by)list.push(opt('untie','Убрать ватрушку'));
    }
    return list;
  }
  function leave(s){
    const p=s.player;
    if(!p.tube)return;
    const linked=s.winterLife.tubes.find(a=>a.by===p.id);
    if(linked)linked.by='';
    delete p.tube;p.lift=0;p.moving=false;
  }
  function action(s,w,id,others,t){
    if(s.season!=='winter')return fail('Доступно зимой.');
    const g=s.winterLife,p=s.player;
    if(id==='winter-off'){leave(s);return ok('Слезли с ватрушки.');}
    if(id==='winter-shoot'||id==='winter-pass'){
      const q=g.puck;
      if(!onRink(p)||dist(q,p)>1.87||s.elapsed<g.draw)return fail('Подойдите к шайбе.');
      const power=id==='winter-shoot'?18:7.6;
      Things.item(s,w,'stash');
      Object.assign(q,{vx:Math.sin(p.heading)*power,vz:-Math.cos(p.heading)*power});
      p.swingAt=s.elapsed;
      return ok('');
    }
    if(id==='winter-reset'){
      if(!onRink(p)||s.elapsed<g.draw||Math.hypot(g.puck.vx,g.puck.vz)>1.5)return fail('Шайба в игре.');
      g.puck=centre();g.call='';g.draw=s.elapsed+.75;return ok('Вбрасывание в центре.');
    }
    const c=driver(s,t.car||t.id);
    if(!c)return fail('Машина уехала.');
    if(id==='winter-blade'&&c.model==='tractor'&&s.drive.id===c.id){
      c.plough=!c.plough;return ok(c.plough?'Расчищайте дорогу на малой скорости.':'Отвал поднят.');
    }
    if(id==='winter-lap'&&onTrack(c)&&s.drive.id===c.id){
      const old=g.race.find(a=>a.id===c.id);
      if(old){g.race=g.race.filter(a=>a!==old);return ok('Вы вышли из заезда.');}
      if(g.race.length>=4)return fail('На льду уже четыре машины.');
      g.race.push({id:c.id,who:p.id,points:0,gate:0});
      return ok('Старт у двух оранжевых стоек на востоке, дальше по часовой стрелке.');
    }
    if(!stopped(c))return fail('Сначала остановитесь.');
    const tube=g.tubes.find(a=>a.car===c.id);
    if(id==='winter-tie'&&!tube&&!c.tow&&g.tubes.length<4){
      const x=c.x-Math.sin(c.heading)*4.5,z=c.z+Math.cos(c.heading)*4.5;
      if(!FleetRules.clear(s,w,x,z,.58))return fail('Сзади тесно. Подгоните машину на открытое место.');
      g.tubes.push({car:c.id,x,z,vx:0,vz:0,h:0,vh:0,by:''});
      return ok('Готово. Друг может сесть на ватрушку сзади.');
    }
    if(id==='winter-ride'&&tube&&!tube.by&&available(s)&&dist(tube,p)<1.9){
      Things.item(s,w,'stash');s.crouched=false;
      tube.by=p.id;p.tube=c.id;p.lift=-.38;
      return ok('E — слезть с ватрушки.');
    }
    if(id==='winter-untie'&&tube&&!tube.by){
      g.tubes=g.tubes.filter(a=>a!==tube);return ok('Ватрушка в багажнике.');
    }
    return fail('Действие недоступно.');
  }
  function stepPlayer(s,w,input,dt){
    if(!s.player.tube)return false;
    if(s.season!=='winter'){leave(s);return false;}
    if(Number.isFinite(input.yaw))s.player.heading=input.yaw;s.player.sprinting=false;
    return true;
  }
  function pack(s){
    if(!available(s)||s.season!=='winter')return fail('Выйдите на снег.');
    if(s.inventory.snowball>=8)return fail('В руках уже целая охапка.');
    Things.add(s,'snowball');Things.item(s,null,'hold',s.bag[s.bag.length-1].uid);
    return ok('E — запустить снежок.');
  }
  function toss(s,w){
    const p=s.player,g=s.winterLife;
    if(!available(s)||s.season!=='winter'||g.snowballs.length>=12)return fail('Выйдите на снег.');
    const x=Math.sin(p.heading),z=-Math.cos(p.heading);
    g.snowballs.push({x:p.x+.3*x,z:p.z+.3*z,h:1.35,vx:15*x,vz:15*z,vh:3.1,by:p.id});
    return ok('');
  }
  function hockey(s,players,g,dt){
    const skaters=players.filter(p=>available(p)&&onRink(p.player));
    for(const id of Object.keys(g.team))if(!skaters.some(p=>p.player.id===id))delete g.team[id];
    for(const {player:p} of skaters)if(g.team[p.id]===undefined){
      const red=Object.values(g.team).filter(k=>k===0).length;
      g.team[p.id]=red*2<=Object.keys(g.team).length?0:1;
    }
    const q=g.puck;
    if(s.elapsed<g.draw||(!q.vx&&!q.vz))return;
    q.x+=q.vx*dt;q.z+=q.vz*dt;
    const slow=Math.exp(-.32*dt);
    q.vx*=slow;q.vz*=slow;
    if(Math.hypot(q.vx,q.vz)<.21)q.vx=q.vz=0;
    if(Math.abs(q.z-71)>5.92){q.z=71+clip(q.z-71,5.92);q.vz*=-.79;}
    if(Math.abs(q.x-40)>10.03){
      if(Math.abs(q.z-71)<1.57){
        const team=q.x>40?0:1;
        g.goals[team]++;g.puck=centre();g.draw=s.elapsed+1.6;
        g.call=(g.goals[team]>=3?'Матч выиграли ':'Гол! ')+(team?'Синие':'Красные')+'  '+g.goals.join(' : ');
        if(g.goals[team]>=3){g.draw+=1.8;g.goals=[0,0];}
      }else{q.x=40+clip(q.x-40,10.03);q.vx*=-.8;}
    }
  }
  function tubes(s,w,g,players,dt){
    g.tubes=g.tubes.filter(t=>{
      const c=driver(s,t.car),rider=players.find(a=>a.player.id===t.by);
      if(!rider)t.by='';
      if(!c||c.tow||dist(t,c)>14){if(rider)leave(rider);return false;}
      const ax=c.x-2*Math.sin(c.heading),az=c.z+2*Math.cos(c.heading);
      const dx=ax-t.x,dz=az-t.z,d=Math.hypot(dx,dz)||.001;
      const pull=Math.max(0,Math.min(190,(d-2.65)*165-(dx*t.vx+dz*t.vz)/d*1.6));
      const drag=Math.exp(-dt*.63);
      t.vx=(t.vx+dt*pull*dx/d)*drag;t.vz=(t.vz+dt*pull*dz/d)*drag;
      const x=t.x+dt*t.vx,z=t.z+dt*t.vz;
      const hit=!FleetRules.clear(s,w,x,z,.51);
      if(!hit){t.x=x;t.z=z;}else{t.vx*= -.25;t.vz*= -.25;}
      const speed=Math.hypot(t.vx,t.vz);
      if(!t.h&&speed>4&&(c.snowBank>.18||Math.abs(c.bounce)>.048))t.vh=1.5+Math.min(1.7,speed*.08);
      t.vh-=9.81*dt;t.h=Math.max(0,t.h+t.vh*dt);if(!t.h)t.vh=0;
      if(rider){
        Object.assign(rider.player,{x:t.x,z:t.z,lift:t.h-.38,moving:false});
        if((hit&&speed>2)||speed>23||c.flipped||d>6.1){
          leave(rider);rider.player.emote='slip';rider.player.emoteEnd=s.elapsed+1.25;rider.gesture={kind:'slip',start:s.elapsed,duration:1.25};
          rider.events.push('Слетели с ватрушки!');if(rider.events.length>12)rider.events.shift();
        }
      }
      return true;
    });
  }
  function drift(s,g,players,dt){
    g.race=g.race.filter(r=>{
      const c=driver(s,r.id);
      if(!c||!onTrack(c)||!players.some(a=>a.drive.id===r.id&&a.player.id===r.who))return false;
      const angle=(r.gate%8)*Math.PI*.25;
      const radius=dist(c,track),skid=Math.abs(c.slip);
      if(radius>=35&&radius<=57&&skid>2.2&&Math.abs(c.speed)>3)
        r.points+=dt*(skid-2)*12;
      if(dist(c,{x:660+46*Math.cos(angle),z:880+46*Math.sin(angle)})<10&&r.gate<24)r.gate++;
      if(r.gate===24&&!r.until){
        r.until=s.elapsed+6;
        const best=Math.round(r.points);
        if(!g.best||g.best.points<best)g.best={who:r.who,points:best};
      }
      return !r.until||s.elapsed<r.until;
    });
  }
  // Keep the driver's last 80 strokes independent of municipal trucks.
  // Cache stamps in place so the renderer can reuse trail slots on bends.
  function pushStrip(g,source,car,offset){
    const x=car.x+offset*Math.sin(car.heading),z=car.z-offset*Math.cos(car.heading);
    const prev=source.last;
    if(prev&&(prev.x-x)**2+(prev.z-z)**2<1.3**2)return;
    const p={x,z,yaw:car.heading};
    source.last=p;
    source.strips[source.next]=p;
    source.next=(source.next+1)%source.capacity;
    g.tracks=g.sweeps.flatMap(a=>a.strips);
  }
  function sweep(s,w,v){
    if(!s.winterLife||s.season!=='winter'||v.speed<=.3)return;
    const g=s.winterLife;
    let a=g.sweeps.find(d=>d.id===v.id);
    if(!a&&g.sweeps.length<3){
      a={id:v.id,next:0,capacity:26,strips:[]};g.sweeps.push(a);
    }
    if(a)pushStrip(g,a,v,3.54);
  }
  function cleared(s,x,z){
    return !!s.winterLife?.tracks.some(p=>(p.x-x)**2+(p.z-z)**2<2.1**2);
  }
  function tick(s,w,dt,players){
    const g=s.winterLife;if(!g)return;
    for(const q of players){
      if(!q.drive.id)q.walkie=false;
      if(q.player.swingAt!==undefined&&s.elapsed-q.player.swingAt>.55)delete q.player.swingAt;
    }
    if(s.season!=='winter'){
      if(!g.thawed){g.tubes=[];g.goals=[0,0];g.draw=0;g.call='';g.sweeps.splice(1);Object.assign(g.sweeps[0],{next:0,last:null,strips:[]});g.snowballs=[];g.race=[];g.tracks=[];g.thawed=true;g.team={};g.puck=centre();
        for(const c of s.vehicles)c.plough=false;}
      return;
    }
    g.thawed=false;
    hockey(s,players,g,dt);
    if(g.tubes.length)tubes(s,w,g,players,dt);
    if(g.race.length)drift(s,g,players,dt);
    const tractor=driver(s,'car-tractor');
    if(tractor?.plough&&tractor.speed>.18)pushStrip(g,g.sweeps[0],tractor,2.55);
    if(g.snowballs.length)g.snowballs=g.snowballs.filter(b=>{
      b.x+=b.vx*dt;b.z+=b.vz*dt;b.vh-=9.81*dt;b.h+=b.vh*dt;
      if(b.h<.04)return false;
      for(const c of s.vehicles){
        if(dist(c,b)>3)continue;
        const dx=b.x-c.x,dz=b.z-c.z,co=Math.cos(c.heading),si=Math.sin(c.heading);
        if(Math.abs(dx*co+dz*si)<.9&&Math.abs(dx*si-dz*co)<2.29&&b.h>.75&&b.h<1.81){
          globalThis.Glass?.splat(s,w,c.id,dx*co+dz*si,b.h);return false;
        }
      }
      for(const a of players)if(a.player.id!==b.by&&dist(a.player,b)<.5&&b.h<1.83&&!a.drive.id){
        a.snowHit=s.elapsed;a.player.emote='wave';a.player.emoteEnd=s.elapsed+.65;a.gesture={kind:'wave',start:s.elapsed,duration:.65};
        return false;
      }
      return FleetRules.clear(s,w,b.x,b.z,.045,null,b.h);
    });
  }
  function view(s,state){
    const g=s.winterLife;if(!g)return;
    let hint='';
    const me=s.player.id;
    if(s.season==='winter'){
      if(g.team[me]!==undefined)hint=g.draw>s.elapsed?(g.call||'Вбрасывание'):
        (g.team[me]?'Синие':'Красные')+'   ·   '+g.goals.join(' : ')+'   ·   до трёх';
      if(s.player.tube)hint='Ватрушка   ·   E слезть';
      if(g.tubes.some(t=>t.car===s.drive.id&&t.by))hint='Друг на ватрушке';
      const r=g.race.find(a=>a.who===me);
      if(r)hint=(r.until?'Финиш':'Ворота '+(r.gate%8+1)+'/8  ·  Круг '+(1+Math.floor(r.gate/8))+'/3')+
        '   ·   '+g.race.map(a=>a.who+'  '+Math.round(a.points)).join(' / ');
      if(s.elapsed-s.snowHit<1.8)hint='Снежок!';
    }
    state.winterHint=hint;
  }
  globalThis.WinterLife={build,near,actions,vehicle,action,leave,stepPlayer,pack,toss,tick,view,cleared,sweep};
})();
