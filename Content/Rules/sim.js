// Free play. The host owns the world, each participant owns a separate pose and inventory.
(() => {
  'use strict';
  const RULES = Object.freeze({version:2, halfSize:1800, daySeconds:240, walk:3.55, run:6.5});
  const result=(ok,message)=>({ok,message});
  const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
  const clamp=(n,lo,hi)=>Math.max(lo,Math.min(n,hi));
  const weatherNames={clear:'Ясно',rain:'Дождь',storm:'Гроза',fog:'Туман',snow:'Снег',blizzard:'Метель',overcast:'Пасмурно'};
  const seasonNames={spring:'Весна',summer:'Лето',autumn:'Осень',winter:'Зима'};
  const entry=(id,name,description,usable=true,extra={})=>[id,{name,description,usable,...extra}];
  const items={...Things.items,...Nature.items,...Outing.items,...globalThis.Leisure?.items,...Object.fromEntries([
    entry('lamp','Фонарь','Включить или выключить свет.'),
    entry('water','Вода','Бутылка воды.'),
    entry('fish','Рыба','Улов с берега.',false),
    entry('rod','Удочка','Рыбалка у воды.',false),
    entry('beer_crate','Ящик «Охоты»','Достать одну из двенадцати бутылок.'),
    entry('lighter','Зажигалка','Достаётся автоматически. Можно передать другу.',true),
    entry('cigarettes','Сигареты','В полной пачке 20 штук. X — потушить, Z — стряхнуть пепел.'),
    entry('cigarette','Сигарета','Можно передать другому игроку.'),
    entry('cash','Рубли','Сохранены от предыдущей версии.',false),
    entry('garage_lemon','Garage Lemon','Слабоалкогольный напиток, 6,9%.',true,{alcohol:14}),
    entry('okhota','Охота Крепкое','Крепкое светлое пиво, 8,1%.',true,{alcohol:20}),
    entry('baltika9','Балтика 9','Крепкий лагер, 8%.',true,{alcohol:19}),
    entry('russian_standard','Русский Стандарт','Водка, 40%.',true,{alcohol:55}),
    entry('five_lakes','Пять Озёр','Водка, 40%.',true,{alcohol:55}),
    entry('nemiroff','Nemiroff Original','Водка украинского происхождения, 40%.',true,{alcohol:58}),
  ])};
  const fixed=[
    ['camp','camp',0,69,'Гаражный двор'],
    ['dock','fish',-17,17,'Рыбацкий настил'], ['dock-city','fish',62,-29,'Понтон протоки'],
    ['fasol','store',88,-78,'«Фасоль» 24 часа'],['garage','garage',54,-84,'Автосервис'],
    ['banya','banya',103,-99,'Русская баня'],['tennis','tennis',78,-96,'Настольный теннис'],
    ['highway','sign',124,40,'А-310 · Троицк — Челябинск'],['motherland','monument',65,105,'Развязка у памятника']
  ];
  const starts=[
    ['lada','ВАЗ-2107',3,69,0],['niva','Лада Нива',47,-91,Math.PI/2],
    ['uaz','УАЗ-452 «Буханка»',61,-84,Math.PI/2],['skyline','Nissan Skyline R34',-4,76,0],
    ['bike','Велосипед «Урал»',5,63,0],['moped','Мопед «Рассвет»',7,63,0],['camper','Прицеп-дача',38,-91,Math.PI/2],...FleetRules.showroom,
    ['tractor','Трактор «Урал»',49,-97,Math.PI/2],['sled','Снегоход «Вихрь»',9.25,63,0],
    ['lada','Забытый ВАЗ-2107',-390,-158,0,'car-barn'],
    ['gaz24','ГАЗ-24 «Север»',-402,1016,Math.PI,'car-ural']
  ];
  function world(s) {
    const sites=fixed.map(([id,kind,x,z,name])=>({id,kind,x,z,name}));
    for(const v of s.vehicles)sites.push({id:v.id,kind:'vehicle',subtype:v.model,x:v.x,z:v.z,name:v.name});
    const w={halfSize:RULES.halfSize,homeShell:{width:4.7,depth:4.9,setback:3},sites,boxes:[],solids:[],
      roads:[],obstacles:[],lakes:[]};
    Tract.build(s,w);FleetRules.build(w);globalThis.Town?.build(s,w);
    Estate.build(s,w);
    Yard.build(s,w);globalThis.Leisure?.build(s,w);
    w.boxes.push(...Pastimes.boxes(w));
    globalThis.WinterLife?.build(s,w);
    Rescue.build(s,w);
    FleetRules.buildWinter(s,w);
    w.ice.push([-404,1046,16],[480,-78,9.3]);
    FleetRules.recover(s,w);
    Boat.build(s,w);Nature.build(s,w);Outing.world(s,w);
    updateLocations(s,w);
    return w;
  }
  function updateLocations(s,w){
    for(const site of w.sites)if(site.kind==='vehicle'){
      const v=s.vehicles.find(k=>k.id===site.id);
      if(v){site.x=v.x;site.z=v.z;site.heading=v.heading;}
    }
  }
  const starterSettings=()=>({clock:'clock',offset:138.75,fixed:17.7,season:'winter',weather:'snow',traffic:'normal',newYear:true,bob:true,effects:true,fps:60});
  function create(seed=Math.floor(Math.random()*4294967296),id='host'){
    const inventory=Object.fromEntries(Object.keys(items).map(key=>[key,0]));
    Object.assign(inventory,{water:2,rod:1,lamp:1,lighter:1,brush:1,tarkhun:1});
    const vehicles=starts.map(([model,name,x,z,heading,uid])=>({id:uid||'car-'+model,model,name,x,z,heading,health:100,speed:0}));
    const little=vehicles.find(c=>c.model==='oka');
    if(little)vehicles.push({...little,id:'car-oka-two',name:'Ока · дерби',x:-382,z:1054});
    const drops=[['vodka','five_lakes',1.1,73],['crate','beer_crate',-1.3,73],['smokes','cigarettes',.6,74]]
      .map(([name,item,x,z])=>({id:'spawn-'+name,item,x,z,h:0,vh:0,vx:0,vz:0}));
    const s={version:RULES.version,seed:seed>>>0,status:'playing',elapsed:0,day:1,hour:17.7,season:'winter',weather:'snow',temperature:-14,
      settings:starterSettings(),player:{id,x:0,z:73,heading:.55,outfit:0,moving:false,sprinting:false},stats:{intoxication:0},
      inventory,vehicles,drops,returns:[],held:'',drive:{id:null,seat:'driver'},traffic:[],events:[],effects:{lamp:false},
      animals:[],home:{siteId:null},mill:{fixed:true},gate:'open',crouched:false};
    prepare(s);sync(s);Evening.init(s);globalThis.Glass?.prepare(s);return s;
  }
  function prepare(s){
    FleetRules.prepare(s);
    Things.prepare(s);
    Pastimes.prepare(s);
  }

  // Older saves can contain finished story lines, dead players and obsolete inventory keys.
  // Import just the transferable world and belongings. Never shadow a good slot with malformed data.
  function restore(raw){
    let r;
    try{
      r=typeof raw==='string'?JSON.parse(raw):raw;
      const validPos=p=>p&&[p.x,p.z,p.heading].every(Number.isFinite)&&Math.max(Math.abs(p.x),Math.abs(p.z))<=RULES.halfSize;
      if(!r||![1,2].includes(r.version)||!Number.isInteger(r.seed)||r.seed<0||r.seed>0xffffffff||
          !Number.isFinite(r.elapsed)||r.elapsed<0||!validPos(r.player)||!r.inventory||
          !Number.isInteger(r.inventory.water)||!r.stats||!['playing','lost'].includes(r.status))return null;
      const s=create(r.seed);
      s.elapsed=r.elapsed;
      Object.assign(s.player,{x:r.player.x,z:r.player.z,heading:r.player.heading,outfit:Number.isInteger(r.player.outfit)?clamp(r.player.outfit,0,3):0});
      s.stats.intoxication=clamp(Number(r.stats.intoxication)||0,0,100);
      s.effects.lamp=!!r.effects?.lamp;
      const opts=r.settings||{};
      for(const field of ['effects','bob'])if(typeof opts[field]==='boolean')s.settings[field]=opts[field];
      if(['clock','freeze','summer-evening','day','night'].includes(opts.clock))s.settings.clock=opts.clock;
      if(Number.isFinite(opts.offset))s.settings.offset=opts.offset%240;
      if(Number.isFinite(opts.fixed))s.settings.fixed=clamp(opts.fixed,0,23.99999);
      if(Object.hasOwn(weatherNames,opts.weather)||opts.weather==='auto-weather')s.settings.weather=opts.weather;
      // Keep the weather chosen in an old campaign, including dry summer saves.
      s.settings.season=['winter','summer'].includes(opts.season)?opts.season:
        (['snow','blizzard'].includes(opts.weather)||!opts.weather?'winter':'summer');
      if(['light','normal','busy'].includes(opts.traffic))s.settings.traffic=opts.traffic;
      s.settings.newYear=opts.newYear===true;
      s.settings.fps=opts.fps===30?30:60;
      for(const k of Object.keys(items)){
        const n=r.inventory[k];
        if(n===undefined&&(r.version===1||Object.hasOwn(Things.items,k)||Object.hasOwn(Nature.items,k)||Object.hasOwn(Outing.items,k)||Object.hasOwn(globalThis.Leisure?.items||{},k)))continue;
        if(!Number.isInteger(n)||n<0||n>(k==='cash'?999:99))return null;
        s.inventory[k]=n;
      }
      if(r.version===1){
        s.inventory.lighter=Math.max(1,s.inventory.lighter);
        delete s.bag;
      }else{
        for(const k of ['town','highway','leisure','bag','quick','itemSerial','smoke','gesture','hand','bath','tennis','traffic','cones','estate','natureSave'])if(r[k]!=null)s[k]=r[k];
        // An interrupted session resumes on foot, never trapped on a bench or in a match.
        if(r.player.boat&&[r.player.dockX,r.player.dockZ].every(v=>Number.isFinite(v)&&Math.abs(v)<1800))
          Object.assign(s.player,{x:r.player.dockX,z:r.player.dockZ});
        if(r.player.pit)Object.assign(s.player,{x:-106.25,z:65.54});
        if(r.player.flat)Object.assign(s.player,r.player.flat==='tower'?{x:r.player.tower===1?391:333,z:-109}:
          r.player.flat==='hill'?{x:445,z:-88.4}:r.player.flat==='passage'?{x:250,z:-43}:{x:24,z:60});
        if(r.player.bus)Object.assign(s.player,{x:156,z:-61.5});
        if(r.player.spa)Object.assign(s.player,{x:577,z:748});
        if(r.player.leisure||r.player.onLake||r.player.perch)Object.assign(s.player,{x:0,z:73});
        if(r.player.tube||r.player.riding)Object.assign(s.player,{x:0,z:73});
        if(r.player.upstairs||r.player.swimming||r.player.transit||r.player.relax)Object.assign(s.player,{x:103,z:-94.5});
        if(s.bath?.seated){s.player.x=101.6;s.bath.seated=false;}
      }
      if(Array.isArray(r.returns)){
        const ids=new Set();
        for(const v of r.returns)if(v&&typeof v.uid==='string'&&!ids.has(v.uid)&&Object.hasOwn(items,v.item)&&v.item!=='cash'){
          ids.add(v.uid);
          s.returns.push({item:v.item,uid:v.uid,left:v.left,open:v.open===true,pocket:v.pocket===true,condition:v.condition});
        }
      }
      s.held=Object.hasOwn(items,r.held)&&s.inventory[r.held]?r.held:'';
      if(Array.isArray(r.drops))s.drops=r.drops.filter(d=>d&&Object.hasOwn(items,d.item)&&typeof d.id==='string'&&
        [d.x,d.z,d.h,d.vh,d.vx,d.vz].every(Number.isFinite)).slice(0,100);
      if(Array.isArray(r.vehicles))for(const car of s.vehicles){
        const old=r.vehicles.find(v=>v?.id===car.id);
        if(!validPos(old)||!Number.isFinite(old.health)||!Number.isFinite(old.speed))continue;
        if(r.version===1&&((car.model==='lada'&&old.x===63&&old.z===-76)||
            (car.model==='uaz'&&old.x===48&&old.z===-80)||(car.model==='niva'&&old.x===58&&old.z===-88))){
          Object.assign(old,{x:car.x,z:car.z,heading:car.heading});
        }
        Object.assign(car,old,{anchor:null,subwoofer:old.subwoofer===true,sunroof:old.sunroof===true,battery:Number.isFinite(old.battery)?clamp(old.battery,0,1):1,id:car.id,name:car.name,model:car.model,speed:0,slip:0,health:clamp(old.health,0,100)});
        if(!car.battery){car.ignition=false;car.rpm=0;car.blower=false;}
        for(const k of ['cargo','glovebox'])car[k]=Array.isArray(old[k])?old[k].filter(key=>Object.hasOwn(items,key)).slice(0,k==='cargo'?24:4):[];
      }
      if(s.vehicles.some(v=>v.id===r.drive?.id))s.drive={id:r.drive.id,seat:['passenger','boot'].includes(r.drive.seat)?r.drive.seat:'driver'};
      prepare(s);sync(s);Evening.init(s,r);globalThis.Glass?.prepare(s);return s;
    }catch(_){return null;}
  }

  function setting(s,id){
    const t=s.settings;
    if(['clock','summer-evening','day','night','freeze'].includes(id)){
      if(id==='freeze')t.fixed=s.hour;
      if(id==='clock'&&t.clock!=='clock')t.offset=phaseAt(s.hour)-s.elapsed%240;
      t.clock=id;
    }
    else if(Object.hasOwn(weatherNames,id)||id==='auto-weather'){
      t.weather=id;
      if(id==='rain'||id==='storm')t.season='summer';
      if(id==='snow'||id==='blizzard')t.season='winter';
    }else if(id==='winter'||id==='summer'){
      t.season=id;t.weather=id==='winter'?'snow':'clear';
    }else if(['light','normal','busy'].includes(id))t.traffic=id;
    else if(id==='new-year')t.newYear=!t.newYear;
    else if(id==='camera-bob')t.bob=!t.bob;
    else if(id==='effects')t.effects=!t.effects;
    else if(id==='fps60'||id==='fps30')t.fps=Number(id.slice(3));
    else return result(false,'Настройка недоступна.');
    const previous=s.season;
    sync(s);
    if(previous!==s.season)globalThis.Glass?.prepare(s);
    return result(true,'Настройки изменены.');
  }
  // 30 s dawn, 100 s daylight, 50 s dusk, 60 s night. Midnight
  // falls during the last section. The phase survives a save/load.
  const phases=[[0,4],[30,7],[130,17],[180,21],[240,28]];
  function convert(v,axis){
    const i=phases.findIndex(q=>q[axis]>v);
    if(i<=0)return phases[0][1-axis];
    const a=phases[i-1],b=phases[i];
    return a[1-axis]+(v-a[axis])*(b[1-axis]-a[1-axis])/(b[axis]-a[axis]);
  }
  const phaseAt=hour=>convert(hour<4?hour+24:hour,1);
  const fronts={summer:['clear','rain','clear','fog','overcast','storm'],
    winter:['snow','clear','overcast','snow','fog','blizzard']};
  function forecast(s,cycle){
    return s.settings.weather==='auto-weather'?fronts[s.settings.season][(cycle+s.seed)%6]:s.settings.weather;
  }
  function sync(s){
    const t=s.settings,phase=(s.elapsed+t.offset+240)%240;
    s.day=Math.floor((s.elapsed+240-phaseAt(0)+138.75)/240)+1;
    s.hour=({clock:convert(phase,0)%24,freeze:t.fixed,'summer-evening':18.75,day:12.5,night:23.3})[t.clock];
    s.season=t.season;
    s.weather=forecast(s,Math.floor(s.elapsed/105));
    const wave=Math.cos((s.hour-14)*Math.PI/12);
    s.temperature=Math.round(s.season==='winter'?-16+3*wave-(s.weather==='blizzard'?4:0):18+6*wave-(s.weather==='rain'?3:0));
  }
  function stepPlayer(s,w,input,dt,players){
    const p=s.player;
    const ride=s.drive.id&&s.vehicles.find(v=>v.id===s.drive.id);
    const turn=ride&&Number.isFinite(input.yaw)?input.yaw-ride.heading:0;
    p.lookYaw=Math.atan2(Math.sin(turn),Math.cos(turn));
    p.drawGlass=!!(ride&&Math.hypot(ride.speed,ride.slip)<.5&&s.drive.seat!=='boot'&&input.hit);
    p.lookPitch=clamp(input.pitch||0,-80,80)*Math.PI/180;
    if(ride&&input.handbrake&&s.drive.seat==='driver')ride.anchor=null;
    const restricted=Pastimes.tick(s,w,input,dt);
    const inTown=globalThis.Town?.tick(s,w,input,dt,players);
    const away=globalThis.Leisure?.tick(s,w,input,dt,players);
    // Keep host-owned town/club clocks running while the host is a passenger.
    if(globalThis.WinterLife?.stepPlayer(s,w,input,dt))return;
    const seated=Outing.perched(s,w);
    if(!Estate.tick(s,w,input,dt,players)&&!Boat.tick(s,w,input,dt,players)&&!restricted&&!p.riding&&!away&&!inTown&&!seated){
      if(s.drive.id){
        if(s.drive.seat==='driver')FleetRules.drive(s,w,input,dt);
      }else{
        const forward=clamp(input.forward||0,-1,1),side=clamp(input.strafe||0,-1,1),yaw=input.yaw||0;
        p.heading=yaw;
        s.crouched=!!input.crouch;
        const running=input.sprint&&!s.crouched;
        const footing=s.season==='winter'&&p.snowSink>.055?1-Math.min(.29,(p.snowSink-.055)*3.65):1;
        const v=dt*(running?RULES.run:RULES.walk)*footing*(s.crouched?.50:1)/Math.max(1,Math.hypot(forward,side));
        const dx=(forward*Math.sin(yaw)+side*Math.cos(yaw))*v,dz=(-forward*Math.cos(yaw)+side*Math.sin(yaw))*v;
        const x=p.x,z=p.z;
        if(dx&&FleetRules.walkable(s,w,x+dx,z))p.x+=dx;
        if(dz&&FleetRules.walkable(s,w,p.x,z+dz))p.z+=dz;
        p.moving=x!==p.x||z!==p.z;p.sprinting=!!running&&p.moving;
        Tract.stairs?.(s);
      }
    }
    s.stats.intoxication=Math.max(0,s.stats.intoxication-dt*.24);
  }
  function step(s,w,input={},dt=0,peers=[]){
    if(!Number.isFinite(dt)||dt<=0)return;
    const time=Math.min(.5,dt),n=Math.ceil(time/.02),part=time/n;
    const players=[s,...peers.map(p=>p.state)];
    FleetRules.setPlayers(w,players);
    Pastimes.pointer(s,input,time);
    for(const peer of peers)Pastimes.pointer(peer.state,peer.input,time);
    for(let i=0;i<n;i++){
      s.elapsed+=part;sync(s);
      Tract.tick(s,w,part,peers);
      stepPlayer(s,w,input,part,players);
      for(const peer of peers){
        share(s,peer.state);
        stepPlayer(peer.state,w,peer.input,part,players);
        Things.tickPlayer(peer.state,w,part);
      }
      Rescue.tick(s,w,part,players);
      for(const p of players){
        if(p.drive.id){
          const c=s.vehicles.find(v=>v.id===p.drive.id);
          if(c)Object.assign(p.player,{x:c.x,z:c.z,heading:c.heading,moving:Math.hypot(c.speed,c.slip||0)>.2,sprinting:false});
        }
      }
      FleetRules.tickCabins(s,w,part);
      globalThis.WinterLife?.tick(s,w,part,players);
      Nature.tick(s,w,part,peers,input);
      Outing.tick(s,w,part,players);
      Yard.tick(s,w,part,peers);
      Things.drops(s,w,part);
    }
    updateLocations(s,w);
  }
  function share(host,p){
    globalThis.Town?.share(host,p);globalThis.Leisure?.share(host,p);Boat.share(host,p);Estate.share(host,p);Nature.share(host,p);
    if(!p.social)Outing.init(p);
    p.album=host.album; p.highway=host.highway; p.shatter=host.shatter; p.winterLife=host.winterLife; p.temperature=host.temperature;
    for(const k of ['elapsed','weather','hour','season','day','traffic','vehicles','drops','settings','returns','cones'])p[k]=host[k];
  }
  function nearest(s,w){
    const play=globalThis.WinterLife?.near(s,w);if(play)return play;
    if(s.player.perch)return {kind:'perch',id:'perch',name:s.player.perch==='roof'?'На крыше':'На капоте',x:s.player.x,z:s.player.z};
    const visit=globalThis.Leisure?.near(s,w)||globalThis.Town?.near(s,w);
    if(visit)return visit;
    const roadStop=globalThis.Tract?.near?.(s,w);if(roadStop)return roadStop;
    const key=s.drive.id||(s.tennis?.active?'tennis':s.bath?.seated?'banya':'');
    if(key)return w.sites.find(t=>t.id===key)||null;
    const point=Estate.near(s,w)||Boat.near(s,w)||Nature.near(s,w);
    if(point)return point;
    const cone=Yard.near(s);
    if(cone)return cone;
    let best=null,score=Infinity;
    for(const t of w.sites){
      if(!['banya','tennis','store','vehicle','garage','camp','outfit','dealer'].includes(t.kind))continue;
      const d=dist(s.player,t);
      if(d>(t.kind==='banya'?5.2:t.kind==='store'||t.kind==='garage'?5.6:t.kind==='vehicle'?5.1:4.25))continue;
      if(t.kind==='vehicle'&&s.vehicles.find(v=>v.id===t.id)?.bedRide)continue;
      const rank=d+(t.kind==='camp'?6:t.kind==='garage'?2:0);
      if(rank<score){score=rank;best=t;}
    }
    return best;
  }
  const goods=['beer_crate','okhota','garage_lemon','baltika9','cigarettes','lighter','russian_standard','five_lakes','nemiroff','water','lamp','rod','camera','speaker','tarkhun','brush','folding_grill','spare','shovel','planks','jump_leads'];
  function actions(s,w,t=nearest(s,w)){
    const out=[];
    const a=(id,label)=>out.push({id,label,enabled:true,reason:''});
    if(!t)return out;
    if(t.kind==='winter')return WinterLife.actions(s,w,t);
    if(t.kind==='perch'){a('stand','Слезть с машины');return out;}
    if(t.kind==='leisure')return Leisure.actions(s,w,t);
    if(t.kind==='roadstop')return Tract.actions(s,w,t);
    if(t.kind==='town')return Town.actions(s,w,t);
    if(t.kind==='dealer')return FleetRules.dealerActions(s,w);
    if(t.kind==='boat')return Boat.actions(s,w,t);
    if(t.kind==='outfit')return Outing.shop();
    if(t.kind==='estate')return Estate.actions(s,w,t);
    if(t.kind==='nature')return Nature.actions(s,w,t);
    if(t.kind==='cone'){a('move-cone',s.carryCone?'Поставить конус':'Взять конус');return out;}
    if(t.kind==='camp'||t.kind==='store'){
      const seen=new Set();
      for(const obj of s.returns)if(!seen.has(obj.item)){
        seen.add(obj.item);a('return-'+obj.item,'Забытые вещи · '+items[obj.item].name);
      }
    }
    if(t.kind==='banya'||t.kind==='tennis')return Pastimes.actions(s,w,t);
    if(t.kind==='vehicle'){
      if(s.drive.id&&s.drive.seat==='boot'){a('exit-car','Вылезти из багажника');return out;}
      if(t.subtype==='tractor'){
        if(s.drive.id){
          a('exit-car','Выйти из кабины');
          out.push(...WinterLife.vehicle(s,w,t));
          a('lights','Фары');a('ignition','Зажигание');a('horn','Сигнал');
        }else a('enter-car','Сесть в трактор');
        a('recover','Вернуть трактор на дорогу');return out;
      }
      if(t.subtype==='camper'){a('trunk','Открыть / закрыть ящик');a('recover','Вернуть прицеп на дорогу');return out;}
      if(['moped','bike','quad','sled'].includes(t.subtype)){
        if(s.drive.id){a('exit-car','Слезть');a('horn','Сигнал');a('lights','Фонарь');
          out.push(...FleetRules.cabinActions(s,w).filter(action=>action.id==='ignition'&&t.subtype!=='bike'));
        }else a('enter-car',t.subtype==='sled'?'Сесть на снегоход':'Сесть');
        if(t.subtype==='sled')out.push(...WinterLife.vehicle(s,w,t));
        a('recover','Вернуть на дорогу');
        return out;
      }
      if(s.drive.id){
        a('exit-car','Выйти из машины');a('switch-seat','Пересесть');a('horn','Посигналить');
        out.push(...FleetRules.cabinActions(s,w));
        a('station',s.vehicles.find(v=>v.id===t.id)?.station?'Выключить «Радио двора»':'Включить «Радио двора»');
        a('windows','Поднять / опустить стёкла');a('lights','Переключить фары');
      }else{a('enter-car','Сесть за руль');a('passenger','Сесть пассажиром');a('trunk','Открыть / закрыть багажник');if(s.vehicles.find(v=>v.id===t.id)?.trunk)a('boot','Залезть в багажник');}
      out.push(...Rescue.options(s,w,s.vehicles.find(v=>v.id===t.id)));
      out.push(...(globalThis.WinterLife?.vehicle(s,w,t)||[]));
      a('recover','Вернуть машину на дорогу и починить');
    }else if(t.kind==='garage')a('repair','Починить машины у гаража');
    else if(t.kind==='camp'||t.kind==='store')for(const key of goods)a('take-'+key,'Взять · '+items[key].name);
    return out;
  }
  function interact(s,w,id,others=[]){
    const t=nearest(s,w),list=actions(s,w,t);
    if(!id)id=list[0]?.id;
    const action=list.find(x=>x.id===id);
    if(!action||!action.enabled)return result(false,action?.reason||'Подойдите ближе.');
    if(id.startsWith('winter-'))return WinterLife.action(s,w,id,others,t);
    if(t.kind==='perch')return Outing.action(s,w,'stand',others);
    if(t.kind==='roadstop')return Tract.interact(s,w,id,others);
    if(t.kind==='town')return Town.interact(s,w,id,others);
    if(t.kind==='leisure')return Leisure.interact(s,w,id,others);
    if(t.kind==='dealer')return FleetRules.collect(s,w,id,others);
    if(t.kind==='boat')return Boat.interact(s,w,id,others);
    if(t.kind==='outfit')return Outing.collect(s,id);
    if(t.kind==='estate')return Estate.interact(s,w,id,others);
    if(t.kind==='nature')return Nature.interact(s,w,id,others);
    if(t.kind==='cone')return Yard.action(s,w,id);
    if(id.startsWith('return-')){
      const i=s.returns.findIndex(q=>q.item===id.slice(7));
      if(i<0||!Things.reclaim(s,s.returns[i]))return result(false,'Освободите место в сумке.');
      s.returns.splice(i,1);return result(true,'Забытый предмет снова у вас.');
    }
    if(t.kind==='banya'||t.kind==='tennis')return Pastimes.interact(s,w,id);
    if(t.kind==='vehicle'){
      if(id.startsWith('rescue-'))return Rescue.action(s,w,s.vehicles.find(v=>v.id===t.id),id);
      if(id==='horn')return result(true,'Бип!');
      const part=['enter-car','exit-car'].includes(id)?'seat':id;
      return FleetRules.action(s,w,t.id,part);
    }
    if(id==='repair'){
      const cars=s.vehicles.filter(v=>dist(t,v)<11);
      for(const v of cars)FleetRules.repair(v);
      return result(!!cars.length,cars.length?'Машины у гаража отремонтированы.':'Подгоните машину ближе.');
    }
    const key=id.slice(5);
    if(!Things.add(s,key))return result(false,'Свободных мест нет.');
    Things.item(s,w,'hold',s.bag[s.bag.length-1].uid);
    return result(true,'Взято · '+items[key].name);
  }
  globalThis.Life={RULES,forecast,create,restore,world,share,step,near:nearest,actions,interact,setting,items,weatherNames,seasonNames};
})();
