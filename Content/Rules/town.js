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
    ['kiosk',-19,70.25,'Шаурма у гаражей',1.9,'shawarma','mors','tarkhun'],
    ['dumplings',173,-75.45,'Пельменная «Уральская»',2.3,'pelmeni','mors'],
    ['diner',20.5,345,'Столовая на тракте',2.9,'cutlet','soup','mors'],
    ['grill',23,347.97,'Мангал · на углях',1.45,'shashlik','grilled_fish'],
    ['canteen',29.25,345,'Столовая · раздача',1.82,'cutlet','soup','mors','pelmeni'],
    ['motelDesk',1635,847,'Южный · стойка дежурной',1.9,'water','mors','mittens'],
    ['spares',-421,1015,'Разборка · у прилавка',1.82,'spare','jump_leads','planks'],
    ['drinks',151,-77,'Напитки',1.98,'water','mors','garage_lemon'],
    ['cold',161,-77,'Кулинария',1.98,'pelmeni','cutlet','grilled_fish'],
    ['gear',156,-77,'Хозтовары',2.1,'lamp','lighter','rod'],
    ['night',168,-69.15,'Шаурма 24 часа',1.8,'shawarma','tarkhun','water','mors'],
    ['mall',274,-25.5,'Автомат с газировкой',2.1,'tarkhun','mors','water'],
    ['pharmacy',288,-74.7,'Аптека',2.1,'water'],
    ['guest3',327.36,-113.14,'Победы, 3 · угощение',1.45,'mors','water'],
    ['guest5',385.36,-113.14,'Победы, 5 · угощение',1.45,'tarkhun','water']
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
    return [vehicle(7.7,427+n%18,Math.PI,1.9,4.4)];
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
  // Road names, door locations, parcel extents and addresses live in the
  // shared map. All versions of the city use the same metre-space geometry.
  function neighbourhoods(w,pin){
    const street=(name,width,...path)=>{
      for(let i=1;i<path.length;i++){
        const [x1,z1]=path[i-1],[x2,z2]=path[i];
        w.roads.push({x1,z1,x2,z2,name,width});
      }
    };
    const home=(kind,x,z,width,d,h)=>w.obstacles.push({kind,x,z,w:width,d,h});
    const box=(x,z,width,d,top)=>w.boxes.push({x,z,w:width,d,top});
    w.blocks=[];
    const block=(kind,x,z,width,d,n,title,door=1,lobby=false)=>{
      w.blocks.push({kind,x,z,w:width,d,n,title,door,lobby});
      if(!lobby){box(x,z,width,d);return;}
      // These two entrances and first-floor flats are directly walkable
      // from the street. Block only their walls, stair and furniture.
      box(x,z-2.325,width,5.35);
      box(x-(width/2+7.2)/2,z+2.675,width/2-7.2,4.65);
      box(x+(width/2+1.52)/2,z+2.675,width/2-1.52,4.65);
      box(x-3.99,z+4.91,6.42,.18);box(x+1.15,z+4.91,.74,.18);
      box(x-1.52,z+.89,.16,1.08);box(x-1.52,z+4.06,.16,1.88);
      box(x,z+.955,2.88,1.21,.85);
      box(x-5.22,z+1.01,2.23,1.17,.71);box(x-6.57,z+3.09,1.09,1.09,.84);
      box(x-3.11,z+4.22,2.23,1.038,1.07);
    };
    // Two access streets join the older commercial quarter to a civic
    // square. Leave a 12 m pedestrian apron between doors and curbs.
    street('Посадская',9.2,[236,-56],[304,-56],[420,-56],[500,-56]);
    street('Лётная',9.2,[229,-132],[236,-132],[304,-132],[420,-132]);
    street('Заводская',9.2,[236,-96],[236,-132]);
    street('Проспект Победы',10.2,[304,-132],[304,-56],[304,5],[304,56]);
    street('Молодёжная',9.2,[236,5],[304,5],[420,5],[500,5],[500,-56]);
    street('Строителей',9.2,[420,5],[420,-56],[420,-132]);
    street('Купеческая',7,[124,43],[150,56],[236,56],[304,56]);
    street('Почтовая',6,[236,5],[236,56]);
    block('council',270,-116,39,13,3,'АДМИНИСТРАЦИЯ');
    block('bank',252,-82,15,12,2,'ПОЧТА');
    block('pharmacy',288,-82,15,12,2,'АПТЕКА');
    block('market',274,-35,39,16,2,'ТЦ  УРАЛ');
    box(270,-95,3.8,3.8,2.1);
    // A year-round stone planter anchors the optional festive tree.
    box(270,-77,3.8,3.8,1.0);
    for(const x of [261.4,278.6])for(const z of [-104,-96,-85,-75])box(x,z,.44,.44);
    pin('square',270,-84,'Площадь Ленина','Часы на фасаде администрации, почта и аллея к памятнику. Зимой зажигают ёлку.');
    pin('pharmacy',288,-74.7,'Аптека','Зелёный крест у восточного края площади. У окна можно взять воду.');
    box(276.21,-26.57,1.08,.842);
    pin('mall',274,-25.5,'ТЦ «Урал»','У стеклянного входа стоит автомат с газировкой.');
    // Residential blocks face a pedestrian spine. Courtyard roads must
    // never cross a stairwell or the swing set.
    street('Дворовая',5.8,[362,-132],[362,-56]);
    for(const x of [333,391]){
      block('slab',x,-116,37,10,9,'ПОБЕДЫ  '+(x===333?3:5),1,true);
      block('slab',x,-71,39,10,5,'ПОСАДСКАЯ  '+(x===333?18:20),-1);
      home('playset',x,-94,11,6,3.4);
      home('bench',x-8,-94,2.4,.65,.87);
      home('bins',x+15,-92,4.2,1.9,1.7);
      box(x-14,-90,3.4,4.3);
      for(let i=0;i<4;i++)block('parked',x-12+i*4,-102,2.08,4.42,1,'',i%2?-1:1);
    }
    block('terminal',340,-37,38,12,2,'АВТОВОКЗАЛ');
    block('slab',393,-39,31,11,9,'СТРОИТЕЛЕЙ  4');
    block('slab',394,-11,32,10,9,'МОЛОДЁЖНАЯ  16',-1);
    pin('towers',333,-109.4,'Квартал «Заря»','Победы, 3 и 5. Вход со двора. В подъезде сверните налево к открытой квартире на первом этаже.');
    pin('busport',340,-28,'Автовокзал','Перрон 1 — междугородний № 408 до мотеля «Южный». Городской автобус № 7 останавливается у рынка.');
    // Two-storey pre-war brick storefronts with narrow service alleys.
    for(const [x,name] of [[161,'ПЕКАРНЯ'],[181,'ЧАЙ'],[201,'КНИГИ'],[221,'ФОТО']])
      block('brick',x,40,17,9,2,name);
    for(const [x,name] of [[254,'АТЕЛЬЕ'],[274,'ЦВЕТЫ'],[290,'ХЛЕБ']])
      block('brick',x,24,15,10,2,name,-1);
    block('brick',259,43,22,9,2,'МЕБЕЛЬ');
    block('brick',286,43,20,9,2,'САПОЖНИК');
    pin('old',201,47,'Улица Купеческая','Краснокирпичные лавки и книжный за почтой.');
    home('unfinished',451,-32,23,17,13);home('ruin',483,-33,17,11,7);
    home('garages',471,-11,27,6,3.3);
    pin('edge',453,-18,'Стройка','Рядом с объездной на улице Строителей.');
    // West of the ponds. Leave the lakeshore, the airstrip and the
    // service road alongside the railway free of residential plots.
    street('Гаражная',7,[-88,44],[-157,44],[-157,78],[-78,78],[-78,44]);
    street('Слободская',6,[-157,44],[-157,3],[-157,-44],[-157,-75]);
    street('Мельничный переулок',6,[-86,3],[-157,3]);
    street('Заречная',6,[-157,-44],[-102,-44],[-102,3],[-102,44]);
    for(const x of [-142,-119,-99]){
      home('garages',x,55,17,6,3.2);
      home('garages',x,90,18,6,3.15);
    }
    for(const z of [-32,-8,16,31])for(const x of [-142,-118]){
      home('cottage',x,z,9,7,4.5+(x+z)%2*.3);
      home('glasshouse',x+7.6,z,3.15,7,2.1);
      home('fence',x-8.3,z,.18,12,1.77);
    }
    home('well',-131,-14,1.6,1.6,2.2);
    pin('row',-114,65,'Гаражи «Восход»','Боксы и автомойка на западном берегу пруда.');
    pin('wood',-125,-3,'Слобода','Деревянные дома с огородами и теплицами.');
    home('washWall',-132,65,.24,10,3.8);box(-126,65,.24,10);
    pin('wash',-129,65,'Мойка у гаражей','Сквозной бокс у заднего ряда гаражей «Восход».');
    street('Литейная',9.2,[-157,-75],[-81,-75],[-26,-75],[-26,-151],[29,-151]);
    street('Тепловая',7,[-157,-75],[-157,-151],[-81,-151],[-26,-151]);
    street('Проезд ТЭЦ',6,[-81,-75],[-81,-151]);
    home('works',-125,-117,39,22,10.7);home('works',-51,-102,27,16,8.2);
    home('garages',-129,-90,30,7,3.4);
    block('boiler',-49,-132,24,13,2,'КОТЕЛЬНАЯ № 2');
    home('pipes',-34,-113,.89,31,1.4);
    home('pipes',-93,-111,.92,32,1.5);
    pin('plant',-49,-121,'Теплоцентраль','За котельной уходит теплотрасса в сторону заводских ворот.');
    // The railway station is next to the *actual* passing train.
    street('Привокзальная',7,[-520,-395],[-416,-395],[-416,-420],[-329,-420],[-329,-395],[-416,-395]);
    block('station',-367,-437,38,12,2,'ВОКЗАЛ');
    home('garages',-393,-405,22,6,3.1);
    pin('station',-367,-429,'Вокзал','За зданием станции — высокая платформа и проходящие поезда.');
    // Kiosk, car meet and a driveable parking loop. No furnishings across
    // the two pedestrian shortcuts to either side of the bus shelter.
    box(168,-71.7,5.5,2.75);
    for(const [x,z] of [[179,-65],[184,-65],[189,-65]])block('parked',x,z,2.02,4.24,1,'');
    box(175.1,-69.4,.59,.56);
    box(164.1,-69.7,.64,.65);
    pin('night',168,-69.15,'Ночная стоянка · Шаурма','Окно у рынка открыто круглосуточно. Нажмите E для заказа, удерживайте E для напитков.');
    // Long routes live on paved sidewalks. Walkers on crossings below
    // have a separate, signal-driven timetable.
    const walk=(role,x,z,dx,dz,start=6,end=23,heading=0)=>w.residents.push({role,x,z,heading,dx,dz,start,end});
    walk('sweeper',245,-63,40,0,4,12);
    walk('sweeper',316,-62,34,0,4,14);
    walk('sweeper',149,-64,12,0,5,11);
    walk('queue',170.12,-69.01,0,0,18,24,0);
    walk('queue',166.53,-69.11,0,0,0,5,0);
    walk('walker',248,-23,41,0);walk('shopper',256,-67,32,0,8,22);
    walk('shopper',322,-26.15,27,0,6,22);
    walk('walker',264,-108,0,39);walk('walker',276,-69,0,-38);
    walk('walker',321,-109,24,0);walk('walker',378,-83,27,0);
    walk('walker',213,50,-55,0);walk('walker',246,12,48,0);
    walk('walker',-153,12,0,22);walk('walker',-106,-34,0,27);
    walk('mechanic',-140,73,28,0,7,20);walk('mechanic',-153,-138,0,47,5,22);
    walk('walker',-381,-447,28,0,5,23);
    for(const x of [331,334.5,347])walk('queue',x,-27,0,0,5,23,Math.PI);
    for(const x of [153,160.2])walk('queue',x,-62,0,0,5,23,Math.PI);
    // Axis along traffic. The same stop lines, lens colours and walking
    // progress are consumed by host, guests and renderer.
    w.signals=[
      [124,-21,0,4],[124,31,0,13],[0,157,0,21],[171,-56,1,7],
      [236,-44,0,12],[276,-56,1,20],[304,-91,0,2],[199,-79,0,12]
    ].map(([x,z,axis,offset])=>({x,z,axis,offset}));
    for(const q of w.signals)for(const d of [-1,1]){
      const x=q.x+(q.axis?-2.8:5.7)*d,z=q.z+(q.axis?5.7:2.8)*d;
      box(x,z,.24,.24);
      for(const end of [-1,1]){
        box(q.x+(q.axis?5.26*end:5.24*d),q.z+(q.axis?5.24*d:5.26*end),q.axis?3.48:.09,q.axis?.09:3.48);
      }
    }
    // A two-phase junction where the local loop crosses service 7.
    w.junction={x:199,z:-56};
    for(const d of [-1,1]){
      box(w.junction.x-7.4*d,w.junction.z+5.95*d,.24,.24);
      box(w.junction.x+5.95*d,w.junction.z+7.4*d,.24,.24);
    }
    // Span endpoints also drive pole collision and the renderer.
    w.powerLines=[
      [245,263,288,314,342,373,398,413].map(x=>({x,z:-64.14})),
      [-149,-126,-102,-82].map(x=>({x,z:49.01})),
      [-149,-124,-96,-70,-41].map(x=>({x,z:-82.52}))
    ];
    for(const cable of w.powerLines)for(const pole of cable)box(pole.x,pole.z,.27,.27);
    for(const x of [324,335,344,355])box(x,-28.9,.2,.2);
    for(const x of [-391,-379,-367,-355,-343])box(x,-445.33,.23,.23);
  }
  function junctionColor(elapsed,axis){
    // One second with both approaches red after each amber.
    const t=(elapsed+(axis?0:18))%36;
    return t<14?0:t<17?1:2;
  }
  function cyclePhase(s,q){return (s.elapsed+q.offset)%36;}
  function yieldSpeed(s,w,vehicle){
    if(!w.signals||vehicle.x>313||vehicle.x< -12||vehicle.z< -104||vehicle.z>190)return Infinity;
    let limit=Infinity;
    const vx=Math.sin(vehicle.heading),vz=-Math.cos(vehicle.heading);
    const j=w.junction;
    if(j&&Math.abs(j.x-vehicle.x)<35&&Math.abs(j.z-vehicle.z)<35){
      const x=j.x-vehicle.x,z=j.z-vehicle.z,h=Math.abs(vx)>.83;
      const distance=x*vx+z*vz-8.42-.5*vehicle.d;
      if((h||Math.abs(vz)>.83)&&Math.abs(h?z:x)<4.59&&distance>=-.8&&distance<22){
        const color=junctionColor(s.elapsed,h);
        if(color===2||color===1&&distance>vehicle.speed*vehicle.speed/9)
          limit=Math.sqrt(Math.max(0,distance*6.8));
      }
    }
    for(const q of w.signals){
      const x=q.x-vehicle.x,z=q.z-vehicle.z;
      if(Math.abs(x)>46||Math.abs(z)>46||Math.abs(q.axis?z:x)>4.65)continue;
      if(Math.abs(q.axis?vx:vz)<.72)continue;
      const front=x*vx+z*vz;
      // Do not trap a vehicle that has already entered the crossing.
      const distance=front-4.35-.5*vehicle.d;
      if(distance<-.8)continue;
      // Yellow starts at 17 s. Drivers inside their stopping distance
      // clear the crossing before the protected pedestrian interval.
      const t=cyclePhase(s,q);
      if(t<17||(t<20&&vehicle.speed>1&&distance<vehicle.speed*vehicle.speed/9))continue;
      limit=Math.min(limit,Math.sqrt(Math.max(0,distance*6.8)));
    }
    return limit;
  }
  function updateSignals(s,w){
    s.town.eastLight=junctionColor(s.elapsed,true);
    s.town.northLight=junctionColor(s.elapsed,false);
    for(let i=0;i<w.signals.length;i++){
      const q=w.signals[i],f=s.town.signals[i],t=cyclePhase(s,q);
      const carInWay=c=>Math.abs(c.x-q.x)<5.05&&Math.abs(c.z-q.z)<5.05;
      if(t<21){
        f.hold=false;
        f.walk=false;
      }else if(!f.walk&&!f.hold&&t<24){
        f.hold=s.traffic.some(carInWay)||s.vehicles.some(carInWay)||s.town.traffic.some(carInWay);
      }
      f.color=t<17?0:t<20?1:2;
      // A late driver blocking the zebra makes the walkers skip this
      // cycle. Keep their side, even on a reload during the next red.
      const allow=!f.hold;
      f.walk=allow&&t>=24&&t<34;
      if(f.walk){
        const u=(t-24)/10;
        f.p=f.from?1-u:u;
      }else if(t>=34&&allow){f.p=f.from?0:1;}
      if(t<17)f.from=f.p>.5;
      if(t<17)f.p=+f.from;
    }
  }
  const expressStops=[[329.5,-27.35,'Автовокзал · перрон 1'],[1636,859.5,'Мотель «Южный»']];
  const coachOf=town=>town.traffic.find(o=>o.model==='coach');
  function expressLine(s,w,pin,old){
    // Use the actual A-310 lane miters in both directions. The only new
    // pavement is the junction at the end of Победы and two coach aprons.
    const roads=w.ring;
    if(!roads)return;
    const first=roads.findIndex(r=>r.x1>313&&r.x1<344&&r.z1>116&&r.z1<140);
    const last=roads.findIndex(r=>r.x1>1540&&r.z1<700&&r.z2>860);
    if(first<0||last<=first)return;
    const link=(x1,z1,x2,z2,width)=>w.roads.push({x1,z1,x2,z2,width,name:'Автовокзальный проезд'});
    link(304,56,304,138,9.2);link(304,-21.5,359,-21.5,10.8);link(1616,864,1632,864,7);
    for(const [i,[x,z,name]] of expressStops.entries())
      pin('express'+i,x,z,'№ 408 · '+name,'Междугородний рейс по А-310. E у перрона — узнать расстояние до автобуса или сесть.');
    const A=roads.slice(first,last+1),line=[],bays=[];
    const outward=A.map(r=>[r.x1+r.from.x*1.72,r.z1+r.from.z*1.72,18]);
    const inward=A.reverse().map(r=>[r.x1-r.from.x*1.72,r.z1-r.from.z*1.72,18]);
    const points=[[329.5,-24.12,0],[302.28,-24.12,8],[302.28,140.28,11],
      ...outward,[1601,782,8],[1631.4,812.75,7],[1665.25,812.75,8],[1665.25,862.25,9],
      [1636,862.25,0],[1617.48,862.25,9],...inward,[305.72,135.75,11],[305.72,-17.61,8],
      [355.15,-17.61,4],[359,-20.88,2],[355.17,-24.12,4]];
    let run=0;
    function write(x,z){
      const q=line[line.length-1];
      if(q){
        q.n=Math.hypot(x-q.x,z-q.z);q.heading=Math.atan2(x-q.x,q.z-z);
        run+=q.n;
      }
      line.push({x,z,start:run});
    }
    for(let i=0;i<points.length;i++){
      const [x,z,r]=points[i];
      if(!r){write(x,z);bays.push(run);continue;}
      const tangent=([u,v])=>{
        const f=Math.min(.41,r/Math.hypot(u-x,v-z));
        return [x+(u-x)*f,z+(v-z)*f];
      };
      const [ax,az]=tangent(points[i-1]),[bx,bz]=tangent(points[(i+1)%points.length]);
      for(let j=0;j<=6;j++){
        const t=j/6,u=1-t;
        write(u*u*ax+2*t*u*x+t*t*bx,u*u*az+2*t*u*z+t*t*bz);
      }
    }
    write(...points[0]);line.pop();
    for(let i=0;i<line.length;i++){
      const q=line[i],next=line[(i+1)%line.length];
      const bend=Math.abs(Math.sin(q.heading-next.heading));
      const city=q.x<315&&q.z<129,apron=(q.z>779&&q.x>1590)||q.z<0;
      q.cap=Math.min(apron?7.2:city?10.3:19.2,Math.sqrt(1.43*(q.n+next.n)/Math.max(.0001,bend)));
    }
    // Backward pass propagates the bend speed upstream, including the wrap.
    for(let i=2*line.length-1;i>=0;i--){
      const q=line[i%line.length],after=line[(i+1)%line.length];
      q.cap=Math.min(q.cap,Math.sqrt(after.cap**2+5.4*q.n));
    }
    function pose(at){
      let a=0,b=line.length;
      while(b-a>1){const mid=(a+b)>>1;if(line[mid].start<=at)a=mid;else b=mid;}
      const v=line[a],u=line[(a+1)%line.length],t=clamp((at-v.start)/v.n,0,1);
      const turn=u.heading-v.heading;
      const heading=v.heading+Math.atan2(Math.sin(turn),Math.cos(turn))*Math.max(0,1-(1-t)*Math.max(1,v.n*.25));
      return {x:v.x+(u.x-v.x)*t,z:v.z+(u.z-v.z)*t,heading,cap:v.cap+(u.cap-v.cap)*t};
    }
    Object.defineProperty(w,'expressRoute',{value:{pose,run,bays},configurable:true});
    const path=Number.isFinite(old?.path)&&old.path>=0&&old.path<run?old.path:0;
    const bay=bays.findIndex(v=>Math.abs(v-path)<.001);
    s.town.traffic.push({...pose(path),model:'coach',route:true,w:2.24,d:5.86,
      bay,next:path<bays[1]?1:0,speed:0,path,travel:path,wait:bay<0?0:12,blocked:0});
  }
  function driveExpress(s,w,dt,players){
    const bus=coachOf(s.town);
    if(!bus)return;
    if(bus.wait>0){bus.wait=Math.max(0,bus.wait-dt);return;}
    const {pose,run,bays}=w.expressRoute;
    const dist=(bays[bus.next]+run-bus.path)%run;
    const speed=Math.min(bus.cap,bus.speed+dt*2.08,yieldSpeed(s,w,bus),Math.sqrt(dist*5.4));
    const step=Math.min(dist,Math.max(.0001,speed*dt)),arrive=step>=dist-1e-7;
    const path=arrive?bays[bus.next]:(bus.path+step)%run,aim=pose(path);
    if(speed===0||!FleetRules.canMoveTraffic(s,w,bus,aim)||players.some(q=>!q.drive.id&&!q.player.bus&&
        inside(q.player,aim.x,aim.z,4)&&FleetRules.vehicleContact({...bus,...aim},q.player,.32))){
      bus.speed=0;bus.blocked+=dt;return;
    }
    Object.assign(bus,aim,{path,travel:bus.travel+step,speed,bay:-1,blocked:0});
    if(arrive){bus.bay=bus.next;bus.next=1-bus.next;bus.wait=12;bus.speed=0;}
  }
  // Walls, furniture, control stations and the retracted garage shutter
  // correspond to AlderQuarter.inl. A wall is never placed across a door.
  const shutter={x:-109,z:68,w:4,d:.17,workshopGate:true};
  const lounges=[
    ['settee',-103.8,64.5,-Math.PI/2,'Диван в гараже'],
    ['booth',25.6,338,Math.PI,'Столик у окна'],
    ['booth2',25.6,352,0,'Столик у печи'],
    ['bed',1624.3,845,Math.PI/2,'Мотель · номер 1'],
    ['bed2',1639.7,845,-Math.PI/2,'Мотель · номер 2']
  ];
  function serviceAreas(s,w,pin){
    const box=(x,z,width,d,top)=>w.boxes.push({x,z,w:width,d,top});
    // Vehicle bays share a forecourt. Service controls are on the right
    // pillar, outside the path of a departing car and of the rolling door.
    pin('bay',-106.3,69,'Мой гараж · 17','E у красной кнопки. Яма у жёлтой полосы, за ней верстак, слева краски. Удерживайте E рядом с предметом.');
    pin('tyres',-97,64,'Шиномонтаж','Заезжайте между стойками со стороны Гаражной. Остановитесь для смены шин.');
    for(const x of [-112,-103,-101,-93])box(x,63.5,.23,9);
    box(-107.5,59,9,.23);box(-97,59,8,.23);
    box(-111.5,68,1,.23);box(-105,68,4,.23);
    box(-109,60,1.04,1.16,1.31);box(-104,61,1.23,.71,1.1);box(-103.8,64.5,1.07,2.52,1.06);
    for(const x of [-98.84,-95.16])box(x,64,.28,.46);
    box(-94,60.09,1.49,1.32);box(-99.97,60.02,1.39,1.37);
    if(!s.town.garageOpen)w.boxes.push({...shutter});
    // Takeaway orders are available from the doorway as well as inside.
    box(33,345,.23,16);box(21,341.45,.23,6.90);box(21,350.05,.23,5.90);
    for(const z of [337,353])box(27,z,12,.23);
    box(29.8,345,1.15,7.56,1.23);box(32.39,345,1.13,13.07);
    box(23,349,1.74,1.1);box(27.98,341,.98,.69,1.11);
    for(const side of [-1,1]){
      box(25.6,345+side*7,2.71,1.07,1.1);box(25.6,345+side*5.73,2.03,.82,.83);
    }
    pin('grill',23,347.92,'Шашлык на углях','Войдите в столовую. Справа мангал, прямо раздача, у окон столики.');
    // Motel rooms face a shared hall. Each opening is 1.8 metres wide.
    for(const x of [1621.5,1642.5])box(x,845,.22,11);
    box(1632,839.5,21,.22);
    for(const k of [-1,1]){
      box(1632+k*5.83,850.5,9.34,.22);
      box(1632+k*5,842.93,.18,6.86);
      box(1632+k*5,849.33,.18,2.34);
      box(1632+k*8.13,845,1.78,2.73,.69);
      box(1632+k*8.87,841.03,1.62,1.04,1.34);
    }
    box(1638.9,859.5,.17,.17);
    box(1635.44,847,1.15,3.54,1.08);box(1632,840.11,7.73,1.01,2.21);
    pin('inn',1632,851.45,'Мотель «Южный» · вход','Войдите со стороны стоянки. За стойкой два открытых номера.');
    pin('breakers',-421,1014.73,'Авторазборка','Сверните с Промышленной. У прилавка можно взять запаску, доски и провода.');
    box(-421,1016.03,4.42,1.18,1.18);
    for(const x of [-426,-416])box(x,1017.7,2.5,7.16);
    box(-421,1020.71,7.55,.18);
    // Single flight from the approach road to a raised platform.
    pin('lookout',386,79.7,'Смотровая «Северный склон»','Поднимитесь по деревянной лестнице. Прямо — силуэт города.');
    for(const k of [-1,1]){
      box(386+k*.744,79.18,.15,.15);
      box(386+k*1.1,74,.14,10);box(386+k*3.84,66,.14,6.12);
      box(386+k*2.47,69,2.74,.17);
    }
    box(386,63,7.74,.17);
  }
  function toggleShutter(s,w,others){
    const open=s.town.garageOpen;
    if(open){
      const inWay=(p,r)=>Math.abs(p.x+109)<2+r&&Math.abs(p.z-68)<.15+r;
      if([s,...others].some(q=>inWay(q.player,.39))||s.vehicles.some(c=>inWay(c,2.85)))
        return fail('В проёме кто-то есть. Отведите машину и освободите ворота.');
    }
    // Changing the number of boxes invalidates the fleet spatial index.
    const i=w.boxes.findIndex(q=>q.workshopGate);
    if(open&&i===-1)w.boxes.push({...shutter});
    if(!open&&i!==-1)w.boxes.splice(i,1);
    s.town.garageOpen=!open;s.town.gateChanged=s.elapsed;
    return ok(open?'Ворота закрыты.':'Ворота подняты. Заезжайте!');
  }
  function sitDown(p,seat,others){
    const [key,x,z,heading]=seat,dx=Math.sin(heading),dz=-Math.cos(heading);
    for(const n of [0,1,-1]){
      const a=x+.71*n*dz,b=z-.71*n*dx;
      if(others.some(q=>inside(q.player,a,b,.65)))continue;
      p.townSeat={x:p.x,z:p.z,key};
      Object.assign(p,{x:a,z:b,heading,leisureSeat:'town',moving:false,sprinting:false});
      return ok('E — встать.');
    }
    return fail('Все места заняты.');
  }
  function standUp(s,w,others){
    const p=s.player,{x,z}=p.townSeat;
    for(const r of [0,.83,1.48,2.15])for(let i=0;i<12;i++){
      const a=x+r*Math.sin(i*Math.PI/6),b=z+r*Math.cos(i*Math.PI/6);
      if(!FleetRules.walkable(s,w,a,b)||others.some(q=>inside(q.player,a,b,.61)))continue;
      p.x=a;p.z=b;if(p.townSeat.key==='swing')p.lift=0;delete p.townSeat;delete p.leisureSeat;
      return ok('');
    }
    return fail('Освободите проход.');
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
    const pin=(key,x,z,name,hint)=>w.sites.push({kind:key==='wash'?'wash':'landmark',id:'town-'+key,x,z,name,hint});
    s.town.garageOpen=last?.garageOpen===true;
    s.town.garageHeat=last?.garageHeat!==false;
    s.town.garageRadio=last?.garageRadio===true;
    neighbourhoods(w,pin);
    posad.build(s,w,pin,last);
    serviceAreas(s,w,pin);
    globalThis.Workshop?.build(s,w,last,pin);
    expressLine(s,w,pin,Array.isArray(last?.traffic)?last.traffic.find(q=>q?.model==='coach'):null);
    s.town.light=last?.light!==false;s.town.pc=!!last?.pc;s.town.radio=!!last?.radio;
    s.town.signals=w.signals.map((q,i)=>{
      const f=last?.signals?.[i];
      const from=typeof f?.from==='boolean'?f.from:!!(Math.floor((s.elapsed+q.offset)/36)%2);
      return {color:0,walk:false,hold:f?.hold===true,p:+from,from};
    });
    updateSignals(s,w);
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
    pin('san',577,748,'Санаторий «Сосны»','Три этажа. Справа от входа палаты, слева лестница на крышу с видом на озеро Песчаное.');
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
    if(p.townSeat)return site('seated',p.x,p.z,'Отдых');
    if(!s.town||p.leisure||p.perch||p.onLake||s.carryCone||s.drive?.id||p.riding||p.boat||p.relax||p.upstairs||p.swimming||p.transit||s.tennis?.active||s.bath?.seated||s.fishing?.active)return null;
    if(p.bus)return site('bus',p.x,p.z,p.express?'Междугородний № 408':'Автобус № 7');
    if(w.expressRoute&&coachOf(s.town))for(const [i,[x,z,name]] of expressStops.entries())
      if(inside(p,x,z,2.38))return site('express'+i,x,z,'№ 408 · '+name);
    const urban=posad.near(s);if(urban)return urban;
    if(p.flat==='hall'){
      if(inside(p,22.4,56.7,1.07))return site('mail',22.4,56.7,'Почтовые ящики');
      return site('hall',24,55.3,'Подъезд № 1');
    }
    if(p.flat==='room'){
      if(inside(p,27.7,50.43,1.66))return site('pc',27.7,50.43,'Домашний компьютер');
      if(inside(p,25.22,50.,1.16))return site('radio',25.22,50.,'Магнитола');
      if(inside(p,19.5,54.2,1.59))return site('fridge',19.5,54.2,'Холодильник');
      if(inside(p,19.5,56.8,1.65))return site('stove',19.5,56.8,'Кухня');
      if(inside(p,28.5,55.4,2.17))return site('tv',28.5,55.4,'Телевизор');
      if(p.z>58.45)return site('balcony',26.6,59.4,'Балкон');
      return site('room',24,50,'Квартира № 12');
    }
    if(!p.pit&&inside(p,-106.5,68,1.56))return site('gate',-106.5,68,'Гараж № '+(s.town.shop?.number||17)+' · ворота');
    const station=globalThis.Workshop?.near(s);
    if(station&&(!station.id.startsWith('town-shop-prop')||!inside(p,-103.8,64.5,1.41)))return station;
    if(p.z>59&&p.z<68&&p.x> -112&&p.x< -103){
      if(inside(p,-109,60,1.76))return site('heater',-109,60,'Буржуйка');
      if(inside(p,-104,61,1.61))return site('tape',-104,61,'Кассетная магнитола');
    }
    // A seat less than two metres from the exterior must still be used
    // from inside. The nearby takeaway counter remains usable outdoors.
    for(const [id,x,z,,name] of lounges){
      if(id==='settee'&&p.x>=-103)continue;
      if(id.startsWith('booth')&&(p.z<=337||p.z>=353))continue;
      if(inside(p,x,z,1.93))return site(id,x,z,name);
    }
    for(const [id,x,z,name,r] of counters){
      if(id==='diner'&&p.x>21.1)continue;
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
    if(t.id.startsWith('town-shop-'))return Workshop.actions(s,t);
    const key=t.id.slice(5),town=s.town,p=s.player;
    const urban=posad.actions(s,t);if(urban)return urban;
    const express=p.express||key.startsWith('express');
    const bus=express?coachOf(town):town.traffic[0],stations=express?expressStops:stops;
    if(key.startsWith('express')){
      const row=+key.slice(7),r=w.expressRoute;
      const distance=Math.round((r.bays[row]-bus.path+r.run)%r.run);
      if(bus.wait>0&&bus.bay===row)return [option('board','Сесть на № 408 · '+stations[1-row][2])];
      return [option('timetable','№ 408 · до перрона '+distance+' м')];
    }
    const take=item=>option('take-'+item,'Взять · '+Life.items[item].name);
    if(key==='gate')return [option('gate',town.garageOpen?'Опустить ворота':'Поднять ворота'),...(globalThis.Workshop?.extras(s,key)||[])];
    if(key==='heater')return [option('heater',town.garageHeat?'Погасить печку':'Растопить печку'),
      ...(town.garageHeat?[option('cook','Сварить пельмени на печке')]:[])];
    if(key==='tape')return [option('tape',town.garageRadio?'Выключить магнитолу':'Включить магнитолу'),...(globalThis.Workshop?.extras(s,key)||[])];
    if(key==='seated')return [option('rise','Встать'),...(['settee','stool'].includes(p.townSeat.key)?[option('tape',town.garageRadio?'Выключить магнитолу':'Включить магнитолу')]:[]),...(globalThis.Workshop?.extras(s,key)||[])];
    if(lounges.some(q=>q[0]===key))return [option('sit','Присесть')];
    if(key==='home')return [option('enter','Приложить ключ к домофону')];
    if(key==='hall'||key==='mail'){
      const up=option('up','Подняться на третий этаж · кв. 12'),out=option('exit','Выйти во двор');
      const list=p.z>57.3?[out,up]:[up,out];
      if(key==='mail')list.unshift(option('post','Проверить ящик № 12'));
      return list;
    }
    if(key==='room'||key==='balcony')return [option('down',key==='balcony'?'Вернуться в подъезд':'Спуститься в подъезд'),
      option('light',town.light?'Выключить свет':'Включить свет'),option('invite','Позвать друзей в гости')];
    if(key==='pc')return [option('pc',town.pc?'Выключить компьютер':'Включить компьютер'),option('invite','Позвать друзей в гости')];
    if(key==='radio')return [option('radio',town.radio?'Выключить магнитолу':'Включить магнитолу')];
    if(key==='tv')return [option('tv',town.tv?'Выключить телевизор':'Включить телевизор'),option('channel','Переключить канал')];
    if(key==='fridge')return town.fridge?[take('water'),take('mors'),take('pelmeni'),take('cutlet'),option('open','Закрыть холодильник')]:[option('open','Открыть холодильник')];
    if(key==='stove')return [option('cook','Сварить пельмени'),option('fish','Поджарить рыбу',s.inventory.fish?'':'Нужна свежая рыба.')];
    if(key==='bus'){
      if(bus.wait>0)return [option('off','Выйти · '+stations[bus.bay][2])];
      const list=[option('request',p.busExit?'Отменить просьбу об остановке':'Выйти на следующей · '+stations[bus.next][2])];
      if(bus.blocked>=1.5)list.unshift(option('curb','Автобус стоит · выйти к обочине'));
      return list;
    }
    if(key.startsWith('stop')){
      const here=bus.wait>0&&+key.slice(4)===bus.bay;
      return [here?option('board','Сесть в автобус № 7'):option('route','№ 7 · следующая остановка «'+stops[bus.next][2]+'»')];
    }
    const counter=counters.find(c=>c[0]===key);
    return counter?counter.slice(5).filter(i=>Life.items[i]).map(take):[];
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
    const p=s.player,[x,z,title]=(p.express?expressStops:stops)[bus.bay];
    for(const k of [0,.82,-.82,1.64,-1.64]){
      const horizontal=p.express||bus.bay%2===0,east=x+(horizontal?k:0),south=z+(horizontal?0:k);
      if(!FleetRules.walkable(s,w,east,south))continue;
      p.bus=0;p.busExit=false;delete p.express;transfer(p,east,south,'',0);
      return ok(title+' · вы вышли из автобуса.');
    }
    return fail('Выход перекрыт. Можно выйти на следующей остановке.');
  }
  function interact(s,w,id,others=[]){
    const t=near(s,w),choice=actions(s,w,t).find(a=>a.id===id);
    if(!choice?.enabled)return fail(choice?.reason||'Подойдите ближе.');
    if(id.startsWith('town-shop-'))return Workshop.interact(s,w,t,id,others);
    const p=s.player,town=s.town,express=!!p.express||t.id.startsWith('town-express');
    const bus=express?coachOf(town):town.traffic[0],stations=express?expressStops:stops;
    if(id.startsWith('town-take-')||id==='town-cook'||id==='town-fish'){
      const item=id==='town-cook'?'pelmeni':id==='town-fish'?'grilled_fish':id.slice(10);
      if(!Things.add(s,item))return fail('Освободите место в карманах.');
      if(id==='town-fish')Things.consume(s,'fish');
      Things.item(s,w,'hold',s.bag[s.bag.length-1].uid);
      return ok('В руке · '+Life.items[item].name);
    }
    const urban=posad.interact(s,w,t,id,others);if(urban)return urban;
    switch(id){
      case 'town-gate':return toggleShutter(s,w,others);
      case 'town-heater':town.garageHeat=!town.garageHeat;return ok(town.garageHeat?'Печка растоплена. На ней можно готовить.':'Печка погасла.');
      case 'town-tape':town.garageRadio=!town.garageRadio;return ok(town.garageRadio?'В гараже играет музыка.':'Магнитола выключена.');
      case 'town-sit':return sitDown(p,lounges.find(q=>q[0]===t.id.slice(5)),others);
      case 'town-rise':return standUp(s,w,others);
      case 'town-light':town.light=!town.light;return ok(town.light?'Свет включён.':'Свет выключен.');
      case 'town-pc':town.pc=!town.pc;return ok(town.pc?'Компьютер включён. Сеть доступна.':'Компьютер выключен.');
      case 'town-radio':town.radio=!town.radio;return ok(town.radio?'Радио двора · в эфире':'Магнитола выключена.');
      case 'town-invite':
        if(!others.length)return fail('В комнате пока нет друзей.');
        if(s.elapsed<(s.nextInvite||0))return fail('Приглашение уже отправлено.');
        s.nextInvite=s.elapsed+12;
        for(const q of others){
          q.events.push('Заходи в гости! Мостовая, 7 · подъезд 1 · кв. 12 · М → Моя квартира');
          if(q.events.length>12)q.events.shift();
        }
        return ok('Друзья получили адрес квартиры.');
      case 'town-enter':town.porchUntil=s.elapsed+2.35;transfer(p,24,57.15,'hall',.12);return ok('Слева почта. Прямо — лестница в квартиру № 12.');
      case 'town-post':return ok('Объявление · Во дворе играют в футбол. Автобус № 7 идёт от рынка к аэродрому.');
      case 'town-up':transfer(p,24,50.7,'room',6.15);return ok('Кухня справа, телевизор у левой стены. Балкон выходит во двор.');
      case 'town-down':transfer(p,24,57.55,'hall',.12);return ok('E — выйти во двор.');
      case 'town-exit':
        for(const x of [24,23,25,22,26])if(FleetRules.walkable(s,w,x,60)){
          town.porchUntil=s.elapsed+2.35;transfer(p,x,60,'',0);return ok('Мостовая, 7');
        }
        return fail('Вход перекрыт. Освободите крыльцо.');
      case 'town-tv':town.tv=!town.tv;return ok(town.tv?'Удерживайте E для смены канала.':'Телевизор выключен.');
      case 'town-channel':town.channel=1-town.channel;town.tv=true;return ok(town.channel?(s.settings.newYear?'Канал 2 · новогодний огонёк':'Канал 2 · ночной эфир'):'Канал 1 · прогноз погоды');
      case 'town-open':town.fridge=!town.fridge;return ok(town.fridge?'На полках вода, морс, пельмени и котлета с пюре.':'Холодильник закрыт.');
      case 'town-route':return ok('№ 7 · Рынок → Банный переулок → Аэродром → Старый посад → Рынок.');
      case 'town-timetable':return ok(choice.label+' · Автовокзал — Южный по А-310');
      case 'town-board':{
        const slot=[1,2,3,4].find(n=>!others.some(q=>q.player.bus===n&&!!q.player.express===express));
        if(!slot)return fail('Все места заняты.');
        p.bus=slot;p.express=express;p.busExit=false;seat(s,bus);return ok('E в пути — выйти на следующей остановке.');
      }
      case 'town-request':p.busExit=!p.busExit;return ok(p.busExit?'Выход на остановке «'+stations[bus.next][2]+'».':'Едем дальше.');
      case 'town-off':return leave(s,w,bus);
      case 'town-curb':{
        // A vehicle can remain parked across the line indefinitely. Never
        // trap a passenger on that leg, even away from a marked bus stop.
        for(const depth of [2.4,1.9,1.64])for(const forward of [1.71,.86,0,-1.23]){
          const x=bus.x+Math.cos(bus.heading)*depth+Math.sin(bus.heading)*forward;
          const z=bus.z+Math.sin(bus.heading)*depth-Math.cos(bus.heading)*forward;
          if(!FleetRules.walkable(s,w,x,z))continue;
          p.bus=0;p.busExit=false;delete p.express;transfer(p,x,z,'',0);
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
    if(x>24.61&&z<50.72)return false;
    return true;
  }
  function advance(s,w,dt,players){
    const town=s.town,bus=town.traffic[0],cycle=Math.floor(s.elapsed/84);
    const events=town.traffic.length-(w.expressRoute?2:1);
    if(cycle!==town.cycle){
      const next=roadEvent(s.seed,cycle);
      const nearPlayer=item=>players.some(q=>inside(q.player,item.x,item.z,172));
      if(!town.traffic.slice(1,1+events).some(nearPlayer)&&!next.some(nearPlayer)&&
         next.every(o=>FleetRules.canMoveTraffic(s,w,o,o))){
        town.cycle=cycle;town.traffic.splice(1,events,...next);
      }
    }
    for(let i=1;i<town.traffic.length;i++){
      const o=town.traffic[i];
      if(o.model==='broken'||o.model==='coach')continue;
      const speed=o.model==='tractor'?o.z>362||o.z<175?1.82:3.9:.79;
      const aim=farmPath(o,i,o.path+dt*speed);
      if(FleetRules.canMoveTraffic(s,w,o,aim))Object.assign(o,aim,{speed,travel:o.travel+dt*speed});
      else o.speed=0;
    }
    updateSignals(s,w);
    driveExpress(s,w,dt,players);
    if(bus.wait>0){bus.wait=Math.max(0,bus.wait-dt);return;}
    const target=bays[bus.next],dist=target-bus.path+(target<=bus.path?length:0);
    let limit=Math.min(8.7,yieldSpeed(s,w,bus));
    if(limit===0){bus.speed=0;bus.blocked+=dt;return;}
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
      globalThis.Workshop?.advance(s,w,dt,players);
      posad.advance(s.town,s.elapsed,dt,players);
      advance(s,w,dt,players);
    }
    const p=s.player;
    if(p.pit&&globalThis.Workshop?.pit(s,input,dt))return true;
    if(posad.tick(s,w,input,dt))return true;
    if(p.townSeat){
      if(p.townSeat.key==='swing'){
        p.townSeat.lean=clamp(input.forward||0,-1,1);
        const a=s.town.swings[p.townSeat.swing];
        p.z=-88+1.68*Math.sin(a.angle);
        p.lift=1.68*(1-Math.cos(a.angle));
      }
      p.heading=Number.isFinite(input.yaw)?input.yaw:p.heading;
      p.moving=p.sprinting=s.crouched=false;return true;
    }
    if(!s.drive?.id&&!p.bus&&!p.leisure&&!p.flat&&p.z>=63&&p.z<79&&Math.abs(p.x-386)<(p.z>69?1.1:3.84)){
      p.lookout=true;p.lift=.09+4.4*clamp((79-p.z)/10,0,1);
    }else if(p.lookout){p.lift=0;delete p.lookout;}
    if(!p.bus&&!p.flat)return false;
    s.crouched=false;
    const yaw=Number.isFinite(input.yaw)?input.yaw:p.heading;
    p.heading=yaw;
    if(p.bus){
      const bus=p.express?coachOf(s.town):s.town.traffic[0];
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
  // Distances in this quarter are metres, floor zero is the first storey.
  // The host owns the two lifts. No passenger can send a floor or position.
  const towerX=[333,391],storey=2.905;
  const meeting=()=>{
    const shops=[
      [181,'Чайная','Горячий чай и морс с собой.'],
      [201,'Книжный','Полистайте путеводитель у витрины.'],
      [221,'Фотосалон','Камеру можно бесплатно взять в окошке выдачи.']
    ];
    const almanac=[
      'Купеческая · Этажи над лавками когда-то снимали железнодорожники.',
      'Площадь Ленина · На другую сторону Посадской ведёт переход у почты.',
      'Заря · С девятого этажа на Победы, 3 видны промзона и старые крыши.',
      'Орбита · За пунктом выдачи есть коробка. Вход в сетке со стороны катка.',
      'Троицк · Проверьте расписание у перрона, чтобы успеть снять поезд.'
    ];
    const build=(s,w,pin,last)=>{
      const box=(x,z,a,b,top)=>w.boxes.push({x,z,w:a,d:b,top});
      const t=s.town;
      t.lifts=towerX.map(()=>({level:0,to:0,from:0,opened:1,begin:0,trip:0}));
      t.movie=last?.movie===true;
      t.swings=[{angle:0,speed:0},{angle:0,speed:0}];
      t.terminals=(last?.terminals|0)&15;
      t.shops=last?.shops===true;
      // The portal is set back from the kerb on both sides. The tiled
      // passage below the carriageway has its own bounds and does not
      // disturb tyres or road queries between the entrances.
      pin('subway',250,-43,'Переход · Посадская','Спуститесь к киоску под дорогой. Второй выход ведёт к почте.');
      for(const sign of [-1,1]){
        const z=-56+10*sign;
        box(250,z,4,4);
        for(const x of [248.18,251.82])box(x,z+.41*sign,.28,4.63);
      }
      // A stand-alone internet café, the games gallery and two separate
      // billiard rooms share a foyer facing the park. The centre is left
      // to the arcade module, including its furniture and contacts.
      pin('orbit',453,-91,'Клуб «Орбита»','Вход под козырьком. Слева четыре компьютера и кинозал, справа две бильярдные.');
      pin('billiards',460,-94.5,'Бильярд · два зала','Зелёный и синий столы в правом крыле. По соседству карты и домино.');
      pin('lan',445,-94.5,'Компьютерный клуб','Старые мониторы, четыре места и кинозал у окна.');
      box(453,-107,34,.24);
      for(const x of [436,470])box(x,-100,.24,14);
      for(const x of [447.5,458.5]){
        box(x,-104,.22,6);box(x,-98.1,.22,2.2);
      }
      for(const x of [443.5,462.5])box(x,-93,15,.24);
      for(const x of [461.9,468.8])box(x,-101,x===461.9?6.8:2.4,.2);
      for(const z of [-104,-98]){box(463,z,2.8,1.45,.9);box(466.45,z,1.2,1,.87);}
      for(const x of [438,440.24,442.48,444.72]){
        box(x,-106.14,1.96,1.08,1.52);box(x,-105.26,.59,.56,1.02);
      }
      box(436.49,-99.3,.62,3.8,1.22);box(440.57,-99.3,.92,3.52,1.12);
      // The post office annex has a counter, two fitting cubicles and an
      // individual parcel station. Packages are free like all supplies.
      pin('parcel',485,-96.8,'Пункт выдачи · «Урал»','У стойки можно забрать походный комплект. Примерочные справа.');
      for(const x of [480,490])box(x,-100,.2,8);
      box(485,-104,10,.23);
      box(482,-96,4,.23);box(488,-96,4,.23);
      box(483,-101.86,5.78,.89,1.13);
      box(483,-103.54,5.81,.78,2.43);
      for(const x of [486.44,488.18])box(x,-103,.12,2);
      box(489.47,-99,.9,2.53,2.12);
      pin('sledhill',445,-87.49,'Ледяной городок','Зимой поднимитесь на помост через E и скатитесь к воротам.');
      // The timber platform remains when the icing melts.
      box(445,-81,3.73,6.6);box(445,-85.53,2.25,2.74);
      for(const side of [-1,1])for(const z of [-82,-70])box(445+side*5.7,z,1.77,1.77);
      for(const x of [443.16,446.84])box(x,-67,.48,.48);
      pin('poolside',480,-78,'Каток у клуба','На промёрзшем асфальте зимой скользит даже полноприводная машина.');
      for(const [x,name,hint] of shops){
        pin('stalls'+x,x+3.45,46.13,'Купеческая · '+name,hint);
        box(x+3.45,44.88,2.24,.79,1.39);
      }
      pin('cinema',438.7,-99.3,'Видеосалон','У телевизора можно запустить старую плёнку с силуэтами Урала.');
      pin('shopfloor',-360,1002,'Цех № 8 · проходная','Старый прокатный цех у Промышленной. Заходите через большие ворота.');
      for(const x of [-375,-345])box(x,990,.45,20);
      for(const sign of [-1,1]){
        box(-360+10*sign,1000,10,.44);
        box(-360+9*sign,980,12,.44);
        for(let i=0;i<4;i++)box(-360+8*sign,982.5+i*5,1.55,1.58);
        box(-360+11.7*sign,990,3.7,8.4);
      }
      for(const x of [-5,5])box(-360+x,990,.26,7.88);
      pin('trains',-379,-446,'Табло · Троицк','Проверьте время до прохода состава на перроне.');
      for(const x of [333,391])pin('lift'+x,x,-113.49,'Лифт · Победы, '+(x===333?3:5),'Заходите с Дворовой. Девятый этаж выходит окнами на весь двор.');
      pin('plantview',-121,-128.9,'ТЭЦ · градирни','За насосной — две башни и пар в свете прожекторов.');
      for(const x of [-132,-115])box(x,-138,12.6,12.6);
      for(const x of [333,391]){
        box(x+7,-88,2.38,1.43,2.5);
        pin('swing'+x,x+7,-86.68,'Качели · Победы, '+(x===333?3:5),'Садитесь по E и раскачивайтесь клавишами W и S.');
      }
      for(const x of [-135,-111])for(let i=0;i<3;i++)box(x,-133.57+2.14*i,.31,.31);
      // Local cup on the fenced court behind the locker building.
      for(const x of [433,472])box(x,-87,.26,.26);
      for(const x of [477,495]){
        box(x,-117,.16,16);
        box(x===477?477.43:494.57,-117,.81,4.14,2.1);
      }
      box(486,-125,18,.18);box(480.86,-109,7.72,.18);box(491.14,-109,7.72,.18);
      pin('miniball',486,-110.9,'Футбол · двор за «Орбитой»','У мяча нажмите E. В меню доступны пас и сброс в центр.');
      t.streetBall={x:486,z:-117,h:.14,dx:0,dz:0,dy:0,spin:0,lock:0,score:[0,0]};
    };
    const station=(p,slot,floor,nick)=>{
      const x=towerX[slot];
      return {...site('lift',x,p.z,nick),slot,floor};
    };
    function near(s){
      const p=s.player;
      if(p.flat==='tower')return station(p,p.tower,p.level,p.inCabin?'Лифт · выбор этажа':'Площадка · этаж '+(p.level+1));
      if(p.flat==='passage')return site('passage',250,p.z,'Переход под Посадской');
      if(p.flat==='hill')return site('hill',445,p.z,'Ледяная горка');
      if(p.flat)return null;
      if(s.club?.parlor)return site('cue',p.x,p.z,'Бильярдная');
      if(p.z>45.21&&p.z<47.04)for(const [x,name] of shops)if(Math.abs(p.x-x-3.45)<1.56)
        return site('stalls'+x,x+3.45,46.13,name);
      if(p.x>=477&&p.x<=495&&p.z>=-125&&p.z<=-109){
        const ball=s.town.streetBall;
        return site('street-ball',ball.x,ball.z,'Дворовая коробка · '+ball.score.join(' — '));
      }
      for(const [slot,x] of towerX.entries())if(inside(p,x+7,-88,1.94))return {...site('swing',x+7,-88,'Дворовые качели'),slot};
      if(inside(p,250,-43,1.4)||inside(p,250,-69,1.4))return site('step',250,p.z,'Подземный переход');
      for(const [slot,x] of towerX.entries())if(Math.abs(p.x-x)<1.16&&p.z>=-114.2&&p.z<=-112.95)return station(p,slot,0,'Лифт · Победы, '+(slot?5:3));
      if(p.x>436&&p.x<470&&p.z> -107&&p.z< -93){
        if(p.x>458.5&&globalThis.Club?.actions(s)?.length)return site('cue',p.x,p.z,'Бильярдная');
        if(p.x<447.5&&p.z< -103.43){
          const k=clamp(Math.round((p.x-438)/2.24),0,3);
          if(Math.abs(p.x-438-2.24*k)<1.22)return {...site('terminal',p.x,p.z,'Компьютер № '+(1+k)),slot:k};
        }
        if(p.x<442&&Math.abs(p.z+99.3)<2.16)return site('cinema',p.x,p.z,'Видеосалон «Спектр»');
      }
      if(p.x>480&&p.x<490&&p.z> -104&&p.z< -96){
        if(p.x<486.35&&p.z< -99.8)return site('parcel',p.x,p.z,'Заказ на ваше имя');
        if(p.x>486.4&&p.z< -100.74)return site('fit',p.x,p.z,'Примерочная');
        if(p.x>487.6)return site('locker',p.x,p.z,'Постамат');
      }
      if(s.season==='winter'&&inside(p,445,-87.49,1.59)&&p.z< -86.89)return site('sledhill',445,p.z,'Ледяная горка');
      if(inside(p,-379,-446,1.67))return site('trains',p.x,p.z,'Вокзал · расписание');
      if(inside(p,-360,998.4,1.9))return site('power',p.x,p.z,'Щит освещения цеха');
      return null;
    }
    const at=(l,floor)=>!l.trip&&l.level===floor;
    const floorName=f=>'Этаж '+(f+1)+(f===8?' · вид на город':f===0?' · двор':'');
    function actions(s,t){
      const p=s.player,u=s.town,key=t.id.slice(5);
      if(key==='cue')return Club.actions(s);
      if(key==='stalls181')return [option('take-tea','Взять чай в подстаканнике'),option('take-mors','Взять ягодный морс')];
      if(key==='stalls201')return [option('leaflet','Путеводитель · стр. '+((p.leaflet||0)+1)+' из '+almanac.length)];
      if(key==='stalls221')return [option('take-camera','Взять фотоаппарат')];
      if(key==='street-ball'){
        const b=u.streetBall,reason=b.lock>0?'Мяч вернётся в центр.':inside(p,b.x,b.z,1.52)&&b.h<1.17?'':'Подойдите к мячу.';
        return [option('kick','Ударить · '+b.score.join(' — '),reason),option('layoff','Пас',reason),option('centre','Мяч в центр')];
      }
      if(key==='swing')return [option('swing','Сесть на качели')];
      if(key==='lift'){
        const l=u.lifts[t.slot],out=[];
        if(l.trip)out.push(option('wait','Кабина · '+floorName(Math.round(l.level)), 'Лифт движется.'));
        else if(p.inCabin){
          out.push(option('out','Выйти · '+floorName(l.to)));
          for(const f of [8,0,1,2,3,4,5,6,7])if(f!==l.to)out.push(option('level-'+f,floorName(f)));
        }else if(at(l,t.floor))out.push(option('board-lift','Зайти в лифт'));
        else out.push(option('call','Вызвать лифт'));
        if(!p.inCabin&&p.flat==='tower')out.push(option('stairs','По лестнице во двор'));
        return out;
      }
      if(key==='step')return [option('descend','Спуститься в переход')];
      if(key==='passage')return Math.abs(p.z+56)>8?[option('ascend',p.z< -56?'Выйти к почте':'Выйти к торговому центру')]:
        Math.abs(p.z+56)<2.65?[option('take-water','Киоск · взять воду'),option('take-tarkhun','Киоск · взять тархун')]:[];
      if(key==='sledhill')return [option('slide','Скатиться с горки')];
      if(key==='hill')return [option('rolling','Спуск','Подождите до конца спуска.')];
      if(key==='trains')return [option('departure','Посмотреть расписание')];
      if(key==='power')return [option('power',u.shops?'Погасить прожекторы':'Зажечь прожекторы')];
      if(key==='terminal')return [option('power-pc',u.terminals&(1<<t.slot)?'Завершить сеанс':'Запустить компьютер'),
        ...((u.terminals&(1<<t.slot))?[option('message','Написать всем в локальной сети')]:[])];
      if(key==='cinema'||(key==='seated'&&p.townSeat?.key==='cinema')){
        const play=option('play',u.movie?'Остановить фильм':'Запустить фильм «Ночной Урал»');
        return key==='seated'?[option('rise','Встать'),play]:[play,option('watch','Занять место в зале')];
      }
      if(key==='parcel')return ['planks','jump_leads','folding_grill','speaker'].filter(id=>Life.items[id]).map(id=>option('take-'+id,'Получить · '+Life.items[id].name));
      if(key==='fit')return [option('try','Примерить следующую куртку')];
      if(key==='locker')return [option('take-camera','Забрать фотоаппарат'),option('take-lamp','Забрать фонарь')];
      return null;
    }
    const travel=(l,f,now)=>{
      l.from=l.level;l.to=f;l.begin=now;l.trip=1.18+Math.abs(f-l.level)*.89;
      return ok('Едем · '+floorName(f));
    };
    function interact(s,w,t,id,others){
      const u=s.town,p=s.player;
      if(t.id==='town-cue')return Club.interact(s,w,id,others);
      if(t.id==='town-street-ball'){
        const a=u.streetBall;
        if(id==='town-centre'){serve(a);return ok('Разыгрывайте!');}
        const pass=id==='town-layoff',speed=pass?5.7:11.2;
        a.dx=Math.sin(p.heading)*speed;a.dz=-Math.cos(p.heading)*speed;a.dy=pass?.67:3.74;
        a.spin=pass?1:3.5;
        return ok(pass?'Пас':'Удар!');
      }
      if(id==='town-leaflet'){
        const page=p.leaflet||0;p.leaflet=(page+1)%almanac.length;
        return ok(almanac[page]);
      }
      if(id==='town-swing'){
        if(others.some(q=>q.player.townSeat?.swing===t.slot))return fail('Качели заняты.');
        p.townSeat={x:p.x,z:p.z,key:'swing',swing:t.slot};
        Object.assign(p,{x:t.x,z:t.z,lift:0,heading:Math.PI,leisureSeat:'town',moving:false,sprinting:false});
        return ok('W / S — раскачаться · E — встать.');
      }
      if(t.id==='town-lift'){
        const l=u.lifts[t.slot],x=towerX[t.slot];
        if(id==='town-stairs'||(id==='town-out'&&l.level===0)){
          const positions=id==='town-stairs'?[0,-1.23,1.23]:[0,.62,-.62];
          const z=id==='town-stairs'?-109.57:-113.34;
          const dx=positions.find(n=>FleetRules.walkable(s,w,x+n,z));
          if(dx===undefined)return fail('Выход перекрыт.');
          delete p.tower;delete p.level;delete p.inCabin;delete p.liftSpot;
          transfer(p,x+dx,z,'',0);return ok('Первый этаж.');
        }
        if(id==='town-out'){
          const seatNo=p.liftSpot;
          p.inCabin=false;p.level=l.level;delete p.liftSpot;
          transfer(p,x+(seatNo%2?.43:-.43),-113.8+(seatNo>1?.75:0),'tower',.067+storey*l.level);
          return ok(floorName(l.level)+' · вызовите лифт или вернитесь пешком.');
        }
        if(id==='town-call'){
          if([s,...others].some(q=>q.player.inCabin&&q.player.tower===t.slot))return fail('Кабина занята.');
          return travel(l,t.floor,s.elapsed);
        }
        if(id==='town-board-lift'){
          const slot=[0,1,2,3].find(i=>!others.some(q=>q.player.inCabin&&q.player.tower===t.slot&&q.player.liftSpot===i));
          if(slot===undefined)return fail('Нет мест.');
          p.inCabin=true;p.tower=t.slot;p.level=t.floor;p.liftSpot=slot;
          transfer(p,x+(slot%2?.43:-.43),-115.91-(slot>1?.75:0),'tower',.067+storey*l.level);
          return ok('Удерживайте E для выбора этажа.');
        }
        if(id.startsWith('town-level-'))return travel(l,Number(id.slice(11)),s.elapsed);
      }
      if(id==='town-descend'){
        transfer(p,250,p.z< -56?-65.7:-46.3,'passage',-3.52);
        return ok('Идите по коридору к противоположному выходу.');
      }
      if(id==='town-ascend'){
        const z=p.z< -56?-69:-43;
        for(const x of [250,249,251,247.32,252.68])if(FleetRules.walkable(s,w,x,z)){
          transfer(p,x,z,'',0);return ok(z< -56?'Площадь Ленина':'Торговый центр');
        }
        return fail('Выход перекрыт.');
      }
      if(id==='town-slide'){
        if(others.some(q=>q.player.flat==='hill'))return fail('Дождитесь следующей очереди.');
        transfer(p,445,-83.9,'hill',2.14);p.rideTime=0;p.heading=Math.PI;
        return ok('Поехали!');
      }
      if(id==='town-departure'){
        const d=(s.elapsed%85)*22-1150;
        const seconds=Math.ceil((((-379-d)/22)%85+85)%85);
        const train=s.elapsed%170<85?'Грузовой':'Электричка';
        return ok(train+(seconds>=79||seconds===0?' · проходит станцию.':' · до прохода '+seconds+' с.'));
      }
      if(id==='town-power'){u.shops=!u.shops;return ok(u.shops?'Цех освещён.':'Свет погашен.');}
      if(id==='town-power-pc'){
        u.terminals^=1<<t.slot;
        return ok('Компьютер № '+(t.slot+1)+(u.terminals&(1<<t.slot)?' · подключён к сети.':' · сеанс завершён.'));
      }
      if(id==='town-message'){
        for(const q of others){
          q.events.push('Орбита · '+p.id+' зовёт в компьютерный клуб. Вход со стороны ледяной горки.');
          if(q.events.length>12)q.events.shift();
        }
        return ok(others.length?'Сообщение отправлено.':'В сети только вы.');
      }
      if(id==='town-watch'){
        const rows=[-1.5,-.5,.5,1.5].map(i=>-99.3+.876*i);
        rows.sort((a,b)=>Math.abs(a-p.z)-Math.abs(b-p.z));
        const z=rows.find(pos=>!others.some(q=>inside(q.player,440.51,pos,.61)));
        if(z===undefined)return fail('Все места в зале заняты.');
        p.townSeat={x:p.x,z:p.z,key:'cinema'};
        Object.assign(p,{x:440.51,z,heading:-Math.PI/2,leisureSeat:'town',moving:false,sprinting:false});
        return ok('E — встать. Удерживайте E для управления проектором.');
      }
      if(id==='town-play'){u.movie=!u.movie;u.reelStart=s.elapsed;return ok(u.movie?'Ночной Урал · плёнка запущена.':'Проектор выключен.');}
      if(id==='town-try'){
        p.outfit=((p.outfit||0)+1)%4;
        return ok('Куртка · '+['Синяя','Бордо','Хаки','Графит'][p.outfit]);
      }
      return null;
    }
    function serve(b){Object.assign(b,{x:486,z:-117,h:.14,dx:0,dz:0,dy:0,spin:0,lock:0});}
    function streetBall(b,dt,players){
      if(b.lock>0){b.lock-=dt;if(b.lock<=0)serve(b);return;}
      if(!b.dx&&!b.dz&&!b.dy)return;
      const n=Math.max(1,Math.ceil(dt*70)),step=dt/n;
      for(let i=0;i<n;i++){
        b.x+=b.dx*step;b.z+=b.dz*step;b.dy-=9.81*step;b.h+=b.dy*step;
        if(b.h<=.14){
          b.h=.14;b.dy=Math.abs(b.dy)<.6?0:-b.dy*.42;
          const drag=Math.exp(-step*2.7);b.dx*=drag;b.dz*=drag;
          if(!b.dy&&Math.hypot(b.dx,b.dz)<.083){b.dx=b.dz=b.spin=0;return;}
        }
        if(b.z<-124.74||b.z>-109.26){b.z=clamp(b.z,-124.74,-109.26);b.dz*=-.71;}
        if(b.x<477.95||b.x>494.05){
          if(Math.abs(b.z+117)<1.894&&b.h<1.96){
            b.score[b.x>486?0:1]++;b.lock=1.44;b.dx=b.dz=b.dy=0;
            for(const q of players)if(inside(q.player,486,-117,21)){
              q.events.push('Гол! Дворовая коробка · '+b.score.join(' — '));
              if(q.events.length>12)q.events.shift();
            }
            return;
          }
          b.x=clamp(b.x,477.95,494.05);b.dx*=-.71;
        }
      }
    }
    function advance(t,now,dt,players){
      streetBall(t.streetBall,dt,players);
      for(let i=0;i<2;i++){
        const a=t.swings[i],rider=players.find(q=>q.player.townSeat?.swing===i);
        if(!rider&&Math.abs(a.angle)+Math.abs(a.speed)<.0003){a.angle=a.speed=0;continue;}
        const lean=rider?rider.player.townSeat.lean||0:0;
        const steps=Math.max(1,Math.ceil(dt*60)),step=dt/steps;
        for(let j=0;j<steps;j++){
          a.speed+=(lean*2.35-5.86*Math.sin(a.angle)-a.speed*.63)*step;
          a.angle+=a.speed*step;
          if(Math.abs(a.angle)>.75){a.angle=clamp(a.angle,-.75,.75);a.speed*=-.29;}
        }
      }
      for(const l of t.lifts)if(l.trip){
        const dt=now-l.begin,f=clamp((dt-.5)/(l.trip-1),0,1);
        l.opened=clamp(1-Math.min(dt,l.trip-dt)*2,0,1);
        l.level=l.from+(l.to-l.from)*f*f*(3-2*f);
        if(dt>=l.trip){l.level=l.to;l.trip=0;l.opened=1;}
      }
    }
    function tick(s,w,input,dt){
      const p=s.player;
      if(s.club?.parlor){
        Club.tick(s,w,input,dt);
        return true;
      }
      if(!['tower','hill','passage'].includes(p.flat))return false;
      p.heading=Number.isFinite(input.yaw)?input.yaw:p.heading;
      p.moving=p.sprinting=s.crouched=false;
      if(p.flat==='hill'){
        const u=clamp((p.rideTime+=dt)/2.55,0,1);
        p.z=-83.9+15.2*u*(1.72-.72*u)*(.38+.62*u);
        p.lift=.19+1.946*clamp((-77.71-p.z)/4.29,0,1)-.15*clamp((p.z+77.71)/10.448,0,1);
        if(u>=1||s.season!=='winter'){
          for(const z of [-68.7,-69.84,-66.15,-65.11,-87.49]){
            for(const x of [445,444,446,442,448,439,451])if(FleetRules.walkable(s,w,x,z)){
              transfer(p,x,z,'',0);delete p.rideTime;return true;
            }
          }
        }
        return true;
      }
      if(p.inCabin){
        p.lift=.067+storey*s.town.lifts[p.tower].level;return true;
      }
      const f=clamp(input.forward||0,-1,1),k=clamp(input.strafe||0,-1,1);
      const pace=dt*2.75/Math.max(1,Math.hypot(f,k)),yaw=p.heading;
      const x=p.x,z=p.z,below=p.flat==='passage',cx=below?250:towerX[p.tower];
      const half=below?1.26:1.04;
      p.x=clamp(x+(f*Math.sin(yaw)+k*Math.cos(yaw))*pace,cx-half,cx+half);
      p.z=clamp(z+(-f*Math.cos(yaw)+k*Math.sin(yaw))*pace,below?-66.1:-114.46,below?-45.9:-111.48);
      p.moving=x!==p.x||z!==p.z;
      return true;
    }
    return {build,near,actions,interact,tick,advance};
  };
  const posad=meeting();
  globalThis.Town={build,share,tick,near,actions,interact,yieldSpeed};
})();
