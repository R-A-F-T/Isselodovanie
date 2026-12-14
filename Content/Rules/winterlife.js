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
  const canPull=c=>c&&!['bike','moped','quad','sled','tractor','camper'].includes(c.model);
  function build(s,w){
    s.winterLife={puck:centre(),goals:[0,0],draw:0,snowballs:[],tracks:[],team:{},race:[],tubes:[]};
    w.sites.push(rink,track,spot('tube',3,72,'Ватрушка у гаражей','У автомобиля удерживайте E. Прицепите ватрушку и сядьте в неё, когда друг за рулём.'));
    // Integrator history stays on the server and out of LAN snapshots.
    Object.defineProperty(s.winterLife,'sweeps',{value:[{id:'owner',next:0,capacity:80,strips:[]}]});
    globalThis.Party?.build(s,w);
    for(const c of s.vehicles)c.plough=false;
  }
  function near(s,w){
    const g=s.winterLife,p=s.player;
    const visit=globalThis.Party?.near(s,w,available(s));
    if(visit)return visit;
    if(!g||s.season!=='winter')return null;
    if(p.tube){
      const own=g.tubes.find(a=>a.by===p.id);
      if(own?.sofa)return {...spot('tube',p.x,p.z,'Диван'),sofa:true};
      const hood=own?.hood;
      return {...spot('tube',p.x,p.z,hood?'Капот-санки':'Ватрушка'),hood};
    }
    if(!available(s))return null;
    if(onRink(p))return rink;
    const tube=g.tubes.filter(a=>!a.by&&dist(a,p)<1.9).sort((a,b)=>dist(a,p)-dist(b,p))[0];
    return tube?{...spot('tube',tube.x,tube.z,tube.sofa?'Диван':tube.hood?'Капот-санки':'Ватрушка'),car:tube.car,hood:tube.hood,sofa:tube.sofa,chain:tube.chain||0}:null;
  }
  function actions(s,w,t){
    const g=s.winterLife;
    if(t.id.startsWith('night-'))return Party.standAction(s,t);
    if(t.sofa)return s.player.tube?[opt('off','Слезть с дивана')]:[opt('ride','Сесть на диван'),opt('untie','Убрать диван')];
    if(t.id==='winter-tube'&&t.hood)return s.player.tube?[opt('off','Слезть с капота')]:
      [opt('ride','Сесть на капот'),opt('untie','Убрать капот')];
    if(t.id==='winter-tube')return s.player.tube?[opt('off','Слезть с ватрушки')]:
      [opt('ride','Сесть на ватрушку'),opt('untie','Убрать ватрушку')];
    const reason=g.draw>s.elapsed?'Вбрасывание':dist(s.player,g.puck)>1.87?'Подойдите к шайбе':'';
    return [opt('shoot','Ударить клюшкой',reason),opt('pass','Пас низом',reason),opt('reset','Новое вбрасывание')];
  }
  function vehicle(s,w,t){
    const c=driver(s,t.id);
    const more=globalThis.Party?.carMenu(s,w,c)||[];
    if(s.season!=='winter'||!s.winterLife||!c||s.drive.id&&s.drive.seat!=='driver')return more;
    const list=[],g=s.winterLife;
    if(s.drive.id&&canPull(c)){
      const tug=g.tug;
      if(!tug&&stopped(c)&&!c.tow&&!c.towReady)list.push(opt('invite-tug','Перетягивание · вызвать друга'));
      else if(tug&&!tug.result&&[tug.a,tug.b].includes(c.id)){
        if(tug.b===c.id&&!tug.start)list.push(opt('start-tug','Принять вызов · перетягивание'));
        list.push(opt('end-tug',tug.start?'Закончить перетягивание':'Отменить вызов'));
      }
    }
    if(s.drive.id&&c.model==='tractor')list.push(opt('blade',c.plough?'Поднять отвал':'Опустить отвал'));
    if(s.drive.id&&onTrack(c)){
      const signed=g.race.some(a=>a.id===c.id);
      list.push(opt('lap',signed?'Завершить заезд':'Дрифт · три круга по льду'));
    }
    const tow=g.tubes.find(a=>a.car===c.id);
    if(!s.drive.id&&available(s)&&c.model!=='tractor'){
      if(!tow){
        const reason=stopped(c)&&!c.tow&&!c.towReady&&!c.anchor&&!s.vehicles.some(v=>v.tow===c.id)?
          '':'Остановите машину и снимите трос.';
        list.push(opt('tie','Прицепить ватрушку',reason),opt('hood','Санки из старого капота',reason),opt('sofa','Прицепить диван',reason));
      }else{
        const train=g.tubes.filter(a=>a.car===c.id);
        if(!tow.sofa&&train.length<3&&g.tubes.length<4)list.push(opt('chain','Добавить санки в связку'));
        if(!train.some(a=>a.by))list.push(opt('untie',tow.sofa?'Убрать диван':train.length>1?'Убрать связку':tow.hood?'Убрать капот':'Убрать ватрушку'));
      }
    }
    return list.concat(more);
  }
  function leave(s){
    const p=s.player;
    const t=s.winterLife?.tug;
    if(t&&!t.result&&s.drive.seat==='driver'&&(t.a===s.drive.id||t.b===s.drive.id))
      endTug(s,s.winterLife,'Игрок вышел из машины');
    if(!p.tube)return;
    const linked=s.winterLife.tubes.find(a=>a.by===p.id);
    if(linked)linked.by='';
    delete p.tube;p.lift=0;p.moving=false;
  }
  function action(s,w,id,others,t){
    if(id.startsWith('winter-night-'))return Party.action(s,w,id.slice(13),others,t);
    if(s.season!=='winter')return fail('Доступно зимой.');
    const g=s.winterLife,p=s.player;
    if(id==='winter-off'){leave(s);return ok(t.sofa?'Слезли с дивана.':t.hood?'Слезли с капота.':'Слезли с ватрушки.');}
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
    if(id.endsWith('-tug'))return tugAction(s,w,c,id,others);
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
    const tube=g.tubes.find(a=>a.car===c.id&&(a.chain||0)===(t.chain||0));
    if(id==='winter-chain'&&tube&&g.tubes.length<4){
      const train=g.tubes.filter(a=>a.car===c.id);
      const last=train[train.length-1];
      const x=last.x-2.65*Math.sin(c.heading),z=last.z+2.65*Math.cos(c.heading);
      if(train.length>=3||!FleetRules.clear(s,w,x,z,.81))return fail('Освободите место сзади.');
      g.tubes.push({car:c.id,x,z,vx:0,vz:0,h:0,vh:0,by:'',hood:true,hook:0,chain:train.length,lean:0});
      return ok('В связке санок · '+(train.length+1));
    }
    if((id==='winter-tie'||id==='winter-hood'||id==='winter-sofa')&&!tube&&!c.tow&&g.tubes.length<4){
      const hood=id==='winter-hood',sofa=id==='winter-sofa',hook=c.model==='sled'?1.39:Math.max(1.7,(globalThis.AutoPark?.models[c.model]?.d||4.16)/2);
      const x=c.x-Math.sin(c.heading)*(hook+2.42),z=c.z+Math.cos(c.heading)*(hook+2.42);
      if(!FleetRules.clear(s,w,x,z,sofa?1.12:hood?.82:.58))return fail('Сзади тесно. Подгоните машину на открытое место.');
      g.tubes.push({car:c.id,x,z,vx:0,vz:0,h:0,vh:0,by:'',hood,sofa,hook,lean:0});
      if(sofa)return ok('Диван готов. Позовите пассажира!');
      if(hood)return ok('Капот на тросе. Друг может сесть сзади и рулить наклоном.');
      return ok('Готово. Друг может сесть на ватрушку сзади.');
    }
    if(id==='winter-ride'&&tube&&!tube.by&&available(s)&&dist(tube,p)<1.9){
      Things.item(s,w,'stash');s.crouched=false;
      tube.by=p.id;p.tube=c.id;p.lift=tube.hood?-.445:tube.sofa?-.04:-.38;
      if(tube.sofa)return ok('Диван · E слезть');
      return ok(tube.hood?'A / D — наклонить капот · E — слезть':'E — слезть с ватрушки.');
    }
    if(id==='winter-untie'&&tube&&!tube.by){
      if(g.tubes.some(a=>a.car===c.id&&a.by))return fail('Сначала друзья должны слезть.');
      g.tubes=g.tubes.filter(a=>a.car!==c.id);return ok(tube.sofa?'Диван убран.':tube.hood?'Капот снят.':'Ватрушка убрана.');
    }
    return fail('Действие недоступно.');
  }
  function stepPlayer(s,w,input,dt){
    if(globalThis.Party?.stepPlayer(s,w,input,dt))return true;
    if(!s.player.tube)return false;
    if(s.season!=='winter'){leave(s);return false;}
    const ride=s.winterLife.tubes.find(a=>a.by===s.player.id);
    if(!ride){leave(s);return false;}
    if(ride.hood)ride.lean+=(clip(input.strafe||0,1)-ride.lean)*(1-Math.exp(-7*dt));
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
      if(!rider){t.by='';t.lean=0;}
      if(!c||c.tow||dist(t,c)>14){if(rider)leave(rider);return false;}
      const ahead=t.chain&&g.tubes.find(a=>a.car===t.car&&(a.chain||0)===t.chain-1);
      const ax=ahead?ahead.x:c.x-t.hook*Math.sin(c.heading),az=ahead?ahead.z:c.z+t.hook*Math.cos(c.heading);
      t.ax=ax;t.az=az;
      const dx=ax-t.x,dz=az-t.z,d=Math.hypot(dx,dz)||.001;
      const pull=Math.max(0,Math.min(190,(d-2.65)*165-(dx*t.vx+dz*t.vz)/d*1.6));
      const drag=Math.exp(-dt*(t.hood?.39:.63));
      const edge=t.hood&&!t.h?t.lean*Math.min(6,.52*Math.hypot(t.vx,t.vz)):0;
      t.vx=(t.vx+dt*(pull*dx-edge*dz)/d)*drag;t.vz=(t.vz+dt*(pull*dz+edge*dx)/d)*drag;
      const x=t.x+dt*t.vx,z=t.z+dt*t.vz;
      const hit=!FleetRules.clear(s,w,x,z,t.sofa?.99:t.hood?.75:.51);
      if(!hit){t.x=x;t.z=z;}else{t.vx*= -.25;t.vz*= -.25;}
      const speed=Math.hypot(t.vx,t.vz);
      if(t.hood&&!t.h&&speed>.4){
        t.travel=(t.travel||0)+speed*dt;
        if(t.travel>.18){FleetRules.sledTrace(s,w,t,dx/d,-dz/d);t.travel=0;}
      }
      if(!t.h&&speed>4&&(c.snowBank>.18||Math.abs(c.bounce)>.048))t.vh=1.5+Math.min(1.7,speed*.08);
      t.vh-=9.81*dt;t.h=Math.max(0,t.h+t.vh*dt);if(!t.h)t.vh=0;
      if(rider){
        Object.assign(rider.player,{x:t.x,z:t.z,lift:t.h-(t.hood?.445:t.sofa?.04:.38),moving:false});
        if((hit&&speed>2)||speed>23||c.flipped||d>6.1){
          leave(rider);rider.player.emote='slip';rider.player.emoteEnd=s.elapsed+1.25;rider.gesture={kind:'slip',start:s.elapsed,duration:1.25};
          rider.events.push(t.hood?'Слетели с капота!':'Слетели с ватрушки!');if(rider.events.length>12)rider.events.shift();
        }
      }
      return true;
    });
  }
  // Both drivers opt in. Vehicle mass, tyres, buried axles and their own
  // throttle decide the contest. The referee only watches the midpoint.
  function tugAction(s,w,c,id,others){
    if(!canPull(c)||s.drive.id!==c.id||s.drive.seat!=='driver')return fail('Сядьте за руль машины.');
    const g=s.winterLife,t=g.tug;
    if(id==='winter-end-tug'&&t&&(t.a===c.id||t.b===c.id)){
      endTug(s,g,'Перетягивание отменено');return ok('Трос убран.');
    }
    if(!stopped(c)||c.tow||c.towReady||c.anchor||c.flipped||g.tubes.some(q=>q.car===c.id))
      return fail('Остановитесь и снимите все тросы.');
    if(!t&&id==='winter-invite-tug'){
      const friend=others.filter(q=>q.drive.seat==='driver').map(q=>driver(s,q.drive.id))
        .filter(d=>canPull(d)&&d!==c&&stopped(d)&&!d.tow&&!d.towReady&&!d.flipped&&!d.anchor&&
          dist(c,d)<10&&Math.cos(c.heading-d.heading)<-.78&&
          (d.x-c.x)*Math.sin(c.heading)-(d.z-c.z)*Math.cos(c.heading)<-3)
        .sort((a,b)=>dist(c,a)-dist(c,b))[0];
      if(!friend)return fail('Поставьте две машины багажниками друг к другу, между бамперами 1–5 м.');
      g.tug={a:c.id,b:friend.id,until:s.elapsed+20};
      return ok('Вызов отправлен. Другу нужно подтвердить в меню машины.');
    }
    if(t&&id==='winter-start-tug'&&t.b===c.id&&!t.start&&!t.result&&s.elapsed<t.until){
      const a=driver(s,t.a);
      if(!a||!others.some(q=>q.drive.id===a.id&&q.drive.seat==='driver')||!FleetRules.tugStart(s,w,a,c))
        return fail('Подъедьте ближе. Нужен свободный трос между задними бамперами.');
      const d=dist(a,c);
      Object.assign(t,{start:s.elapsed+3,until:s.elapsed+23,progress:0,x:(a.x+c.x)/2,z:(a.z+c.z)/2,
        dx:(a.x-c.x)/d,dz:(a.z-c.z)/d});
      return ok('Старт через три секунды. Перетяните друга на два метра.');
    }
    return fail('Этот вызов уже завершён.');
  }
  function endTug(s,g,result){
    const t=g.tug;
    if(t.start)FleetRules.tugEnd(s,driver(s,t.a),driver(s,t.b));
    g.tug={a:t.a,b:t.b,result,until:s.elapsed+3.5};
  }
  function referee(s,g,players){
    const t=g.tug;
    if(t.result){if(s.elapsed>=t.until)delete g.tug;return;}
    const a=driver(s,t.a),b=driver(s,t.b);
    if(!a||!b||[a,b].some(c=>!players.some(q=>q.drive.id===c.id&&q.drive.seat==='driver'))){
      endTug(s,g,'Игрок вышел из машины');return;
    }
    if(!t.start){if(s.elapsed>=t.until)delete g.tug;return;}
    if(a.tow!==b.id){endTug(s,g,a.towBroken>=t.start?'Трос порвался':'Трос снят');return;}
    if(s.elapsed<t.start)return;
    const delta=((a.x+b.x)*.5-t.x)*t.dx+((a.z+b.z)*.5-t.z)*t.dz;
    t.progress=Math.round(delta*100)/100;
    if(Math.abs(delta)>=2||s.elapsed>=t.until)
      endTug(s,g,Math.abs(delta)<.15?'Ничья':'Победитель · '+(delta>0?a.name:b.name));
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
    globalThis.Party?.tick(s,w,dt,players);
    for(const q of players){
      if(!q.drive.id)q.walkie=false;
      if(q.player.swingAt!==undefined&&s.elapsed-q.player.swingAt>.55)delete q.player.swingAt;
    }
    if(s.season!=='winter'){
      if(g.tug){endTug(s,g,'');delete g.tug;}
      if(!g.thawed){g.tubes=[];g.goals=[0,0];g.draw=0;g.call='';g.sweeps.splice(1);Object.assign(g.sweeps[0],{next:0,last:null,strips:[]});g.snowballs=[];g.race=[];g.tracks=[];g.thawed=true;g.team={};g.puck=centre();
        for(const c of s.vehicles)c.plough=false;}
      return;
    }
    g.thawed=false;
    if(g.tug)referee(s,g,players);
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
      if(s.player.tube)hint=g.tubes.some(t=>t.by===me&&t.hood)?'Капот   ·   A / D наклон   ·   E слезть':'Ватрушка   ·   E слезть';
      const ride=g.tubes.find(t=>t.car===s.drive.id&&t.by);
      if(ride)hint=ride.sofa?'Друг на диване':ride.hood?'Друг на капоте-санках':'Друг на ватрушке';
      const r=g.race.find(a=>a.who===me);
      if(r)hint=(r.until?'Финиш':'Ворота '+(r.gate%8+1)+'/8  ·  Круг '+(1+Math.floor(r.gate/8))+'/3')+
        '   ·   '+g.race.map(a=>a.who+'  '+Math.round(a.points)).join(' / ');
      const t=g.tug;
      if(t&&(t.a===s.drive.id||t.b===s.drive.id)){
        const owner=s.drive.id===t.a;
        const metres=(owner?1:-1)*t.progress;
        hint=t.result||(!t.start?owner?'Перетягивание · ждём друга':'Вызов · удерживайте E и примите перетягивание':
          s.elapsed<t.start?'Старт через '+Math.ceil(t.start-s.elapsed):
          'Тяните!   '+(metres>0?'+':'')+metres.toFixed(1)+' / 2 м   ·   '+Math.ceil(t.until-s.elapsed)+' с');
      }
      if(s.elapsed-s.snowHit<1.8)hint='Снежок!';
    }
    if(s.player.tube&&g.tubes.some(t=>t.by===me&&t.sofa))hint='Диван   ·   E слезть';
    state.winterHint=globalThis.Party?.hint(s,state)||hint;
  }
  globalThis.WinterLife={build,near,actions,vehicle,action,leave,stepPlayer,pack,toss,tick,view,cleared,sweep};
})();
