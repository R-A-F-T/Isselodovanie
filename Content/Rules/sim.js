/* A Long Life. Чистая модель: без DOM, времени компьютера и побочных эффектов.
   Единицы мира — метры, step получает секунды активной игры. */
(() => {
  'use strict';
  const RULES = Object.freeze({version:1, daySeconds:420, daysPerSeason:3, startHour:8, weatherSeconds:72, halfSize:135, reach:5.2, walk:5.15, run:8, eventSeconds:52});
  const seasons=['spring','summer','autumn','winter'];
  const seasonNames={spring:'Весна',summer:'Лето',autumn:'Осень',winter:'Зима'};
  const weatherNames={clear:'Ясно',rain:'Дождь',fog:'Туман',snow:'Снег'};
  const animalNames={deer:'Олень',wolf:'Волк',bear:'Чёрный медведь',moose:'Лось',dog:'Бродячая собака'};
  const clamp=(n,lo,hi)=>Math.min(hi,Math.max(lo,n));
  const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
  const result=(ok,message)=>({ok,message});
  const entry=(id,name,description,usable=false,extra={})=>[id,{name,description,usable,...extra}];
  const items=Object.fromEntries([
    entry('log','Брёвна','Лесная делянка и плавник. Каркас дома, заготовка для досок.'),
    entry('board','Доски','Штабеля у мельницы или распил брёвен.'),entry('fiber','Волокно','Сухие стебли в лесном подлеске.'),
    entry('bark','Кора','Валежник у старой делянки.'),entry('resin','Смола','Пролежавшие в лесу хвойные брёвна.'),
    entry('stone','Камень','Выработки у уреза воды.'),entry('clay','Глина','Береговые ямы под наносным илом.'),
    entry('reed','Камыш','Сухие метёлки в заводях.'),entry('berry','Ягоды','Спелые кусты и старые запасы. Восстанавливают сытость.',true),
    entry('mushroom','Грибы','Лесные поляны. Восстанавливают сытость.',true),entry('herb','Травы','Лесной сбор. В игре восстанавливает немного здоровья.',true),
    entry('fish','Рыба','Улов у рыбацкой пристани. Восстанавливает сытость.',true),entry('meat','Мясо','Добыча с промысла. Еда и подношение собаке.',true),
    entry('hide','Шкура','Добыча с промысла или обмен.'),entry('water','Вода','Питьевая вода в лагере и у родника.',true),
    entry('ice','Лёд','Зимний запас с поверхности заводи.'),entry('scrap','Металлолом','Разбор содержимого ящиков.'),
    entry('wire','Провод','Арматура старой мастерской.'),entry('bolt','Болты','Столярные и ремонтные ящики.'),
    entry('cloth','Ткань','Шкафчики и посылки.'),entry('glass','Стекло','Разбор окон и приборов в городе.'),
    entry('can','Банки','Пустые жестянки на пристани и в городе.'),entry('salt','Соль','Закрытые кладовые.'),
    entry('belt','Ремень','Запчасть со склада или обмен с артелью.'),
    entry('cord','Шнур','Универсальная связка для строительства и рыбалки.'),entry('rod','Удочка','Даёт возможность ловить рыбу у пристаней.'),
    entry('cassette','Ледовая кассета','Зимний модуль для домашнего погреба.'),entry('coat','Подкладка','Постоянно сокращает потери тепла.'),
    entry('stew','Походный паёк','Запас для долгого пути и ночёвок.',true),entry('lamp','Фонарь','Ночная подсветка тропы. Включайте в рюкзаке.',true),
    entry('patch','Латка','Позволяет сшить подкладку.'),entry('raincoat','Непромокаемая накидка','Снижает потери тепла под дождём.'),
    entry('cash','Купюры по 100 ₽','Наличные для магазина «Фасоль» и эвакуатора.'),
    entry('fir_bough','Пихтовые ветки','Ароматный настой для русской бани.'),
    entry('garage_lemon','Garage Lemon','Слабоалкогольный напиток, 6,9%.',true,{alcohol:14}),
    entry('okhota','Охота Крепкое','Крепкое светлое пиво, 8,1%.',true,{alcohol:20}),
    entry('baltika9','Балтика 9','Крепкий лагер, 8%.',true,{alcohol:19}),
    entry('russian_standard','Русский Стандарт','Водка, 40%.',true,{alcohol:55}),
    entry('five_lakes','Пять Озёр','Водка, 40%.',true,{alcohol:55}),
    entry('nemiroff','Nemiroff Original','Водка украинского происхождения, 40%.',true,{alcohol:58}),
    entry('cigarettes','Сигареты','Пачка из магазина. Курение ненадолго снимает дрожь, но отнимает здоровье и силы.',true)
    ,entry('beer_crate','Ящик «Охоты»','12 бутылок. Можно переносить и класть в багажник.',true)
  ]);
  const recipes=[
    {id:'cord',name:'Шнур',cost:{fiber:2},station:'field',description:'Сплести связку для дома или удочки.'},
    {id:'boards',name:'Распилить бревно',cost:{log:1},out:{board:2},station:'bench',description:'Две доски из одного бревна.'},
    {id:'rod',name:'Удочка',cost:{reed:2,cord:1,wire:1},station:'bench',description:'Открывает рыбалку на пристани.',unique:true},
    {id:'cassette',name:'Ледовая кассета',cost:{ice:2,can:1,salt:1,resin:1},station:'bench',season:'winter',description:'Установка в погребе уменьшает порчу припасов один год.'},
    {id:'patch',name:'Латка',cost:{cloth:1,bark:1},station:'field',description:'Заготовка для тёплой подкладки.'},
    {id:'coat',name:'Тёплая подкладка',cost:{hide:1,patch:1,cord:1},station:'bench',description:'Уменьшает охлаждение на холоде.',unique:true},
    {id:'raincoat',name:'Накидка',cost:{cloth:2,resin:1,cord:1},station:'bench',description:'Защищает от потери тепла под дождём.',unique:true},
    {id:'stew',name:'Походный паёк',cost:{fish:1,mushroom:1,salt:1},out:{stew:2},station:'bench',description:'Два пайка для привала или дороги.'},
    {id:'lamp',name:'Карманный фонарь',cost:{scrap:1,wire:1,glass:1,bolt:1},station:'bench',description:'Включаемый свет — ориентир на ночном маршруте.',unique:true}
  ];
  const skills=[
    {id:'track',branch:'Проводник',name:'Взять след',description:'Пометить ближайшего зверя на 55 секунд.'},
    {id:'stealth',branch:'Проводник',name:'Тихий проход',requires:'track',description:'На 45 секунд звери замечают вас только вблизи.'},
    {id:'strip',branch:'Мастер',name:'Полевой разбор',description:'Разобрать банку на лом и провод.'},
    {id:'mobile',branch:'Мастер',name:'Выездной верстак',requires:'strip',description:'Развернуть полевое рабочее место на 30 секунд.'},
    {id:'forecast',branch:'Связной',name:'Запрос сводки',description:'Получить точное время следующего погодного фронта.'}
  ];
  const achievements=[
    ['home','Адрес без улицы','Построить собственное жильё.'],['cellar','На потом','Оснастить дом погребом.'],
    ['bridge','Сухие ноги','Получить мирный пропуск через мост.'],['january','Кусочек января','Вставить зимнюю кассету в погреб.'],
    ['fieldguide','Пятеро в кадре','Зарисовать пять видов животных.'],['run','Рыба по расписанию','Выловить рыбу во время кормового хода.'],
    ['meter','Старый счётчик','Вернуть мельничную динамо в строй.'],['back','На обороте','Прочитать двенадцать находок.'],
    ['year','Долгая вахта','Дожить до следующей весны.'],['dogmeal','Обед на двоих','Угостить собаку мясом.'],
    ['driver','Своя полоса','Сесть за руль российского автомобиля.'],['bath','С лёгким паром','Поддать пихтового настоя в бане.'],
    ['pingpong','Первая подача','Сыграть партию в настольный теннис.']
  ].map(([id,name,description])=>({id,name,description}));
  const homeCost={log:4,board:3,cord:1}, cellarCost={stone:3,clay:2,board:2};
  const HOUSES=[
    [-11,68,8,7,3.8],[16,71,7,5,3],[-37,-31,10,9,5],[-58,-40,9,12,4],[-39,-17,7,6,3],
    [49,-24,6,6,3], [52,-61,10,8,7],[52,-81,10,11,6],[82,-67,12,8,5],[67,-97,8,7,4],
    [88,-89,10,7,6],[34,-101,12,9,6],[104,-67,9,8,8],[100,-105,9,8,5],[-85,42,7,6,3.6]
  ];
  const LAKES=[{x:-48,z:14,rx:32,rz:24},{x:67,z:-41,rx:49,rz:9}];
  const ROUTES=[
    [0,87,0,49,6],[0,49,-18,20,5],[0,49,12,38,5],[12,38,37,-12,6],[37,-12,39,-28,6],
    [39,-28,39,-54,6],[39,-54,69,-68,7],[69,-68,73,-105,6],[69,-68,107,-68,6],
    [-18,20,-11,-10,4],[-11,-10,-47,-26,5],[-47,-26,-79,-8,5],[-79,-8,-84,3,4],
    [-47,-26,10,-66,4],[10,-66,39,-54,4],[0,49,-45,42,4],[-45,42,-85,42,4],
    [0,80,20,105,9],[20,105,52,105,9],[52,105,58,116,9],[58,116,72,116,9],[72,116,80,105,9],
    [52,105,58,94,9],[58,94,72,94,9],[72,94,80,105,9],[80,105,124,70,9],[124,70,124,-112,9],
    [124,-78,91,-78,9]
  ];
  const fixed=[
    ['camp','camp',0,69,'Лесная стоянка'],['bench','bench',7,61,'Стол обходчицы'],
    ['plot-pine','plot',12,38,'Поляна у сосен'],['plot-shore','plot',-84,3,'Участок у заводи'],['plot-town','plot',72,-89,'Двор у депо'],
    ['water','water',-17,29,'Родник'],['dock','fish',-17,17,'Рыбацкий настил'],['dock-city','fish',62,-29,'Понтон протоки'],
    ['mill','mill',-47,-26,'Мельница с динамо'],['gate','gate',39,-28,'Мостовая вахта'],['town','town',69,-68,'Где-то на Урале'],
    ['fasol','store',88,-78,'Магазин «Фасоль» 24 часа'],['garage','garage',54,-84,'Гараж «Автосервис»'],
    ['banya','banya',103,-99,'Русская баня'],['tennis','tennis',78,-96,'Стол для настольного тенниса'],
    ['highway','sign',124,40,'А-310 · Троицк — Челябинск'],['motherland','monument',65,105,'Родина-мать · развязка']
  ];
  // The plot marker is on the veranda. Only the closed cabin behind it is solid.
  const homeShell=Object.freeze({width:4.7,depth:4.9,setback:3});
  const homePlots=new Map(fixed.filter(p=>p[1]==='plot').map(p=>[p[0],{x:p[2],z:p[3]}]));
  function insideHome(plot,x,z){
    const clearance=.20;
    return plot && Math.abs(x-plot.x)<homeShell.width/2+clearance
      && Math.abs(z-(plot.z-homeShell.setback))<homeShell.depth/2+clearance;
  }
  function recoverAtPorch(s){
    const plot=homePlots.get(s.home.siteId);
    if(insideHome(plot,s.player.x,s.player.z)){
      s.player.x=plot.x;
      s.player.z=plot.z;
    }
  }
  const clusters=[
    ['logs',-6,54,'Валежник у тропы','wood',{log:5,fiber:3,bark:2,resin:1}],
    ['stack',-19,43,'Штабель у волока','workshop',{board:3,wire:1,bolt:1}],
    ['bank',-15,4,'Глинистый уступ','stone',{stone:4,clay:3}],
    ['reeds',-20,32,'Камышовая отмель','reeds',{reed:3,fiber:2,can:1}],
    ['grove',5,46,'Ягодная поляна','thicket',{berry:4,herb:1,fiber:2}],
    ['beds',20,17,'Лесные грядки','food',{mushroom:3,herb:1}],
    ['swale',-66,44,'Излучина с плавником','wood',{log:5,resin:2,reed:2}],
    ['millstock',-55,-16,'Штабель мельницы','workshop',{board:4,belt:1,bolt:2}],
    ['tools',-31,-24,'Слесарный шкаф','debris',{wire:2,scrap:3,cloth:2,belt:1}],
    ['quarry',-69,-13,'Старая выработка','stone',{stone:4,clay:3}],
    ['copse',-82,-29,'Осинник','thicket',{fiber:3,mushroom:2,berry:3}],
    ['citybox',63,-59,'Ящики мастерской','debris',{can:2,scrap:2,glass:1,wire:1,bolt:2,belt:1}],
    ['store',82,-79,'Кладовая артели','food',{salt:3,cloth:2,can:1,berry:2}],
    ['bridgepile',28,-21,'Запас мостовой вахты','workshop',{board:3,log:2,bark:2,resin:1}],
    ['gravel',52,-95,'Глинистый двор','stone',{stone:4,clay:3}],
    ['fir',-5,-61,'Еловый бурелом','wood',{log:5,bark:2,fiber:2,resin:1,fir_bough:2}]
  ];
  function hash(seed,index){let a=(seed^Math.imul(index+19,0x9e3779b1))>>>0;a=Math.imul(a^(a>>>16),0x85ebca6b);a=Math.imul(a^(a>>>13),0xc2b2ae35);return(a^(a>>>16))>>>0;}
  function noise(seed,i){return hash(seed,i)/4294967296;}
  function inLake(x,z,m=0){return LAKES.some(k=>((x-k.x)/(k.rx+m))**2+((z-k.z)/(k.rz+m))**2<1);}
  function inBuilding(x,z,margin=.42){return HOUSES.some(([bx,bz,w,d])=>Math.abs(x-bx)<w/2+margin&&Math.abs(z-bz)<d/2+margin);}
  const notesList=()=>window.LifeBook?.notes||[];
  function createWorld(s) {
    const sites=fixed.map(([id,kind,x,z,name])=>({id,kind,x,z,name}));
    clusters.forEach(([id,x,z,name,subtype,loot],i)=>{
      const jitter=id==='logs'?0:2.5;
      const xx=x+(noise(s.seed,i*3)-.5)*jitter, zz=z+(noise(s.seed,i*3+1)-.5)*jitter;
      const bag={...loot}, bonus=Object.keys(bag)[hash(s.seed,i*3+2)%Object.keys(bag).length];
      bag[bonus]+=hash(s.seed,i+81)%2;
      sites.push({id,kind:'resource',subtype,x:xx,z:zz,name,loot:bag});
    });
    sites.push({id:'secret',kind:'resource',subtype:'debris',x:12,z:-59,name:'Тайник у опоры',loot:{belt:1,wire:2,can:2,salt:2}});
    for(const car of s.vehicles)sites.push({id:car.id,kind:'vehicle',subtype:car.model,x:car.x,z:car.z,name:car.name});
    return {halfSize:RULES.halfSize,homeShell,sites,roads:ROUTES.map(([x1,z1,x2,z2,width])=>({x1,z1,x2,z2,width})),
      obstacles:HOUSES.map(([x,z,w,d,h])=>({x,z,w,d,h,kind:h>=4?'house':'shed'})),lakes:LAKES.map(k=>({...k}))};
  }
  function anims(seed){
    const groups=[['deer',5,36],['deer',-36,53],['wolf',-56,-62],['wolf',-62,-58],['bear',-92,-27],['moose',-86,22],['dog',44,-60],['dog',74,-59]];
    return groups.map(([kind,ax,az],i)=>{const a=noise(seed,800+i)*Math.PI*2;
      return {id:'animal-'+i,kind,ax,az,x:ax+Math.cos(a)*2,z:az+Math.sin(a)*2,heading:a,mode:'wander',active:true,until:0,attackAt:0,respawn:0,phase:a};});
  }
  function create(seed=Math.floor(Math.random()*4294967296)){
    seed=seed>>>0;
    const bag=Object.fromEntries(Object.keys(items).map(id=>[id,0]));Object.assign(bag,{water:2,berry:3,can:1,cloth:1,cash:14});
    return FleetRules.prepare({version:RULES.version,seed,status:'playing',elapsed:0,day:1,hour:RULES.startHour,season:'spring',weather:'clear',
      player:{x:0,z:73,heading:0,moving:false,sprinting:false},stats:{health:100,food:83,water:88,warmth:91,stamina:100,intoxication:0},
      inventory:bag,home:{siteId:null,cellar:false,food:0,stock:[],coldUntil:0},completed:false,animals:anims(seed),depleted:{},
      skills:[],points:1,notes:[],achievements:[],observed:[],events:[],milestones:[],reputation:{keepers:0,shore:0,depot:0},
      gate:'open',mill:{fixed:false,uses:0,day:0},activeEvent:null,eventIndex:0,fishUntil:0,
      effects:{track:null,trackUntil:0,stealthUntil:0,benchUntil:0,forecastUntil:0,smokeUntil:0,lamp:false},secret:true,secretTaken:false,
      vehicles:[
        {id:'car-lada',model:'lada',name:'ВАЗ-2107',x:3,z:69,heading:0,health:100,speed:0,steer:0},
        {id:'car-niva',model:'niva',name:'Лада Нива',x:58,z:-88,heading:1.57,health:100,speed:0,steer:0},
        {id:'car-uaz',model:'uaz',name:'УАЗ-452 «Буханка»',x:48,z:-80,heading:-1.57,health:100,speed:0,steer:0}
        ,{id:'car-skyline',model:'skyline',name:'Nissan Skyline R34',x:-4,z:76,heading:0,health:100,speed:0,steer:0}
      ],drive:{id:null},held:'',drops:[
        {id:'spawn-vodka',item:'five_lakes',x:1.1,z:73,h:0,vh:0,vx:0,vz:0},
        {id:'spawn-crate',item:'beer_crate',x:-1.3,z:73,h:0,vh:0,vx:0,vz:0},
        {id:'spawn-smokes',item:'cigarettes',x:.6,z:74,h:0,vh:0,vx:0,vz:0}]});
  }
  const clockDay=e=>Math.floor(e/RULES.daySeconds+RULES.startHour/24)+1;
  function weatherAt(seed,t){
    const day=clockDay(t),season=seasons[Math.floor((day-1)/RULES.daysPerSeason)%4],phase=Math.floor(t/RULES.weatherSeconds);
    if(phase===0)return 'clear';
    const list=season==='winter'?['clear','snow','fog','snow','clear']:season==='summer'?['clear','rain','clear','fog','clear']:['clear','rain','fog','clear','rain'];
    return list[hash(seed,phase+303)%list.length];
  }
  function sync(s){
    s.day=clockDay(s.elapsed);s.hour=(RULES.startHour+s.elapsed*24/RULES.daySeconds)%24;
    s.season=seasons[Math.floor((s.day-1)/RULES.daysPerSeason)%4];s.weather=weatherAt(s.seed,s.elapsed);
  }
  function record(s,msg){s.events.push(msg);if(s.events.length>35)s.events.shift();}
  function grant(s,id){if(!s.achievements.includes(id)){s.achievements.push(id);const a=achievements.find(e=>e.id===id);if(a)record(s,'Достижение «'+a.name+'».');}}
  function milestone(s,id){if(!s.milestones.includes(id)){s.milestones.push(id);s.points++;}}
  function add(s,goods){for(const [id,n] of Object.entries(goods))s.inventory[id]=clamp(s.inventory[id]+n,0,99);}
  function has(s,cost){return Object.entries(cost).every(([id,n])=>s.inventory[id]>=n);}
  function spend(s,cost){for(const [id,n] of Object.entries(cost))s.inventory[id]-=n;}
  const amounts=goods=>Object.entries(goods).map(([id,n])=>items[id].name+' ×'+n).join(', ');
  function newDay(s,oldDay){
    if(s.day===oldDay)return;
    const days=s.day-oldDay;
    // Без погреба свежий улов и мясо теряют порции на рассвете. Сухой паёк хранится в рюкзаке.
    let spoiled=0;
    for(let d=oldDay+1;d<=s.day;d++){
      const climate=seasons[Math.floor((d-1)/RULES.daysPerSeason)%4];
      if(climate==='winter')continue;
      for(const id of ['fish','meat']){
        const loss=Math.min(s.inventory[id],climate==='summer'?2:1);
        s.inventory[id]-=loss;spoiled+=loss;
      }
    }
    if(spoiled)record(s,'Свежие припасы в рюкзаке испортились: ×'+spoiled+'. В погребе они хранятся дольше.');
    if(s.home.cellar&&s.home.food){
      let loss=0;for(let day=oldDay+1;day<=s.day;day++)if(day>s.home.coldUntil&&day%3===0)loss++;
      s.home.stock.splice(0,loss);s.home.food=s.home.stock.length;
    }
    if(s.season!=='winter'){
      s.inventory.ice=0;
      // При оттепели персонаж на прежнем льду выходит на ближайший свободный берег.
      if(inLake(s.player.x,s.player.z)&&!walkable(s,s.player.x,s.player.z)){
        let shore=null;
        for(let r=1;r<90&&!shore;r++)for(let i=0;i<32&&!shore;i++){
          const a=i*Math.PI/16,x=s.player.x+r*Math.cos(a),z=s.player.z+r*Math.sin(a);
          if(walkable(s,x,z))shore={x,z};
        }
        if(shore){Object.assign(s.player,shore);s.stats.warmth=Math.max(5,s.stats.warmth-8);record(s,'Лёд отступил. Вы выбрались на берег.');}
      }
    }
    for(const a of s.animals){if(!a.active&&a.respawn<=s.day){a.active=true;a.x=a.ax;a.z=a.az;a.mode='wander';a.until=0;}}
    if(days>0&&s.day>=13)grant(s,'year');
  }
  function bench(s,w){return s.effects.benchUntil>s.elapsed||w.sites.some(p=>(p.kind==='bench'||p.kind==='mill'||p.id===s.home.siteId)&&dist(p,s.player)<6);}
  function availableLoot(s,site){
    const goods={...site.loot};
    if(s.season==='winter'&&['thicket','food'].includes(site.subtype)&&site.id!=='store'){delete goods.berry;delete goods.mushroom;goods.fiber=(goods.fiber||0)+1;}
    if(s.season==='autumn'&&goods.mushroom)goods.mushroom++;
    return goods;
  }
  function craftable(s,w,id){
    const r=recipes.find(v=>v.id===id);if(!r||s.status!=='playing')return result(false,'Рецепт недоступен.');
    if(r.unique&&s.inventory[id])return result(false,'Уже есть.');
    if(r.season&&r.season!==s.season)return result(false,'Собирается зимой.');
    if(r.station==='bench'&&!bench(s,w))return result(false,'Нужен верстак в лагере, дома или на мельнице.');
    if(!has(s,r.cost))return result(false,'Требуются '+amounts(r.cost)+'.');
    return result(true,'Можно собрать.');
  }
  function craft(s,w,id){
    const can=craftable(s,w,id);if(!can.ok)return can;const r=recipes.find(v=>v.id===id);
    spend(s,r.cost);add(s,r.out||{[id]:1});milestone(s,'craft');return result(true,'Готово: '+r.name+'.');
  }
  const foods={berry:10,mushroom:10,fish:23,meat:26,stew:39};
  function use(s,w,id){
    if(id===undefined&&typeof w==='string'){id=w;}
    if(s.status!=='playing'||!s.inventory[id]||!items[id]?.usable)return result(false,'Предмет недоступен.');
    if(id==='lamp'){s.effects.lamp=!s.effects.lamp;return result(true,s.effects.lamp?'Фонарь включён.':'Фонарь выключен.');}
    if(id==='beer_crate'){s.inventory.beer_crate--;s.inventory.okhota=Math.min(99,s.inventory.okhota+12);return result(true,'Открыт ящик: 12 бутылок «Охоты».');}
    if(id==='cigarettes'){
      s.inventory[id]--;s.effects.smokeUntil=s.elapsed+24;s.stats.health=Math.max(0,s.stats.health-2);s.stats.stamina=Math.max(0,s.stats.stamina-6);
      return result(true,'Вы закурили. Дрожь на время стихла, но здоровье −2 и силы −6.');
    }
    const alcohol=items[id].alcohol;
    if(alcohol){
      s.inventory[id]--;s.stats.intoxication=clamp(s.stats.intoxication+alcohol,0,100);s.stats.water=Math.max(0,s.stats.water-alcohol*.16);
      if(s.stats.intoxication>82)s.stats.health=Math.max(0,s.stats.health-5);
      return result(true,items[id].name+' выпито. Опьянение: '+Math.round(s.stats.intoxication)+'/100.');
    }
    const stat=id==='water'?'water':id==='herb'?'health':'food',qty=id==='water'?38:id==='herb'?14:foods[id];
    if(s.stats[stat]>=99)return result(false,'Пока лучше оставить этот запас.');
    s.inventory[id]--;s.stats[stat]=Math.min(100,s.stats[stat]+qty);return result(true,items[id].name+' использованы.');
  }
  function walkable(s,x,z){
    if(Math.abs(x)>RULES.halfSize-1||Math.abs(z)>RULES.halfSize-1||inBuilding(x,z)||insideHome(homePlots.get(s.home.siteId),x,z))return false;
    if(!inLake(x,z)||s.season==='winter')return true;
    return x>=35&&x<=43&&z< -29&&z> -53&&s.gate==='open';
  }
  function inCover(s,w){return w.sites.some(t=>(t.kind==='camp'||t.kind==='mill'||t.kind==='town'||(s.home.siteId&&s.home.siteId===t.id))&&dist(t,s.player)<5.5);}
  function crossedWall(a,b){for(const t of [.25,.5,.75])if(inBuilding(a.x+(b.x-a.x)*t,a.z+(b.z-a.z)*t,.05))return true;return false;}
  function faceDirection(a,dx,dz){if(Math.abs(dx)+Math.abs(dz)>.001)a.heading=Math.atan2(dx,-dz);}
  function wildStep(s,w,dt,underRoof){
    const p=s.player,quiet=s.effects.stealthUntil>s.elapsed;
    for(const a of s.animals){
      if(!a.active)continue;
      let dx=0,dz=0,speed=1;
      const d=dist(a,p),hx=a.ax-a.x,hz=a.az-a.z;
      const visible=d<(quiet?5.5:p.sprinting?22:14)&&!crossedWall(a,p)&&!underRoof;
      const awayX=(a.x-p.x)/(d||1),awayZ=(a.z-p.z)/(d||1);
      const alarm=a.until>s.elapsed,civil=a.kind==='dog'&&a.mode==='friend'&&alarm;
      if(civil){
        a.mode='friend';if(d>4.5){dx=-awayX;dz=-awayZ;speed=2.8;}
      }else if(a.kind==='deer'&&(visible||Math.abs(d)<4)){
        a.mode='flee';dx=awayX;dz=awayZ;speed=d<8?4.7:2.5;
      }else if(a.kind==='moose'&&visible&&d<7){
        a.mode=d<3.2?'charge':'warn';if(d<4.2){dx=-awayX;dz=-awayZ;speed=2.5;}
      }else if(a.kind==='bear'&&visible&&d<12){
        a.mode=d<6?'chase':'warn';dx=-awayX;dz=-awayZ;speed=d<6?3:.65;
      }else if(a.kind==='wolf'&&(visible||alarm)&&!underRoof&&d<27&&Math.hypot(hx,hz)<28){
        a.mode=d<5.4?'chase':'circle';
        if(visible){for(const pack of s.animals)if(pack.kind==='wolf'&&dist(a,pack)<14)pack.until=s.elapsed+2.5;}
        const injured=s.stats.health<45;
        dx=-awayX+(d>5&&!injured?awayZ:0);dz=-awayZ-(d>5&&!injured?awayX:0);speed=injured?3.9:d<5?2.8:1.55;
      }else if(a.kind==='dog'&&visible&&d<13){
        a.mode=d<3.1?'chase':'bark';dx=-awayX;dz=-awayZ;speed=d<6?.9:.2;
        for(const dog of s.animals)if(dog!==a&&dog.kind==='dog'&&dist(a,dog)<35&&dog.mode!=='friend')dog.until=s.elapsed+3;
      }else{
        a.mode='wander';
        const pace=a.kind==='bear'?.12:.17,t=s.elapsed*pace+a.phase;
        const rad=a.kind==='deer'?5:a.kind==='dog'&&alarm?7:4;
        const tx=a.ax+Math.sin(t)*rad,tz=a.az+Math.cos(t*.74)*rad;
        dx=tx-a.x;dz=tz-a.z;speed=Math.min(1.3,Math.hypot(dx,dz));
      }
      const length=Math.hypot(dx,dz);
      if(length>.001){
        faceDirection(a,dx,dz);const nx=a.x+dx/length*speed*dt,nz=a.z+dz/length*speed*dt;
        if(!inBuilding(nx,a.z)&&!inLake(nx,a.z)&&Math.abs(nx)<131)a.x=nx;
        if(!inBuilding(a.x,nz)&&!inLake(a.x,nz)&&Math.abs(nz)<131)a.z=nz;
      }
      if(!underRoof&&!civil&&a.kind!=='deer'&&d<2.1&&a.attackAt<=s.elapsed){
        const harm=({bear:13,wolf:6,moose:10,dog:4})[a.kind];
        s.stats.health=Math.max(0,s.stats.health-harm);a.attackAt=s.elapsed+5;
        record(s,animalNames[a.kind]+' теснит вас. Отойдите в укрытие.');
      }
    }
  }
  function active(s,a){return s.elapsed<a.until;}
  const eventDefs=[
    {id:'parcel',name:'Посылка вниз по течению',text:'У кромки воды застрял посылочный ящик.',label:'Поднять посылку',region:'shore'},
    {id:'ring',name:'Грибной круг',text:'Ровный круг светлых шляпок проступил у тропы.',label:'Собрать грибы',region:'forest'},
    {id:'phone',name:'Звонок без абонента',text:'Старая трубка позвонила один раз. В крышке записка.',label:'Снять трубку'},
    {id:'squall',name:'Боковой дождь',text:'Порыв ветра гонит косую стену дождя.'},
    {id:'fishrun',name:'Ход рыбы',text:'Над заводью кружат чайки. Ближайший улов удвоится.'},
    {id:'beltdeal',name:'Ремень на обмен',text:'Артель оставила короб обмена: ремень за две горсти ягод.',label:'Обменять 2 ягод на ремень'},
    {id:'snowprint',name:'След на снегу',text:'Свежий след пересекает тропу и уходит под ели.',label:'Осмотреть след'}
  ];
  function eventRoll(s,w){
    const p=s.player,closeWater=w.lakes.some(l=>Math.hypot(p.x-l.x,p.z-l.z)<Math.max(l.rx,l.rz)+38);
    const pool=eventDefs.filter(e=>{
      if(e.id==='squall')return s.weather==='rain';if(e.id==='snowprint')return s.season==='winter';
      if(e.id==='ring')return s.season!=='winter'&&p.z> -38;
      if(e.id==='fishrun'||e.id==='parcel')return closeWater;
      if(e.id==='phone')return s.notes.length<notesList().length;
      return true;
    });
    const e=pool[hash(s.seed,s.eventIndex+460)%pool.length];
    s.activeEvent={id:e.id,until:s.elapsed+70,siteId:null};
    if(e.id==='squall'){
      const safe=inCover(s,w)||s.inventory.raincoat>0;if(!safe)s.stats.warmth=Math.max(0,s.stats.warmth-9);
      record(s,e.name+'. '+(safe?'Вы остались в тепле.':'Тепло −9.'));return;
    }
    if(e.id==='fishrun'){s.fishUntil=s.elapsed+100;record(s,e.name+'. '+e.text);return;}
    const candidates=w.sites.filter(q=>{
      if(e.id==='parcel')return q.kind==='water'||q.kind==='fish';
      if(e.id==='ring')return q.subtype==='food'||q.subtype==='thicket';
      if(e.id==='beltdeal')return q.kind==='town'||q.kind==='gate'||q.kind==='mill';
      return ['camp','bench','mill','town','gate','plot'].includes(q.kind);
    }).sort((a,b)=>dist(p,a)-dist(p,b));
    const site=candidates[0];s.activeEvent.siteId=site.id;
    record(s,e.name+' · '+site.name+'. '+e.text);
  }
  function step(s,w,input={},dt=0){
    if(s.status!=='playing'||!Number.isFinite(dt)||dt<=0)return;
    const time=Math.min(.5,dt),parts=Math.ceil(time/.025),part=time/parts;
    // Подшаг движения сохраняет коллизии на слабом устройстве.
    for(let i=0;i<parts;i++){
      const p=s.player,st=s.stats,oldDay=s.day;
      const forward=clamp(input.forward||0,-1,1),side=clamp(input.strafe||0,-1,1),yaw=input.yaw||0;
      const car=s.drive.id&&s.vehicles.find(v=>v.id===s.drive.id);
      let run=false;
      if(car){
        FleetRules.drive(s,w,input,part);
      }else{
        const drunk=st.intoxication/100,wobble=Math.sin(s.elapsed*2.7)*drunk*.48;
        const norm=Math.max(1,Math.hypot(forward,side)),vx=(forward*Math.sin(yaw+wobble)+side*Math.cos(yaw))/norm,vz=(-forward*Math.cos(yaw+wobble)+side*Math.sin(yaw))/norm;
        p.heading=yaw;run=Boolean(input.sprint&&st.stamina>4&&(forward||side));
        const speed=(run?RULES.run:RULES.walk)*(input.crouch?.46:1)*(1-drunk*.25);
        const x=p.x,z=p.z,nx=x+vx*speed*part,nz=z+vz*speed*part;
        if(walkable(s,nx,p.z))p.x=nx;if(walkable(s,p.x,nz))p.z=nz;
        p.moving=dist(p,{x,z})>.0001;p.sprinting=run&&p.moving;
      }
      FleetRules.drops(s,part);s.elapsed+=part;sync(s);newDay(s,oldDay);
      const sheltered=inCover(s,w),night=s.hour<6||s.hour>=20;
      const cold=(s.season==='winter'?.24:s.season==='autumn'?.09:.015)+(night?.105:0)+(s.weather==='rain'?(s.inventory.raincoat?.04:.15):s.weather==='snow'?.12:0);
      st.warmth=clamp(st.warmth+part*(sheltered?1.4:(s.season!=='winter'&&!night&&s.weather==='clear'?.05:0)-cold*(s.inventory.coat?.45:1)),0,100);
      st.water=clamp(st.water-part*(run?.125:.072),0,100);st.food=clamp(st.food-part*(run?.095:.055),0,100);
      st.stamina=clamp(st.stamina+part*(p.sprinting?-7.7:p.moving?3.7:8),0,100);
      st.intoxication=clamp(st.intoxication-part*.085,0,100);
      const harm=(st.water<5?.45:0)+(st.food<5?.37:0)+(st.warmth<6?.46:0);
      st.health=clamp(st.health+part*(harm?-harm:sheltered&&st.warmth>50&&st.food>28&&st.water>28?.14:0),0,100);
      wildStep(s,w,part,sheltered);
      // Free play has no timed story encounters.
      s.activeEvent=null;
      s.eventIndex=Math.floor(s.elapsed/RULES.eventSeconds);
      if(st.health<=0){s.status='lost';p.moving=p.sprinting=false;return;}
      for(const v of s.vehicles){if(v!==car)v.steer*=Math.exp(-7*part);const site=w.sites.find(q=>q.id===v.id);if(site){site.x=v.x;site.z=v.z;site.heading=v.heading;}}
    }
  }
  function nearest(s,w){
    const p=s.player;
    if(s.drive.id){
      const car=s.vehicles.find(v=>v.id===s.drive.id);
      if(car)return {...car,kind:'vehicle',subtype:car.model,distance:0};
    }
    const tangible=w.sites.filter(t=>!(t.kind==='lore'&&s.notes.includes(t.noteIndex))&&!(t.id==='secret'&&(!s.secret||s.secretTaken)));
    const byRange=(a,b)=>dist(a,p)-dist(b,p);
    const candidates=tangible.filter(q=>dist(q,p)<=RULES.reach).sort(byRange);
    const animal=s.animals.filter(a=>{
      if(!a.active||dist(p,a)>17||crossedWall(p,a))return false;
      const d=dist(p,a)||1,facing=((a.x-p.x)*Math.sin(p.heading)-(a.z-p.z)*Math.cos(p.heading))/d;
      return d<3||facing>.74;
    }).sort(byRange)[0];
    const site=candidates[0];
    if(animal&&(!site||dist(p,animal)<dist(p,site)-.85))return {...animal,name:animalNames[animal.kind],kind:'animal',species:animal.kind,distance:dist(p,animal)};
    return site?{...site,distance:dist(p,site)}:null;
  }
  function canPay(s,cost){return has(s,cost)?null:amounts(cost);}
  function actions(s,w){
    const t=nearest(s,w);if(!t||s.status!=='playing')return [];
    const opts=[];const a=(id,label,disabled=null)=>opts.push({id,label,enabled:!disabled,reason:disabled||''});
    if(t.id===s.activeEvent?.siteId){
      const e=eventDefs.find(v=>v.id===s.activeEvent.id);if(e?.label)a('event',e.label,e.id==='beltdeal'&&!has(s,{berry:2})?'Нужны 2 ягод':null);
    }
    if(t.kind==='resource'){
      const spent=s.depleted[t.id]>s.day;
      a('gather',spent?'Место обследовано':'Собрать припасы',spent?'Новые припасы на '+s.depleted[t.id]+'-й день':null);
    }
    if(t.kind==='lore')a('read','Прочитать находку');
    if(t.kind==='camp'||t.kind==='water')a('water','Наполнить фляги',s.inventory.water>=5?'Фляги полны':null);
    if(t.kind==='water'||t.kind==='fish'){
      if(s.season==='winter')a('ice','Взять лёд',s.inventory.ice>=6?'Запас льда полон':null);
      if(t.kind==='fish')a('fish','Закинуть удочку',!s.inventory.rod?'Нужна удочка':s.depleted['fish-'+t.id]>s.day?'Рыба ушла до следующего дня':null);
    }
    if(t.kind==='bench')a('table','Осмотреть верстак');
    if(t.kind==='plot'){
      if(!s.home.siteId)a('build','Возвести дом',canPay(s,homeCost));
      else if(s.home.siteId!==t.id)a('site','Осмотреть площадку');
      else{
        if(!s.home.cellar)a('cellar','Оборудовать погреб',canPay(s,cellarCost));
        else{
          const carried=storageChoices(s),stored=[...new Set(s.home.stock)];
          if(!carried.length)a('store','Оставить еду в погребе','Нужна еда');
          carried.forEach((key,i)=>a(i?'store-'+key:'store','Оставить: '+items[key].name,s.home.food>=12?'Погреб полон':null));
          if(!stored.length)a('retrieve','Взять еду из погреба','Погреб пуст');
          stored.forEach((key,i)=>a(i?'retrieve-'+key:'retrieve','Забрать: '+items[key].name));
          if(s.home.coldUntil<=s.day)a('install','Вставить ледовую кассету',canPay(s,{cassette:1}));
        }
      }
    }
    if(t.kind==='camp'||t.id===s.home.siteId)a('sleep','Ночевать до 08:00',!firstFood(s)||!s.inventory.water?'Нужны 1 еда и 1 вода':null);
    if(t.kind==='mill'){
      if(!s.mill.fixed)a('fix','Починить динамо',canPay(s,{belt:1,bolt:1}));
      else a('cut','Включить станок',!s.inventory.log?'Нужно одно бревно':s.mill.day===s.day&&s.mill.uses>=(s.season==='spring'?2:1)?'Дневная энергия исчерпана':s.season==='winter'&&!s.inventory.belt?'Привод замёрз, нужен сменный ремень':null);
      a('table','Осмотреть верстак');
    }
    if(t.kind==='town'){
      a('barter','Обменять 2 рыбы на соль и ремень',canPay(s,{fish:2}));
      a('supplies','Обследовать городскую кладовую',s.depleted.town>s.day?'Кладовая пуста до '+s.depleted.town+'-го дня':null);
    }
    if(t.kind==='store'){
      const buy=(id,label,price)=>a('buy-'+id,label+' · '+price+'00 ₽',s.inventory.cash<price?'Недостаточно наличных':null);
      buy('garage_lemon','Купить Garage Lemon',2);buy('okhota','Купить «Охота Крепкое»',2);buy('baltika9','Купить «Балтика 9»',2);
      buy('russian_standard','Купить «Русский Стандарт»',6);buy('five_lakes','Купить «Пять Озёр»',5);buy('nemiroff','Купить Nemiroff',6);
      buy('cigarettes','Купить сигареты',2);
      buy('beer_crate','Купить ящик «Охоты»',20);
    }
    if(t.kind==='banya')a('steam','Поддать пихтового настоя на стены',canPay(s,{water:1,fir_bough:1}));
    if(t.kind==='tennis')a('pingpong','Сыграть партию в настольный теннис',s.stats.stamina<12?'Нужно 12 сил':null);
    if(t.kind==='vehicle'){
      const car=s.vehicles.find(v=>v.id===t.id),garage=w.sites.find(v=>v.id==='garage'),atGarage=car&&garage&&dist(car,garage)<9;
      if(s.drive.id===t.id){
        a('exit-car','Выйти из машины');a('horn','Посигналить');
      }else if(car.health>0)a('enter-car','Сесть за руль');
      else a('tow-car','Вызвать эвакуатор в гараж',s.inventory.cash<3?'Нужно 300 ₽':null);
      if(car.health<100)a('repair-car','Починить машину в гараже',!atGarage?'Нужно загнать машину в гараж':canPay(s,{scrap:2,bolt:2}));
    }
    if(t.kind==='garage')a('garage-info','Осмотреть мастерскую');
    if(t.kind==='animal'){
      a('observe','Зарисовать: '+t.name,s.observed.includes(t.species)?'Вид уже в дневнике':null);
      if(t.species==='deer'||t.species==='moose')a('hunt','Промысловый выход',t.distance>11?'Подойдите на 11 м':s.stats.stamina<20?'Нужно 20 сил':null);
      if(t.species==='dog')a('feed','Поделиться мясом',canPay(s,{meat:1}));
      if(t.species==='bear'||t.species==='wolf'||t.species==='moose'||t.species==='dog')a('back','Отступить без схватки');
    }
    return opts;
  }
  function storageChoices(s){return ['fish','meat','berry','mushroom','stew'].filter(id=>s.inventory[id]>0);}
  function firstFood(s){return Object.keys(foods).find(id=>s.inventory[id]>0);}
  function read(s,index){
    const n=notesList()[index];if(!n||s.notes.includes(index))return result(false,'Уже прочитано.');
    s.notes.push(index);milestone(s,'lore');if(s.notes.length>=12)grant(s,'back');
    return {...result(true,n.title+'. '+n.text),noteIndex:index};
  }
  function interact(s,w,id){
    const t=nearest(s,w);if(!t)return result(false,'Подойдите ближе.');
    const list=actions(s,w),opt=id?list.find(e=>e.id===id):list.find(e=>e.enabled);
    if(!opt?.enabled)return result(false,opt?.reason||'Действие недоступно.');
    const inv=s.inventory,st=s.stats,p=s.player;id=opt.id;
    if(id==='gather'){
      const loot=availableLoot(s,t);add(s,loot);s.depleted[t.id]=s.day+2;milestone(s,'gather');
      if(t.id==='secret')s.secretTaken=true;return result(true,'Получено: '+amounts(loot)+'.');
    }
    if(id==='event'){
      const event=s.activeEvent.id;s.activeEvent=null;
      if(event==='parcel'){add(s,{can:1,cloth:1});return result(true,'В ящике нашлись банка и ткань.');}
      if(event==='ring'){add(s,{mushroom:3});return result(true,'Собраны три гриба.');}
      if(event==='phone'){
        const unread=notesList().map((_,i)=>i).filter(i=>!s.notes.includes(i));
        return unread.length?read(s,unread[hash(s.seed,s.eventIndex)%unread.length]):result(true,'В трубке тихо.');
      }
      if(event==='beltdeal'){spend(s,{berry:2});add(s,{belt:1});s.reputation.depot++;return result(true,'Ягоды переданы. Вы получили ремень и доверие артели.');}
      if(event==='snowprint')return track(s);
    }
    if(id==='read')return read(s,t.noteIndex);
    if(id==='water'){inv.water=5;return result(true,'Запас воды пополнен до пяти порций.');}
    if(id==='ice'){inv.ice=Math.min(inv.ice+3,6);return result(true,'Лёд отправлен в рюкзак. Оттепель растопит остаток.');}
    if(id==='fish'){
      const run=s.fishUntil>s.elapsed,qty=run?4:2;add(s,{fish:qty});s.depleted['fish-'+t.id]=s.day+1;
      if(run){grant(s,'run');s.fishUntil=0;}milestone(s,'fish');return result(true,'Улов: рыба ×'+qty+'.');
    }
    if(id==='table')return result(true,'Здесь работает стол для сборки. Откройте рюкзак и выберите рецепт.');
    if(id==='site')return result(true,'Дом стоит на другом участке. На карте отмечен ваш адрес.');
    if(id==='build'){spend(s,homeCost);s.home.siteId=t.id;recoverAtPorch(s);grant(s,'home');milestone(s,'home');return result(true,'Дом готов. Здесь можно согреться, поспать и работать за верстаком.');}
    if(id==='cellar'){spend(s,cellarCost);s.home.cellar=true;s.completed=true;grant(s,'cellar');milestone(s,'cellar');return result(true,'Дом готов к зиме. Погреб вмещает двенадцать пайков. Жизнь в долине продолжается.');}
    if(id==='store'||id.startsWith('store-')){const food=id==='store'?storageChoices(s)[0]:id.slice(6);inv[food]--;s.home.stock.push(food);s.home.food=s.home.stock.length;return result(true,'В погребе пайков: '+s.home.food+'/12.');}
    if(id==='retrieve'||id.startsWith('retrieve-')){const food=id==='retrieve'?s.home.stock[0]:id.slice(9);s.home.stock.splice(s.home.stock.indexOf(food),1);s.home.food=s.home.stock.length;add(s,{[food]:1});return result(true,'Из погреба взяты продукты: '+items[food].name+'.');}
    if(id==='install'){inv.cassette--;s.home.coldUntil=s.day+12;grant(s,'january');return result(true,'Годовой запас холода. Погреб сохранит пищу до '+s.home.coldUntil+'-го дня.');}
    if(id==='sleep'){
      inv[firstFood(s)]--;inv.water--;const old=s.day;
      const hours=(8-s.hour+24)%24;s.elapsed+=(hours<.03?24:hours)*RULES.daySeconds/24+.001;
      sync(s);newDay(s,old);s.eventIndex=Math.floor(s.elapsed/RULES.eventSeconds);s.activeEvent=null;
      st.food=Math.min(100,st.food+10);st.water=Math.min(100,st.water+12);st.warmth=88;st.stamina=100;st.health=Math.min(100,st.health+12);
      return result(true,'Вы проснулись. День '+s.day+', 08:00. Израсходовано по одной порции еды и воды.');
    }
    if(id==='fix'){spend(s,{belt:1,bolt:1});s.mill.fixed=true;s.reputation.keepers++;grant(s,'meter');milestone(s,'power');return result(true,'Ремень натянут. Течение снова крутит генератор. Обходчики запомнят помощь.');}
    if(id==='cut'){
      inv.log--;if(s.season==='winter')inv.belt--;if(s.mill.day!==s.day){s.mill.day=s.day;s.mill.uses=0;}
      s.mill.uses++;add(s,{board:4});return result(true,'Станок выдал четыре доски. Доступный заряд уменьшился.');
    }
    if(id==='talk')return result(true,'Вахтенная машет рукой. По настилу можно пройти в город.');
    if(id==='give'){
      if(s.reputation.keepers<1)inv.board--;s.reputation.keepers++;s.gate='open';grant(s,'bridge');milestone(s,'gate');
      return result(true,'«Проходи, Рут. Твой груз записала». Вахта отпирает настил.');
    }
    if(id==='insist'){
      s.gate='hostile';s.reputation.keepers-=2;st.health=Math.max(0,st.health-18);st.stamina=Math.max(0,st.stamina-25);
      if(!st.health)s.status='lost';return result(true,'Завязалась стычка: здоровье −18. Настил закрыт. В город ведёт западный объезд.');
    }
    if(id==='code'){s.secret=true;if(s.gate==='closed')s.gate='informed';s.reputation.keepers++;return result(true,'Вахтенная назвала тайник у опоры западного обхода. Он отмечен на карте.');}
    if(id==='barter'){spend(s,{fish:2});add(s,{salt:2,belt:1});s.reputation.depot++;s.reputation.shore++;milestone(s,'trade');return result(true,'Обмен состоялся: соль ×2, ремень ×1. Два двора запомнили сделку.');}
    if(id==='supplies'){add(s,{glass:1,salt:2,can:2,cloth:1});s.depleted.town=s.day+3;return result(true,'Из кладовой: стекло, две порции соли, две банки и ткань.');}
    if(id.startsWith('buy-')){
      const product=id.slice(4),prices={garage_lemon:2,okhota:2,baltika9:2,russian_standard:6,five_lakes:5,nemiroff:6,cigarettes:2,beer_crate:20},price=prices[product];
      if(!price||inv.cash<price)return result(false,'Покупка не прошла.');inv.cash-=price;add(s,{[product]:1});return result(true,'Куплено: '+items[product].name+'.');
    }
    if(id==='steam'){
      spend(s,{water:1,fir_bough:1});st.warmth=100;st.health=Math.min(100,st.health+6);st.intoxication=Math.max(0,st.intoxication-20);grant(s,'bath');
      return result(true,'Пихтовый настой зашипел на горячих стенах. Тепло 100, здоровье +6, опьянение уменьшилось.');
    }
    if(id==='pingpong'){
      st.stamina-=12;const won=hash(s.seed,Math.floor(s.elapsed*10)+s.day)%100 < 52+Math.round(st.stamina*.22);grant(s,'pingpong');milestone(s,'tennis');
      return result(true,won?'Партия 11:8 — победа за вами.':'Партия 9:11 — соперник забрал концовку. Можно сыграть ещё.');
    }
    if(id==='garage-info')return result(true,'Здесь ремонтируют ВАЗ, Ниву, УАЗ и Skyline. Поставьте машину на площадке у гаража и приготовьте лом ×2 и болты ×2.');
    const car=s.vehicles.find(v=>v.id===t.id);
    if(id==='enter-car'&&car){s.drive.id=car.id;car.speed=0;p.x=car.x;p.z=car.z;p.heading=car.heading;grant(s,'driver');return result(true,'W/S — газ и тормоз, A/D — руль, Q — камера, H — гудок, E — действия.');}
    if(id==='exit-car'&&car){s.drive.id=null;car.speed=0;p.x=clamp(car.x+Math.cos(car.heading)*2,-133,133);p.z=clamp(car.z+Math.sin(car.heading)*2,-133,133);return result(true,'Вы вышли из '+car.name+'.');}
    if(id==='horn'&&car)return result(true,car.name+' громко гудит.');
    if(id==='repair-car'&&car){const garage=w.sites.find(v=>v.id==='garage');if(!garage||dist(car,garage)>=9)return result(false,'Ремонт возможен только в гараже.');spend(s,{scrap:2,bolt:2});car.health=100;car.damage=0;return result(true,car.name+' полностью отремонтирован.');}
    if(id==='tow-car'&&car){
      if(inv.cash<3)return result(false,'Нужно 300 ₽.');
      const bay=[{x:61,z:-84},{x:61,z:-89}].find(p=>s.vehicles.every(v=>v===car||dist(v,p)>3.1));
      if(!bay)return result(false,'Освободите ремонтную площадку возле гаража.');
      inv.cash-=3;Object.assign(car,bay,{heading:0,speed:0,slip:0});
      const site=w.sites.find(v=>v.id===car.id);if(site)Object.assign(site,bay);
      return result(true,car.name+' доставлен эвакуатором на площадку у гаража. Подойдите к машине: Tab → ремонт (лом ×2, болты ×2).');
    }
    const animal=s.animals.find(a=>a.id===t.id);
    if(id==='observe'){s.observed.push(t.species);milestone(s,'species-'+t.species);if(s.observed.length===5)grant(s,'fieldguide');return result(true,'Зарисовка добавлена. Описано видов: '+s.observed.length+'/5.');}
    if(id==='hunt'){st.stamina-=20;animal.active=false;animal.respawn=s.day+3;add(s,{meat:3,hide:1});milestone(s,'hunt');return result(true,'Промысел завершён: три порции мяса и шкура. Следующее стадо появится через три дня.');}
    if(id==='feed'){inv.meat--;animal.mode='friend';animal.until=s.elapsed+110;grant(s,'dogmeal');return result(true,'Собака следует за вами. На время она перестала охранять двор.');}
    if(id==='back'){
      const dx=s.player.x-animal.x,dz=s.player.z-animal.z,d=Math.hypot(dx,dz)||1;
      const nx=animal.x-dx/d*6,nz=animal.z-dz/d*6;if(walkable(s,nx,nz)){animal.x=nx;animal.z=nz;}
      animal.attackAt=s.elapsed+8;return result(true,'Вы разошлись. До следующего сближения есть время.');
    }
    return result(false,'Действие недоступно.');
  }
  function learn(s,id){
    const value=skills.find(v=>v.id===id);
    if(!value||s.status!=='playing'||s.skills.includes(id))return result(false,'Навык недоступен.');
    if(value.requires&&!s.skills.includes(value.requires))return result(false,'Сначала откройте предыдущее умение ветки.');
    if(s.points<1)return result(false,'Нужно очко опыта. Первое применение нового занятия приносит очко.');
    s.points--;s.skills.push(id);return result(true,'Освоено: '+value.name+'.');
  }
  function track(s){
    const target=s.animals.filter(a=>a.active).sort((a,b)=>dist(a,s.player)-dist(b,s.player))[0];
    if(!target)return result(false,'Свежих следов поблизости нет.');
    s.effects.track=target.id;s.effects.trackUntil=s.elapsed+55;
    return result(true,'Взят след: '+animalNames[target.kind]+'. Метка будет видна 55 секунд.');
  }
  function forecast(s){
    const seconds=Math.max(1,Math.ceil(RULES.weatherSeconds-s.elapsed%RULES.weatherSeconds));
    const weather=weatherAt(s.seed,s.elapsed+seconds+.01);return {weather,name:weatherNames[weather],inSeconds:seconds};
  }
  function skill(s,w,id){
    if(s.status!=='playing'||!s.skills.includes(id))return result(false,'Сначала изучите это умение.');
    if(id==='track')return track(s);
    if(id==='stealth'){
      if(s.stats.stamina<15)return result(false,'Для тихого прохода нужно 15 сил.');
      s.stats.stamina-=15;s.effects.stealthUntil=s.elapsed+45;return result(true,'Тихий проход на 45 секунд.');
    }
    if(id==='strip'){
      if(!s.inventory.can)return result(false,'Для разбора нужна банка.');s.inventory.can--;add(s,{wire:1,scrap:1});return result(true,'Получены провод и металлолом.');
    }
    if(id==='mobile'){s.effects.benchUntil=s.elapsed+30;return result(true,'Полевой верстак развёрнут на 30 секунд.');}
    if(id==='forecast'){const f=forecast(s);s.effects.forecastUntil=s.elapsed+f.inSeconds;return result(true,'Сводка. Через '+f.inSeconds+' с: '+f.name.toLowerCase()+'.');}
    if(id==='vouch'){
      if(dist(s.player,w.sites.find(p=>p.id==='gate'))>7)return result(false,'Поручиться нужно у мостовой вахты.');
      if(s.gate==='open')return result(false,'Настил уже открыт.');s.gate='open';s.reputation.keepers=Math.max(1,s.reputation.keepers+1);
      grant(s,'bridge');milestone(s,'gate');return result(true,'Ваш позывной узнали. Вахта открывает настил.');
    }
    return result(false,'Умение недоступно.');
  }
  function objective(s,w){
    return {title:'Свободная игра',text:'',targetId:null,target:null};
  }
  function restore(raw){
    let r;try{r=typeof raw==='string'?JSON.parse(raw):raw;}catch{return null;}
    if(!r||r.version!==RULES.version||!Number.isInteger(r.seed)||r.seed<0||r.seed>0xffffffff||!Number.isFinite(r.elapsed)||r.elapsed<0||r.elapsed>315360000)return null;
    const s=create(r.seed);
    const num=(n,lo,hi)=>Number.isFinite(n)&&n>=lo&&n<=hi;
    const isObj=v=>v&&typeof v==='object'&&!Array.isArray(v);
    if(!isObj(r.stats)||!isObj(r.player)||!isObj(r.inventory)||!isObj(r.home)||!isObj(r.reputation)||!isObj(r.effects)||!isObj(r.mill))return null;
    if(!Number.isFinite(r.stats.intoxication))r.stats.intoxication=0;
    // Only newly introduced items may be absent in an older save; reject damaged core inventory.
    for(const k of ['cash','fir_bough','garage_lemon','okhota','baltika9','russian_standard','five_lakes','nemiroff','cigarettes','beer_crate'])
      if(r.inventory[k]===undefined)r.inventory[k]=0;
    if(!['x','z'].every(k=>num(r.player[k],-RULES.halfSize,RULES.halfSize))||!Number.isFinite(r.player.heading))return null;
    if(!Object.keys(s.stats).every(k=>num(r.stats[k],0,100))||!Object.keys(items).every(k=>Number.isInteger(r.inventory[k])&&num(r.inventory[k],0,99)))return null;
    if(!['playing','lost'].includes(r.status)||!['closed','open','hostile','informed'].includes(r.gate)||!(r.home.siteId===null||fixed.some(p=>p[0]===r.home.siteId&&p[1]==='plot')))return null;
    for(const k of ['notes','achievements','skills','observed','events','milestones','animals'])if(!Array.isArray(r[k]))return null;
    if(!Number.isInteger(r.points)||!num(r.points,0,200)||!isObj(r.depleted)||r.animals.length!==s.animals.length)return null;
    if(r.notes.some(n=>!Number.isInteger(n)||n<0||n>=notesList().length)||r.skills.some(id=>id!=='vouch'&&!skills.some(k=>k.id===id))||r.achievements.some(id=>!achievements.some(k=>k.id===id)))return null;
    if(r.animals.some((a,i)=>!a||a.id!==s.animals[i].id||a.kind!==s.animals[i].kind||![a.x,a.z,a.heading,a.until,a.attackAt,a.respawn].every(Number.isFinite)))return null;
    if(!Object.values(r.depleted).every(v=>num(v,0,1e8))||!Object.values(r.reputation).every(v=>num(v,-1e8,1e8)))return null;
    if(!Array.isArray(r.home.stock)||r.home.stock.length!==r.home.food||r.home.stock.some(k=>!Object.hasOwn(foods,k)))return null;
    if(!num(r.home.food,0,12)||!num(r.home.coldUntil,0,1e8)||!num(r.mill.uses,0,2)||!num(r.mill.day,0,1e8))return null;
    if(r.activeEvent&&(!eventDefs.some(e=>e.id===r.activeEvent.id)||!Number.isFinite(r.activeEvent.until)))return null;
    for(const k of ['trackUntil','stealthUntil','benchUntil','forecastUntil'])if(!num(r.effects[k],0,1e9))return null;
    for(const k of ['elapsed','gate','points','secret','secretTaken','fishUntil','eventIndex'])s[k]=r[k];
    if(!num(s.fishUntil,0,1e9)||!num(s.eventIndex,0,1e8))return null;
    Object.assign(s.stats,r.stats);Object.assign(s.player,{x:r.player.x,z:r.player.z,heading:r.player.heading});
    for(const k of Object.keys(items))s.inventory[k]=r.inventory[k];
    for(const k of ['achievements','skills','notes','observed','milestones'])s[k]=[...new Set(r[k])];
    s.skills=s.skills.filter(id=>id!=='vouch');
    s.events=r.events.filter(t=>typeof t==='string').slice(-35);s.depleted={...r.depleted};
    s.home={...r.home,stock:r.home.stock.slice()};s.mill={...r.mill};s.effects={...s.effects,...r.effects};s.reputation={...r.reputation};
    if(Array.isArray(r.vehicles))s.vehicles=s.vehicles.map(v=>{
      const old=r.vehicles.find(q=>q&&q.id===v.id);if(!old||![old.x,old.z,old.heading,old.health,old.speed].every(Number.isFinite))return v;
      return {...v,...old,steer:Number.isFinite(old.steer)?clamp(old.steer,-1,1):0,health:clamp(old.health,0,100),speed:clamp(old.speed,-7,48),
        cargo:Array.isArray(old.cargo)?old.cargo.filter(k=>items[k]).slice(0,24):[],glovebox:Array.isArray(old.glovebox)?old.glovebox.filter(k=>items[k]).slice(0,4):[]};
    });
    if(Array.isArray(r.drops))s.drops=r.drops.filter(d=>d&&items[d.item]&&[d.x,d.z,d.h,d.vh,d.vx,d.vz].every(Number.isFinite)).slice(0,80);
    s.held=items[r.held]?r.held:'';
    // Older saves placed the VAZ in town. Move that untouched legacy car beside the starting player.
    const starter=s.vehicles.find(v=>v.id==='car-lada');
    if(starter&&Math.abs(starter.x-63)<.01&&Math.abs(starter.z+76)<.01){starter.x=3;starter.z=69;starter.heading=0;starter.speed=0;}
    if(isObj(r.drive)&&s.vehicles.some(v=>v.id===r.drive.id))s.drive.id=r.drive.id;
    s.animals=s.animals.map((a,i)=>({...a,...r.animals[i]}));s.activeEvent=null;
    s.gate='open';s.secret=true;
    s.completed=Boolean(s.home.siteId&&s.home.cellar);s.status=s.stats.health===0?'lost':'playing';sync(s);recoverAtPorch(s);
    return FleetRules.prepare(s);
  }
  window.Life={RULES,create,restore,world:createWorld,step,near:nearest,actions,interact,craftable,craft,use,learn,skill,objective,
    items,recipes,skills,achievements,homeCost,cellarCost,animalNames,seasonNames,weatherNames,forecast,eventDefs};
})();
