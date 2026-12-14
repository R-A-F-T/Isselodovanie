// Fixed facilities are shared with the scenery. Only the host advances loose
// objects. Per-player activities keep a safe return point, never a saved lock.
(() => {
  'use strict';
  const ok=(message='')=>({ok:true,message}), no=message=>({ok:false,message});
  const opt=(key,label,reason='')=>({id:'le-'+key,label,enabled:!reason,reason});
  const clamp=(n,a,b)=>Math.max(a,Math.min(n,b));
  const saved=(v,limit)=>Number.isInteger(v)&&v>=0&&v<=limit?v:0;
  const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
  const close=(p,x,z,r)=>Math.hypot(p.x-x,p.z-z)<=r;
  const inside=(p,x,z,w,d)=>Math.abs(p.x-x)<=w&&Math.abs(p.z-z)<=d;
  const location=(key,x,z,name,extras={})=>({id:'le-'+key,kind:'leisure',x,z,name,...extras});
  const stops=[
    ['box',13,82,'Гараж № 17','Заезжайте с севера. У ямы есть лестница, у дивана — магнитола и холодильник.'],
    ['foot',40,71,'Дворовая лига','E — удар по направлению взгляда. Удерживайте E для паса или навеса.'],
    ['basket',37,86,'Стритбол','Подберите мяч, ведите его и бросайте в кольцо на восточном щите.'],
    ['dk',24,-115,'ДК «Горняк»','Слева боулинг, у дальней стены автоматы, справа танцпол.'],
    ['dacha',0,-83,'Наша дача','У крыльца можно менять отделку и освещение. На веранде четыре места.'],
    ['beach',-44,39.6,'Пляж «Чайка»','Прокат гидроциклов и матрасов. У лестницы — прыжки с вышки.'],
    ['race',175,-148,'Старый аэродром','Встаньте перед линией на одной из двух полос по направлению к востоку. Дистанция 402 м.']
  ];
  const ball=(x,z,r)=>({x,z,r,h:r,vx:0,vz:0,vh:0,spin:0,wait:0,owner:''});
  const pins=()=>{
    const rack=[];
    for(let i=0;i<4;i++)for(let j=0;j<=i;j++)rack.push({x:15+(j-i*.5)*.305,z:-125.33-.264*i,vx:0,vz:0,tilt:0});
    return rack;
  };
  const campBoxes=c=>[
    {x:c.x-1.42,z:c.z-1.05,w:2.18,d:1.75,top:1.42},
    {x:c.x+1.65,z:c.z-1.15,w:.94,d:.56,top:.84},
    ...[-1,1].map(side=>({x:c.x+side*.98,z:c.z+1.29,w:.56,d:.56,top:.83}))
  ];
  function placeCamp(s,w,c){
    if(!Number.isFinite(c.x)||!Number.isFinite(c.z)||Math.abs(c.x)>w.halfSize-3||Math.abs(c.z)>w.halfSize-3)return false;
    const boxes=campBoxes(c);
    // Keep an aisle at the center so nobody gets boxed in on setup.
    for(const a of boxes)for(const u of [-.5,0,.5])for(const v of [-.5,0,.5]){
      const x=a.x+a.w*u,z=a.z+a.d*v;
      if(!FleetRules.walkable(s,w,x,z)||w.lakes.some(l=>((x-l.x)/l.rx)**2+((z-l.z)/l.rz)**2<1.01))return false;
    }
    if(s.leisure.shared.camps.some(q=>dist(c,q)<5.4))return false;
    for(const b of boxes)b.camp=c.owner;
    w.boxes.push(...boxes);
    s.leisure.shared.camps.push(c);
    return true;
  }
  function build(s,w){
    const old=s.leisure?.shared,p=s.player;
    const ret=s.leisure?.back;
    if(ret&&Number.isFinite(ret.x)&&Number.isFinite(ret.z)&&Math.max(Math.abs(ret.x),Math.abs(ret.z))<w.halfSize&&!s.drive.id){
      p.x=ret.x;p.z=ret.z;
    }
    s.leisure={shared:{
      decor:saved(old?.decor,2),lights:old?.lights!==false,flowers:old?.flowers!==false,
      radio:saved(old?.radio,2),fridge:false,disco:old?.disco===true,
      foot:ball(40,71,.11),basket:ball(37,86,.12),goals:[0,0],points:0,
      camps:[],race:{runners:[],best:saved(old?.race?.best,120000),go:0},
      alley:{rack:pins(),tries:0,last:0},best:saved(old?.best,1000),splash:-8
    }};
    for(const [key,x,z,name,hint] of stops)w.sites.push(location(key,x,z,name,{hint}));
    const box=(x,z,width,depth,top)=>w.boxes.push({x,z,w:width,d:depth,top});
    // Garage doors face the apartments. Leave a straight approach to the lift.
    box(10,85.5,.2,9);box(19,85.5,.2,9);box(14.5,90,9,.2);
    box(11.55,81,3.1,.2);box(18.16,81,1.68,.2);
    box(10.73,84.6,1,2.52,.88);box(10.63,82.04,.86,.82,1.79);
    box(11.92,89.41,3.25,.84,.93);box(17.99,89.4,1.51,.94);
    // Dance hall opens to the south. The lane has its own channel and pin deck.
    box(24,-128,24,.24);box(12,-121.5,.24,13);box(36,-121.5,.24,13);
    for(const x of [17,31])box(x,-115,10,.24);
    box(15,-122.35,1.68,9.49,.22);
    for(const x of [20,22])box(x,-127.21,1.04,.93);
    box(30,-126.8,9,2.05,.7);
    for(const x of [25.8,34.2])box(x,-125.52,1.2,.9);
    // Summer house, open porch, table, long benches and a garden fence.
    box(0,-95,10,.2);
    for(const side of [-1,1]){
      box(side*5,-91,.2,8);box(side*3,-87,4,.2);
      box(side*8,-87,.15,18,1.35);box(side*5.25,-78,5.5,.15,1.35);
      box(side*4.74,-80,.2,.2);box(side*3.1,-83.3,1,.43,.48);
    }
    box(0,-96,16,.15,1.35);box(0,-94.5,7,.8,.83);
    box(0,-83.3,3.13,1.22,.81);
    for(const z of [-82.14,-84.46])box(0,z,2.92,.43,.46);
    for(const x of [30,50])for(const side of [-1,1])box(x,71+side*1.65,.10,.10);
    box(43.27,86,.16,.16);
    box(-48,39,.32,.38);box(-39.8,39.9,1.87,.94);
    w.roads.push({x1:137,z1:-132,x2:150,z2:-148,width:7,name:'Подъезд к аэродрому'});
    w.roads.push({x1:150,z1:-148,x2:650,z2:-148,width:14,name:'Взлётная полоса'});
    for(const x of [175,577])for(const z of [-155,-141])box(x,z,.32,.32);
    if(Array.isArray(old?.camps))for(const c of old.camps.slice(0,4)){
      if(!c||typeof c.owner!=='string'||!/^(host|p[0-9]{1,14})$/.test(c.owner)||s.leisure.shared.camps.some(q=>q.owner===c.owner))continue;
      const data={owner:c.owner,x:c.x,z:c.z};
      if(['shashlik','grilled_fish'].includes(c.dish)){
        data.dish=c.dish;data.turned=c.turned===true;
        data.due=Number.isFinite(c.due)?clamp(c.due,s.elapsed,s.elapsed+5):s.elapsed+5;
      }
      placeCamp(s,w,data);
    }
  }
  function share(host,p){
    if(!p.leisure)p.leisure={};
    p.leisure.shared=host.leisure.shared;
  }
  const busy=s=>s.tennis?.active||s.bath?.seated||s.carryCone||s.fishing?.active||s.social?.carry||
    ['transit','relax','swimming','upstairs','riding','boat','bus','flat','perch'].some(k=>s.player[k]);
  const driver=s=>s.vehicles.find(v=>s.drive.seat==='driver'&&s.drive.id===v.id);
  const runner=(g,p)=>g.race.runners.find(v=>v.who===p.id);
  function near(s,w){
    const l=s.leisure,g=l?.shared,p=s.player;
    if(!g||(busy(s)&&!p.leisure))return null;
    if(s.drive.id){
      const car=driver(s);
      if(!car)return null;
      if(runner(g,p)||inside(p,172.6,-148,2.4,5.6)&&Math.abs(car.speed)<.5&&Math.sin(car.heading)>.96)
        return location('race',175,-148,'Драг · 402 м');
      return null;
    }
    if(p.leisure)return location(p.leisure,p.x,p.z,l.title);
    if(g.basket.owner===p.id)return location('dribble',p.x,p.z,'Ведение мяча');
    for(const c of g.camps)if(inside(p,c.x,c.z,3.45,2.9)){
      const key=close(p,c.x+1.65,c.z-1.15,1.45)?'grill':close(p,c.x-1.42,c.z-1.05,1.8)?'tent':'chair';
      return location(key,c.x,c.z,'Пикник · '+(key==='grill'?'мангал':key==='tent'?'палатка':'складные стулья'),{owner:c.owner});
    }
    if(inside(p,14.5,85.5,4.35,4.36)){
      if(close(p,10.63,82.04,1.47))return location('cold',10.63,82.04,'Холодильник «Бирюса»');
      if(close(p,10.73,84.6,2.05))return location('sofa',10.73,84.6,'Диван в гараже');
      if(close(p,11.92,89.41,2.12))return location('radio',11.92,89.41,'Магнитола «Лето»');
      if(inside(p,15.23,85.85,1.98,3.7))return location('pit',15.23,85.85,'Смотровая яма');
    }
    if(inside(p,0,-87,7.88,8.86))return location('dacha',0,-83,'Дача «Яблонька»');
    if(inside(p,24,-121.5,11.85,6.35)){
      if(inside(p,15,-116.4,1.65,1.42))return location('bowl',15,-116.4,'Кегельбан · дорожка № 1');
      for(const x of [20,22])if(close(p,x,-127,1.8))return location(x===20?'arc':'rhythm',x,-127,x===20?'Автомат «Огонёк»':'Автомат «Дуэт»');
      if(p.x>24)return location('floor',30,-122,'Дискотека · ДК «Горняк»');
    }
    if(close(p,-48,39,2.3))return location('tower',-48,39,'Вышка · 5 метров');
    if(close(p,-42,39.5,3.86))return location('beach',-42,39.5,'Прокат «Чайка»');
    if(inside(p,40,71,11.55,6.92))return location('foot',g.foot.x,g.foot.z,'Футбол · '+g.goals.join(' : '));
    if(inside(p,37,86,7,5.2))return location('basket',g.basket.x,g.basket.z,'Стритбол · '+g.points);
    return null;
  }
  function actions(s,w,t=near(s,w)){
    if(t?.kind!=='leisure')return [];
    const p=s.player,l=s.leisure,g=l.shared,key=t.id.slice(3);
    const radio=opt('radio',['Включить магнитолу','Кассета · диско','Выключить магнитолу'][g.radio]);
    const winter=s.season==='winter'?'Прокат откроется летом':'';
    const quit=opt('leave','Закончить игру');
    if(p.leisureSeat)return [opt('leave','Встать'),...(p.leisureSeat==='sofa'?[radio]:[])];
    if(key==='pit-in')return [opt('leave','Выйти из ямы'),opt('check','Осмотреть днище')];
    if(key==='cold')return g.fridge?[opt('mors','Взять холодный морс'),opt('water','Взять воду'),opt('pelmeni','Пельмени со сметаной'),opt('cutlet','Котлета с пюре'),opt('fridge','Закрыть дверцу')]:[opt('fridge','Открыть холодильник')];
    if(key==='radio')return [radio,opt('tea','Заварить чай'),opt('noodles','Залить кипятком лапшу')];
    if(key==='sofa')return [opt('sofa','Сесть на диван'),opt('nap','Прилечь на диван'),radio];
    if(key==='pit')return [opt('pit','Спуститься в яму · W/S — вдоль машины')];
    if(key==='dacha'){
      const list=[opt('decor','Отделка · '+['Гжель','Рябина','Лён'][g.decor]),opt('lights',g.lights?'Погасить гирлянду':'Зажечь гирлянду'),opt('flowers',g.flowers?'Убрать кашпо':'Повесить кашпо')];
      if(inside(p,0,-83.3,3.44,2.91))list.unshift(opt('table','Сесть за дачный стол'));
      return list;
    }
    if(t.owner){
      const c=g.camps.find(a=>a.owner===t.owner),list=[];
      if(key==='grill'){
        if(!c.dish){
          list.push(opt('meat','Положить шашлык на мангал'));
          if(s.inventory.fish)list.push(opt('fish','Запечь свой улов'));
        }else{
          const left=Math.ceil(c.due-s.elapsed-.00001);
          list.push(left>0?opt('wait','Угли · ещё '+left+' с','Подождите немного'):c.turned?opt('serve','Снять с огня'):opt('turn','Перевернуть'));
        }
      }else list.push(key==='tent'?opt('tent','Отдохнуть в палатке'):opt('chair','Сесть в складное кресло'));
      list.push(opt('pack','Свернуть лагерь',c.dish?'Сначала снимите еду с мангала':''));
      return list;
    }
    if(key==='tower')return [opt('climb','Подняться на вышку',winter)];
    if(key==='top')return [opt('jump','Прыгнуть с вышки'),opt('leave','Спуститься по лестнице')];
    if(key==='climb'||key==='jump')return [opt('leave','Вернуться к лестнице')];
    if(key==='dip')return [opt('leave','Выбраться на пляж')];
    if(key==='beach')return [opt('jet','Прокатиться на гидроцикле',winter),opt('raft','Надуть матрас',winter)];
    if(key==='jet'||key==='raft')return [opt('leave','Вернуться на пляж · '+Math.round(Math.abs(p.jetSpeed)*3.6)+' км/ч')];
    if(key==='foot'){
      if(g.foot.wait>0)return [opt('wait','Гол!  '+g.goals.join(' : '),'Развод с центра')];
      if(dist(p,g.foot)>1.65||g.foot.h>1.5)return [opt('wait','Счёт '+g.goals.join(' : ')+' · до мяча '+Math.ceil(dist(p,g.foot))+' м','Подойдите к мячу')];
      return [opt('kick','Удар · '+g.goals.join(' : ')),opt('pass','Низом'),opt('chip','Навес')];
    }
    if(key==='basket')return [opt('grab','Подобрать мяч · '+g.points+' очк.',g.basket.owner?'Мяч у друга':dist(p,g.basket)>1.7||g.basket.h>2?'Подойдите к мячу':'')];
    if(key==='dribble')return [opt('throw','Бросок в кольцо · '+g.points+' очк.'),opt('drop','Отдать пас')];
    if(key==='bowl')return [opt('bowl','Боулинг · сбито '+g.alley.last+' из 10',g.alley.owner?'Дождитесь броска':'')];
    if(key==='aim'){
      const a=g.alley;
      if(a.over)return [opt('again','Сыграть ещё · '+a.score+' за 5 фреймов'),quit];
      const aim='A/D · '+Math.round(a.aim*100)+' см · бросок '+(a.tries+1);
      const note=a.note&&a.until>s.elapsed?a.note+' · '+a.score+' очк.':'Фрейм '+a.frame+' из 5 · '+aim;
      return [opt('roll',a.ball?'Сбито '+a.rack.filter(q=>q.tilt).length+' из 10':note,a.ball?'Шар в движении':''),quit];
    }
    if(key==='arc'||key==='rhythm')return [opt(key,key==='arc'?'Поймать бегущий огонёк':'Повторить ритм · A и D')];
    if(key==='play'){
      const a=l.play;
      return [opt('tap',a.done?'Ещё раз · '+a.score+' очк. · рекорд '+g.best:a.rhythm?'Повторите  '+a.cue.slice(a.index).split('').join(' ')+' · '+a.score:'Поймать в центре · '+a.score+' · осталось '+a.left,a.rhythm&&!a.done?'Нажимайте A и D':''),quit];
    }
    if(key==='floor')return [opt('dance','Танцевать · 120 ударов/мин'),opt('disco',g.disco?'Остановить музыку':'Включить музыку')];
    if(key==='race'){
      const r=runner(g,p);
      if(!r)return [opt('run','Драг · 402 м'+(g.race.best?' · рекорд '+(g.race.best/1000).toFixed(3)+' с':''),g.race.runners.length&&g.race.go-s.elapsed<1?'Заезд уже начался':'')];
      const rival=g.race.runners.find(v=>v!==r);
      const place=r.ms&&rival?.result?(!rival.ms||r.ms<rival.ms?'Победа · ':r.ms===rival.ms?'Ничья · ':'Второе место · '):'';
      const text=r.result?place+r.result:(s.elapsed<g.race.go?'Старт через '+Math.ceil(g.race.go-s.elapsed)+' с':'Старт!  '+Math.max(0,Math.ceil(577-p.x))+' м');
      return [opt('cancel',text+(r.result?' · готово':' · выйти'))];
    }
    return [];
  }
  function lock(s,key,title,x,z,heading){
    const l=s.leisure,p=s.player;
    l.back={x:p.x,z:p.z};l.title=title;
    Object.assign(p,{leisure:key,x,z,heading,moving:false,sprinting:false,lift:0});
  }
  function release(s,w){
    const l=s.leisure,g=l.shared,p=s.player;
    if(g.alley.owner===p.id)g.alley={rack:pins(),last:g.alley.last,tries:0};
    if(g.machine?.who===p.id)delete g.machine;
    if(l.back){
      const o=l.back;
      Object.assign(p,o);
      for(let j=0;j<57;j++){
        const d=Math.floor((j+7)/8)*.63,x=o.x+d*Math.cos(Math.PI*j/4),z=o.z+d*Math.sin(Math.PI*j/4);
        if(FleetRules.walkable(s,w,x,z)){Object.assign(p,{x,z});break;}
      }
    }
    for(const k of ['leisure','leisureSeat','onLake','jetSpeed'])delete p[k];
    for(const k of ['play','title','back','camp','start'])delete l[k];
    p.lift=0;p.moving=p.sprinting=false;
    return ok('Готово.');
  }
  function setup(s,w,others){
    const p=s.player,g=s.leisure.shared;
    if(busy(s)||s.drive.id||p.leisure||p.perch||p.bus||p.upstairs||g.basket.owner===p.id)return no('Для пикника выйдите на свободную площадку.');
    const prev=g.camps.find(a=>a.owner===p.id);
    if(prev)return no('Ваш лагерь в '+Math.round(dist(prev,p))+' м. Подойдите и удерживайте E, чтобы свернуть.');
    if(g.camps.length>=4)return no('Все комплекты разобраны.');
    for(const angle of [0,.5,-.5,1.15,-1.15,Math.PI]){
      const r=angle===0?2.45:3.1;
      const c={owner:p.id,x:p.x+r*Math.sin(p.heading+angle),z:p.z-r*Math.cos(p.heading+angle)};
      if([s,...others].some(q=>campBoxes(c).some(b=>inside(q.player,b.x,b.z,b.w/2+.38,b.d/2+.38))))continue;
      if(placeCamp(s,w,c))return ok('Пикник готов! Мангал справа от палатки · Удерживайте E — свернуть лагерь.');
    }
    return no('Нужна ровная свободная поляна примерно 5 × 4 м.');
  }
  function newGame(s,rhythm){
    const g=s.leisure.shared,p=s.player;
    s.leisure.play={rhythm,left:10,score:0,stamp:s.elapsed,done:false,side:0,cue:'AD',index:0};
    g.machine={who:p.id,x:rhythm?22:20,pos:rhythm?-.28:-.33};
  }
  function arcade(s,hit){
    const g=s.leisure.shared,a=s.leisure.play;
    if(a.done){newGame(s,a.rhythm);return ok('Новая партия');}
    if(hit)a.score++;
    a.left--;
    if(!a.left){a.done=true;g.best=Math.max(g.best,a.score);}
    a.stamp=s.elapsed;
    if(!a.rhythm)g.machine.pos=-.33;
    return ok((hit?'Точно! ':'Мимо. ')+a.score+' из 10');
  }
  function interact(s,w,id,others=[]){
    const l=s.leisure,g=l.shared,p=s.player;
    if(id==='le-camp')return setup(s,w,others);
    const t=near(s,w),choice=actions(s,w,t).find(a=>a.id===id);
    if(!choice?.enabled)return no(choice?.reason||'Подойдите поближе.');
    const key=id.slice(3),c=t.owner?g.camps.find(a=>a.owner===t.owner):null;
    const free=([x,z])=>!others.some(q=>close(q.player,x,z,.64));
    if(key==='leave')return release(s,w);
    if(key==='nap'){
      if(others.some(q=>['sofa','nap'].includes(q.player.leisureSeat)))return no('Диван занят.');
      lock(s,'sit',t.name,10.87,84.62,0);
      p.leisureSeat='nap';p.lift=-.39;return ok('E — встать');
    }
    if(key==='sofa'&&others.some(q=>q.player.leisureSeat==='nap'))return no('Здесь спят.');
    if(key==='tea'||key==='noodles'){
      if(!Things.add(s,key))return no('Нет места в рюкзаке.');
      Things.item(s,w,'hold',s.bag[s.bag.length-1].uid);
      return ok(key==='tea'?'Чай в подстаканнике.':'Лапша готова, осторожно, горячо!');
    }
    if(key==='radio'){
      g.radio=(g.radio+1)%3;return ok(['Тихо.','Радио двора','Кассета «Лето 2012»'][g.radio]);
    }
    if(key==='fridge'){g.fridge=!g.fridge;return ok(g.fridge?'Напитки внизу, обед на верхней полке.':'Закрыто.');}
    if(key==='cutlet'||key==='pelmeni')return Things.add(s,key)?ok('Обед в сумке.'):no('Нет места в сумке.');
    if(key==='water'||key==='mors')return Things.add(s,key)?ok('Напиток в сумке.'):no('Нет места в сумке.');
    if(key==='pit'){
      if(others.some(q=>q.player.leisure==='pit-in'||q.drive.id&&close(q.player,15.23,85.85,4)))return no('Яма занята.');
      lock(s,'pit-in',t.name,15.23,87.6,0);p.lift=-1.42;return ok('W/S — вдоль машины · Удерживайте E — осмотр · E — выйти');
    }
    if(key==='check'){
      const car=s.vehicles.find(v=>inside(v,15.23,85.85,.85,1.78));
      return car?ok(car.name+' · состояние '+Math.round(car.health)+' % · грязь '+Math.round(car.mud*100)+' %'):no('Сначала поставьте машину над ямой.');
    }
    if(['sofa','chair','tent','table'].includes(key)){
      const seats=key==='sofa'?[0,-.8,.8].map(n=>[10.86,84.6+n,Math.PI/2]):
        key==='table'?[-1,1].flatMap(k=>[-.65,.65].map(x=>[x,-83.3+k*1.16,k===1?0:Math.PI])):
        key==='tent'?[-.4,.4].map(dx=>[c.x-1.42+dx,c.z-.78,Math.PI]):
        [-1,1].map(k=>[c.x+k*.98,c.z+1.29,0]);
      const seat=seats.sort(([x,z],[a,b])=>Math.hypot(p.x-x,p.z-z)-Math.hypot(p.x-a,p.z-b)).find(free);
      if(!seat)return no('Места заняты.');
      lock(s,'sit',t.name,...seat);
      if(c)l.camp=c.owner;
      p.leisureSeat=key;p.lift=key==='tent'?-.46:-.08;
      return ok('E — встать');
    }
    if(key==='decor'){g.decor=(g.decor+1)%3;return ok('Обновлены наличники, шторы и скатерть.');}
    if(key==='lights'||key==='flowers'){g[key]=!g[key];return ok('Готово.');}
    if(c){
      if(key==='pack'){
        if(others.some(q=>q.leisure?.camp===c.owner))return no('Дождитесь, пока освободят лагерь.');
        if(p.id!==c.owner&&others.some(q=>q.player.id===c.owner))return no('Свернуть лагерь может только хозяин.');
        g.camps.splice(g.camps.indexOf(c),1);
        w.boxes=w.boxes.filter(b=>b.camp!==c.owner);return ok('Сложено. K → Пикник — поставить снова.');
      }
      if(key==='fish'||key==='meat'){
        if(key==='fish'&&!Things.consume(s,'fish'))return no('Сначала поймайте рыбу.');
        c.dish=key==='fish'?'grilled_fish':'shashlik';c.turned=false;c.due=s.elapsed+5;
        return ok('Через пять секунд переверните.');
      }
      if(key==='turn'){c.turned=true;c.due=s.elapsed+5;return ok('Ещё пять секунд.');}
      if(key==='serve'){
        if(!Things.add(s,c.dish))return no('Нет места в сумке.');
        c.dish='';return ok('Приятного аппетита!');
      }
    }
    if(key==='climb'||key==='jet'||key==='raft'){
      let x=-48;
      if(key==='climb'){
        if(others.some(q=>['climb','top'].includes(q.player.leisure)))return no('Вышка занята.');
      }else{
        x=[-43,-40,-37,-34].find(n=>free([n,33])&&!others.some(q=>close(q.player,n,33,2.4)));
        if(!x)return no('Освободите место у причала.');
      }
      lock(s,key,t.name,x,key==='climb'?38.8:33,0);
      p.onLake=true;p.jetSpeed=0;l.start=s.elapsed;p.lift=key==='climb'?1.68:0;
      return ok(key==='climb'?'Наверху нажмите E для прыжка.':'W/S — ход · A/D — поворот · E — вернуться');
    }
    if(key==='jump'){p.leisure='jump';l.start=s.elapsed;return ok('Полетели!');}
    if(['kick','pass','chip'].includes(key)){
      p.kickAt=s.elapsed;
      const strength=key==='pass'?6.9:key==='chip'?9.5:15.7;
      Object.assign(g.foot,{vx:Math.sin(p.heading)*strength,vz:-Math.cos(p.heading)*strength,vh:key==='pass'?.65:key==='chip'?5.65:2.55,by:p.id});
      return ok();
    }
    if(key==='grab'){g.basket.owner=p.id;p.dribbling=true;return ok('Смотрите в сторону кольца · E — бросить · Удерживайте E — пас');}
    if(key==='drop'||key==='throw'){
      delete p.dribbling;p.shotAt=s.elapsed;
      const b=g.basket,dx=42.4-p.x,dz=86-p.z,d=Math.hypot(dx,dz);
      const yaw=Math.atan2(dx,-dz),err=Math.atan2(Math.sin(p.heading-yaw),Math.cos(p.heading-yaw));
      const release=key==='throw',flight=.83+Math.min(d,8)*.064;
      const aim=release&&Math.abs(err)<.23?yaw+err*.058:p.heading;
      const v=release?Math.min(d,10)/flight:5.7;
      Object.assign(b,{owner:'',x:p.x,z:p.z,h:1.75,vx:Math.sin(aim)*v,vz:-Math.cos(aim)*v,
        vh:release?(3.05-1.75)/flight+4.905*flight:1.85,worth:d>6.75?3:2});
      return ok();
    }
    if(key==='bowl'||key==='again'){
      if(key==='bowl')lock(s,'aim',t.name,15,-116.74,0);
      g.alley={owner:p.id,aim:-.28,tries:0,rack:pins(),frame:1,score:0,last:0};
      return ok('A/D — смещайте прицел · E — катить шар · Удерживайте E — выйти');
    }
    if(key==='roll'){
      const a=g.alley;
      a.ball={x:15,z:-117.88,vx:a.aim*.91,vz:-6.85};
      a.tries++;delete a.note;p.rollAt=s.elapsed;return ok();
    }
    if(key==='arc'||key==='rhythm'){
      if(g.machine)return no('Дождитесь окончания партии.');
      lock(s,'play',t.name,t.x,-126,0);newGame(s,key==='rhythm');
      return ok(key==='arc'?'E, когда огонёк в центре · Удерживайте E — выход':'Повторяйте клавишами A/D · Удерживайте E — выход');
    }
    if(key==='tap')return arcade(s,Math.abs(g.machine.pos)<.089);
    if(key==='dance'){
      g.disco=true;p.emote='dance';p.emoteEnd=s.elapsed+5;
      s.gesture={kind:'dance',start:s.elapsed,duration:5};
      return ok('ДК «Горняк» · Лето 2012');
    }
    if(key==='disco'){g.disco=!g.disco;return ok(g.disco?'Включили музыку.':'Перерыв.');}
    if(key==='run'){
      const r=g.race,side=p.z< -148?-1:1;
      if(Math.abs(p.z+148)<.93||r.runners.some(v=>v.side===side))return no('Займите свободную полосу.');
      if(!r.runners.length)r.go=s.elapsed+5;
      r.runners.push({who:p.id,id:s.drive.id,side,x:p.x});
      return ok('Ждите зелёного. Дистанция 402 м.');
    }
    if(key==='cancel'){g.race.runners=g.race.runners.filter(r=>r.who!==p.id);return ok('Заезд завершён.');}
    return no('Недоступно.');
  }
  function race(s,g,players,dt){
    const r=g.race;
    for(let i=r.runners.length-1;i>=0;i--){
      const v=r.runners[i],c=s.vehicles.find(car=>car.id===v.id);
      if(!c||!players.some(q=>q.player.id===v.who&&q.drive.id===v.id&&q.drive.seat==='driver')||s.elapsed>=v.end){
        r.runners.splice(i,1);continue;
      }
      if(v.result)continue;
      if(s.elapsed<r.go&&(c.x>175||c.speed>1))v.result='Фальстарт';
      else if(c.x<166||s.elapsed-r.go>90||(c.z+148)*v.side<.3||Math.abs(c.z+148)>6.6)v.result='Сход с дистанции';
      else if(c.x>=577){
        const part=clamp((c.x-577)/(c.x-v.x||1),0,1);
        const ms=Math.round(1000*(s.elapsed-r.go-dt*part));
        if(ms<=0){v.result='Фальстарт';}
        else{
          if(!r.best||ms<r.best)r.best=ms;
          v.ms=ms;v.result=(ms/1000).toFixed(3)+' с · '+Math.round(c.speed*3.6)+' км/ч';
        }
      }
      if(v.result)v.end=s.elapsed+9;
      v.x=c.x;
    }
  }
  // Sphere-plane and sphere-ring contacts run at <= 5 ms, even on a 30 Hz client.
  function post(b,x,z,h,r){
    const dx=b.x-x,dz=b.z-z,dh=b.h-h,d=Math.hypot(dx,dz,dh);
    if(d>=r+b.r||d<1e-6)return;
    const nx=dx/d,nz=dz/d,nh=dh/d;
    const approach=b.vx*nx+b.vz*nz+b.vh*nh;
    if(approach>=0)return;
    const impulse=-1.67*approach;
    b.vx+=impulse*nx;b.vz+=impulse*nz;b.vh+=impulse*nh;
    b.x=x+nx*(r+b.r);b.z=z+nz*(r+b.r);b.h=h+nh*(r+b.r);
  }
  function advanceBall(g,b,dt,basket,players){
    if(b.owner)return;
    if(b.wait>0){
      b.wait-=dt;
      if(b.wait<=0)Object.assign(b,ball(40,71,.11));
      return;
    }
    if(!b.vx&&!b.vz&&!b.vh&&b.h===b.r)return;
    const oldH=b.h,oldX=b.x;
    b.x+=b.vx*dt;b.z+=b.vz*dt;b.h+=b.vh*dt-4.905*dt*dt;b.vh-=9.81*dt;
    b.spin=(b.spin+Math.hypot(b.vx,b.vz)*dt/b.r)%(2*Math.PI);
    if(basket){
      if(oldX<42.69&&b.x>=42.69&&Math.abs(b.z-86)<1&&b.h>2.66&&b.h<4.02){b.x=42.69;b.vx*=-.69;}
      const dx=b.x-42.4,dz=b.z-86,d=Math.hypot(dx,dz),dh=b.h-3.05;
      if(oldH>=3.05&&dh<0&&d<=.115&&b.worth){g.points+=b.worth;b.worth=0;b.vx*=.34;b.vz*=.34;}
      const radial=d-.24,n=Math.hypot(radial,dh);
      if(n<.129&&d>.001&&n>.0001){
        const nx=dx/d*radial/n,nz=dz/d*radial/n,ny=dh/n;
        const proj=nx*b.vx+nz*b.vz+ny*b.vh;
        if(proj<0){b.vx-=1.62*proj*nx;b.vz-=1.62*proj*nz;b.vh-=1.62*proj*ny;}
      }
    }else{
      // The posts and crossbar can send a shot back into play. Below knee
      // height another player can also trap a pass or block a shot.
      if(Math.abs(b.x-40)>9.7){
        const x=b.x<40?30:50;
        post(b,x,b.z<71?69.35:72.65,clamp(b.h,0,2.1),.05);
        post(b,x,clamp(b.z,69.35,72.65),2.1,.05);
      }
      if(b.h<.58)for(const person of players){
        const p=person.player;
        if(!person.drive.id&&p.id!==b.by&&Math.abs(p.x-b.x)<.4&&Math.abs(p.z-b.z)<.4){
          const speed=Math.hypot(b.vx,b.vz);
          post(b,p.x,p.z,b.h,.23);
          if(speed<7.1&&dist(b,p)<.35){b.vx*=.17;b.vz*=.17;}
        }
      }
      if(Math.abs(b.x-40)>10.11&&Math.abs(b.z-71)<1.54&&b.h<1.98){
        g.goals[b.x>40?0:1]++;b.wait=1.6;b.vx=b.vh=b.vz=0;b.h=b.r;return;
      }
    }
    const x=basket?37:40,z=basket?86:71;
    const wx=basket?6.48:10.12,wz=basket?4.7:5.91;
    if(Math.abs(b.x-x)>wx){b.x=x+Math.sign(b.x-x)*wx;b.vx*=-.62;}
    if(Math.abs(b.z-z)>wz){b.z=z+Math.sign(b.z-z)*wz;b.vz*=-.62;}
    if(b.h<=b.r){
      b.h=b.r;b.vh=b.vh<-.48?-b.vh*(basket?.77:.57):0;
      const drag=b.vh?.91:Math.exp(-1.85*dt);
      b.vx*=drag;b.vz*=drag;
      if(Math.hypot(b.vx,b.vz)<.10)b.vx=b.vz=0;
    }
  }
  function bowling(a,dt,time){
    const b=a.ball;if(!b)return;
    b.x+=b.vx*dt;b.z+=b.vz*dt;
    if(Math.abs(b.x-15)>.55){b.gutter=true;b.vx=0;b.x=b.x<15?14.34:15.66;}
    // Transfer momentum on impact, then propagate pin-to-pin hits. Fallen
    // pins persist into the second throw but are swept from the lane.
    for(const q of a.rack){
      if(q.swept)continue;
      if(!b.gutter&&!q.tilt&&Math.hypot(q.x-b.x,q.z-b.z)<.187){
        q.tilt=.01;q.vx=clamp((q.x-b.x)*19,-3.3,3.3);q.vz=b.vz*.73;
        b.vx-=q.vx*.12;b.vz*=.93;
      }
      if(!q.tilt)continue;
      q.tilt=Math.min(1.48,q.tilt+dt*6.8);
      q.x=clamp(q.x+q.vx*dt,14.31,15.69);q.z=Math.max(-126.72,q.z+q.vz*dt);
      q.vx*=Math.exp(-dt*3.2);q.vz*=Math.exp(-dt*3.2);
      for(const other of a.rack)if(!other.tilt&&Math.hypot(q.x-other.x,q.z-other.z)<.205){
        other.tilt=.01;other.vx=(other.x-q.x)*13+q.vx*.49;other.vz=q.vz*.83;
      }
    }
    if(b.z<-129.8){
      a.last=a.rack.filter(q=>q.tilt).length;
      delete a.ball;
      a.note=a.last===10?(a.tries===1?'Страйк!':'Спэр!'):a.last+' из 10';
      a.until=time+2.6;
      // The short house game counts fallen pins over five frames. It does
      // not grant a strike a second ball or score the same pin twice.
      if(a.last===10||a.tries===2){
        a.score+=a.last;
        if(a.frame===5)a.over=true;
        else {a.rack=pins();a.tries=0;a.frame++;a.aim=[-.28,.32,-.38,.26,-.33][a.frame-1];}
      }else for(const q of a.rack)if(q.tilt)q.swept=true;
    }
  }
  function tick(s,w,input,dt,players=[s]){
    const l=s.leisure,g=l.shared,p=s.player,key=p.leisure;
    if(players[0]===s){
      if(g.machine&&!players.some(q=>q.player.id===g.machine.who&&q.leisure.play))delete g.machine;
      if(g.alley.owner&&!players.some(q=>q.player.id===g.alley.owner&&q.player.leisure==='aim'))g.alley={rack:pins(),last:g.alley.last,tries:0};
      if(g.basket.owner&&!players.some(q=>q.player.id===g.basket.owner&&q.player.dribbling))g.basket=ball(37,86,.12);
      if(g.race.runners.length)race(s,g,players,dt);
      const n=Math.max(1,Math.ceil(dt/.005));
      for(let j=0;j<n;j++){
        advanceBall(g,g.foot,dt/n,false,players);advanceBall(g,g.basket,dt/n,true,players);
        if(g.alley.ball)bowling(g.alley,dt/n,s.elapsed);
      }
    }
    const b=g.basket;
    if(b.owner===p.id){
      if(!inside(p,37,86,6.6,4.7)||s.drive.id||busy(s)){delete p.dribbling;g.basket=ball(37,86,.12);}
      else{
        b.x=p.x+.34*Math.cos(p.heading)+.31*Math.sin(p.heading);
        b.z=p.z+.34*Math.sin(p.heading)-.31*Math.cos(p.heading);
        b.h=.12+.88*Math.abs(Math.sin(s.elapsed*5.25));b.spin=s.elapsed*3;
      }
    }
    for(const stamp of ['kickAt','shotAt','rollAt'])if(s.elapsed-p[stamp]>.65)delete p[stamp];
    if(!key)return false;
    if(s.drive.id||p.onLake&&s.season==='winter'){release(s,w);return true;}
    const side=clamp(input.strafe||0,-1,1),throttle=clamp(input.forward||0,-1,1),age=s.elapsed-l.start;
    if(key==='pit-in')p.z=clamp(p.z-throttle*dt*1.48,83.96,87.68);
    if(key==='aim'&&!g.alley.ball)g.alley.aim=clamp(g.alley.aim+side*dt*.69,-.74,.74);
    if(key==='play'){
      const a=l.play,m=g.machine;
      if(!m){release(s,w);return true;}
      if(!a.done){
        if(a.rhythm){
          m.pos=.28*(a.cue[a.index]==='A'?-1:1);
          const tap=side&&side!==a.side;
          if(tap||s.elapsed-a.stamp>2.1){
            const hit=!!tap&&a.cue[a.index]===(side<0?'A':'D');
            arcade(s,hit);
            if(!hit||++a.index===a.cue.length){
              const rounds=['AD','DA','DD','AA','ADA','DDA','ADD','DAD'];
              a.cue=rounds[(a.score+10-a.left)%rounds.length];a.index=0;
            }
          }
          a.side=side;
        }else m.pos=.33*Math.sin((s.elapsed-a.stamp)*(3+a.score*.34)-1.57);
      }
    }
    if(key==='climb'){
      p.moving=true;
      const f=clamp(age/2.5,0,1);
      p.z=f<.68?38.8-3.1*f/.68:35.7-1.8*(f-.68)/.32;p.lift=1.68+3.32*Math.min(1,f/.68);
      if(f>=1){p.leisure='top';p.moving=false;}
    }
    if(key==='jump'){
      p.z=33.9-3.8*age;p.lift=5+1.94*age-4.905*age*age;
      if(p.lift< -1.24){p.leisure='dip';g.splash=s.elapsed;g.splashZ=p.z;}
    }
    if(key==='dip')p.lift=-1.24+.038*Math.cos(s.elapsed*3);
    if(key==='jet'||key==='raft'){
      const jet=key==='jet';
      p.heading=(p.heading+side*dt*(jet?1.87:1.28))%(2*Math.PI);
      const target=throttle*(jet?(throttle<0?3.2:13.6):1.54);
      p.jetSpeed+=(target-p.jetSpeed)*(1-Math.exp(-dt*(jet?1.45:2.28)));
      const x=p.x+Math.sin(p.heading)*p.jetSpeed*dt,z=p.z-Math.cos(p.heading)*p.jetSpeed*dt;
      if(((x+48)/30.42)**2+((z-14)/22.42)**2<1&&!inside({x,z},-48,36,2.2,3.8)&&
        !players.some(q=>q!==s&&q.player.onLake&&close(q.player,x,z,2))&&!s.boats?.some(q=>close(q,x,z,2.68))){
        p.x=x;p.z=z;
      }else p.jetSpeed=0;
      p.lift=(jet?.13:-.39)+.038*Math.sin(s.elapsed*3.1);
    }
    return true;
  }
  globalThis.Leisure={build,near,actions,interact,tick,share};
})();
