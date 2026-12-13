// Posad market, a walkable third-floor flat, local service 7 and rural events.
// All coordinates are metres. Only the host advances shared vehicles.
(() => {
  'use strict';
  const ok=message=>({ok:true,message}),fail=message=>({ok:false,message});
  const option=(id,label,reason='')=>({id:'town-'+id,label,reason,enabled:!reason});
  const clamp=(v,a,b)=>Math.max(a,Math.min(v,b));
  const inside=(p,x,z,r)=>Math.hypot(p.x-x,p.z-z)<=r;
  const site=(key,x,z,name)=>({kind:'town',id:'town-'+key,x,z,name});
  const counters=[
    ['home',24,59.15,'Мостовая, 7 · домофон',1.8],
    ['kiosk',-19,70.25,'Шаурма у гаражей',1.9,'shawarma','mors'],
    ['dumplings',173,-75.45,'Пельменная «Уральская»',2.3,'pelmeni','mors'],
    ['diner',20.5,345,'Столовая на тракте',2.9,'cutlet','soup','mors'],
    ['drinks',151,-77,'Напитки',1.98,'water','mors','garage_lemon'],
    ['cold',161,-77,'Кулинария',1.98,'pelmeni','cutlet','grilled_fish'],
    ['gear',156,-77,'Хозтовары',2.1,'lamp','lighter','rod']
  ];
  const stops=[
    [156,-61.5,'Рынок'],[142.5,-96,'Банный переулок'],
    [165,-126.5,'Аэродром'],[193.5,-96,'Старый посад']
  ];
  // Straight sections with 7 m corner radii. Distance along this curve drives
  // both the driver and the passengers, including while a door is open.
  const path=[],bays=[];
  let length=0;
  function line(x,z,x1,z1){
    const dx=x1-x,dz=z1-z,n=Math.hypot(dx,dz),heading=Math.atan2(dx,-dz);
    path.push({start:length,n,at:t=>({x:x+t*dx/n,z:z+t*dz/n,heading})});length+=n;
  }
  function bend(x,z,a){
    const n=7*Math.PI/2;
    path.push({start:length,n,corner:true,at:t=>{
      const angle=a+t/7;
      return {x:x+7*Math.cos(angle),z:z+7*Math.sin(angle),heading:angle+Math.PI};
    }});length+=n;
  }
  bays.push(length);line(156,-57.75,145.75,-57.75);bend(145.75,-64.75,Math.PI/2);
  line(138.75,-64.75,138.75,-96);bays.push(length);
  line(138.75,-96,138.75,-123.25);bend(145.75,-123.25,Math.PI);
  line(145.75,-130.25,165,-130.25);bays.push(length);
  line(165,-130.25,190.25,-130.25);bend(190.25,-123.25,Math.PI*1.5);
  line(197.25,-123.25,197.25,-96);bays.push(length);
  line(197.25,-96,197.25,-64.75);bend(190.25,-64.75,0);line(190.25,-57.75,156,-57.75);
  const position=d=>{
    const segment=path.find(q=>q.start+q.n>d)||path[0];
    const pose=segment.at(Math.max(0,d-segment.start));
    pose.heading=Math.atan2(Math.sin(pose.heading),Math.cos(pose.heading));
    return pose;
  };
  function roadEvent(seed,cycle){
    // Each three-event block is a seeded permutation. The cow crossing is
    // offset in time to keep the second animal behind the first one.
    const n=Math.imul(seed^Math.floor(cycle/3),0x45d9f3b)>>>0;
    const type=['tractor','cow','broken'][(n%3+(cycle%3)*(1+((n>>>9)&1)))%3];
    const vehicle=(x,z,heading,w,d)=>({x,z,heading,w,d,model:type,route:true,speed:0,path:0,travel:0});
    if(type==='tractor')return [vehicle(-1590.8,170,Math.PI,2.1,4.2)];
    if(type==='cow')return [vehicle(-502,212,Math.PI,.87,2.28),vehicle(-498.6,210,Math.PI,.86,2.23)];
    return [vehicle(7.7,461+n%48,Math.PI,1.9,4.4)];
  }
  function farmPath(o,index,distance){
    // Each end of a field lane has a half-circle turnaround. Follow the
    // tangent through it rather than changing direction in a single frame.
    const tractor=o.model==='tractor',radius=tractor?1.8:.69;
    const x=tractor?-1589:(index===1?-502:-498.6)+radius;
    const z=tractor?170:index===1?212:210,end=tractor?368:228;
    const run=end-z,half=run+Math.PI*radius,path=distance%(half*2);
    const south=path<half,at=path%half,sign=south?1:-1;
    const angle=Math.max(0,at-run)/radius;
    const progress=Math.min(run,at)+radius*Math.sin(angle);
    return {path,x:x-sign*radius*Math.cos(angle),z:(south?z:end)+sign*progress,
      heading:(south?Math.PI:0)-angle};
  }
  function build(s,w){
    const last=s.town,prior=last?.traffic?.[0];
    const pathAt=Number.isFinite(prior?.path)&&prior.path>=0&&prior.path<length?prior.path:0;
    const bay=bays.findIndex(d=>Math.abs(d-pathAt)<.001);
    const bus={...position(pathAt),model:'bus',w:2.24,d:5.86,route:true,path:pathAt,travel:pathAt,
      speed:0,bay,blocked:0,wait:bay<0?0:6,next:(bay<0?bays.findIndex(d=>d>pathAt):bay+1)};
    if(bus.next<0||bus.next>=stops.length)bus.next=0;
    const cycle=Math.floor(s.elapsed/84);
    s.town={tv:last?.tv===true,fridge:last?.fridge===true,channel:last?.channel===1?1:0,
      cycle,traffic:[bus,...roadEvent(s.seed,cycle)]};
    const pin=(key,x,z,name,hint)=>w.sites.push({kind:'landmark',id:'town-'+key,x,z,name,hint});
    pin('home',24,60,'Моя квартира','Мостовая, 7. Приложите ключ к домофону и поднимитесь в квартиру № 12.');
    pin('shop',156,-70.5,'Продукты · Старый посад','Зайдите внутрь. Подойдите к полке и нажмите или удерживайте E.');
    for(const [key,x,z,name] of counters.slice(1,4))pin(key,x,z,name,'У прилавка нажмите E для заказа или удерживайте E для выбора блюда.');
    for(let i=0;i<stops.length;i++){
      const [x,z,name]=stops[i];
      pin('stop'+i,x,z,'№ 7 · '+name,'Дождитесь автобуса у таблички. E — сесть или выйти на остановке.');
    }
    pin('park',51,61,'Микрорайон Школьный','Детская площадка и спортивные дворы за школой.');
    pin('works',-405,1005,'Промзона · цеха','По Промышленной мимо цехов к старой фабрике.');
    pin('shell',-353,1031,'Недострой','У поворота на Промышленную сохранился железобетонный каркас.');
    pin('san',577,748,'Санаторий «Сосны»','За заброшенным корпусом вид на озеро Песчаное.');
    pin('garden',-596,-344,'СНТ «Лесное»','Дачи с колодцами и теплицами недалеко от переезда.');
    // Shop walls and shelving match MarketHall. Both doorways stay open.
    for(const sign of [-1,1]){
      w.boxes.push({x:156+sign*6,z:-77,w:.2,d:10});
      for(const end of [-1,1])w.boxes.push({x:156+sign*3.55,z:-77+end*5,w:4.9,d:.2});
    }
    for(const x of [150.57,156,161.43])w.boxes.push({x,z:-77,w:x===156?1.12:.84,d:4.2,top:1.75});
    for(const [x,z] of [[158.8,-63],[144,-98.6],[163,-125],[192,-93.5]])w.boxes.push({x,z,w:.17,d:.17});
    // These driveable event locations are also reserved in TownPaving.
    Object.defineProperty(w,'townClock',{value:{elapsed:-1},configurable:true});
  }
  function share(host,p){p.town=host.town;}
  function near(s,w){
    const p=s.player;
    if(!s.town||p.leisure||p.perch||p.onLake||s.carryCone||s.drive?.id||p.riding||p.boat||p.relax||p.upstairs||p.swimming||p.transit||s.tennis?.active||s.bath?.seated||s.fishing?.active)return null;
    if(p.bus)return site('bus',p.x,p.z,'Автобус № 7');
    if(p.flat==='hall'){
      if(inside(p,22.4,56.7,1.07))return site('mail',22.4,56.7,'Почтовые ящики');
      return site('hall',24,55.3,'Подъезд № 1');
    }
    if(p.flat==='room'){
      if(inside(p,19.5,54.2,1.59))return site('fridge',19.5,54.2,'Холодильник');
      if(inside(p,19.5,56.8,1.65))return site('stove',19.5,56.8,'Кухня');
      if(inside(p,28.5,55.4,2.17))return site('tv',28.5,55.4,'Телевизор');
      if(p.z>58.45)return site('balcony',26.6,59.4,'Балкон');
      return site('room',24,50,'Квартира № 12');
    }
    for(const [id,x,z,name,r] of counters){
      if((id==='drinks'||id==='cold'||id==='gear')&&Math.abs(p.x-156)>5.9)continue;
      if(inside(p,x,z,r))return site(id,x,z,name);
    }
    for(let i=0;i<stops.length;i++){
      const [x,z,name]=stops[i];
      if(inside(p,x,z,2.32))return site('stop'+i,x,z,'Маршрут № 7 · '+name);
    }
    return null;
  }
  function actions(s,w,t=near(s,w)){
    if(!t)return [];
    const key=t.id.slice(5),town=s.town,bus=town.traffic[0],p=s.player;
    const take=item=>option('take-'+item,'Взять · '+Life.items[item].name);
    if(key==='home')return [option('enter','Приложить ключ к домофону')];
    if(key==='hall'||key==='mail'){
      const up=option('up','Подняться на третий этаж · кв. 12'),out=option('exit','Выйти во двор');
      const list=p.z>57.3?[out,up]:[up,out];
      if(key==='mail')list.unshift(option('post','Проверить ящик № 12'));
      return list;
    }
    if(key==='room'||key==='balcony')return [option('down',key==='balcony'?'Вернуться в подъезд':'Спуститься в подъезд')];
    if(key==='tv')return [option('tv',town.tv?'Выключить телевизор':'Включить телевизор'),option('channel','Переключить канал')];
    if(key==='fridge')return town.fridge?[take('water'),take('mors'),option('open','Закрыть холодильник')]:[option('open','Открыть холодильник')];
    if(key==='stove')return [option('cook','Сварить пельмени'),option('fish','Поджарить рыбу',s.inventory.fish?'':'Нужна свежая рыба.')];
    if(key==='bus'){
      if(bus.wait>0)return [option('off','Выйти · '+stops[bus.bay][2])];
      const list=[option('request',p.busExit?'Отменить просьбу об остановке':'Выйти на следующей · '+stops[bus.next][2])];
      if(bus.blocked>=1.5)list.unshift(option('curb','Автобус стоит · выйти к обочине'));
      return list;
    }
    if(key.startsWith('stop')){
      const here=bus.wait>0&&+key.slice(4)===bus.bay;
      return [here?option('board','Сесть в автобус № 7'):option('route','№ 7 · следующая остановка «'+stops[bus.next][2]+'»')];
    }
    const counter=counters.find(c=>c[0]===key);
    return counter?counter.slice(5).map(take):[];
  }
  function transfer(p,x,z,flat,lift){
    Object.assign(p,{x,z,flat,lift,moving:false,sprinting:false});
  }
  function seat(s,bus){
    const p=s.player,dx=p.bus%2?-.68:.68,dz=p.bus<=2?.06:1.35;
    p.x=bus.x+Math.cos(bus.heading)*dx-Math.sin(bus.heading)*dz;
    p.z=bus.z+Math.sin(bus.heading)*dx+Math.cos(bus.heading)*dz;
    p.heading=bus.heading;p.lift=.73;p.moving=p.sprinting=false;
  }
  function leave(s,w,bus){
    const p=s.player,[x,z]=stops[bus.bay];
    for(const k of [0,.82,-.82,1.64,-1.64]){
      const east=x+(bus.bay%2===0?k:0),south=z+(bus.bay%2===1?k:0);
      if(!FleetRules.walkable(s,w,east,south))continue;
      p.bus=0;p.busExit=false;transfer(p,east,south,'',0);
      return ok(stops[bus.bay][2]+' · вы вышли из автобуса.');
    }
    return fail('Выход перекрыт. Можно выйти на следующей остановке.');
  }
  function interact(s,w,id,others=[]){
    const t=near(s,w),choice=actions(s,w,t).find(a=>a.id===id);
    if(!choice?.enabled)return fail(choice?.reason||'Подойдите ближе.');
    const p=s.player,town=s.town,bus=town.traffic[0];
    if(id.startsWith('town-take-')||id==='town-cook'||id==='town-fish'){
      const item=id==='town-cook'?'pelmeni':id==='town-fish'?'grilled_fish':id.slice(10);
      if(!Things.add(s,item))return fail('Освободите место в карманах.');
      if(id==='town-fish')Things.consume(s,'fish');
      Things.item(s,w,'hold',s.bag[s.bag.length-1].uid);
      return ok('В руке · '+Life.items[item].name);
    }
    switch(id){
      case 'town-enter':transfer(p,24,57.15,'hall',.12);return ok('Слева почта. Прямо — лестница в квартиру № 12.');
      case 'town-post':return ok('Объявление · Во дворе играют в футбол. Автобус № 7 идёт от рынка к аэродрому.');
      case 'town-up':transfer(p,24,50.7,'room',6.15);return ok('Кухня справа, телевизор у левой стены. Балкон выходит во двор.');
      case 'town-down':transfer(p,24,57.55,'hall',.12);return ok('E — выйти во двор.');
      case 'town-exit':
        for(const x of [24,23,25,22,26])if(FleetRules.walkable(s,w,x,60)){
          transfer(p,x,60,'',0);return ok('Мостовая, 7');
        }
        return fail('Вход перекрыт. Освободите крыльцо.');
      case 'town-tv':town.tv=!town.tv;return ok(town.tv?'Удерживайте E для смены канала.':'Телевизор выключен.');
      case 'town-channel':town.channel=1-town.channel;town.tv=true;return ok(town.channel?'Канал 2 · ночной эфир':'Канал 1 · прогноз погоды');
      case 'town-open':town.fridge=!town.fridge;return ok(town.fridge?'В холодильнике вода и морс.':'Холодильник закрыт.');
      case 'town-route':return ok('№ 7 · Рынок → Банный переулок → Аэродром → Старый посад → Рынок.');
      case 'town-board':{
        const slot=[1,2,3,4].find(n=>!others.some(q=>q.player.bus===n));
        if(!slot)return fail('Все места заняты.');
        p.bus=slot;p.busExit=false;seat(s,bus);return ok('E в пути — выйти на следующей остановке.');
      }
      case 'town-request':p.busExit=!p.busExit;return ok(p.busExit?'Выход на остановке «'+stops[bus.next][2]+'».':'Едем дальше.');
      case 'town-off':return leave(s,w,bus);
      case 'town-curb':{
        // A vehicle can remain parked across the line indefinitely. Never
        // trap a passenger on that leg, even away from a marked bus stop.
        for(const depth of [2.4,1.9,1.64])for(const forward of [1.71,.86,0,-1.23]){
          const x=bus.x+Math.cos(bus.heading)*depth+Math.sin(bus.heading)*forward;
          const z=bus.z+Math.sin(bus.heading)*depth-Math.cos(bus.heading)*forward;
          if(!FleetRules.walkable(s,w,x,z))continue;
          p.bus=0;p.busExit=false;transfer(p,x,z,'',0);
          return ok('Вы вышли на обочину.');
        }
        return fail('Справа нет свободного места для выхода.');
      }
    }
    return fail('Действие недоступно.');
  }
  function fits(layer,x,z){
    if(layer==='hall')return x>22.74&&x<25.5&&z>55.32&&z<58.03;
    if(x<19.45||x>28.55||z<49.95||z>59.94)return false;
    if(z>58.06&&(x<25.23||x>27.96))return false;
    if(z>58.06&&z<58.85&&Math.abs(x-26.6)>.47)return false;
    if(z>53.13&&Math.abs(x-22.7)<.38)return false;
    if(x<20.19&&z>53.44)return false;
    if(x>27.82&&Math.abs(z-55.4)<1.17)return false;
    if(x<24.26&&x>22.74&&Math.abs(z-55.46)<1.56)return false;
    if(x<22.02&&z<51.51)return false;
    return true;
  }
  function advance(s,w,dt,players){
    const town=s.town,bus=town.traffic[0],cycle=Math.floor(s.elapsed/84);
    if(cycle!==town.cycle){
      const next=roadEvent(s.seed,cycle);
      const nearPlayer=item=>players.some(q=>inside(q.player,item.x,item.z,172));
      if(!town.traffic.slice(1).some(nearPlayer)&&!next.some(nearPlayer)&&
         next.every(o=>FleetRules.canMoveTraffic(s,w,o,o))){
        town.cycle=cycle;town.traffic.splice(1,town.traffic.length-1,...next);
      }
    }
    for(let i=1;i<town.traffic.length;i++){
      const o=town.traffic[i];
      if(o.model==='broken')continue;
      const speed=o.model==='tractor'?o.z>362||o.z<175?1.82:3.9:.79;
      const aim=farmPath(o,i,o.path+dt*speed);
      if(FleetRules.canMoveTraffic(s,w,o,aim))Object.assign(o,aim,{speed,travel:o.travel+dt*speed});
      else o.speed=0;
    }
    if(bus.wait>0){bus.wait=Math.max(0,bus.wait-dt);return;}
    const target=bays[bus.next],dist=target-bus.path+(target<=bus.path?length:0);
    let limit=8.7;
    for(const segment of path){
      if(!segment.corner||segment.start+segment.n<bus.path)continue;
      limit=Math.min(limit,Math.sqrt(4.5**2+Math.max(0,segment.start-bus.path)*6.2));
      break;
    }
    const v=Math.min(limit,bus.speed+dt*2.15,Math.sqrt(dist*6.2));
    const step=Math.min(dist,Math.max(.0001,v*dt)),arrive=step>=dist-1e-7;
    const next=arrive?target:(bus.path+step)%length;
    const pose=position(next);
    if(!FleetRules.canMoveTraffic(s,w,bus,pose)){bus.speed=0;bus.blocked+=dt;return;}
    Object.assign(bus,pose,{path:next,travel:bus.travel+step,speed:v,bay:-1,blocked:0});
    if(arrive){
      bus.bay=bus.next;bus.next=(bus.next+1)%bays.length;bus.wait=6;bus.speed=0;
    }
  }
  function tick(s,w,input,dt,players=[s]){
    if(!s.town)return false;
    if(players[0]===s&&w.townClock.elapsed!==s.elapsed){
      w.townClock.elapsed=s.elapsed;
      advance(s,w,dt,players);
    }
    const p=s.player;
    if(!p.bus&&!p.flat)return false;
    s.crouched=false;
    const yaw=Number.isFinite(input.yaw)?input.yaw:p.heading;
    p.heading=yaw;
    if(p.bus){
      const bus=s.town.traffic[0];
      seat(s,bus);
      if(bus.wait>0&&p.busExit){
        const result=leave(s,w,bus);
        if(result.ok){s.events.push(result.message);if(s.events.length>12)s.events.shift();}
      }
      return true;
    }
    const f=clamp(input.forward||0,-1,1),k=clamp(input.strafe||0,-1,1);
    const pace=dt*2.75/Math.max(1,Math.hypot(f,k));
    const x=p.x,z=p.z;
    const dx=(f*Math.sin(yaw)+k*Math.cos(yaw))*pace,dz=(-f*Math.cos(yaw)+k*Math.sin(yaw))*pace;
    if(fits(p.flat,p.x+dx,p.z))p.x+=dx;
    if(fits(p.flat,p.x,p.z+dz))p.z+=dz;
    p.moving=x!==p.x||z!==p.z;p.sprinting=false;
    return true;
  }
  globalThis.Town={build,share,tick,near,actions,interact};
})();
