/* Wildlife is simulated at 10 Hz only around players. The authoritative world
   remains in a weak map. A snapshot only includes things the recipient can see. */
(() => {
  'use strict';
  const worlds=new WeakMap();
  const ok=message=>({ok:true,message}), no=message=>({ok:false,message});
  const option=(id,label,reason='')=>({id,label,reason,enabled:!reason});
  const clamp=(n,lo,hi)=>Math.max(lo,Math.min(n,hi));
  const dist2=(a,b)=>(a.x-b.x)**2+(a.z-b.z)**2;
  const direction=(a,b)=>Math.atan2(b.x-a.x,a.z-b.z);
  const rotate=(a,b)=>Math.atan2(Math.sin(b-a),Math.cos(b-a));
  const random=seed=>()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296);
  const item=(name,description)=>({name,description,usable:false});
  const items={
    mushroom:item('Подберёзовики','Грибы с лесной опушки. Можно приготовить у мангала.'),
    berries:item('Лесные ягоды','Горсть спелых ягод с куста.'),
    fur:item('Клочок шерсти','Зацепился за ветку на звериной тропе.'),
    antler:item('Сброшенный рог','Находка в берёзовой роще.'),
    feather:item('Перо','Лёгкое перо с берега озера.')
  };
  const names={cat:'Кот',dog:'Дворовый пёс',rabbit:'Кролик',hare:'Заяц',wolf:'Волк',bear:'Бурый медведь',boar:'Кабан',deer:'Олень'};
  // Distance at which a quiet walker is noticed, escape speed, grazing speed.
  const stats={cat:[0,3,.52],dog:[0,7,1],hare:[10,8,1.3],rabbit:[6,5,.9],wolf:[18,7.8,1.7],
    bear:[13,5.5,.87],deer:[20,9,1.2],boar:[10,6.3,1.05]};
  const radius=(p,l)=>Math.hypot((p.x-l.x)/l.rx,(p.z-l.z)/l.rz);
  const dry=(s,w,x,z)=>!w.lakes.some(l=>radius({x,z},l)<1.02)&&FleetRules.walkable(s,w,x,z);
  function openPoint(s,w,p){
    if(dry(s,w,p.x,p.z))return p;
    for(let i=0;i<32;i++){
      const n=1+i*.36,x=p.x+n*Math.sin(i*2.4),z=p.z+n*Math.cos(i*2.4);
      if(dry(s,w,x,z))return {x,z};
    }
    return null;
  }
  function build(s,w){
    const roll=random(s.seed^0x529e281f);
    const previous=s.natureSave||{};
    const record={picked:{},away:{},best:{},pet:''};
    s.natureSave=record;
    for(const species of ['Карась','Плотва','Судак','Щука','Окунь','Лещ','Линь']){
      const grams=previous.best?.[species];
      if(Number.isInteger(grams)&&grams>0&&grams<50000)record.best[species]=grams;
    }
    const group={animals:[],spots:[],tracks:[],roll,next:0,last:0,stamp:0,record};
    worlds.set(s,group);
    const animal=(kind,x,z)=>{
      const home=openPoint(s,w,{x,z});
      if(!home)return;
      const id='wild-'+group.animals.length;
      const pet=kind==='dog'&&previous.pet===id?'host':'';
      if(pet)record.pet=id;
      const until=previous.away?.[id];
      if(!pet&&Number.isFinite(until)&&until>s.elapsed&&until<=s.elapsed+Life.RULES.daySeconds)record.away[id]=until;
      group.animals.push({id,kind,home,...home,heading:roll()*6.28,goal:roll()*6.28,
        active:!record.away[id],speed:0,pet,rest:roll()*2,flight:0,call:s.elapsed+2+roll()*12,
        trail:0,curious:0,transport:false});
    };
    function spot(key,x,z){
      const p=openPoint(s,w,{x,z});
      if(!p)return;
      const id='sprout-'+group.spots.length,until=previous.picked?.[id];
      if(Number.isFinite(until)&&until>s.elapsed&&until<=s.elapsed+90)record.picked[id]=until;
      group.spots.push({id,key,...p});
    }
    animal('dog',-6,68);animal('cat',7,70);
    animal('cat',81,-80);animal('dog',50,-94);
    animal('dog',-1585,271);animal('cat',-1583,247);
    const groves=[
      [-39,36,'rabbit rabbit hare'],[-65,-19,'deer deer deer'],[-98,33,'boar boar'],
      [-84,-84,'wolf wolf'],[-116,-35,'bear'],[-12,8,'rabbit hare'],[19,31,'deer deer'],
      [-1507,-103,'deer deer boar'],[-1528,-67,'wolf wolf wolf'],[-1490,11,'bear'],
      [-1276,-186,'boar boar boar'],[594,752,'deer deer deer'],[734,742,'rabbit hare hare'],
      [621,1026,'bear'],[760,1011,'wolf wolf'],[1178,-531,'boar boar hare'],
      [1296,-530,'deer deer rabbit'],[1203,-850,'wolf wolf'],[1403,-629,'bear']
    ];
    // Dedicated berry and mushroom patches avoid random uncollectable ingredients.
    for(const [x,z,kinds] of groves){
      for(const kind of kinds.split(' '))animal(kind,x+roll()*10-5,z+roll()*10-5);
      const keys=['mushroom','berries',kinds.includes('deer')?'antler':'fur'];
      for(let i=0;i<keys.length;i++)spot(keys[i],x+4-i*5,z+4+roll()*3);
    }
    spot('berries',-14,50);spot('mushroom',-18,53);spot('fur',-15,55);spot('antler',-21,55);
    for(const t of w.sites)if(t.kind==='fish')spot('feather',t.x+3,t.z+2);
    s.fishing={active:false};s.natureSound=null;
  }
  function share(host,p){
    const world=worlds.get(host);
    if(world&&worlds.get(p)!==world){
      worlds.set(p,world);p.fishing={active:false};p.natureSound=null;
    }
  }
  function creatures(s){return worlds.get(s)?.animals.filter(a=>a.active&&!a.transport)||[];}
  function retire(s,id){
    const world=worlds.get(s),a=world?.animals.find(t=>t.id===id);
    if(!a?.active||a.pet||a.kind==='cat'||a.kind==='dog'||dist2(s.player,a)>10000)return false;
    a.active=false;world.record.away[id]=s.elapsed+Life.RULES.daySeconds;
    return true;
  }
  function sound(s,kind,gain=1){
    const old=s.natureSound;
    if(old&&s.elapsed-old.at<.22&&old.gain>=gain)return;
    s.natureSound={kind,at:s.elapsed,gain};
  }
  function nearbySound(players,a,kind,max){
    for(const p of players){
      const d=Math.sqrt(dist2(p.player,a));
      if(d<max)sound(p,kind,1-d/max);
    }
  }
  function move(s,w,g,a,players,dt){
    const time=s.elapsed;
    if(!a.active){
      if(g.record.away[a.id]>time)return;
      delete g.record.away[a.id];a.active=true;
      Object.assign(a,a.home,{speed:0});
    }
    const master=a.pet&&players.find(p=>p.player.id===a.pet);
    if(a.pet&&!master){a.pet='';a.transport=false;Object.assign(a,a.home);}
    if(master&&master.drive.id){a.transport=master.drive.id;return;}
    if(master&&(a.transport||dist2(a,master.player)>45**2)){
      const spot=openPoint(s,w,{x:master.player.x+1.5,z:master.player.z+1});
      if(spot){Object.assign(a,spot);a.transport=false;}
    }
    let close=players[0],distance=dist2(close.player,a);
    for(let i=1;i<players.length;i++){
      const d=dist2(players[i].player,a);
      if(d<distance){close=players[i];distance=d;}
    }
    if(distance>132**2&&!master)return;
    distance=Math.sqrt(distance);
    const [spook,run,walk]=stats[a.kind],domestic=!spook;
    const night=s.hour<6||s.hour>=21;
    const car=close.drive.id&&s.vehicles.find(v=>v.id===close.drive.id);
    const loud=car&&time-car.hornAt<1;
    const fear=spook*(car?(loud?2.45:1.55):close.crouched?.43:close.player.sprinting?1.5:1);
    a.rest-=dt;a.flight-=dt;
    if(a.call<=time){
      const howl=a.kind==='wolf'&&night;
      if(howl||a.kind==='dog'||a.kind==='cat'){
        nearbySound(players,a,howl?'howl':a.kind==='dog'?'bark':'meow',howl?126:a.kind==='dog'?44:14);
      }
      a.call=time+12+g.roll()*24;
    }
    const danger=(!domestic&&distance<fear)||(domestic&&car&&distance<5);
    let speed=0;
    if(master){
      const d=Math.sqrt(dist2(a,master.player));
      a.goal=direction(a,master.player);
      speed=clamp((d-1.42)*1.6,0,run);
    }else if(danger){
      a.goal=direction(close.player,a);a.flight=1.5;speed=run;
    }else if(a.flight>0)speed=run*.85;
    else if(domestic&&distance<3.6){a.goal=direction(a,close.player);}
    else if(dist2(a,a.home)>(domestic?7:22)**2){
      a.goal=direction(a,a.home);speed=walk*1.35;
    }else{
      if(a.rest<0){a.rest=2+g.roll()*6;a.goal+=g.roll()*3.2-1.6;}
      speed=a.rest>1.8?walk:0;
    }
    // A close vehicle makes wildlife turn away before committing a step.
    for(const v of s.traffic||[]){
      if(Math.abs(v.x-a.x)>9||Math.abs(v.z-a.z)>9)continue;
      speed=run;a.goal=direction(v,a);a.flight=1.1;break;
    }
    a.heading+=clamp(rotate(a.heading,a.goal),-dt*5.5,dt*5.5);
    a.speed+=clamp(speed-a.speed,-dt*12,dt*8);
    if(a.speed<.04)return;
    const step=a.speed*dt;
    const dx=Math.sin(a.heading)*step,dz=-Math.cos(a.heading)*step;
    const free=(!domestic||master||dist2(a,a.home)<100||speed<run)
      &&dry(s,w,a.x+dx,a.z+dz)&&dry(s,w,a.x+dx*.5,a.z+dz*.5);
    if(!free){a.goal=a.heading+2.35;a.speed=0;a.rest=4;return;}
    a.x+=dx;a.z+=dz;a.trail+=step;
    if(a.trail>1.2&&distance<45&&g.tracks.length<40){
      a.trail=0;g.tracks.push({x:a.x,z:a.z,heading:a.heading,kind:a.kind,until:time+10});
    }
  }
  const fishByLake=[
    ['Карась','Окунь','Линь'],['Плотва','Окунь','Судак'],['Карась','Лещ','Щука'],
    ['Окунь','Судак','Щука'],['Плотва','Карась','Линь']
  ];
  const kg={Карась:[160,1300],Окунь:[100,790],Линь:[350,2200],Плотва:[90,540],
    Судак:[600,4100],Щука:[750,5700],Лещ:[480,3200]};
  function shore(s,w){
    const p=s.player;
    if(p.boat)return w.lakes.findIndex(l=>radius(p,l)<=1.02);
    if(p.x>34&&p.x<44&&p.z>=-55&&p.z<=-27)return -1;
    for(let i=0;i<w.lakes.length;i++){
      const l=w.lakes[i],r=radius(p,l);
      if(r<=1.001+Math.max(.09,3.8/Math.min(l.rx,l.rz))&&r>.65)return i;
    }
    return -1;
  }
  function stop(s,message){
    s.fishing={active:false};
    if(message){s.events.push(message);if(s.events.length>12)s.events.shift();}
  }
  function setPhase(f,phase,hint){
    f.phase=phase;f.timer=0;f.hint=hint;
  }
  function button(s,w){
    const f=s.fishing,g=worlds.get(s);
    if(!f?.active)return no('Сначала достаньте удочку.');
    const l=w.lakes[f.lake];
    if(f.phase==='aim'){
      // Solve ray / lake ellipse intersection. Keep the float between the shores,
      // including shallow casts from the end of one of the two projecting piers.
      const p=s.player,dx=Math.sin(f.yaw),dz=-Math.cos(f.yaw);
      const a=(dx/l.rx)**2+(dz/l.rz)**2,b=dx*(p.x-l.x)/l.rx**2+dz*(p.z-l.z)/l.rz**2;
      const c=radius(p,l)**2-.93**2,d=b*b-a*c;
      if(d<=0||(-b+Math.sqrt(d))/a<3)return no('Развернитесь к воде.');
      const near=Math.max(2.8,(-b-Math.sqrt(d))/a),far=(-b+Math.sqrt(d))/a;
      const length=near+(Math.min(near+24,far)-near)*clamp(f.power,.08,.98);
      f.x=p.x+length*dx;f.z=p.z+length*dz;f.range=length;
      f.pull=clamp((length-near)/Math.max(1,length-2),.04,.91);
      f.air=0;f.wait=2.1+g.roll()*4.6;
      setPhase(f,'cast','Заброс');
      return ok('');
    }
    if(f.phase==='wait'){
      stop(s,'Слишком рано. Дождитесь, пока поплавок уйдёт под воду.');
      return ok('');
    }
    if(f.phase==='bite'){
      f.tension=.18;f.progress=0;f.pulse=.18;f.force=.85+g.roll()*.25;
      f.hadHit=true;
      setPhase(f,'reel','ЛКМ или E · ослабляйте леску на 75 %');
      sound(s,'reel');return ok('');
    }
    if(f.phase==='reel'){f.pulse=.24;return ok('');}
    return no('Дождитесь приводнения.');
  }
  function fishStep(s,w,dt,input){
    const f=s.fishing;
    if(!f?.active)return;
    if((s.player.boat||'')!==f.boat||dist2(s.player,f.origin)>2.25||s.drive.id||s.tennis?.active||s.bath?.seated||s.season==='winter'||!s.inventory.rod){
      stop(s,'Удочка убрана.');return;
    }
    const g=worlds.get(s);
    f.timer+=dt;
    if(f.phase==='aim'){
      f.power=.51-.49*Math.cos(f.timer*3.1);
      const angle=direction(s.player,w.lakes[f.lake]);
      if(Number.isFinite(input?.yaw))f.yaw=f.boat?input.yaw:angle+clamp(rotate(angle,input.yaw),-.56,.56);
    }
    const click=!!input?.hit;
    if(click&&!f.hadHit&&['aim','bite'].includes(f.phase))button(s,w);
    f.hadHit=click;
    if(f.phase==='cast'){
      f.air=Math.min(1,f.timer/(.54+f.range*.021));
      if(f.air>=1){setPhase(f,'wait','Следите за поплавком');sound(s,'splash');}
    }else if(f.phase==='wait'){
      f.dip=.03*Math.sin(f.timer*5.2);
      if(f.timer>f.wait){setPhase(f,'bite','Клюёт!  E или ЛКМ — подсечь');sound(s,'splash');}
    }else if(f.phase==='bite'){
      f.dip=.16+.045*Math.cos(f.timer*17);
      if(f.timer>1.9)stop(s,'Рыба сорвалась. Попробуйте ещё.');
    }else if(f.phase==='reel'){
      f.pulse-=dt;
      const pull=click||f.pulse>0;
      const burst=1+.22*Math.sin(5.2*f.timer)+.21*Math.cos(2.7*f.timer);
      f.dip=.045+.06*burst;
      f.tension=clamp(f.tension+dt*(pull?.53*burst*f.force:-.8),0,1);
      f.progress=clamp(f.progress+dt*(pull?.32/f.force:-.039),0,1);
      if(f.tension>=1){stop(s,'Леска оборвалась.');sound(s,'splash');return;}
      if(f.timer>20){stop(s,'Рыба ушла в камыши.');return;}
      if(f.progress>=1){
        const list=fishByLake[f.lake%fishByLake.length];
        const index=Math.min(2,Math.floor((g.roll()*.62+f.power*.38)*3));
        const species=list[index],bounds=kg[species],weight=Math.round(bounds[0]+g.roll()*(bounds[1]-bounds[0]));
        if(!Things.add(s,'fish')){stop(s,'Нет места в сумке. Рыба отпущена.');return;}
        const best=g.record.best,record=weight>(best[species]||0);
        if(record)best[species]=weight;
        stop(s,species+' · '+weight+' г'+(record?' · рекорд компании!':''));
        sound(s,'splash');return;
      }
    }
  }
  function tick(s,w,dt,peers=[],input={}){
    const g=worlds.get(s);if(!g)return;
    fishStep(s,w,dt,input);
    for(const peer of peers)fishStep(peer.state,w,dt,peer.input);
    if(s.elapsed<g.next)return;
    const span=clamp(s.elapsed-g.last,.001,.12);
    g.last=s.elapsed;g.next=s.elapsed+.099;
    const players=[s,...peers.map(p=>p.state)];
    g.tracks=g.tracks.filter(t=>t.until>s.elapsed);
    for(const a of g.animals)move(s,w,g,a,players,span);
  }
  function near(s,w){
    const g=worlds.get(s);
    if(!g||s.drive.id||s.tennis?.active||s.bath?.seated||s.carryCone)return null;
    const site=(id,name,p,subtype)=>({id,name,kind:'nature',subtype,x:p.x,z:p.z});
    if(s.fishing?.active)return site('fishing','Рыбалка',s.player,'rod');
    if(s.player.boat)return shore(s,w)>=0&&s.inventory.rod&&s.season!=='winter'?site('afloat','Рыбалка с лодки',s.player,'rod'):null;
    for(const a of g.animals){
      if((a.kind==='cat'||a.kind==='dog')&&!a.transport&&dist2(s.player,a)<3.15){
        return site(a.id,names[a.kind],a,a.kind);
      }
    }
    for(const p of g.spots){
      if(dist2(s.player,p)<3.62&&!(g.record.picked[p.id]>s.elapsed))return site(p.id,items[p.key].name,p,p.key);
    }
    const lake=shore(s,w);
    if(lake>=0&&s.inventory.rod&&s.season!=='winter')return site('lake-'+lake,'Рыбалка на озере',s.player,'rod');
    return null;
  }
  function actions(s,w,t){
    const g=worlds.get(s);
    if(!g||!t)return [];
    if(t.subtype==='rod'){
      const f=s.fishing;
      if(!f?.active)return [option('cast-start','Достать удочку')];
      const label={aim:'Забросить',cast:'Заброс…',wait:'Вынуть поплавок',bite:'Подсечь!',reel:'Подтянуть леску'}[f.phase];
      return [option('cast-hit',label,f.phase==='cast'?'Дождитесь приводнения.':''),option('cast-end','Убрать удочку')];
    }
    if(t.subtype==='dog'||t.subtype==='cat'){
      const a=g.animals.find(b=>b.id===t.id);
      if(!a)return [];
      const list=[option('pet','Погладить')];
      if(a.kind==='dog'&&(!a.pet||a.pet===s.player.id)){
        list.push(option(a.pet?'stay':'follow',a.pet?'Отпустить пса':'Позвать с собой'));
      }
      return list;
    }
    return [option('gather-'+t.id,'Собрать · '+t.name)];
  }
  function interact(s,w,id){
    const g=worlds.get(s),t=near(s,w);
    if(!t||!actions(s,w,t).some(o=>o.id===id&&o.enabled))return no('Подойдите ближе.');
    if(id==='cast-start'){
      const p=s.player,lake=shore(s,w);
      if(lake<0||!s.inventory.rod)return no('Возьмите удочку у воды.');
      const yaw=p.boat?(Number.isFinite(p.yaw)?p.yaw:p.heading):direction(p,w.lakes[lake]);
      s.fishing={active:true,phase:'aim',boat:p.boat||'',origin:{x:p.x,z:p.z},yaw,timer:0,
        power:.08,progress:0,tension:0,lake,hint:'Наведите мышью · E или ЛКМ — забросить'};
      return ok('');
    }
    if(id==='cast-hit')return button(s,w);
    if(id==='cast-end'){stop(s);return ok('Удочка убрана.');}
    const a=g.animals.find(v=>v.id===t.id);
    if(a){
      if(id==='pet'){
        a.goal=direction(a,s.player);a.rest=1.8;
        sound(s,a.kind==='dog'?'bark':'meow');return ok(a.kind==='dog'?'Виляет хвостом.':'Урчит.');
      }
      if(id==='stay'){
        a.pet='';a.home={x:a.x,z:a.z};
        if(g.record.pet===a.id)g.record.pet='';
        return ok('Пёс останется здесь.');
      }
      if(g.animals.some(v=>v.pet===s.player.id))return no('С вами уже идёт пёс.');
      a.pet=s.player.id;
      if(a.pet==='host')g.record.pet=a.id;
      sound(s,'bark');return ok('Пёс пойдёт за вами и поедет в машине.');
    }
    const spot=g.spots.find(v=>v.id===t.id);
    if(!spot||!Things.add(s,spot.key))return no('Нет места в сумке.');
    g.record.picked[spot.id]=s.elapsed+90;
    return ok('Собрано · '+t.name);
  }
  const compact=n=>Math.round(n*100)/100;
  function view(s){
    const g=worlds.get(s);
    if(!g)return {animals:[],natureSave:undefined};
    const p=s.player;
    const animals=[];
    for(const a of g.animals){
      if(!a.active)continue;
      if(a.transport){
        const car=s.vehicles.find(c=>c.id===a.transport);
        if(!car||dist2(p,car)>56**2||!['lada','skyline','niva','uaz'].includes(car.model))continue;
        const seat=animals.filter(q=>q.ride===car.id).length;
        if(seat>=2)continue;
        animals.push({id:a.id,kind:a.kind,active:true,x:car.x,z:car.z,heading:car.heading,
          speed:0,pet:true,ride:car.id,seat});
      }else if(dist2(p,a)<125**2){
        animals.push({id:a.id,kind:a.kind,active:true,x:compact(a.x),z:compact(a.z),
          heading:compact(a.heading),speed:compact(a.speed),pet:!!a.pet});
      }
    }
    animals.sort((a,b)=>dist2(p,a)-dist2(p,b));
    return {
      natureSave:undefined,
      animals,
      forage:g.spots.filter(t=>!(g.record.picked[t.id]>s.elapsed)&&dist2(p,t)<26**2),
      tracks:g.tracks.filter(a=>dist2(p,a)<16**2).slice(-16),
      fishingRecords:g.record.best
    };
  }
  globalThis.Nature={items,build,share,tick,near,actions,interact,view,creatures,retire};
})();
