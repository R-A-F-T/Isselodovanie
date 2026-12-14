// Shared leisure activities. Peer identities and points are assigned by the host.
(() => {
  'use strict';
  const ok=message=>({ok:true,message}), no=message=>({ok:false,message});
  const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
  const things=(name,description)=>({name,description,usable:false});
  // Fictional arcade items only. Coupons are interchangeable game tokens.
  const items={
    coupon:things('Жетон следопыта','В лавке жетоны выдают бесплатно.'),
    field_bow:things('Лук «Зарница»','Игра на лесной тропе. ПКМ — видоискатель.'),
    field_tool:things('Ружьё «Север»','Игровой предмет из лавки «Следопыт».'),
    field_zoom:things('«Север» с оптикой','Оптика с четырёхкратным приближением.'),
    camera:things('Фотоаппарат','N — кадр в альбом, Y — селфи, ПКМ — приближение.'),
    speaker:things('Колонка «Волна»','Звук включается в телефоне. Можно оставить на столе.'),
    trophy:things('Значок следопыта','Сувенир приключения.'),
  };
  const recipes=[
    {item:'field_bow',ingredients:[{item:'coupon',count:2}]},
    {item:'field_zoom',ingredients:[{item:'field_tool',count:1},{item:'coupon',count:1}]},
    {item:'trophy',ingredients:[{item:'antler',count:1},{item:'fur',count:1}]}
  ];
  const stock=['field_tool','coupon','field_bow','camera','speaker'];
  const shop=()=>stock.map(key=>({id:'gear-'+key,label:'Взять · '+items[key].name,enabled:true,reason:''}));
  function collect(s,id){
    const key=id.slice(5);
    if(!stock.includes(key)||!Things.add(s,key))return no('Не удалось взять предмет.');
    Things.item(s,null,'hold',key);
    return ok(items[key].name+' · в руке');
  }
  function notify(s,message){
    s.events.push(message);if(s.events.length>12)s.events.shift();
  }
  function init(s){
    s.social={drift:0,combo:0,streak:0,record:0,follow:'',carry:'',call:'',ring:'',offer:'',until:0};
  }
  function world(s,w){
    init(s);
    w.outing={start:null,finish:null,marks:[],ranking:[],speakers:[]};
  }
  const outdoors=q=>!q.player.party&&!q.drive.id&&!q.tennis.active&&!q.bath.seated&&!q.fishing?.active&&
    !q.player.tube&&!q.player.flat&&!q.player.bus&&!q.player.leisure&&!q.player.perch&&!q.player.onLake&&!q.club?.active&&
    !q.player.boat&&!q.player.transit&&!q.player.relax&&!q.player.upstairs&&!q.player.swimming;
  const gestures={wave:'Помахать',point:'Показать рукой',dance:'Станцевать',clap:'Похлопать',cheers:'Поднять тост',slip:'Шлёпнуться'};
  const byId=(people,id)=>people.find(p=>p.player.id===id);
  function dismount(s,w){
    const c=s.social,p=s.player,spot=c.sit;
    if(!spot)return false;
    const valid=(x,z)=>FleetRules.walkable(s,w,x,z);
    if(valid(spot.x,spot.z))Object.assign(p,{x:spot.x,z:spot.z});
    else{
      let found=false;
      for(let j=0;j<64;j++){
        const a=j*Math.PI/8,rad=1.5+Math.floor(j/16)*.8;
        const x=p.x+Math.cos(a)*rad,z=p.z+Math.sin(a)*rad;
        if(valid(x,z)){Object.assign(p,{x,z});found=true;break;}
      }
      if(!found)return false;
    }
    p.lift=0;p.perch='';delete c.sit;return true;
  }
  function perched(s,w){
    const seat=s.social?.sit;
    if(!seat)return false;
    const car=s.vehicles.find(v=>v.id===seat.car);
    if(!car||Math.abs(car.speed)>.15||dist(car,seat.anchor)>.15||s.drive.id){
      dismount(s,w);return false;
    }
    s.player.moving=s.player.sprinting=false;
    return true;
  }
  const carSeat=s=>s.vehicles.filter(v=>!['bike','quad','sled','moped','camper','tractor'].includes(v.model)&&Math.abs(v.speed)<.15&&
    dist(s.player,v)<3.35).sort((a,b)=>dist(s.player,a)-dist(s.player,b))[0];
  const canToast=s=>s.hand?.open&&s.hand.left>0&&!!Life.items[s.held]?.alcohol;
  const needsLight=s=>!s.smoke.lit&&['cigarette','cigarettes'].includes(s.held);
  const partner=(s,others,pred)=>others.filter(q=>outdoors(q)&&dist(s.player,q.player)<2.05&&pred(q))
    .sort((a,b)=>dist(s.player,a.player)-dist(s.player,b.player))[0];
  function sitOn(s,w,id,others){
    if(id==='stand')return dismount(s,w)?ok('На земле.'):no('Освободите место рядом с машиной.');
    const car=carSeat(s);
    if(!car||!outdoors(s)||s.social.carry||s.social.follow)return no('Нужна стоящая машина рядом.');
    if(others.some(q=>q.social?.sit?.car===car.id&&q.player.perch===id))return no('Место занято.');
    const p=s.player,hood=id==='hood',ahead=hood?1.52:-.24;
    s.social.sit={x:p.x,z:p.z,anchor:{x:car.x,z:car.z},car:car.id};
    const high=['niva','uaz','wagon','van'].includes(car.model);
    Object.assign(p,{x:car.x+Math.sin(car.heading)*ahead,z:car.z-Math.cos(car.heading)*ahead,
        perch:id,heading:car.heading,lift:(hood?.84:1.43)+(high?.24:0)-.46,moving:false,sprinting:false});
    return ok('E — слезть с машины.');
  }

  function phone(s,w,others){
    const rows=[],put=(id,label,enabled=true)=>rows.push({id,label,enabled});
    const ctx=s.social,r=w.outing;
    globalThis.Party?.phone(s,w,others,put);
    const sub=['День '+s.day,Life.weatherNames[s.weather],'В сети '+(others.length+1)];
    if(others.length)put('sos',s.player.sos>s.elapsed?'Отменить вызов SOS':'Я застрял · отправить SOS');
    else if(s.drive.id&&s.drive.seat==='driver')put('truck','Вызвать эвакуатор · на дорогу');
    if(s.season==='winter'&&outdoors(s)&&!s.drive.id){
      put('snowball','Слепить снежок');
      put('sculpt-man','Слепить снеговика');
      put('sculpt-wall','Крепость · поставить стенку');
      if(s.winterLife?.figures?.some(q=>!q.hit&&Math.hypot(q.x-s.player.x,q.z-s.player.z)<3))
        put('sculpt-remove','Разобрать постройку');
    }
    put('vhs',s.vhs?'Убрать видеокамеру':'Видеокамера · MiniDV');
    if(s.drive.id)put('walkie',s.walkie?'Выключить рацию':'Включить рацию · U');
    if(s.player.perch)put('stand','Слезть с машины');
    if(outdoors(s)&&!ctx.follow&&!ctx.carry){
      if(globalThis.Leisure)put('camp','Пикник · установить лагерь');
      if(carSeat(s)){put('hood','Сесть на капот');put('roof','Залезть на крышу');}
      if(canToast(s)&&partner(s,others,canToast))put('clink','Чокнуться с другом');
      if(needsLight(s)&&partner(s,others,q=>q.inventory.lighter||q.smoke.lit))put('light','Прикурить у друга');
    }
    if(ctx.call)put('hang','Закончить звонок');
    else if(ctx.ring)put('answer','Принять звонок');
    else for(const q of others)put('call-'+q.player.id,'Позвонить · '+q.player.id+'   '+Math.round(dist(q.player,s.player))+' м');
    if(ctx.offer&&ctx.until>s.elapsed)put('accept','Залезть на плечи');
    if(ctx.carry||ctx.follow)put('down','Спуститься на землю');
    if(!s.drive.id&&others.length&&outdoors(s)){
      put('lift','Предложить прокатить на плечах');
      put('splash','Облить из ведра во дворе бани');
      put('nudge','Подтолкнуть в воду у бортика');
    }
    const uid=s.hand?.item==='speaker'?s.hand.uid:'';
    put('karaoke',ctx.singing?'Закончить караоке':'Караоке · Южный тракт');
    if(uid)put('speaker',r.speakers.includes(uid)?'Выключить колонку':'Включить колонку');
    put('start','Отметить старт заезда здесь');
    if(r.start)put('finish','Назначить финиш здесь',dist(s.player,r.start)>50);
    if(r.finish)put('join',ctx.racing?'Отменить заезд':'На старт · '+Math.round(dist(s.player,r.start))+' м',!!ctx.racing||!!s.drive.id);
    if(ctx.racing)sub.push('До финиша '+Math.round(dist(s.player,r.finish))+' м');
    if(r.ranking.length)sub.push('Лидер '+r.ranking[0].who+' · '+r.ranking[0].time.toFixed(2)+' c');
    sub.push('Дрифт '+Math.round(ctx.drift)+' · рекорд '+Math.round(ctx.record));
    if(!s.drive.id)for(const [id,label] of Object.entries(gestures))put(id,label);
    return {title:'Уралсвязь',sub:sub.join('  ·  '),rows};
  }
  function hang(s,people){
    for(const p of people){
      if(p.social.call===s.player.id)p.social.call='';
      if(p.social.ring===s.player.id)p.social.ring='';
    }
    s.social.call=s.social.ring='';
  }
  function down(s,others,w){
    const c=s.social,q=byId(others,c.follow||c.carry);
    const top=c.follow?s:q;
    if(top){
      top.player.lift=0;top.player.riding=false;
      const base=top===s?q:s;
      if(base&&dist(top.player,base.player)<.65){
        // Release to the nearest unoccupied spot, even when the carrier leaves.
        for(let i=0;i<48;i++){
          const a=i*Math.PI/6,range=.86+Math.floor(i/12)*.48;
          const x=base.player.x+Math.cos(a)*range,z=base.player.z+Math.sin(a)*range;
          if(FleetRules.walkable(top,w,x,z)){Object.assign(top.player,{x,z});break;}
        }
      }
    }
    c.follow=c.carry='';
    if(q)q.social.follow=q.social.carry='';
  }
  function leave(s,others,w){
    globalThis.Party?.leave(s);
    hang(s,others);down(s,others,w);
    for(const q of others)if(q.social.offer===s.player.id)q.social.offer='';
  }
  function action(s,w,id,others){
    const c=s.social,p=s.player,r=w.outing;
    if(id==='photo'){
      if((c.nextPhoto||0)>s.elapsed||!outdoors(s))return no('Подождите немного.');
      c.nextPhoto=s.elapsed+5;
      for(const q of others)notify(q,'Общее фото через 5 секунд · '+p.id);
      return ok('Все в кадр!');
    }
    if(!phone(s,w,others).rows.some(row=>row.id===id&&row.enabled))return no('Действие недоступно.');
    if(id.startsWith('play-'))return Party.phoneAction(s,w,id.slice(5),others);
    if(id==='truck'||id==='sos')return Rescue.servicePhone(s,w,id,others);
    if(id==='vhs'){s.vhs=!s.vhs;return ok(s.vhs?'MiniDV · N для снимка':'Камера убрана.');}
    if(id.startsWith('sculpt-'))return Rescue.sculpt(s,w,id.slice(7),others);
    if(id==='snowball')return WinterLife.pack(s);
    if(id==='walkie'){s.walkie=!s.walkie;return ok(s.walkie?'Рация · удерживайте U для связи':'Рация выключена.');}
    if(id==='camp')return Leisure.interact(s,w,'le-camp',others);
    if(id==='hood'||id==='roof'||id==='stand')return sitOn(s,w,id,others);
    if(id==='clink'||id==='light'){
      if((c.together||0)>s.elapsed)return no('Секунду…');
      const friend=partner(s,others,id==='clink'?canToast:q=>q.inventory.lighter||q.smoke.lit);
      if(!friend)return no('Подойдите к другу поближе.');
      if(id==='light'){
        const res=Things.lightFrom(s);
        if(res.ok)notify(friend,p.id+' прикурил у вас');
        return res;
      }
      for(const who of [s,friend]){
        who.gesture={kind:'cheers',start:s.elapsed,duration:1.75};
        who.social.together=s.elapsed+1.75;
        who.player.emote='cheers';who.player.emoteEnd=s.elapsed+1.75;
      }
      notify(friend,p.id+' · Будем!');return ok('Дзынь!');
    }
    if(id.startsWith('call-')){
      const q=byId(others,id.slice(5));
      if(!q||q.social.call||q.social.ring)return no('Номер занят.');
      hang(s,others);
      q.social.ring=p.id;q.social.ringUntil=s.elapsed+18;
      notify(q,'Звонок от '+p.id+' · K — телефон');return ok('Вызов отправлен.');
    }
    if(id==='hang'){hang(s,others);return ok('Звонок завершён.');}
    if(id==='answer'){
      const q=byId(others,c.ring);c.ring='';
      if(!q||q.social.call||s.elapsed>c.ringUntil)return no('Пропущенный звонок.');
      hang(q,[s,...others]);
      c.call=q.player.id;q.social.call=p.id;
      notify(q,'Связь установлена · U — говорить');return ok('Разговор · удерживайте U');
    }
    if(id==='karaoke'){
      c.singing=!c.singing;
      return ok(c.singing?'Южный тракт · пойте вместе, U для голоса':'Караоке выключено');
    }
    if(id==='speaker'){
      const u=s.hand.uid;
      if(r.speakers.includes(u))r.speakers=r.speakers.filter(x=>x!==u);
      else r.speakers=[...r.speakers.slice(-7),u];
      return ok(r.speakers.includes(u)?'Колонка играет':'Колонка выключена');
    }
    if(id==='start'||id==='finish'){
      if([s,...others].some(q=>q.social.racing))return no('Уже идёт заезд.');
      r[id]={x:p.x,z:p.z};if(id==='start')r.finish=null;r.ranking=[];
      return ok(id==='start'?'Старт отмечен. Укажите финиш дальше 50 м.':'Финиш отмечен. Вернитесь на старт.');
    }
    if(id==='join'){
      if(c.racing){c.racing=false;return ok('Заезд отменён.');}
      if(s.drive.seat!=='driver'||dist(p,r.start)>8)return no('Встаньте на старт за рулём.');
      c.racing=true;c.launched=false;return ok('Старт по пересечению отметки · поехали!');
    }
    if(Object.hasOwn(gestures,id)){
      if(!outdoors(s))return no('Сначала освободитесь.');
      s.gesture={kind:id,start:s.elapsed,duration:id==='dance'?5:2.1};
      p.emote=id;p.emoteEnd=s.elapsed+s.gesture.duration;
      return ok(gestures[id]);
    }
    if(id==='down'){down(s,others,w);return ok('Снова на земле.');}
    const q=id==='accept'?byId(others,c.offer):others.filter(outdoors).sort((a,b)=>dist(p,a.player)-dist(p,b.player))[0];
    if(!q||!outdoors(q)||!outdoors(s)||dist(p,q.player)>2.7)return no('Подойдите к другу поближе.');
    if(id==='lift'||id==='accept'){
      if([s,q].some(o=>o.social.carry||o.social.follow))return no('Уже занято.');
      if(id==='accept'){
        c.follow=q.player.id;c.offer='';q.social.carry=p.id;return ok('K — спуститься.');
      }
      q.social.offer=p.id;q.social.until=s.elapsed+10;notify(q,'Вас зовут на плечи · K — принять');
      return ok('Друг может принять приглашение.');
    }
    if(id==='splash'){
      if(dist(p,{x:103,z:-99})>14)return no('Ведро осталось во дворе бани.');
      q.bath.wet=2;q.bath.wetFeet=8;notify(q,'Вас облили из ведра!');return ok('Окатили друга водой!');
    }
    if(id==='nudge'){
      if(q.player.z> -96.8||q.player.z< -108.4||Math.min(Math.abs(q.player.x-105.5),Math.abs(q.player.x-110.5))>1.1)return no('Друг далеко от края бассейна.');
      q.player.x=q.player.x<108?106.7:109.3;q.player.swimming=true;
      q.bath.wet=2;q.bath.wetFeet=8;s.estate.splash=s.elapsed;s.estate.splashX=q.player.x;s.estate.splashZ=q.player.z;return ok('Плюх!');
    }
    return no('Недоступно.');
  }
  function tick(s,w,dt,players){
    const r=w.outing;
    for(const q of players){
      const c=q.social,p=q.player;
      if(!c)continue;
      if(c.ring&&s.elapsed>c.ringUntil)c.ring='';
      if(p.emote&&s.elapsed>=p.emoteEnd)p.emote='';
      if(c.follow){
        const owner=byId(players,c.follow);
        if(!owner||!outdoors(owner)||!outdoors(q))down(q,players,w);
        else{const a=owner.player;Object.assign(p,{x:a.x,z:a.z,lift:1.04,riding:true,moving:false});}
      }
      const car=q.drive.id&&q.vehicles.find(v=>v.id===q.drive.id);
      if(!car||q.drive.seat!=='driver'){c.racing=false;continue;}
      if(c.racing){
        if(!c.launched&&dist(p,r.start)>4){c.launched=true;c.started=s.elapsed;}
        if(c.launched&&dist(p,r.finish)<8){
          const time=s.elapsed-c.started;
          c.racing=false;r.ranking.push({who:p.id,time});r.ranking.sort((a,b)=>a.time-b.time);r.ranking.length=Math.min(8,r.ranking.length);
          for(const who of players)notify(who,p.id+' · заезд за '+time.toFixed(2)+' с');
        }
      }
      if(Math.abs(car.speed)>5&&Math.abs(car.slip)>1.4){
        c.drift+=Math.abs(car.slip)*dt*6;c.streak=s.elapsed;c.record=Math.max(c.drift,c.record);
      }else if(c.drift>0&&s.elapsed>c.streak+2){
        if(c.drift>20)notify(q,'Занос · '+Math.round(c.drift)+' очков');
        c.drift=0;
      }
    }
  }
  // The station uses one 40 second phrase at 96 BPM. Keep the subtitles
  // on the same host clock so a friend can join halfway through the chorus.
  const lines=[
    'Вечер красит гаражи,','Тёплый ветер за стеклом.','Если знаешь, подскажи,','Где мы свернули кувырком?',
    'Впереди горит «Кафе»,','Дальнобой мигает нам.','Два стакана на двоих,','И дорога пополам.',
    'Южный тракт, вези домой,','Через поле, через дым.','Пахнет лесом и грозой,','Мы опять колесим.',
    'За плотиной ждут друзья,','Свет горит за лопухом.','Слышишь, это ты и я','На весь двор поём вдвоём!'
  ];
  // The host schedules the same short spoken links for all listeners. The five
  // forecasts follow the actual 105-second automatic weather cycle in sim.js.
  const airchecks=[
    "Вы на волне «Радио двора»! У микрофона Серёга. Всем, кто в пути, ровной дороги!",
    "С вами Серёга и «Радио двора». Передаю привет рыбаку у плотины. Тебя дома к ужину ждут!",
    "Это «Радио двора». Кто просил песню про гаражи? Серёга обещал. Серёга ставит!",
    "Прогноз по району. На тракте будет ясно. Самое время вымыть машину!",
    "Прогноз по району. Ожидается дождь. Бельё с балкона лучше снять заранее.",
    "К нам идёт гроза. На рыбалку возьмите книжку. И оставайтесь дома.",
    "На тракт опустится туман. У плотины видимость будет ещё хуже.",
    "Местами ожидается снег. Утром у каждого водителя будет бесплатная зарядка с лопатой.",
    "В магазине «Фасоль» акция! Купи два пакета. В одном унесёшь второй!",
    "Шиномонтаж у гаражей. Балансируем колёса. Личную жизнь пока не берём.",
    "В нашей бане скидка тем, кто придёт со своим веником. Берёзам вход бесплатный!",
    "Кафе у дороги. Пельмени ручной работы. Открываем пачку исключительно руками!"
  ];
  function broadcast(s){
    const cycle=Math.floor(s.elapsed/105),slot=Math.floor(s.elapsed/35)%3;
    const weather=Life.forecast(s,cycle+1);
    const index=slot===0?cycle%3:slot===1?({clear:3,rain:4,storm:5,fog:6,snow:7,blizzard:7,overcast:6}[weather]??3):8+cycle%4;
    const script=slot===1&&weather==='blizzard'?'На перевале метель. Держитесь за жёлтым маячком снегоуборщика.':
      slot===1&&weather==='overcast'?'Небо затянет низкими облаками. У озёр местами туман.':airchecks[index];
    return {radioCue:index,bulletin:s.elapsed%35<5?script:''};
  }
  function view(s,w,others){
    const r=w.outing;
    const placed=s.drops.filter(d=>r.speakers.includes(d.uid));
    const owners=[s,...others].filter(p=>r.speakers.includes(p.hand?.uid)).map(p=>p.player);
    const singers=[s,...others].filter(p=>p.social.singing).map(p=>p.player);
    const distance=Math.min(25,...placed.concat(owners,singers).map(p=>dist(p,s.player)));
    const chorus=singers.some(p=>dist(p,s.player)<12)?lines[Math.floor(s.elapsed/2.5)%lines.length]:'';
    const source=placed.concat(owners,singers).find(p=>dist(p,s.player)===distance);
    let acoustic=1;
    if(source&&distance<=22){
      const p=s.player;
      // Thin walls can lie entirely between two samples. Intersect the
      // source-listener segment with each wall in the horizontal plane.
      for(const b of w.boxes){
        if(b.top<1.46||Math.max(b.w,b.d)<.75||Math.abs(b.x-p.x)>22+b.w*.5||Math.abs(b.z-p.z)>22+b.d*.5)continue;
        let lo=0,hi=1;
        for(const [a,d] of [['x','w'],['z','d']]){
          const v=source[a]-p[a]||1e-8,u=(b[a]-b[d]/2-p[a])/v,z=(b[a]+b[d]/2-p[a])/v;
          lo=Math.max(lo,Math.min(u,z));hi=Math.min(hi,Math.max(u,z));
        }
        if(lo<hi){acoustic*=.54;if(acoustic<.18)break;}
      }
    }
    return {phone:phone(s,w,others),chorus,...broadcast(s),speakerGain:acoustic*Math.max(0,1-distance/22),
      speakerAt:source?{x:source.x,z:source.z}:null,
      race:s.social.racing?(s.social.launched?r.finish:r.start):null};
  }
  const overRadio=(s,q)=>!!(s!==q&&!s.social.call&&!q.social.call&&s.walkie&&q.walkie&&s.drive.id&&q.drive.id&&s.drive.id!==q.drive.id);
  function gain(s,q){
    if(!s||!q||s===q)return 0;
    if(s.social.call===q.player.id&&q.social.call===s.player.id)return 1;
    if(s.social.call||q.social.call)return 0;
    const same=s.drive.id&&s.drive.id===q.drive.id;
    if(same)return .88;
    if(overRadio(s,q))return .76;
    let value=Math.max(0,1-dist(s.player,q.player)/32);
    for(const p of [s,q]){
      const car=p.drive.id&&p.vehicles.find(v=>v.id===p.drive.id);
      if(car&&!car.windows&&!car.door_fl&&!car.door_fr&&!car.door_rl&&!car.door_rr&&!car.trunk)value*=.43;
    }
    return value;
  }
  // Arcade-only event. The host chooses a wildlife sprite from the central
  // screen region. No world entity representing a person is a valid target.
  function field(s,w,pitch){
    if(!['field_bow','field_tool','field_zoom'].includes(s.held)||!outdoors(s)||!Number.isFinite(pitch))return no('Выберите предмет в лавке.');
    if(s.elapsed<(s.nextField||0))return no('Секунду…');
    s.nextField=s.elapsed+.6;
    const p=s.player;
    const list=Nature.creatures(s).filter(a=>!a.pet&&!['cat','dog'].includes(a.kind)).map(a=>{
      const dx=a.x-p.x,dz=p.z-a.z,d=Math.hypot(dx,dz),angle=Math.atan2(dx,dz)-p.heading;
      const bias=Math.atan2(Math.sin(angle),Math.cos(angle));
      const up=Math.atan2((['rabbit','hare'].includes(a.kind)?.24:.9)-1.67,d)-pitch*Math.PI/180;
      return {a,d,error:Math.hypot(bias,up)};
    }).filter(t=>t.d<76&&t.error<.022+.37/Math.max(1,t.d)).sort((a,b)=>a.error-b.error);
    const hit=list[0];
    if(!hit)return no('Мимо.');
    for(const box of w.obstacles.concat(w.boxes)){
      if(box.top<.5)continue;
      for(let j=1;j<hit.d;j++){
        const f=j/hit.d;
        if(Math.abs(p.x+(hit.a.x-p.x)*f-box.x)<box.w/2&&Math.abs(p.z+(hit.a.z-p.z)*f-box.z)<box.d/2)return no('Обзор закрыт.');
      }
    }
    if(!Nature.retire(s,hit.a.id))return no('Ушёл в лес.');
    const loot=hit.a.kind==='deer'?'antler':'fur';
    if(!Things.add(s,loot))return ok('Сумка полна.');
    return ok('В инвентаре · '+Life.items[loot].name);
  }
  globalThis.Outing={perched,items,recipes,init,world,shop,collect,tick,action,view,field,leave,gain,overRadio};
})();
