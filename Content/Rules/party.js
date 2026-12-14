// Hosts own all active games. Sessions, spare keys, handsets and borrowed
// wheels are transient, so leaving a room cannot lock an owner's vehicle.
(() => {
  'use strict';
  const ok=(message='')=>({ok:true,message}), no=message=>({ok:false,message});
  const clip=(v,r)=>Math.max(-r,Math.min(v,r)), dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
  const local=(origin,along,side=0)=>({x:origin.x+Math.sin(origin.heading)*along+Math.cos(origin.heading)*side,
    z:origin.z-Math.cos(origin.heading)*along+Math.sin(origin.heading)*side});
  const vehicle=(s,id=s.drive.id)=>id?s.vehicles.find(v=>v.id===id):null;
  const still=c=>c&&!c.flipped&&Math.hypot(c.speed,c.slip)<.32;
  const state=s=>s.winterLife?.party;
  const tell=(q,line)=>{q.events.push(line);if(q.events.length>12)q.events.shift();};
  const choice=(key,label,reason='')=>({id:'winter-night-'+key,label,enabled:!reason,reason});
  const place=(key,x,z,name,reach,hint='')=>({kind:'winter',id:'night-'+key,name,x,z,reach,hint});
  const stops=[
    place('air',451,-101,'Аэрохоккей',1.96,'Встаньте у торца стола. A/D — движение, W/S — вынос биты. Игра до пяти.'),
    place('snake',454,-104.2,'Автомат «Питон»',1.22,'Подойдите к экрану. WASD поворачивает змейку.'),
    place('stage',456,-101.4,'Микрофон на стойке',1.37,'E — петь вместе. Слова на экране.'),
    place('darts',-109.3,66.75,'Дартс · мастерская',.9,'Отметка на полу у западной стены. Нажмите E в момент броска.'),
    place('pins',-121,68,'Пустая тара',1.1,'Боулинг из бутылок. Бросайте в сторону стены.'),
    place('spray',-129.8,66.95,'Мойка высокого давления',1.28,'Струя направлена по взгляду владельца. Подойдите к шлангу.')
  ];
  const counter={x:454,z:-104.8,w:.78,d:.7,top:1.88};
  const airTable={x:451,z:-101,w:1.35,d:2.22,top:.9};
  const cabinet=()=>({body:[55,54,53],food:37,dir:1,next:1,score:0,step:0});
  const match=()=>({red:{x:0,z:.76},blue:{x:0,z:-.76},score:[0,0]});
  function build(s,w){
    s.winterLife.party={tags:[],holes:[],jobs:[],keys:{},pins:0,marker:0};
    w.sites.push(...stops);
    w.boxes.push({...counter},{...airTable},{x:456,z:-102.1,w:.44,d:.44,top:1.45});
    for(const c of s.vehicles){delete c.missingWheel;delete c.bedRide;delete c.partyLift;}
  }
  function canUse(s,id,part){
    const c=vehicle(s,id),k=state(s)?.keys[id];
    if(!c)return '';
    if(s.player.party)return 'Сначала завершите занятие.';
    if(c.bedRide)return 'Сначала выгрузите мотоцикл.';
    if(k?.locked&&s.drive.id!==id&&k.owner!==s.player.id&&part!=='recover')
      return 'Двери заперты. Попросите владельца открыть.';
    if(k?.taken&&!c.ignition&&part==='ignition'&&k.taken!==s.player.id)return 'Ключи у друга. Удерживайте E для возврата.';
    return '';
  }
  function near(s,w,available){
    const g=state(s),p=s.player;if(!g)return;
    if(p.party)return place('playing',p.x,p.z,p.party.name,1);
    if(!available||p.pit||p.townSeat||p.leisureSeat)return;
    for(const t of stops){
      if(dist(p,t)>t.reach)continue;
      if(t.id==='night-darts'&&s.vehicles.some(c=>dist(c,t)<2.1))continue;
      if(t.id==='night-air'&&Math.abs(p.z-t.z)<1.07)continue;
      return t;
    }
    const hole=g.holes.find(h=>dist(p,h)<1.4);
    if(hole&&s.season==='winter')return place('hole',hole.x,hole.z,'Лунка',1.4);
  }
  const standAction=(s,t)=>{
    switch(t.id){
      case 'night-stage':return [choice('karaoke',s.social.singing?'Убрать микрофон':'Караоке · Южный тракт')];
      case 'night-spray':return [choice('spray','Открыть воду на 6 секунд')];
      case 'night-darts':return [choice('dart','Бросить дротик · цельтесь в центр')];
      case 'night-air':return [choice('air','Сыграть до пяти')];
      case 'night-pins':return [choice('roll','Катнуть мяч по бутылкам'),choice('reset','Расставить бутылки')];
      case 'night-snake':return [choice('snake','Играть · WASD')];
      case 'night-hole':return [choice('bite','Опустить снасть',s.inventory.rod?'':'Возьмите удочку')];
      case 'night-playing':{
        const p=s.player.party;
        const out=[choice('end',p.kind==='bed'?'Вылезти из кузова':'Закончить')];
        if(p.kind==='bite')out.unshift(choice('fish','Подсечь'));
        return out;
      }
    }
    return [];
  };
  // Approximate the long ridges of Upland, omitting the fine visual dunes.
  // Exclude the levelled yards, lake basins and railway embankment.
  function descent(w,c){
    const {x,z,heading:h}=c;
    if(Math.max(Math.abs(x),Math.abs(z))<940||Math.abs(z+455)<162&&x<600||
       Math.hypot(x+1570,z+186)<239||Math.hypot(x-1644,z-865)<212||
       Math.hypot(x+404,z-1046)<130||Math.hypot(x+360,z-990)<106||
       Math.hypot(x+1320,z-46)<135||w.lakes.some(l=>((x-l.x)/l.rx)**2+((z-l.z)/l.rz)**2<6))return 0;
    const dx=Math.sin(h),dz=-Math.cos(h);
    const r=.0077*x+.0033*z,q=.0062*z-.0019*x;
    const ridge=5.25*(Math.cos(r)*Math.cos(q)*(.0077*dx+.0033*dz)-Math.sin(r)*Math.sin(q)*(.0062*dz-.0019*dx));
    const fold=1.93*(-Math.sin(.014*z-.0092*x)*(.014*dz-.0092*dx)+.52*Math.cos(.019*x+.018*z)*(.019*dx+.018*dz));
    return -ridge-fold+7.2*Math.sin(.008*x-.006*z)*(.008*dx-.006*dz)-3.6*Math.cos(.013*z+.004*x)*(.013*dz+.004*dx);
  }
  function canCoast(s,c){
    return still(c)&&!c.ignition&&!c.stuck&&!c.missingWheel&&!c.anchor&&!c.tow&&!c.bedRide&&
      !s.vehicles.some(v=>v.tow===c.id||v.bedRide===c.id)&&!s.winterLife.tubes.some(t=>t.car===c.id);
  }
  function coast(s,w,g,players,dt){
    const t=g.coast,c=vehicle(s,t.car);
    let active=c&&canCoast(s,c)&&s.elapsed<t.until&&!players.some(q=>q.drive.id===c.id||q.player.party?.car===c.id);
    if(active){
      t.speed=Math.min(8,t.speed+dt*(9.81*t.dir*descent(w,c)-.16-(c.snowDepth||0)*.59-.017*t.speed*t.speed));
      const d=Math.max(0,dt*t.speed);
      const n=FleetRules.rollStep(s,w,c,dt,t.dir*d);
      t.travel+=n;active=n>.001&&n>d*.9;
    }
    if(!active){
      for(const q of players)tell(q,'Свободный накат · '+t.travel.toFixed(1)+' м');
      delete g.coast;
    }
  }
  function carMenu(s,w,c){
    if(!state(s)||!c||['tractor','sled','bike','moped','quad','camper'].includes(c.model))return [];
    const key=state(s).keys[c.id],out=[],onFoot=!s.drive.id;
    if(onFoot&&(!still(c)||dist(c,s.player)>4.4||!FleetRules.passage(s,w,c,s.player,c)))return [];
    if(c.bedRide)return [];
    if(onFoot&&key?.locked&&key.owner!==s.player.id)return [choice('request','Постучать в окно')];
    const bed=c.model==='gazelle',bike=bed&&s.vehicles.find(v=>v.bedRide===c.id);
    if(onFoot&&bed){
      if(!bike)out.push(choice('bed','Забраться в кузов'));
      out.push(choice(bike?'unload':'load',bike?'Выгрузить мотоцикл':'Погрузить мотоцикл рядом'));
    }
    if(!onFoot&&s.drive.seat==='passenger'&&c.ignition)out.push(choice('stall','Заглушить мотор'));
    if(!onFoot&&s.drive.seat==='driver')out.push(choice('lock',key?.locked?'Отпереть двери':'Запереть двери'));
    if(key?.taken)out.push(choice('return','Вернуть ключи в замок'));
    else if(still(c)&&!c.ignition)out.push(choice('key','Забрать ключи'));
    if(onFoot&&key?.locked&&key.owner===s.player.id)out.push(choice('lock','Отпереть двери'));
    if(!onFoot&&s.drive.seat==='passenger'&&c.windowOpen>.75&&s.season==='winter')
      out.push(choice('snow','Бросить снежок в открытое окно'));
    if(!onFoot)out.push(choice('light','Прикуриватель · прикурить сигарету'));
    if(onFoot&&!state(s).coast&&canCoast(s,c)&&Math.abs(descent(w,c))>.034)
      out.push(choice('coast','Толкнуть пустую машину под горку'));
    if(onFoot&&c.missingWheel)out.push(choice('refit','Поставить колесо',s.inventory.spare?'':'Нужна запаска'));
    if(onFoot&&!c.missingWheel&&!c.ignition)out.push(choice('remove','Снять заднее левое колесо'));
    if(onFoot&&s.season==='winter'&&!c.hood&&!c.ignition){
      out.push(choice('draw','На капоте · '+['улыбка','сердце','стереть','стереть'][c.doodle||0]));
      out.push(choice('sketch','Провести пальцем по снегу · WASD'));
    }
    return out;
  }
  const ice=(s,w)=>s.season==='winter'&&w.lakes.some(l=>((s.player.x-l.x)/l.rx)**2+((s.player.z-l.z)/l.rz)**2<.87);
  function phone(s,w,others,put){
    const g=state(s);if(!g)return;
    const c=vehicle(s),p=s.player;
    if(p.party){put('play-end','Завершить занятие');return;}
    if(!s.drive.id&&!p.leisure&&!p.tube&&!p.bus&&!p.perch&&!p.upstairs&&!p.swimming&&!p.boat&&!p.flat&&!p.relax&&!p.riding&&!s.tennis.active&&!s.bath.seated&&!s.club?.active){
      if(ice(s,w)&&s.inventory.rod)put('play-hole','Ледобур · сделать лунку');
      if(!g.hide&&others.length)put('play-hide','Прятки · я вожу');
      if(g.hide)put('play-show','Прятки · завершить игру');
      if(s.season==='winter'&&!g.route)put('play-gate','Зимняя трасса · поставить ворота');
      if(s.season==='winter'&&g.tags.length>1&&!g.route)put('play-open','Открыть трассу · '+g.tags.length+' ворот');
      if(g.tags.length)put('play-clear','Собрать все ворота');
      if(p.x>99&&p.x<108&&p.z>=-96.45&&p.z<=-91&&s.season==='winter')put('play-plunge','Нырнуть в сугроб');
    }
    if(!c||s.drive.seat!=='driver')return;
    if(g.jobs.some(j=>j.car===c.id)){put('play-stop','Завершить испытание');return;}
    if(c.model==='oka'&&s.season==='winter')put('play-derby','Дерби на Оках · 60 секунд');
    if(g.route&&s.season==='winter')put('play-route','Зимняя трасса · на время');
    put('play-pair','Парный дрифт · 60 секунд');
    put('play-reverse','Задним ходом · 60 метров');
    put('play-park','Параллельная парковка · на точность');
    put('play-jump','Прыжок с трамплина · аэродром');
    if(['tractor','sled','bike','moped','quad','camper','izh'].includes(c.model))return;
    put('play-cake','Доставка торта · до автовокзала');
    put('play-beer','Довезти ящик · до бани');
  }
  function phoneAction(s,w,key,others){
    const p=s.player,g=state(s),c=vehicle(s);
    if(key==='end')return end(s,w);
    if(key==='hide'){g.hide={who:p.id,start:s.elapsed+20,until:s.elapsed+180,found:[]};return ok('Считайте до 20! Метки скрыты. Найдите друзей в радиусе двух метров.');}
    if(key==='show'){delete g.hide;return ok('Прятки завершены.');}
    if(key==='hole'){
      const h=local(p,.74);
      if(!ice(s,w)||g.holes.some(t=>dist(t,h)<2))return no('Выберите другое место на льду.');
      g.holes.push({...h,made:s.elapsed});
      if(g.holes.length>8)g.holes.shift();
      s.gesture={kind:'drill',start:s.elapsed,duration:1.4};return ok('Лунка готова · E опустить снасть');
    }
    if(key==='gate'){
      if(g.tags.length>=16||g.tags.some(t=>dist(t,p)<6))return no('Не больше 16 ворот, расстояние от 6 м.');
      for(const side of [-2.7,2.7]){
        const post=local(p,0,side);
        if(!FleetRules.clear(s,w,post.x,post.z,.16))return no('Стойке мешает препятствие.');
      }
      g.tags.push({x:p.x,z:p.z,heading:p.heading});
      return ok('Ворота '+g.tags.length+' · поставьте следующие через K.');
    }
    if(key==='open'){g.route=true;return ok('Гонщики выбирают трассу по K за рулём.');}
    if(key==='clear'){g.tags=[];g.route=false;return ok('Ворота сняты.');}
    if(key==='plunge'){
      const f=local(p,.82);
      if(!FleetRules.walkable(s,w,f.x,f.z))return no('Для прыжка выберите открытое место.');
      p.party={name:'Сугроб',kind:'plunge',start:s.elapsed,x:p.x,z:p.z,dx:f.x-p.x,dz:f.z-p.z};
      s.bath.wetFeet=8;s.bath.wet=2;return ok('Холодно!');
    }
    if(!c)return no('Сядьте за руль.');
    if(key==='stop'){delete c.partyLift;g.jobs=g.jobs.filter(j=>j.car!==c.id);return ok('Испытание завершено.');}
    if(!still(c)||c.tow||c.missingWheel)return no('Встаньте на ровной площадке без прицепа.');
    const j={car:c.id,id:p.id,kind:key,begin:s.elapsed+2,x:c.x,z:c.z,heading:c.heading,score:0,last:0};
    if(key==='reverse')j.finish=local(c,-60);
    if(key==='park'){
      j.finish=local(c,0,4);
      if(!FleetRules.clear(s,w,j.finish.x,j.finish.z,1.35))return no('Справа нужно место для парковки.');
    }
    if(key==='cake'||key==='beer'){
      j.finish=key==='cake'?{x:340,z:-28}:{x:102,z:-91};
      if(dist(c,j.finish)<90)return no('Отъедьте от точки доставки хотя бы на 90 м.');
      j.score=key==='cake'?100:12;j.last=c.speed;j.turn=c.heading;j.cracks=0;
    }
    if(key==='jump')j.finish={x:297,z:-147};
    if(key==='route')j.finish=g.tags[0];
    if(g.jobs.length>=4)return no('Все заезды заняты.');
    g.jobs.push(j);
    return ok('Старт через две секунды · K отменить');
  }
  function end(s,w){
    const p=s.player,t=p.party,g=state(s);if(!t)return no('Уже завершено.');
    const car=vehicle(s,t.car);
    if(t.kind==='bed'&&car){
      if(!still(car)&&!car.flipped)return no('Попросите водителя остановиться.');
      let door;
      for(const side of [-1.6,1.6,-2.05,2.05]){
        const v=local(car,-1.2,side);
        if(FleetRules.walkable(s,w,v.x,v.z)){door=v;break;}
      }
      if(!door)return no('Здесь тесно. Подгоните машину на открытое место.');
      Object.assign(p,door);
    }
    if(t.kind==='air'&&g.air){
      delete g.air[t.side].who;
      if(!g.air.blue.who&&!g.air.red.who)delete g.air;
    }
    if(t.kind==='snake')delete g.snake;
    p.lift=0;delete p.party;return ok('Готово.');
  }
  function action(s,w,key,others,t){
    const g=state(s),p=s.player;
    if(!g)return no('Занятие недоступно.');
    if(key==='end')return end(s,w);
    if(key==='karaoke')return Outing.action(s,w,'karaoke',others);
    if(key==='spray'){
      if(others.some(q=>q.player.spray>s.elapsed))return no('Шланг уже занят.');
      p.spray=s.elapsed+6;return ok('Вода! Наведите струю на машину или друга.');
    }
    if(key==='air'){
      const a=g.air??=match(),side=p.z>-101?'red':'blue';
      if(a[side].who)return no('Эта сторона занята. Попробуйте с другой стороны.');
      a[side].who=p.id;p.party={name:'Аэрохоккей',kind:'air',side};
      return ok('A/D — в стороны · W/S — удар · E — закончить');
    }
    if(key==='snake'){
      if(g.snake)return no('Автомат занят.');
      g.snake={...cabinet(),who:p.id};p.party={name:'Питон',kind:'snake'};
      return ok('WASD — собирать красные яблоки · E — закончить');
    }
    if(key==='dart'){
      const heading=p.heading,angle=p.lookPitch||0;
      const dx=p.x+111.72;
      if(Math.sin(heading)>-.2)return no('Посмотрите на мишень слева.');
      const len=-dx/Math.sin(heading),h=1.58+Math.tan(angle)*len-.065+Math.sin(s.elapsed*6)*.024;
      const z=p.z-Math.cos(heading)*len,r=Math.hypot(z-66.75,h-1.6);
      if(r<.34)g.dart={z,h};
      const wedges=[20,1,18,4,13,6,10,15,2,17,3,19,7,16,8,11,14,9,12,5];
      const i=(20+Math.round(Math.atan2(z-66.75,h-1.6)*10/Math.PI))%20;
      const score=r<.017?50:r<.04?25:r>.27?0:wedges[i]*(r>.251?2:r>.14&&r<.156?3:1);
      const hand=s.social;hand.darts=(hand.darts||0)+score;hand.dartsN=(hand.dartsN||0)+1;
      const message=(score===50?'Яблочко! ':'')+score+' очков · '+hand.dartsN+'/3 · сумма '+hand.darts;
      if(hand.dartsN===3){for(const q of others)tell(q,p.id+' · дартс за три броска '+hand.darts);hand.darts=hand.dartsN=0;}
      return ok(message);
    }
    if(key==='reset'||key==='roll'){
      if(g.ball)return no('Подождите, пока мяч остановится.');
      if(key==='reset'){g.pins=0;return ok('Десять бутылок на месте.');}
      if(Math.cos(p.heading)<.64)return no('Посмотрите на бутылки.');
      g.ball={x:p.x,z:p.z,vx:Math.sin(p.heading)*8,vz:-Math.cos(p.heading)*8,by:p.id,start:s.elapsed,count:0};
      return ok('Бросок!');
    }
    if(key==='bite'){
      if(!s.inventory.rod||s.season!=='winter')return no('Нужны лёд и удочка.');
      p.party={name:'Зимняя рыбалка',kind:'bite',when:s.elapsed+2.7+Math.abs(Math.sin(s.elapsed)*4)};
      return ok('Следите за кивком. Когда он дёрнется, нажмите E.');
    }
    if(key==='fish'){
      const f=p.party,n=s.elapsed-f.when;
      if(n<0||n>1.3){f.when=s.elapsed+2.72;return ok(n<0?'Рановато…':'Сорвалась! Попробуйте снова.');}
      if(!Things.add(s,'fish'))return no('В сумке нет места.');
      const kg=.17+1.48*(1-Math.abs(n-.65));
      end(s,w);return ok((kg>1.2?'Судак':'Окунь')+' · '+kg.toFixed(2)+' кг');
    }
    const c=vehicle(s,t.id);if(!c)return no('Автомобиль уехал.');
    const k=g.keys[c.id]??={};
    if(key==='request'){
      for(const q of others)if(q.drive.id===c.id)tell(q,p.id+' стучится · откройте двери');
      return ok('Тук-тук!');
    }
    if(key==='lock'){
      if(k.locked)delete k.locked;else k.locked=true;
      k.owner=p.id;return ok(k.locked?'Двери заперты. Изнутри всегда можно выйти.':'Двери открыты.');
    }
    if(key==='stall'){c.ignition=false;c.rpm=0;return ok('Мотор заглушён.');}
    if(key==='key'){k.taken=p.id;return ok('Ключи у вас. Водитель может вернуть их через E.');}
    if(key==='return'){delete k.taken;return ok('Ключи в замке зажигания.');}
    if(key==='coast'){
      if(others.some(q=>q.drive.id===c.id||q.player.party?.car===c.id))return no('Попросите всех выйти.');
      const dir=Math.sign(descent(w,c));
      const along=(p.x-c.x)*Math.sin(c.heading)-(p.z-c.z)*Math.cos(c.heading);
      if(along*dir>-.29*FleetRules.specs(c).d)return no(dir>0?'Толкайте за задний бампер.':'Толкайте спереди.');
      g.coast={car:c.id,dir,travel:0,speed:.88,until:s.elapsed+12};
      return ok('Поехали! Максимум 12 секунд.');
    }
    if(key==='remove'){
      if(c.tow||c.towReady||c.anchor||s.vehicles.some(v=>v.tow===c.id)||!Things.add(s,'spare'))return no('Снимите трос и освободите место.');
      c.missingWheel=true;return ok('Левое заднее колесо в рюкзаке.');
    }
    if(key==='refit'){
      if(!Things.consume(s,'spare'))return no('Нет запаски.');
      delete c.missingWheel;return ok('Колесо вернулось на место.');
    }
    if(key==='draw'){
      c.doodle=c.doodle>=2?0:(c.doodle||0)+1;delete c.sketch;
      return ok(c.doodle?'Готово! На капоте остался рисунок.':'Снег разгладили.');
    }
    if(key==='sketch'){
      if(others.some(q=>q.player.party?.car===c.id))return no('Подождите, пока друг закончит.');
      c.doodle=3;c.sketch=[{x:0,z:0}];c.lineId=++g.marker;
      p.party={name:'Рисунок на капоте',kind:'sketch',car:c.id,x:0,z:0};
      return ok('WASD — рисовать по снегу в направлении взгляда. E — готово.');
    }
    if(key==='snow'){
      if(s.winterLife.snowballs.length>=12)return no('Слишком много снежков.');
      const side=['skyline','mark2','chaser'].includes(c.model)?-1:1;
      const pos=local(c,.19,side*1.52);
      const dx=Math.cos(c.heading)*side,dz=Math.sin(c.heading)*side;
      s.winterLife.snowballs.push({...pos,h:1.26,vx:13*dx+c.speed*Math.sin(c.heading),vz:13*dz-c.speed*Math.cos(c.heading),vh:3,by:p.id});
      return ok('Снежок брошен.');
    }
    if(key==='light')return c.battery<=0?no('Сел аккумулятор.'):Things.lightFrom(s);
    if(key==='bed'){
      const slots=others.map(q=>q.player.party).filter(u=>u?.kind==='bed'&&u.car===c.id).map(u=>u.side);
      const side=[-.56,.56,0].find(v=>!slots.includes(v));
      if(side===undefined)return no('В кузове нет места.');
      p.party={name:'Кузов Газели',kind:'bed',car:c.id,side};
      return ok('E — слезть на остановке');
    }
    if(key==='load'){
      if(others.some(q=>q.player.party?.car===c.id))return no('Сначала освободите кузов.');
      const bike=s.vehicles.find(v=>['izh','moped','bike'].includes(v.model)&&!v.bedRide&&dist(c,v)<7.5&&still(v)&&
        !v.tow&&!s.vehicles.some(a=>a.tow===v.id)&&!others.some(q=>q.drive.id===v.id)&&FleetRules.passage(s,w,v,s.player,v));
      if(!bike)return no('Поставьте свободный мотоцикл рядом с Газелью.');
      bike.ignition=false;bike.bedRide=c.id;
      Object.assign(bike,local(c,-1.02),{heading:c.heading});return ok('Мотоцикл закреплён в кузове.');
    }
    if(key==='unload'){
      const bike=s.vehicles.find(v=>v.bedRide===c.id),v=local(c,-4.45);
      if(!bike||!FleetRules.clear(s,w,v.x,v.z,1.2))return no('Освободите место за кузовом.');
      Object.assign(bike,v,{heading:c.heading});delete bike.bedRide;return ok('Мотоцикл стоит за машиной.');
    }
    return no('Действие недоступно.');
  }
  function stepPlayer(s,w,input,dt){
    const p=s.player,t=p.party,g=state(s);if(!t||!g)return false;
    p.moving=p.sprinting=false;
    const u=clip(input.strafe||0,1),v=clip(input.forward||0,1);
    if(Number.isFinite(input.yaw))p.heading=input.yaw;
    if(t.kind==='air'&&g.air){
      const bat=g.air[t.side],side=t.side==='red'?1:-1;
      bat.x=clip(bat.x+side*u*2*dt,.526);bat.z=side*(.6+clip(side*bat.z-.6-v*2.35*dt,.34));
    }else if(t.kind==='snake'&&g.snake){
      const game=g.snake,k=u?Math.sign(u):v?-12*Math.sign(v):0;
      if(k&&k!==-game.dir)game.next=k;
    }else if(t.kind==='sketch'){
      const c=vehicle(s,t.car);
      if(!still(c)||!c.sketch||c.hood||c.ignition||dist(c,p)>4.4||s.season!=='winter'){end(s,w);return true;}
      const path=c.sketch,last=path[path.length-1];
      if(path.length<72&&(u||v)){
        const angle=p.heading-c.heading,y=Math.sin(angle),x=Math.cos(angle);
        t.x=clip(t.x+dt*.28*(u*x+v*y),.47);
        t.z=clip(t.z+dt*.28*(u*y-v*x),.212);
        if(dist(last,t)>.025){
          path.push({x:Math.round(t.x*1000)/1000,z:Math.round(t.z*1000)/1000});
          c.lineId=++g.marker;
        }
      }
    }else if(t.kind==='plunge'){
      const f=Math.min(1,(s.elapsed-t.start)*1.6);
      Object.assign(p,{x:t.x+t.dx*f,z:t.z+t.dz*f,lift:2.1*f*(1-f)-.46*f*f});
      if(f>=1){p.emote='slip';p.emoteEnd=s.elapsed+1.2;s.gesture={kind:'slip',start:s.elapsed,duration:1.2};end(s,w);}
    }else if(t.kind==='bite'){
      if(s.season!=='winter')end(s,w);
      else if(s.elapsed>t.when+1.3)t.when=s.elapsed+3;
    }
    return true;
  }
  function slide(a,dt){
    const b=a.ball??={x:0,z:0,vx:0,vz:1.19};
    if(a.wait>0){a.wait-=dt;return;}
    for(const [bat,sign] of [[a.red,1],[a.blue,-1]]){
      if(!bat.who){
        bat.x+=clip(b.x-bat.x,.93*dt);
        bat.z=sign*(.75+clip(sign*b.z-.7,.15));
      }
      const dx=b.x-bat.x,dz=b.z-bat.z,d=Math.hypot(dx,dz)||.001;
      if(d<.145){
        const speed=Math.max(1.33,Math.min(3.2,Math.hypot(b.vx,b.vz)*1.08));
        b.x=bat.x+dx/d*.148;b.z=bat.z+dz/d*.148;
        b.vx=speed*clip(dx/d,.91);b.vz=Math.sign(dz||-sign)*Math.sqrt(speed*speed-b.vx*b.vx);
      }
    }
    b.x+=b.vx*dt;b.z+=b.vz*dt;
    if(Math.abs(b.x)>.578){b.x=clip(b.x,.578);b.vx*=-1;}
    if(Math.abs(b.z)>1.018){
      if(Math.abs(b.x)<.221){
        const sign=Math.sign(b.z),goal=sign>0?1:0;
        a.score[goal]++;a.wait=1.04;
        Object.assign(b,{x:0,z:0,vx:.18*sign,vz:1.12*sign});
      }else{b.z=clip(b.z,1.018);b.vz*=-1;}
    }
  }
  function arcades(s,w,g,players,dt){
    const a=g.air;
    if(a){
      slide(a,dt);
      if(Math.max(...a.score)>=5){
        for(const q of players)if(q.player.party?.kind==='air'){
          tell(q,'Аэрохоккей · '+a.score.join(' — '));end(q,w);
        }
      }
    }
    const n=g.snake;
    if(n&&(n.step-=dt)<=0){
      const head=n.body[0],x=head%12,newHead=head+n.next;
      if(newHead<0||newHead>=108||x===0&&n.next===-1||x===11&&n.next===1||n.body.slice(0,-1).includes(newHead)){
        const q=players.find(q=>q.player.id===n.who);
        if(q){tell(q,'Питон · '+n.score+' яблок');end(q,w);}else delete g.snake;
      }else{
        n.dir=n.next;n.step=Math.max(.105,.32-.012*n.score);n.body.unshift(newHead);
        if(newHead===n.food&&n.body.length<70){
          n.score++;do{n.food=(n.food+29)%108;}while(n.body.includes(n.food));
        }else n.body.pop();
      }
    }
    const b=g.ball;
    if(!b)return;
    b.x+=b.vx*dt;b.z+=b.vz*dt;
    for(let i=0,k=0;i<4;i++)for(let j=0;j<=i;j++,k++){
      if(g.pins&(1<<k))continue;
      const x=-121+(j-i*.5)*.255,z=62.7-i*.23;
      if(Math.hypot(b.x-x,b.z-z)<.198){
        g.pins|=1<<k;b.count++;b.vx+=(b.x-x)*1.83;
        if(Math.abs(b.x-x)<.095&&i<3){
          for(let index of [k+i+1,k+i+2])if(!(g.pins&(1<<index))){g.pins|=1<<index;b.count++;}
        }
      }
    }
    if(b.z<61||s.elapsed-b.start>1.5){
      const q=players.find(q=>q.player.id===b.by);
      if(q)tell(q,'За бросок · '+b.count+' из 10');
      delete g.ball;
    }
  }
  // Drive tests only read the resolved host pose, after contact and tyre forces.
  function trials(s,g,players,dt){
    g.jobs=g.jobs.filter(j=>{
      const c=vehicle(s,j.car),q=players.find(a=>a.player.id===j.id&&a.drive.id===j.car&&a.drive.seat==='driver');
      const finish=line=>{
        if(c)delete c.partyLift;
        for(const who of players)tell(who,j.id+' · '+line);
        return false;
      };
      if(!q||!c||c.flipped)return finish('Сход с дистанции');
      if(j.kind==='cake'||j.kind==='beer'){
        j.east=c.x;j.south=c.z;
        j.roof=players.some(a=>a.drive.id===j.car&&a.drive.seat==='passenger');
      }
      const time=s.elapsed-j.begin;
      if(time<0)return dist(c,j)>2?finish('Фальстарт'):true;
      const at=j.finish?dist(c,j.finish):Infinity;
      if(j.kind==='reverse'){
        if(c.speed>1.3)return finish('Нужно задним ходом');
        if(at<4)return finish('Задним ходом за '+time.toFixed(2)+' с');
      }else if(j.kind==='park'){
        const error=Math.abs(Math.sin(c.heading-j.heading));
        j.hold=at<.46&&error<.184&&still(c)?(j.hold||0)+dt:0;
        if(j.hold>1.2)return finish('Парковка '+Math.round(100-75*at-120*error)+' очков · '+time.toFixed(2)+' с');
      }else if(j.kind==='derby'){
        if(s.season!=='winter')return finish('Нужен снег');
        for(const other of players)if(other!==q&&other.drive.id&&other.drive.seat==='driver'){
          const foe=vehicle(s,other.drive.id);
          if(foe?.model!=='oka'||foe===c||dist(c,foe)>3.72||time<j.last+.9)continue;
          const relative=(c.speed-foe.speed*Math.cos(foe.heading-c.heading));
          const face=(foe.x-c.x)*Math.sin(c.heading)-(foe.z-c.z)*Math.cos(c.heading);
          if(relative>1.8&&face>.4){j.score+=Math.min(25,Math.round(relative*2));j.last=time;}
        }
        if(time>=60)return finish('Дерби · '+j.score+' очков');
      }else if(j.kind==='pair'){
        const buddy=players.find(r=>{
          if(r===q||r.drive.seat!=='driver'||!r.drive.id||r.drive.id===j.car)return false;
          const b=vehicle(s,r.drive.id);
          return b&&dist(c,b)<12&&Math.abs(b.speed)>4&&Math.abs(c.speed)>4&&Math.abs(c.slip)>1.45&&b.slip*c.slip>2.8&&Math.cos(b.heading-c.heading)>.78;
        });
        if(buddy)j.score+=dt*(14-dist(c,vehicle(s,buddy.drive.id)))*Math.min(6,Math.abs(c.slip));
        if(time>=60)return finish('Парный занос · '+Math.round(j.score)+' очков');
      }else if(j.kind==='cake'||j.kind==='beer'){
        const shock=Math.hypot((c.speed-j.last)/dt,c.speed*Math.sin(c.heading-j.turn)/dt);
        if(shock>7)j.cracks+=Math.min(38,shock-7)*dt;
        j.last=c.speed;j.turn=c.heading;
        j.score=j.kind==='cake'?Math.max(0,100-Math.floor(j.cracks*2)):Math.max(0,12-Math.floor(j.cracks/3.2));
        if(at<14&&still(c))return finish(j.kind==='cake'?'Торт цел на '+j.score+'%':'Уцелело '+j.score+' из 12');
      }else if(j.kind==='route'){
        if(!g.route||s.season!=='winter')return finish('Трасса закрыта');
        const gate=j.finish;
        const along=(c.x-gate.x)*Math.sin(gate.heading)-(c.z-gate.z)*Math.cos(gate.heading);
        if(at<3.12&&j.prev<=0&&along>0){
          if(++j.score===g.tags.length)return finish('Зимняя трасса · '+time.toFixed(2)+' с');
          j.finish=g.tags[j.score];delete j.prev;
        }else j.prev=along;
      }else if(j.kind==='jump'){
        const lane=Math.abs(c.z+147)<2.05;
        if(j.launch===undefined&&lane&&c.x>=291&&c.x<297)c.partyLift=(c.x-291)*.18;
        else if(j.launch===undefined&&lane&&c.x>=297&&c.x<298&&c.partyLift>.8){
          j.launch=time;j.vy=Math.min(6.3,Math.max(0,c.speed*.18));j.sx=c.x;j.sz=c.z;
        }else if(j.launch===undefined)delete c.partyLift;
        if(j.launch!==undefined){
          const elapsed=time-j.launch;
          c.partyLift=1.08+elapsed*(j.vy-4.905*elapsed);
          if(c.partyLift<=0)return finish('Прыжок · '+Math.hypot(c.x-j.sx,c.z-j.sz).toFixed(2)+' м');
        }
      }
      return time>600?finish('Время вышло'):true;
    });
  }
  function tick(s,w,dt,players){
    const g=state(s);if(!g)return;
    for(const q of players){
      const p=q.player;
      if(p.party?.kind==='bed'){
        const c=vehicle(q,p.party.car);
        if(!c||c.flipped){end(q,w);continue;}
        Object.assign(p,local(c,-1.02,p.party.side),{lift:.94+(c.partyLift||0)});
      }
      if(p.spray){
        if(p.spray<s.elapsed||q.drive.id||dist(p,stops[5])>4.5)delete p.spray;
        else {
          const along=Math.sin(p.heading),back=Math.cos(p.heading);
          const reaches=(t,radius)=>{
            const dx=t.x-p.x,dz=t.z-p.z,forward=dx*along-dz*back;
            return forward>0&&forward<5&&Math.abs(dx*back+dz*along)<radius;
          };
          for(const car of s.vehicles)if(reaches(car,.94)&&FleetRules.passage(s,w,car,p,car)){
            car.wetBody=1;car.mud=Math.max(0,car.mud-.32*dt);
            delete car.doodle;delete car.sketch;
          }
          for(const friend of players){
            const f=friend.player;
            if(friend===q||friend.drive.id||!reaches(f,.42)||!FleetRules.passage(s,w,{},p,f))continue;
            friend.bath.wet=2;friend.bath.wetFeet=8;
          }
        }
      }
    }
    for(const b of s.vehicles)if(b.bedRide){
      const c=vehicle(s,b.bedRide);
      if(c)Object.assign(b,local(c,-1.02),{heading:c.heading});
      else delete b.bedRide;
    }
    if(g.hide){
      const h=g.hide,seeker=players.find(q=>q.player.id===h.who);
      if(seeker&&s.elapsed>=h.start)for(const q of players){
        if(q===seeker||h.found.includes(q.player.id)||dist(q.player,seeker.player)>2)continue;
        if(!FleetRules.passage(s,w,{id:q.drive.id},seeker.player,q.player))continue;
        h.found.push(q.player.id);tell(q,'Вас нашли!');tell(seeker,'Нашли '+q.player.id);
      }
      if(!seeker||s.elapsed>=h.until||h.found.length>=players.length-1){
        for(const q of players)tell(q,'Прятки · найдено '+h.found.length);
        delete g.hide;
      }
    }
    if(g.coast)coast(s,w,g,players,dt);
    if(g.jobs.length)trials(s,g,players,dt);
    if(g.air||g.snake||g.ball)arcades(s,w,g,players,dt);
    if(s.season!=='winter'&&(g.tags.length||g.holes.length)){g.holes=[];g.tags=[];g.route=false;}
  }
  function leave(s){
    const g=state(s);if(!g)return;
    const id=s.player.id;
    if(s.player.party&&s.player.party.kind!=='bed')end(s);
    for(const [key,value] of Object.entries(g.keys))
      if(value.owner===id||value.taken===id)delete g.keys[key];
  }
  function hint(s,output){
    const g=state(s),p=s.player;if(!g)return '';
    if(g.hide)output.partyHidden=true;
    const t=p.party;
    if(t){
      if(t.kind==='sketch')return (vehicle(s,t.car)?.sketch?.length>=72?'Линия закончилась':'WASD · рисовать')+'   ·   E готово';
      if(t.kind==='bite')return s.elapsed>=t.when?'КЛЮЁТ!   ·   E подсечь':'Ожидание у лунки   ·   удерж. E выйти';
      if(t.kind==='air'&&g.air)return 'A/D · W/S    '+(t.side==='red'?'Красные ':'Синие ')+(t.side==='red'?g.air.score:[g.air.score[1],g.air.score[0]]).join(' — ')+'    E выйти';
      if(t.kind==='snake'&&g.snake)return 'WASD    ·    яблок '+g.snake.score+'    ·    E выйти';
      if(t.kind==='bed')return 'Кузов Газели   ·   E слезть на остановке';
    }
    const j=g.jobs.find(a=>a.id===p.id);
    if(j){
      const time=s.elapsed-j.begin;
      if(time<0)return 'На старт!   '+Math.ceil(-time);
      if(j.kind==='pair'||j.kind==='derby')return (j.kind==='pair'?'Парный дрифт':'Дерби')+'   ·   '+Math.round(j.score)+' очков   ·   '+Math.ceil(60-time)+' с';
      const target=j.finish;
      if(!target)return '';
      let title='Задний ход';
      if(j.kind==='jump')title='Аэродром · на восток';
      if(j.kind==='cake')title='Автовокзал · торт '+j.score+'%';
      if(j.kind==='beer')title='Баня · целых '+j.score+'/12';
      if(j.kind==='route')title='Ворота '+(j.score+1)+'/'+g.tags.length;
      if(j.kind==='park')title='Остановитесь в разметке';
      const az=Math.atan2(target.x-p.x,p.z-target.z)-p.heading;
      const arrow=['↑','↗','→','↘','↓','↙','←','↖'][(Math.round(4*az/Math.PI)%8+8)%8];
      return title+'   '+arrow+' '+Math.round(dist(p,target))+' м    '+time.toFixed(1)+' с';
    }
    if(g.hide)return (g.hide.who===p.id?'Вы водите':'Прячьтесь')+'   ·   '+(s.elapsed<g.hide.start?'до начала '+Math.ceil(g.hide.start-s.elapsed):
      'найдено '+g.hide.found.length+'   ·   '+Math.ceil(g.hide.until-s.elapsed)+' с');
    return '';
  }
  globalThis.Party={build,near,standAction,action,canUse,carMenu,phone,phoneAction,stepPlayer,tick,hint,leave};
})();
