// Free play. The host owns the world, each participant owns a separate pose and inventory.
(() => {
  'use strict';
  const RULES = Object.freeze({version:2, halfSize:1800, daySeconds:5400, walk:3.55, run:6.5});
  const result=(ok,message)=>({ok,message});
  const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
  const clamp=(n,lo,hi)=>Math.max(lo,Math.min(n,hi));
  const weatherNames={clear:'Ясно',rain:'Дождь',fog:'Туман',snow:'Снег'};
  const seasonNames={spring:'Весна',summer:'Лето',autumn:'Осень',winter:'Зима'};
  const entry=(id,name,description,usable=true,extra={})=>[id,{name,description,usable,...extra}];
  const items=Object.fromEntries([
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
  ]);
  const fixed=[
    ['camp','camp',0,69,'Гаражный двор'],
    ['dock','fish',-17,17,'Рыбацкий настил'], ['dock-city','fish',62,-29,'Понтон протоки'],
    ['fasol','store',88,-78,'«Фасоль» 24 часа'],['garage','garage',54,-84,'Автосервис'],
    ['banya','banya',103,-99,'Русская баня'],['tennis','tennis',78,-96,'Настольный теннис'],
    ['highway','sign',124,40,'А-310 · Троицк — Челябинск'],['motherland','monument',65,105,'Развязка у памятника']
  ];
  const starts=[
    ['lada','ВАЗ-2107',3,69,0],['niva','Лада Нива',61,-90,Math.PI/2],
    ['uaz','УАЗ-452 «Буханка»',61,-84,Math.PI/2],['skyline','Nissan Skyline R34',-4,76,0]
  ];
  function world(s) {
    const sites=fixed.map(([id,kind,x,z,name])=>({id,kind,x,z,name}));
    for(const v of s.vehicles)sites.push({id:v.id,kind:'vehicle',subtype:v.model,x:v.x,z:v.z,name:v.name});
    const w={halfSize:RULES.halfSize,homeShell:{width:4.7,depth:4.9,setback:3},sites,boxes:[],solids:[],
      roads:[],obstacles:[],lakes:[]};
    Tract.build(s,w);
    Yard.build(s,w);
    w.boxes.push(...Pastimes.boxes(w));
    FleetRules.recover(s,w);
    updateLocations(s,w);
    return w;
  }
  function updateLocations(s,w){
    for(const site of w.sites)if(site.kind==='vehicle'){
      const v=s.vehicles.find(k=>k.id===site.id);
      if(v){site.x=v.x;site.z=v.z;site.heading=v.heading;}
    }
  }
  const starterSettings=()=>({clock:'summer-evening',weather:'clear',bob:true,effects:true,fps:60});
  function create(seed=Math.floor(Math.random()*4294967296),id='host'){
    const inventory=Object.fromEntries(Object.keys(items).map(key=>[key,0]));
    Object.assign(inventory,{water:2,rod:1,lamp:1,lighter:1});
    const vehicles=starts.map(([model,name,x,z,heading])=>({id:'car-'+model,model,name,x,z,heading,health:100,speed:0}));
    const drops=[['vodka','five_lakes',1.1,73],['crate','beer_crate',-1.3,73],['smokes','cigarettes',.6,74]]
      .map(([name,item,x,z])=>({id:'spawn-'+name,item,x,z,h:0,vh:0,vx:0,vz:0}));
    const s={version:RULES.version,seed:seed>>>0,status:'playing',elapsed:0,day:1,hour:18.75,season:'summer',weather:'clear',
      settings:starterSettings(),player:{id,x:0,z:73,heading:.55,moving:false,sprinting:false},stats:{intoxication:0},
      inventory,vehicles,drops,returns:[],held:'',drive:{id:null,seat:'driver'},traffic:[],events:[],effects:{lamp:false},
      animals:[],home:{siteId:null},mill:{fixed:true},gate:'open',crouched:false};
    prepare(s);return s;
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
      Object.assign(s.player,{x:r.player.x,z:r.player.z,heading:r.player.heading});
      s.stats.intoxication=clamp(Number(r.stats.intoxication)||0,0,100);
      s.effects.lamp=!!r.effects?.lamp;
      const opts=r.settings||{};
      for(const field of ['effects','bob'])if(typeof opts[field]==='boolean')s.settings[field]=opts[field];
      for(const k of [opts.clock,opts.weather,opts.fps===30?'fps30':'fps60'])if(k)setting(s,k);
      for(const k of Object.keys(items)){
        const n=r.inventory[k];
        if(n===undefined&&r.version===1)continue;
        if(!Number.isInteger(n)||n<0||n>(k==='cash'?999:99))return null;
        s.inventory[k]=n;
      }
      if(r.version===1){
        s.inventory.lighter=Math.max(1,s.inventory.lighter);
        delete s.bag;
      }else{
        for(const k of ['bag','quick','itemSerial','smoke','gesture','hand','bath','tennis','traffic','cones'])if(r[k]!=null)s[k]=r[k];
        // An interrupted session resumes on foot, never trapped on a bench or in a match.
        if(s.bath?.seated){s.player.x=101.6;s.bath.seated=false;}
      }
      if(Array.isArray(r.returns)){
        const ids=new Set();
        for(const v of r.returns)if(v&&typeof v.uid==='string'&&!ids.has(v.uid)&&Object.hasOwn(items,v.item)&&v.item!=='cash'){
          ids.add(v.uid);
          s.returns.push({item:v.item,uid:v.uid,left:v.left,open:v.open===true});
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
        Object.assign(car,old,{id:car.id,name:car.name,model:car.model,speed:0,slip:0,health:clamp(old.health,0,100)});
        for(const k of ['cargo','glovebox'])car[k]=Array.isArray(old[k])?old[k].filter(key=>Object.hasOwn(items,key)).slice(0,k==='cargo'?24:4):[];
      }
      if(s.vehicles.some(v=>v.id===r.drive?.id))s.drive={id:r.drive.id,seat:r.drive.seat==='passenger'?'passenger':'driver'};
      prepare(s);sync(s);return s;
    }catch(_){return null;}
  }

  function setting(s,id){
    const t=s.settings;
    if(['clock','summer-evening','day','night'].includes(id))t.clock=id;
    else if(Object.hasOwn(weatherNames,id)||id==='auto-weather')t.weather=id;
    else if(id==='camera-bob')t.bob=!t.bob;
    else if(id==='effects')t.effects=!t.effects;
    else if(id==='fps60'||id==='fps30')t.fps=Number(id.slice(3));
    else return result(false,'Настройка недоступна.');
    sync(s);return result(true,'Настройки изменены.');
  }
  function sync(s){
    const t=s.settings,h=18.75+s.elapsed*24/RULES.daySeconds;
    s.day=Math.floor(h/24)+1;
    s.hour=({clock:h%24,'summer-evening':18.75,day:12.5,night:23.3})[t.clock];
    s.weather=t.weather==='auto-weather'?['clear','rain','clear','fog'][(Math.floor(s.elapsed/360)+s.seed)%4]:t.weather;
    s.season=s.weather==='snow'?'winter':'summer';
  }
  function stepPlayer(s,w,input,dt){
    const p=s.player;
    const restricted=Pastimes.tick(s,w,input,dt);
    if(!restricted){
      if(s.drive.id){
        if(s.drive.seat!=='passenger')FleetRules.drive(s,w,input,dt);
      }else{
        const forward=clamp(input.forward||0,-1,1),side=clamp(input.strafe||0,-1,1),yaw=input.yaw||0;
        p.heading=yaw;
        s.crouched=!!input.crouch;
        const running=input.sprint&&!s.crouched;
        const v=dt*(running?RULES.run:RULES.walk)*(s.crouched?.50:1)/Math.max(1,Math.hypot(forward,side));
        const dx=(forward*Math.sin(yaw)+side*Math.cos(yaw))*v,dz=(-forward*Math.cos(yaw)+side*Math.sin(yaw))*v;
        const x=p.x,z=p.z;
        if(dx&&FleetRules.walkable(s,w,x+dx,z))p.x+=dx;
        if(dz&&FleetRules.walkable(s,w,p.x,z+dz))p.z+=dz;
        p.moving=x!==p.x||z!==p.z;p.sprinting=!!running&&p.moving;
      }
    }
    s.stats.intoxication=Math.max(0,s.stats.intoxication-dt*.24);
  }
  function step(s,w,input={},dt=0,peers=[]){
    if(!Number.isFinite(dt)||dt<=0)return;
    const time=Math.min(.5,dt),n=Math.ceil(time/.02),part=time/n;
    FleetRules.setPlayers(w,[s,...peers.map(p=>p.state)]);
    for(let i=0;i<n;i++){
      s.elapsed+=part;sync(s);
      Tract.tick(s,w,part,peers);
      stepPlayer(s,w,input,part);
      for(const peer of peers){
        share(s,peer.state);
        stepPlayer(peer.state,w,peer.input,part);
        Things.tickPlayer(peer.state,w,part);
      }
      for(const p of [s,...peers.map(v=>v.state)]){
        if(p.drive.id){
          const c=s.vehicles.find(v=>v.id===p.drive.id);
          if(c)Object.assign(p.player,{x:c.x,z:c.z,heading:c.heading,moving:Math.abs(c.speed)>.2,sprinting:false});
        }
      }
      Yard.tick(s,w,part,peers);
      Things.drops(s,w,part);
    }
    updateLocations(s,w);
  }
  function share(host,p){
    for(const k of ['elapsed','weather','hour','season','day','traffic','vehicles','drops','settings','returns','cones'])p[k]=host[k];
  }
  function nearest(s,w){
    const key=s.drive.id||(s.tennis?.active?'tennis':s.bath?.seated?'banya':'');
    if(key)return w.sites.find(t=>t.id===key)||null;
    const cone=Yard.near(s);
    if(cone)return cone;
    let best=null,score=Infinity;
    for(const t of w.sites){
      if(!['banya','tennis','store','vehicle','fish','garage','camp'].includes(t.kind))continue;
      const d=dist(s.player,t);
      if(d>(t.kind==='banya'?5.2:t.kind==='store'||t.kind==='garage'?5.6:t.kind==='vehicle'?5.1:4.25))continue;
      const rank=d+(t.kind==='camp'?6:t.kind==='garage'?2:0);
      if(rank<score){score=rank;best=t;}
    }
    return best;
  }
  const goods=['beer_crate','okhota','garage_lemon','baltika9','cigarettes','lighter','russian_standard','five_lakes','nemiroff','water','lamp','rod'];
  function actions(s,w,t=nearest(s,w)){
    const out=[];
    const a=(id,label)=>out.push({id,label,enabled:true,reason:''});
    if(!t)return out;
    if(t.kind==='cone'){a('move-cone',s.carryCone?'Поставить конус':'Взять конус');return out;}
    if(t.kind==='camp'||t.kind==='store'){
      const seen=new Set();
      for(const obj of s.returns)if(!seen.has(obj.item)){
        seen.add(obj.item);a('return-'+obj.item,'Забытые вещи · '+items[obj.item].name);
      }
    }
    if(t.kind==='banya'||t.kind==='tennis')return Pastimes.actions(s,w,t);
    if(t.kind==='vehicle'){
      if(s.drive.id){
        a('exit-car','Выйти из машины');a('switch-seat','Пересесть');a('horn','Посигналить');
        a('station',s.vehicles.find(v=>v.id===t.id)?.station?'Выключить «Радио двора»':'Включить «Радио двора»');
        a('windows','Поднять / опустить стёкла');a('lights','Переключить фары');
      }else{a('enter-car','Сесть за руль');a('passenger','Сесть пассажиром');a('trunk','Открыть / закрыть багажник');}
      a('recover','Вернуть машину на дорогу и починить');
    }else if(t.kind==='garage')a('repair','Починить машины у гаража');
    else if(t.kind==='fish')a('fish','Забросить удочку');
    else if(t.kind==='camp'||t.kind==='store')for(const key of goods)a('take-'+key,'Взять · '+items[key].name);
    return out;
  }
  function interact(s,w,id){
    const t=nearest(s,w),list=actions(s,w,t);
    if(!id)id=list[0]?.id;
    const action=list.find(x=>x.id===id);
    if(!action||!action.enabled)return result(false,action?.reason||'Подойдите ближе.');
    if(t.kind==='cone')return Yard.action(s,w,id);
    if(id.startsWith('return-')){
      const i=s.returns.findIndex(q=>q.item===id.slice(7));
      if(i<0||!Things.reclaim(s,s.returns[i]))return result(false,'Освободите место в сумке.');
      s.returns.splice(i,1);return result(true,'Забытый предмет снова у вас.');
    }
    if(t.kind==='banya'||t.kind==='tennis')return Pastimes.interact(s,w,id);
    if(t.kind==='vehicle'){
      if(id==='horn')return result(true,'Бип!');
      const part=['enter-car','exit-car'].includes(id)?'seat':id;
      return FleetRules.action(s,w,t.id,part);
    }
    if(id==='repair'){
      const cars=s.vehicles.filter(v=>dist(t,v)<11);
      for(const v of cars){v.health=100;v.damage=0;}
      return result(!!cars.length,cars.length?'Машины у гаража отремонтированы.':'Подгоните машину ближе.');
    }
    const key=id==='fish'?'fish':id.slice(5);
    if(!Things.add(s,key))return result(false,'Свободных мест нет.');
    return result(true,key==='fish'?'Клюёт! Улов в сумке.':'Взято · '+items[key].name);
  }
  globalThis.Life={RULES,create,restore,world,share,step,near:nearest,actions,interact,setting,items,weatherNames,seasonNames};
})();
