// Garage 17 is part of the shared town. All switches, placement and service
// actions are checked by the host, including commands sent from a stale menu.
(() => {
  'use strict';
  const ok=message=>({ok:true,message}),fail=message=>({ok:false,message});
  const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
  const clip=(v,l,h)=>Math.max(l,Math.min(v,h));
  const index=(v,n)=>Number.isInteger(v)&&v>=0&&v<n?v:0;
  const colours=['Заводская','Балтика','Вишня','Сафари','Малахит','Баклажан','Мокрый асфальт'];
  const tapes=['Радио двора','Дискотека 94','Своя запись · R'];
  const names=['ВОСХОД','ЮЖНЫЙ УРАЛ','БРИГАДА','МОТОР','ТИХИЙ ДВОР','СЕВЕР'];
  const toolItems=['cross_wrench','spanner17','mallet'];
  const gears=['Баллонник','Ключ на 17','Киянка'];
  const fixtures=[['Табурет',-105.68,66.24,.41,.475],['Тумба на колёсах',-106.61,62.12,.64,.823],
    ['Стол для посиделок',-105.67,63.72,.88,.755]];
  const corners=['переднее левое','переднее правое','заднее левое','заднее правое'];
  const stops=[['pit','Смотровая яма',-107.32,65.72,1.19],['bench','Верстак',-106.4,60.17,1.34],
    ['lift','Подъёмник',-94.66,64.45,1.42],['lift','Подъёмник',-99.34,64.45,1.42],
    ['icebox','Бирюса',-111.39,60.36,1.54],['tv','Электроника · VHS',-104.88,67.18,1.19],
    ['paint','Баллончики',-111.42,63.36,1.22],['notice','Авторынок',-417.93,1015.03,1.38]];
  const vehicle=c=>!['tractor','sled','bike','moped','quad','camper','paz','zil130','kamaz','izh','gazelle'].includes(c.model);
  const parked=c=>Math.hypot(c.speed,c.slip)<.12&&!c.tow&&!c.anchor&&!c.flipped&&!c.bedRide&&!c.partyLift;
  const shopCar=(s,ramp)=>s.vehicles.find(c=>vehicle(c)&&Math.abs(c.x+(ramp?97:109))<(ramp?.62:1.04)&&
    Math.abs(c.z-64)<(ramp?1.:1.38)&&Math.abs(Math.sin(c.heading))<(ramp?.2:.38));
  const free=(s,c,others)=>c&&parked(c)&&![s,...others].some(q=>q.drive.id===c.id||q.social?.sit?.car===c.id)&&
    !s.vehicles.some(v=>v.tow===c.id);
  const inside=(x,z)=>x> -111.78&&x< -103.17&&z>59.25&&z<67.78;
  const floorRoom=(x,z,r)=>x>=-107+r&&x<=-104.37-r&&z>=60.78+r&&z<=67.3-r;
  const row=(id,label,reason='')=>({id:'town-shop-'+id,label,reason,enabled:!reason});
  const seatItem=(q,i)=>({x:q.props[i].x,z:q.props[i].z,w:fixtures[i][3],d:fixtures[i][3],top:fixtures[i][4],furn:i});
  function build(s,w,last,pin){
    const old=last?.shop||{};
    const q=s.town.shop={channel:index(old.channel,4),cassette:index(old.cassette,3),sign:index(old.sign,names.length),
      cold:!!old.cold,number:Number.isInteger(old.number)&&old.number>=1&&old.number<=99?old.number:17,corner:index(old.corner,4),
      loose:gears.map((_,i)=>index(old.loose?.[i],5)),props:[],deck:false};
    for(const [i,[,x,z,size]] of fixtures.entries()){
      const a=old.props?.[i];
      const valid=Number.isFinite(a?.x)&&Number.isFinite(a.z)&&floorRoom(a.x,a.z,size*.5);
      q.props.push({x:valid?a.x:x,z:valid?a.z:z,angle:index(a?.angle,4)});
    }
    for(const [i,a] of q.props.entries()){
      if(q.props.some((b,j)=>j!==i&&dist(a,b)<(fixtures[i][3]+fixtures[j][3])*.5+.03)){
        q.props=fixtures.map(([,x,z])=>({x,z,angle:0}));break;
      }
    }
    q.props.forEach((p,i)=>w.boxes.push(seatItem(q,i)));
    for(const [x,z,width,d,top] of [[-106.4,59.86,2.52,.83,.954],[-111.39,60.36,.74,.72,1.81],
        [-104.66,67.39,1.41,.63,1.36],[-111.57,63.36,.38,1.57,1.43],[-417.93,1015.92,1.34,.35,1.94]])
      w.boxes.push({x,z,w:width,d,top});
    pin('used',-417.93,1015.03,'Авторынок · обмен','У щита на разборке можно забрать машину из общего гаража или узнать о находке в лесу.');
    const lost=s.vehicles.find(c=>c.id==='car-barn');
    if(lost&&!lost.restored){
      Object.assign(lost,{barnFind:true,shopRust:true,ignition:false,rpm:0,health:Math.min(31,lost.health),hazards:false});
      pin('barn',-388.35,-158,'Находка в Еловом логу','Забытая семёрка. Отбуксируйте её к гаражу № 17, загляните в яму и вернитесь к верстаку.');
    }
    const north=s.vehicles.find(c=>c.id==='car-ural');
    if(north&&!north.secondHand){
      Object.assign(north,{secondHand:true,shopRust:true,shopPaint:1,shopRack:true,shopSpots:true,listed:true,
        ignition:false,health:68,tyres:'winter'});
    }
    for(const c of s.vehicles){
      // A load always starts with the car on the ground, wheels refitted.
      c.shopLift=c.shopRaise=c.shopMissing=0;
      c.shopPaint=index(c.shopPaint,colours.length);
      for(const field of ['shopRack','shopStraps','shopRust','shopDrift','shopSpots','shopBand','listed','inspected'])
        if(c[field]!==undefined)c[field]=c[field]===true;
    }
  }
  function near(s){
    const p=s.player,q=s.town?.shop;
    if(!q||s.drive.id||p.townSeat||p.leisureSeat||p.riding||p.flat||p.onLake||p.bus||p.perch||p.swimming||p.relax||p.tube||p.leisure||s.fishing?.active||s.tennis?.active)return;
    const site=(id,name,x,z)=>({kind:'town',id:'town-shop-'+id,name,x,z});
    if(p.pit)return site('below','Под машиной',p.x,p.z);
    const home=inside(p.x,p.z),tyres=p.x> -100.85&&p.x< -93.14&&p.z>=59.2&&p.z<68;
    if(!home&&!tyres&&Math.abs(p.x+418)>2)return;
    let score=2,best;
    for(const [id,title,x,z,r] of stops){
      if(id==='lift'?!tyres:id!=='notice'&&!home)continue;
      const d=Math.hypot(x-p.x,z-p.z);
      if(d<score&&d<=r){score=d;best=site(id,title,x,z);}
    }
    if(home)q.props.forEach((f,i)=>{
      const d=dist(f,p);
      if(d<score-.01&&d<1.16){score=d;best=site('prop'+i,fixtures[i][0],f.x,f.z);}
    });
    return best;
  }
  const television=q=>row('channel','VHS · '+['Включить','Канал 2','Тестовая таблица','Выключить'][q.channel]);
  function extras(s,key){
    const q=s.town?.shop;
    if(!q)return [];
    if(key==='tape'||key==='seated'&&['settee','stool'].includes(s.player.townSeat?.key)){
      const list=tapes.map((t,i)=>row('tape'+i,'Кассета · '+t+(q.cassette===i&&s.town.garageRadio?'  ✓':'')));
      if(key==='seated')list.push(television(q));
      return list;
    }
    if(key==='gate')return [row('sign','Табличка · '+names[q.sign]),row('number','Номер бокса · '+q.number),row('ten','Номер бокса · +10')];
    return [];
  }
  function actions(s,t){
    const q=s.town.shop,key=t.id.slice(10),ramp=key==='lift',c=shopCar(s,ramp);
    const a=[],put=(...args)=>a.push(row(...args));
    if(key==='below'){
      put('exit','Подняться в гараж');
      if(c)put('inspect','Осмотреть днище · '+c.name);
    }else if(key==='pit'||ramp){
      if(!ramp)put('enter','Спуститься в смотровую яму');
      if(!c)put('empty',ramp?'Заедьте между синими стойками':'Поставьте машину над ямой','Выровняйте машину вдоль бокса.');
      else{
        const raised=!!c.shopRaise,wait=raised&&c.shopLift+.001<c.shopRaise;
        put('lift',raised?'Опустить · '+c.name:(ramp?'Подъёмник':'Подставить домкрат')+' · '+c.name,
          c.shopMissing?'Сначала поставьте снятое колесо.':wait?'Дождитесь подъёма.':'');
        if(raised&&!wait){
          if(!c.shopMissing){
            put('choose','Выбрать колесо · '+corners[q.corner]);
            put('remove','Снять · '+corners[q.corner]);
          }else{
            put('install','Вернуть колесо на место');
            put('replace','Установить запаску',s.inventory.spare?'':'Запаску можно найти на разборке.');
          }
          for(const [set,title] of [['winter','Зимняя'],['studded','Шипованная'],['summer','Летняя'],['offroad','Внедорожная']])
            put(set,title+' резина · комплект',c.shopMissing?'Верните колесо.':'');
        }
      }
    }else if(key==='bench'||key==='paint'){
      if(c){
        if(c.barnFind)put('restore','Восстановить находку',c.inspected?'':'Сначала осмотрите днище из ямы.');
        if(key==='paint'){
          colours.forEach((name,i)=>put('spray'+i,'Эмаль · '+name+(i===c.shopPaint?'  ✓':'')));
          put('rust',c.shopRust?'Зачистить ржавчину':'Патина · облезлые пороги');
        }else{
          put('repair','Восстановить кузов · '+c.name,c.barnFind?'Сначала восстановите находку.':'');
          put('band',c.shopBand?'Убрать полосу на стекле':'Затонировать верх лобового');
          put('tint',c.tint?'Снять тонировку':'Затонировать стёкла');
          put('rack',c.shopRack?'Снять багажник':'Установить багажник на крышу');
          if(c.shopRack)put('strap',c.shopStraps?'Освободить груз':'Затянуть ремни на багаже');
          put('spots',c.shopSpots?'Снять противотуманки':'Установить противотуманки');
          put('bass',c.subwoofer?'Снять сабвуфер':'Поставить сабвуфер');
          if(['lada','volga','gaz24','mark2','bmw','vaz2106','vaz2105','e39','chaser'].includes(c.model))
            put('drift',c.shopDrift?'Вернуть заводскую подвеску':'Зимний корч · настройка для заносов');
          put('list',c.listed?'Снять с обмена':'Разрешить выдачу через авторынок',c.barnFind?'Сначала восстановите находку.':'');
        }
      }else put('work','Загнать машину в гараж','Поставьте машину вдоль смотровой ямы.');
      if(key==='bench'){
        gears.forEach((name,i)=>{
          if(q.loose[i]===4){
            put('return'+i,'Повесить на стенд · '+name,s.inventory[toolItems[i]]?'':'Инструмент у другого игрока или лежит в мире.');
          }else{
            put('borrow'+i,'Взять · '+name);
            put('tool'+i,name+' · '+['на стенде','на верстаке слева','в середине','справа'][q.loose[i]]);
          }
        });
        for(const item of new Set(s.returns.map(obj=>obj.item)))
          put('lost-'+item,'Оставлено друзьями · '+Life.items[item].name);
      }
    }else if(key==='notice'){
      const find=s.vehicles.find(v=>v.barnFind);
      if(find)put('find','Брошенная семёрка · где найти');
      s.vehicles.forEach((v,i)=>{if(v.listed)put('take'+i,'Забрать · '+v.name);});
      put('help','Как оставить свою машину на обмен');
    }else if(key==='tv')a.push(television(q));
    else if(key==='icebox'){
      put('open',q.cold?'Закрыть «Бирюсу»':'Открыть «Бирюсу»');
      if(q.cold)for(const id of ['tarkhun','water','pelmeni','garage_lemon'])put('food-'+id,'Достать · '+Life.items[id].name);
    }else if(key.startsWith('prop')){
      if(key==='prop0')put('sit','Сесть на табурет');
      put('move','Подвинуть по направлению взгляда');
      put('closer','Подтянуть к себе');
      put('turn','Повернуть на четверть оборота');
      put('reset','Вернуть на исходное место');
    }
    return a;
  }
  function adjust(s,w,i,mode,players){
    const p=s.player,q=s.town.shop,f=q.props[i],[,x,z,size]=fixtures[i];
    if(i===0&&players.some(a=>a.player.townSeat?.key==='stool'))return fail('Табурет занят.');
    if(mode==='sit'){
      if(s.drops.some(d=>Math.abs(d.x-f.x)<.22&&Math.abs(d.z-f.z)<.22))return fail('Сначала уберите вещи с табурета.');
      p.townSeat={x:p.x,z:p.z,key:'stool'};
      Object.assign(p,{x:f.x,z:f.z,heading:f.angle*Math.PI/2,leisureSeat:'town',moving:false,sprinting:false});
      return ok('E — встать. Удерживайте E для управления телевизором и музыкой.');
    }
    if(mode==='turn'){f.angle=(f.angle+1)%4;return ok('Готово.');}
    const dir=mode==='move'?.33:-.33;
    const at=mode==='reset'?{x,z}:{x:f.x+dir*Math.sin(p.heading),z:f.z-dir*Math.cos(p.heading)};
    if(!floorRoom(at.x,at.z,size*.5)||q.props.some((b,j)=>i!==j&&dist(at,b)<Math.SQRT1_2*(size+fixtures[j][3]))||
        players.some(v=>dist(v.player,at)<size*.5+.32)||s.vehicles.some(v=>dist(at,v)<2.21)||
        s.drops.some(d=>Math.abs(d.x-f.x)<size*.55&&Math.abs(d.z-f.z)<size*.55))
      return fail('Освободите место и уберите вещи с мебели.');
    Object.assign(f,at);
    w.boxes=w.boxes.map(b=>b.furn===i?seatItem(q,i):b);
    return ok('Переставлено · '+fixtures[i][0]);
  }
  function interact(s,w,t,id,others){
    const q=s.town.shop,p=s.player,key=id.slice(10),place=t.id.slice(10),ramp=place==='lift';
    if(key==='number'||key==='ten'){q.number=1+(q.number+(key==='ten'?9:0))%99;return ok('Гараж № '+q.number);}
    if(key==='sign'){q.sign=(q.sign+1)%names.length;return ok(names[q.sign]);}
    if(key.startsWith('tape')){q.cassette=+key.slice(4);s.town.garageRadio=true;return ok(tapes[q.cassette]);}
    if(key==='open'){q.cold=!q.cold;q.changed=s.elapsed;return ok(q.cold?'Удерживайте E для выбора.':'Дверца закрыта.');}
    if(key.startsWith('food-')){
      if(!Things.add(s,key.slice(5)))return fail('Освободите место в рюкзаке.');
      return Things.item(s,w,'hold',s.bag[s.bag.length-1].uid);
    }
    if(key==='channel'){q.channel=(q.channel+1)%4;return ok(q.channel?'Канал '+q.channel:'Телевизор выключен.');}
    if(key.startsWith('lost-')){
      const i=s.returns.findIndex(o=>o.item===key.slice(5));
      if(i<0||!Things.reclaim(s,s.returns[i]))return fail('Освободите место в рюкзаке.');
      s.returns.splice(i,1);return ok('Вещь снова у вас.');
    }
    if(key.startsWith('borrow')){
      const i=+key.slice(6);
      if(q.loose[i]===4||!Things.add(s,toolItems[i]))return fail('Освободите место в рюкзаке.');
      Things.item(s,w,'hold',s.bag[s.bag.length-1].uid);
      q.loose[i]=4;
      return ok(gears[i]+' · T — положить перед собой.');
    }
    if(key.startsWith('return')){
      const i=+key.slice(6);
      if(q.loose[i]!==4||!Things.consume(s,toolItems[i]))return fail('Инструмент нужен в рюкзаке.');
      q.loose[i]=0;return ok('На стенде · '+gears[i]);
    }
    if(key.startsWith('tool')){
      const i=+key.slice(4);
      let slot=q.loose[i];do slot=(slot+1)%4;while(slot&&q.loose.includes(slot));
      q.loose[i]=slot;return ok(gears[i]+(slot?' на верстаке.':' на стенде.'));
    }
    if(place.startsWith('prop'))return adjust(s,w,+place.slice(4),key,[s,...others]);
    if(key==='find')return ok('Еловый лог · ищите машину на северной обочине. Место есть на карте.');
    if(key==='help')return ok('У верстака в гараже выберите «Разрешить выдачу». Вещи остаются в багажнике.');
    if(key.startsWith('take')){
      const v=s.vehicles[+key.slice(4)];
      if(!v?.listed||v.shopRaise||v.shopLift||!free(s,v,others))return fail('Машина занята.');
      const spot={x:-410,z:1016,heading:Math.PI};
      if(!FleetRules.clear(s,w,spot.x,spot.z,2.75,v.id)||[s,...others].some(a=>dist(a.player,spot)<3))return fail('Освободите проезд рядом с разборкой.');
      Object.assign(v,spot,{listed:false,ignition:false,speed:0,slip:0,rpm:0,towReady:false});
      return ok(v.name+' ждёт восточнее щита.');
    }
    if(key==='exit'){
      for(const [x,z] of [[-107.32,65.72],[-106.67,65.53],[-107.45,64.86],[-106.3,66.7]]){
        if(!FleetRules.walkable(s,w,x,z)||others.some(o=>dist(o.player,{x,z})<.64))continue;
        Object.assign(p,{pit:false,x,z,lift:0});return ok('Вышли из ямы.');
      }
      return fail('Освободите лестницу.');
    }
    if(key==='enter'){
      if(others.some(o=>o.player.pit))return fail('Внизу уже есть человек.');
      Object.assign(p,{pit:true,x:-109,z:65.82,lift:-1.736});return ok('W / S вдоль ямы · удерживайте E для осмотра.');
    }
    const c=shopCar(s,ramp);
    if(!free(s,c,others))return fail('Поставьте машину ровно, снимите трос и выйдите из салона.');
    if(key==='inspect'){
      c.inspected=true;
      return ok(c.barnFind?'Проводка сгнила · на верстаке есть всё для восстановления.':'Кузов · '+Math.round(c.health)+'%');
    }
    if(key==='restore'){
      if(!c.barnFind||!c.inspected)return fail('Сначала осмотрите машину.');
      Object.assign(c,{restored:true,barnFind:false,shopRust:false,battery:1,shopPaint:3,mud:0});
      FleetRules.repair(c);return ok('Семёрка снова на ходу!');
    }
    if(key==='lift'){
      if(others.some(a=>a.player.pit))return fail('Сначала попросите друга выйти из ямы.');
      if(c.shopLift>0&&!c.shopRaise)return fail('Подождите, машина опускается.');
      c.ignition=false;c.rpm=0;
      c.shopRaise=c.shopRaise?0:ramp?1.12:.23;
      return ok(c.shopRaise?'Машина поднимается.':'Машина опускается.');
    }
    if(key==='choose'){q.corner=(q.corner+1)%4;return ok(corners[q.corner]);}
    if(key==='remove'){c.shopMissing=q.corner+1;return ok('Колесо снято · '+corners[q.corner]);}
    if(key==='replace'||key==='install'){
      if(key==='replace'){
        if(!Things.consume(s,'spare'))return fail('Запаска нужна в рюкзаке.');
        c.health=Math.min(100,c.health+15);
      }
      c.shopMissing=0;return ok('Колесо установлено.');
    }
    if(['summer','winter','offroad','studded'].includes(key)){
      c.tyres=key;c.chains=false;return ok('Комплект установлен.');
    }
    if(key==='repair'){FleetRules.repair(c);return ok('Кузов восстановлен.');}
    if(key.startsWith('spray')){c.shopPaint=+key.slice(5);c.shopRust=false;return ok('Цвет · '+colours[c.shopPaint]);}
    if(key==='drift'){c.shopDrift=!c.shopDrift;c.alloys=c.shopDrift;c.stripe=c.shopDrift?2:0;return ok(c.shopDrift?'Дрифт · зимний комплект':'Заводская настройка');}
    const attr={band:'shopBand',rack:'shopRack',strap:'shopStraps',rust:'shopRust',spots:'shopSpots',tint:'tint',bass:'subwoofer',list:'listed'}[key];
    if(!attr)return fail('Недоступно.');
    c[attr]=!c[attr];
    if(!c.shopRack)c.shopStraps=false;
    return ok((c[attr]?'Включено · ':'Отключено · ')+c.name);
  }
  function advance(s,w,dt,players){
    const q=s.town.shop;
    q.deck=players.some(a=>a.player.pit);
    q.rise=q.jack=0;q.looseWheel=0;
    for(const c of s.vehicles){
      if(c.shopRack||c.roofLoaded)c.roofLoaded=c.shopRack&&s.drops.some(d=>d.roof===c.id);
      if(!c.shopRaise&&!c.shopLift)continue;
      const ramp=c.x> -103;
      if(Math.abs(c.x+(ramp?97:109))>1.3||Math.abs(c.z-64)>1.9||players.some(a=>a.drive.id===c.id)){
        c.shopLift=c.shopRaise=c.shopMissing=0;continue;
      }
      c.speed=c.slip=0;
      c.shopLift+=clip(c.shopRaise-c.shopLift,-.55*dt,.55*dt);
      if(ramp)q.rise=c.shopLift;else q.jack=c.shopLift;
      if(c.shopMissing)q.looseWheel|=ramp?1:2;
    }
  }
  function pit(s,input,dt){
    const p=s.player;
    if(!p.pit)return false;
    const v=clip(input.forward||0,-1,1)*Math.cos(input.yaw||0)+clip(input.strafe||0,-1,1)*Math.sin(input.yaw||0);
    const before=p.z;
    p.z=clip(p.z-v*dt*1.63,61.97,66.08);p.heading=input.yaw||0;
    p.moving=before!==p.z;p.sprinting=false;s.crouched=false;
    return true;
  }
  globalThis.Workshop={build,near,actions,interact,extras,advance,pit};
})();
