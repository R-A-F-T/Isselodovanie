/* A compressed A-310 loop. Metres, x east, z south. Visuals, traffic, map and
   the surface/obstacle queries consume the same centre lines and footprints. */
(() => {
  'use strict';
  function ringRoad(w){
    // Leave the short route over the bridge open. Each outer bend is a
    // tangent quadratic; neighbouring segments share a miter in the renderer.
    const corners=[
      [0,190,0],[0,650,95],[320,760,145],[740,655,170],[1190,330,180],
      [1540,400,170],[1640,1010,175],[1420,1430,200],[600,1540,180],
      [120,1300,145],[-525,1060,164],[-1000,1060,140],[-1210,1560,135],[-1580,1540,135],[-1670,1150,144],
      [-1570,700,175],[-1570,-460,160],[-1240,-974,170],[-670,-1050,120],
      [-188,-1050,170],[100,-1350,140],[500,-1570,155],[1100,-1600,165],
      [1590,-1250,180],[1630,-870,164],[1410,-430,175],[850,-245,140],
      [570,-320,110],[400,-650,115],[124,-690,115],[124,66,21],[80,105,5],
      [74,116,5],[57,116,5],[50,105,5],[0,105,16]
    ];
    const points=[];
    for(let i=0;i<corners.length;i++){
      const [x,z,r]=corners[i];
      if(!r){points.push([x,z]);continue;}
      const tangent=([a,b])=>{
        const f=r/Math.hypot(a-x,b-z);
        return [(a-x)*f,(b-z)*f];
      };
      const a=tangent(corners[(i+corners.length-1)%corners.length]);
      const b=tangent(corners[(i+1)%corners.length]);
      const count=Math.ceil(Math.sqrt(r)*.82);
      for(let j=0;j<=count;j++){
        const f=(j/count)**2,g=(1-j/count)**2;
        points.push([x+a[0]*g+b[0]*f,z+a[1]*g+b[1]*f]);
      }
    }
    // A shared corner offset keeps traffic on the same road strip at joins.
    const offsets=points.map(([x,z],i)=>{
      const [ax,az]=points[(i+points.length-1)%points.length];
      const [bx,bz]=points[(i+1)%points.length];
      const da=Math.hypot(x-ax,z-az),db=Math.hypot(bx-x,bz-z);
      const u=(x-ax)/da,v=(z-az)/da,p=(bx-x)/db,q=(bz-z)/db;
      const scale=1/Math.max(.25,1+u*p+v*q);
      return {x:-(v+q)*scale,z:(u+p)*scale};
    });
    const ring=[];
    let metres=0;
    for(let i=0;i<points.length;i++){
      const [x1,z1]=points[i],[x2,z2]=points[(i+1)%points.length];
      const length=Math.hypot(x2-x1,z2-z1);
      const road={x1,z1,x2,z2,width:10.2,ring:true,name:'А-310',start:metres,length};
      w.roads.push(road);
      ring.push({...road,from:offsets[i],to:offsets[(i+1)%points.length]});metres+=length;
    }
    w.ringLength=metres;
    // Keep only one copy in the initial JSON sent to Unreal.
    Object.defineProperty(w,'ring',{value:ring,configurable:true});
  }
  function position(v,w){
    const length=w.ringLength;
    v.path=(v.path%length+length)%length;
    let r=w.ring[v.segment];
    if(!r || v.path<r.start || v.path>=r.start+r.length){
      v.segment=w.ring.findIndex(k=>v.path<k.start+k.length);
      r=w.ring[v.segment];
    }
    const u=(v.path-r.start)/r.length,side=v.direction*(1.72+v.offset);
    const nx=r.from.x+(r.to.x-r.from.x)*u,nz=r.from.z+(r.to.z-r.from.z)*u;
    v.x=r.x1+(r.x2-r.x1)*u+nx*side;
    v.z=r.z1+(r.z2-r.z1)*u+nz*side;
    // Only ease rotation in the six metres around a joint. On long straight
    // sections both the body and its braking probe stay parallel to the lane.
    const dx=(r.x2-r.x1)/r.length,dz=(r.z2-r.z1)/r.length;
    const a=Math.max(0,1-u*r.length/6),b=Math.max(0,1-(1-u)*r.length/6);
    const ex=dx*(1-a-b)+r.from.z*a+r.to.z*b,ez=dz*(1-a-b)-r.from.x*a-r.to.x*b;
    v.heading=Math.atan2(ex*v.direction,-ez*v.direction)+v.skew;
  }
  function build(s,w){
    w.halfSize=1800;
    w.boxes=w.boxes||[];
    w.roads=[];w.obstacles=[];
    w.lakes=[{x:-48,z:14,rx:32,rz:24},{x:67,z:-41,rx:49,rz:9},
      {x:660,z:880,rx:145,rz:112},{x:-1320,z:-75,rx:138,rz:80},{x:1230,z:-690,rx:148,rz:122}];
    const box=(x,z,width,depth)=>w.boxes.push({x,z,w:width,d:depth});
    const house=(kind,x,z,width,depth,h)=>w.obstacles.push({x,z,w:width,d:depth,h,kind});
    const poi=(id,x,z,name)=>w.sites.push({kind:'landmark',id:'tract-'+id,x,z,name});
    const road=(x1,z1,x2,z2,width=7,name='')=>w.roads.push({x1,z1,x2,z2,width,name});
    const street=(name,width,...points)=>{
      for(let i=1;i<points.length;i++)road(...points[i-1],...points[i],width,name);
    };
    // A drive-through bay with two open gates. The store counter faces north.
    box(49.9,-84,.20,7);box(58.1,-84,.20,7);box(88,-76.75,8.7,3.8);
    box(34.9,-41,.30,24);box(43.1,-41,.30,24);
    // Place houses and roads together. The former house at (52,-61)
    // covered the north approach to the bridge, and the one at (52,-81)
    // occupied both the service bay and the UAZ starting space.
    house('shed',-11,68,8,7,3.8);house('shed',16,71,7,5,3);
    house('house',-37,-31,10,9,5);house('house',-58,-40,9,12,4);
    house('shed',-31,-12,7,6,3);house('shed',49,-24,6,6,3);
    house('house',84.8,-89,8,7,6);house('house',34,-101,12,9,6);
    house('shed',-86,53,7,6,3.6);
    // The short run from the courtyard crosses the timber bridge. The
    // old mill is reachable without driving across its raised sluice gates.
    street('Мостовая',6,[0,87],[0,49],[12,38],[37,-12]);
    street('Мостовая',6,[37,-12],[39,-28],[39,-54],[69,-68]);
    street('Торговая',6,[69,-68],[107,-68]);
    street('Озёрная',5,[0,49],[-11,20],[-11,-10]);
    street('Мельничный переулок',5,[-11,-10],[-47,-26],[-79,-8],[-86,3]);
    street('Садовая',5,[-11,-10],[-10,-49],[10,-66],[39,-54]);
    street('Дачный проезд',5,[10,-66],[0,-74]);
    street('Набережная',4,[0,49],[-14,39],[-34,44],[-72,44],[-88,44]);
    street('Школьная',6,[12,38],[26,43],[61,43],[101,43],[124,43]);
    street('Спортивная',6,[15,95],[42,95],[50,105]);
    street('Мостовая',7,[0,87],[0,105]);road(0,95,15,95,6);
    road(50,105,58,94,8);road(58,94,72,94,8);road(72,94,80,105,8);
    road(69,-68,69,-107);road(69,-107,86,-107,5);
    street('Сервисная',7,[124,-82],[69,-82],[54,-75],[54,-97]);
    road(107,-68,111,-82,6);road(103,-82,103,-87.5,5);
    // Cross-streets lead to the front of the bath and the tennis court.
    road(95,-82,95,-87,5);
    road(0,66,-17,58);road(-17,58,-34,58,6);
    ringRoad(w);
    house('garages',-21,50,21,6,3);house('panel',-22,83,27,9,15);
    house('flats',24,54,24,9,15);house('garages',-16,95,16,6,3);
    house('bench',-16,76,2.4,.65,.87);house('bench',17,61,2.4,.65,.87);
    house('bench',78,-101,2.4,.65,.87);house('bench',81,-99,2.4,.65,.87);
    house('kiosk',-19,68,4.2,3.8,3.12);house('kiosk',-30,68,4.5,3.2,3.12);
    w.sites.push({kind:'outfit',id:'field-shop',x:-30,z:71.4,name:'Лавка «Следопыт»'});
    house('pipes',-39,74,.86,23,1.14);
    house('fence',75,-115,.15,9.,1.62);house('fence',89,-115,.15,9.,1.62);
    house('fence',97,-125,.15,10.,1.82);
    house('arcade',88,-61,24,7,7.8);house('tower',103,-61,5,5,20);
    house('cottage',81,-114,9,6,4.2);house('cottage',109,-123,9,7,4.6);
    poi('troitsk',103,-65,'Троицк · водонапорная башня');
    // Roadside service areas have open bays and a separate exit.
    road(0,290,15,320);road(15,320,15,390,8);road(15,390,0,420);
    house('garageCafe',27,345,12,16,4);
    for(const [x,z] of [[0,349],[-1570,-186]]){
      road(x,z-51,x-17,z-29,8);road(x-17,z-29,x-17,z+29,8);road(x-17,z+29,x,z+51,8);
      for(const row of [-1,1])for(const dx of [27,33,45])house('parkedSemi',x-dx,z+row*16,2.52,16.3,4);
      poi('truck-'+x,x-20,z,'Стоянка фур');
    }
    street('Полевой проезд',5,[0,256],[-92,218],[-194,225],[-380,316],[-520,320]);
    street('Лесной объезд',5,[-520,-672],[-705,-636],[-829,-759],[-998,-814],[-1096,-993]);
    house('pump',10,337,1.3,1.2,5);house('pump',10,353,1.3,1.2,5);
    poi('fuel',15,347,'АЗС · кафе');
    house('stop',-795,1049,8,2.5,3);
    poi('stop',-795,1051,'Остановка · Нагорный');
    road(-1570,410,-1589,380);road(-1589,380,-1589,160,8);road(-1589,160,-1570,130);
    for(let i=0;i<8;i++){
      house('cottage',-1604,184+i*25,9,7,4+(i%3)*.4);
      house('fence',-1597,184+i*25,.18,18.,i%2?1.52:1.75);
    }
    house('garages',-1550,298,23,7,3);house('panel',-1540,275,32,10,15);
    house('stop',-1558,220,8,2.5,3);
    poi('village',-1589,274,'Еманжелинск · частный сектор');
    house('elevator',-1532,-185,37,18,24);
    poi('mill',-1554,-183,'Элеватор');
    house('panel',-484,-1027,32,10,15);house('panel',-440,-1027,32,10,15);
    house('garages',-465,-1066,30,7,3);
    poi('yard',-462,-1040,'Гаражный кооператив');
    house('arcade',93,-296,29,9,7.6);house('tower',109,-281,5,5,20);
    road(124,-331,102,-313);road(102,-313,85,-313);road(85,-313,85,-342,6);
    poi('north',103,-305,'Торговые ряды');
    // A self-service bay open at both ends. Walls are also the collision proxy.
    house('washWall',11.9,378,.24,10,3.8);house('washWall',18.1,378,.24,10,3.8);
    poi('wash',15,378,'Мойка самообслуживания');
    // Keep an unbroken road through each of the plateaux, with approaches
    // ending short of the boardwalks so a driver can park by the beach.
    road(633,682,646,721,5);road(646,721,660,748,5);
    road(-1570,-111,-1530,-76,5);road(-1530,-76,-1479,-75,5);
    road(1250,-378,1234,-474,5);road(1234,-474,1230,-547,5);
    for(const [id,x,z,name] of [[1,660,760,'Песчаное'],[2,-1466,-75,'Сосновый плёс'],[3,1230,-560,'Камышовое']])
      w.sites.push({kind:'fish',id:'tract-lake-'+id,x,z,name:'Озеро · '+name});
    house('gazebo',647,750,4.6,4.6,3);house('gazebo',-1483,-91,4.6,4.6,3);
    house('gazebo',1246,-550,4.6,4.6,3);
    // The railway passes above A-310. A second, unsignalised road out of
    // town crosses at grade with a barrier linked to the local train clock.
    road(-520,-1050,-520,-455,6);road(-520,-455,-520,1060,6);
    road(-520,-395,-582,-395,6);road(-582,-395,-582,-438,6);
    house('station',-557,-432,21,10,5.2);
    house('kiosk',-540,-414,4.2,3.8,3.12);
    house('garages',-547,-384,23,7,3);
    house('stop',-510,-410,8,2.5,3);
    poi('cross',-525,-429,'Станция Лесная');
    for(const dx of [-1,1])for(const dz of [-1,1])box(-520+dx*4.4,-455+dz*6,.42,.42);
    // Crossing lamps start flashing 6 s before the cab reaches the road.
    // Avoid trapping a driver already between the two barriers.
    Object.defineProperty(w,'crossing',{configurable:true,value:(elapsed,x,z,r)=>{
      if(Math.abs(z+455)>7+r||x< -1150-r||x>434+r)return false;
      const front=(elapsed%85)*22-1150;
      // The top of the rail ramp lies above the highway. Only cars and
      // walkers on the level section can make contact with the train.
      if(x< -100&&Math.abs(z+455)<1.56+r&&x<front+2+r&&x>front-140-r)return true;
      if(Math.abs(x+520)>4.4+r||front< -600||front> -374)return false;
      return Math.abs(Math.abs(z+455)-6)<.25+r;
    }});
    // Residential alleys under the main highway. Each garden has its own
    // entrance. Alternate roof pitches and add sheds or a small poly-tunnel.
    function settlement(x,z,n){
      road(x,z-14,x+(n-1)*23,z-14,6);
      for(let j=0;j<n;j++){
        const X=x+j*23;
        house('cottage',X,z,8+j%3,6.8,4.3+(j%4)*.26);
        house('fence',X-10,z+1,.17,21,1.58+(j%3)*.075);
        house('glasshouse',X+7,z+5.6,3.1,7.6,2.35);
        if(j%2===0)house('well',X+6.6,z-5.8,1.6,1.6,2.);
      }
    }
    settlement(-661,-334,6);road(-546,-348,-520,-348,6);
    settlement(-505,-563,5);road(-520,-577,-505,-577,6);
    settlement(-481,236,4);road(-520,222,-481,222,6);
    settlement(525,-1488,6);road(525,-1502,489,-1564,6);
    settlement(766,1450,6);road(881,1436,916,1436,6);road(916,1436,960,1493,6);
    settlement(1261,402,5);road(1261,388,1239,340,6);
    settlement(-1450,1488,5);road(-1450,1474,-1479,1474,6);road(-1479,1474,-1489,1545,6);
    settlement(-1525,443,5);road(-1570,429,-1525,429,6);
    // Historic centre, school and rows of garages beyond the starting yard.
    house('panel',-57,96,26,10,15);house('panel',-54,59,25,9,15);
    house('kiosk',-46,85,4.2,3.8,3.12);
    house('bench',-51,81,2.4,.65,.87);house('bench',-55,81,2.4,.65,.87);
    house('panel',83,52,29,9,15);house('garages',85,66,21,6,3);
    house('garages',-22,126,21,6,3);
    house('school',51,30,31,16,8.2);
    house('cottage',-46,-54,9,8,4.7);house('cottage',-68,-53,8.8,7.5,4.3);
    house('cottage',-21,113,9,7,4.6);house('cottage',-34,113,9,7,4.6);
    house('panel',91,-204,32,10,15);house('panel',52,-204,30,10,15);
    house('school',72,-240,32,13,8.2);house('garages',72,-181,33,6,3);
    street('Северная',9.2,[124,-222],[29,-222],[29,-151]);
    street('Клубная',6,[39,-54],[23,-80],[23,-111]);
    street('Северная',6,[29,-151],[70,-139],[70,-107]);
    house('arcade',163,-31,31,9,7.6);house('tower',193,-31,6,6,20);
    house('chapel',185,-78,9,14,10);
    // Four stops around the old market square. Keep the rounded bus turns on
    // paved streets, outside the through traffic and the school courtyard.
    street('Посадская',9.2,[124,-56],[137,-56],[199,-56],[218,-56]);
    street('Вокзальная',9.2,[137,-56],[137,-132]);
    street('Лётная',9.2,[124,-132],[137,-132],[199,-132],[229,-132]);
    street('Улица Мира',9.2,[199,-132],[199,-56],[199,-23],[199,5]);
    street('Молодёжная',9.2,[124,5],[199,5],[236,5],[236,-56],[218,-56]);
    street('Заводская',6,[236,-56],[236,-96],[199,-96]);
    house('panel',164,-10,31,9,15);house('panel',218,-10,25,9,15);
    house('panel',218,-37,25,9,15);house('garages',219,-71,24,7,3);
    house('panel',163,-114,30,10,15);house('garages',218,-114,23,7,3);
    house('panel',167,21,30,9,15);house('panel',209,21,28,9,15);
    house('playset',51,56,11,7,3.3);house('playset',218,-23,11,6,3.3);
    house('bins',-35,65,4.2,1.9,1.7);house('bins',227,-45,4.2,1.9,1.7);
    house('bins',76,59,4.2,1.9,1.7);house('pipes',231,-25,.86,23,1.14);
    house('canteen',173,-80,10,8,4.2);
    house('bench',148,-87,2.4,.65,.87);house('bench',152,-87,2.4,.65,.87);
    house('bench',167,-94,2.4,.65,.87);house('bench',171,-94,2.4,.65,.87);
    // Industrial spur with a gatehouse, active workshops and the disused end.
    street('Промышленная',7,[-520,1010],[-455,1010],[-358,1010],[-358,1080]);
    house('works',-463,990,38,20,10);house('works',-404,990,47,20,12);
    house('garages',-456,1023,26,6,3);house('unfinished',-340,1031,23,17,13);
    street('Санаторный проезд',5,[646,721],[610,738],[556,738]);
    house('sanatorium',577,757,36,13,11.8);house('ruin',548,758,16,10,6);
    house('gazebo',605,750,4.6,4.6,3);
    street('Кооперативная',6,[-524,-1050],[-524,-1079],[-407,-1079],[-407,-1050]);
    house('garages',-492,-1090,30,7,3);house('garages',-445,-1090,33,7,3);
    house('garages',-429,-1066,29,7,3);

    poi('chapel',175,-70,'Старый посад');
    // Truck stops, repair works and landmarks on the outer loop.
    house('motel',1632,845,21,11,6.5);house('garageCafe',1651,845,12,16,4);
    house('garages',1645,889,22,6,3);
    road(1602,782,1632,811,7);road(1632,811,1667,811,7);
    road(1667,811,1667,915,7);road(1667,915,1620,950,7);
    road(1632,864,1667,864,7);
    poi('motel',1632,861,'Мотель «Южный»');
    house('ruin',-385,1047,28,12,8);house('ruin',-425,1036,32,14,12);
    house('tower',-471,1037,5,5,20);poi('ruin',-402,1054,'Старая фабрика');
    house('panel',-701,-1012,27,9,15);house('panel',-742,-1012,31,9,15);
    house('garages',-738,-1026,24,7,3);
    house('chapel',409,-1468,9,14,10);
    house('school',1555,-873,30,12,8.2);
    house('panel',1555,-916,30,10,15);house('panel',1555,-946,30,10,15);
    house('panel',1581,-890,24,10,15);house('garages',1585,-924,23,7,3);
    road(1625,-991,1604,-961,7);road(1604,-961,1604,-860,7);
    road(1604,-860,1611,-830,7);road(1604,-906,1524,-906,6);
    poi('district',1567,-905,'Квартал Берёзовый');
    house('roadworks',-1559,8,5,15,2.8);house('roadworks',135,-268,5,15,2.8);
    house('roadworks',-695,-1063,5,15,2.8);
    house('broken',-1580,48,1.9,4.4,1.56);house('broken',-8,483,1.9,4.4,1.56);
    house('broken',162,-652,1.9,4.4,1.56);
    // Place ambient people on a bench, at a bank or along a dedicated
    // pedestrian run. Authored routes never cross through a house or a road.
    // These are scenery, shared once with the generated map, not snapshots.
    w.residents=[];
    const hours={
      bench:[8,13,16,21],walker:[6,23],mechanic:[7,20],wait:[5,23],
      angler:[4,11,16,23],dog:[5.5,9.5,17,22.5],shopper:[8,13.5,16.5,21.5]
    };
    function person(role,x,z,heading,dx=0,dz=0){
      const [start,end,again=0,until=0]=hours[role];
      w.residents.push({role,x,z,heading,dx,dz,start,end,again,until});
    }
    person('bench',-16.5,76,.29);person('bench',-15.58,76,-.38);
    person('walker',-31,72.5,0,20,0);
    person('mechanic',-17,54.1,2.1);
    person('walker',10.8,66,0,0,13);
    person('bench',17,61,-.3);
    person('mechanic',-20,91,-.41);
    person('walker',-63,89,0,12,0);
    person('walker',-41.7,79,0,0,-12);
    person('bench',78,-101,.65);
    person('walker',72.5,-75,0,9.0,0);
    person('mechanic',48.1,-74,1.05);
    person('walker',94.,-73.,0,16,0);
    person('walker',97,-211,0,-42,0);
    person('walker',135,-49,0,47,0);
    person('mechanic',19.7,344,-1.45);
    person('walker',18.9,357,0,0,-19);
    person('wait',-795,1048.59,Math.PI);person('wait',-1558,219.59,Math.PI);
    person('wait',-510,-410.41,Math.PI);
    person('walker',-554,-442,0,20,0);
    person('walker',-644,-365,0,23,0);
    person('walker',-1593,195,0,0,55);
    person('walker',-1552,281.5,0,22,0);
    person('walker',1589,-900,0,-20,0);
    person('walker',1640,852,0,-16,0);
    person('angler',-17.5,16.3,-1.35);
    person('angler',62.64,-32.6,.6);
    person('angler',647,766.2,Math.PI);
    person('angler',-1461,-89,1.65);
    person('angler',1247,-566,0);
    // Market deliveries in the morning, dog walkers at dawn and dusk.
    // These are actual trips from the adjacent apartment block to the shop.
    person('shopper',155.55,-107,0,0,26.8);
    person('shopper',156.46,-107,0,0,26.65);
    person('shopper',109,-75,0,-15,0);
    person('dog',147,-91,0,39,0);
    person('dog',21.5,61.6,0,20.5,0);
    person('dog',144,-17,0,39,0);
    person('dog',-68,69,0,20,0);
    person('walker',211,-31,0,16,0);
    person('walker',184,11,0,42,0);
    person('mechanic',-389,1003,.55);
    person('walker',-452,1004,0,55,0);
    const old=Array.isArray(s.traffic)?s.traffic:[];
    const types=[
      ['van',1.98,4.7,2180,18],['saloon',1.72,4.29,1150,22],
      ['wagon',1.80,4.63,1460,20],['minibus',2.02,4.70,2320,17],
      ['hatch',1.68,4.03,1030,21],['pickup',1.88,4.67,1700,20]
    ];
    const count=18;
    s.traffic=Array.from({length:count},(_,i)=>{
      const id='traffic-'+i,prior=old.find(o=>o&&o.id===id);
      // Old 6.5 km saves use a different centre line. Distribute that fleet
      // along the new loop once, then retain lane and skid offsets on reload.
      const path=Number.isFinite(prior?.path)&&old.length===count?prior.path:w.ringLength*((i+.2)/count);
      const [model,width,d,mass,cruise]=types[(i+Math.floor(i/types.length))%types.length];
      const read=(k,lo,hi,val=0)=>Number.isFinite(prior?.[k])?Math.max(lo,Math.min(hi,prior[k])):val;
      const v={id,model,direction:i%2?1:-1,w:width,d,mass,cruise,path,speed:read('speed',-13,43,14),
         offset:read('offset',-3,3),skew:read('skew',-.5,.5),slip:read('slip',-9,9),dent:read('dent',0,1),
         shock:read('shock',0,3),spin:read('spin',-1.7,1.7),braking:false};
      position(v,w);return v;
    });
    return w;
  }
  function tick(s,w,dt,peers=[]){
    if(!w.ring||!s.traffic)return;
    for(const v of s.traffic){
      const vx=Math.sin(v.heading),vz=-Math.cos(v.heading);
      const centre=Math.max(Math.abs(v.x),Math.abs(v.z));
      let target=centre<145?6:Math.min(v.cruise,6+(centre-145)*.32);
      const contact=s.season==='winter'?FleetRules.trafficSnow(s,w,v):null;
      const grip=contact ? .68-.35*contact.ice : 1;
      if(contact)target*=.80-.17*contact.ice;
      const brake=(q,clearance)=>{
        if(q===v)return;
        const x=q.x-v.x,z=q.z-v.z;
        if(Math.abs(x)>45||Math.abs(z)>45||Math.abs(x*vz-z*vx)>2.05)return;
        const front=x*vx+z*vz;
        if(front>0)target=Math.min(target,Math.sqrt(Math.max(0,(front-clearance)*12*grip)));
      };
      for(const car of s.vehicles)brake(car,6.3);
      if(!s.drive?.id&&!s.player.bus&&!s.player.flat)brake(s.player,3.65);
      for(const peer of peers)if(!peer.state.drive.id&&!peer.state.player.bus&&!peer.state.player.flat)brake(peer.state.player,3.65);
      for(const other of s.traffic)brake(other,6.3);
      if(v.shock>0){target=0;v.shock=Math.max(0,v.shock-dt);}
      v.braking=v.speed>target+.2||v.shock>0;
      v.speed=v.speed<0?Math.min(0,v.speed+dt*6.8*grip):Math.min(v.speed+dt*2.35*grip,Math.max(target,v.speed-dt*9*grip));
      if(contact){
        // A bank slows a deflected NPC without rebounding into the other lane.
        v.speed*=Math.exp(-dt*contact.bank*(.65+.19*Math.abs(v.speed)));
        const edge=contact.bank*contact.side+(v.braking?-.35*contact.split:0);
        v.spin+=edge*Math.min(1,Math.abs(v.speed)*.18)*dt;
      }
      if(!v.speed&&!v.slip&&!v.offset&&!v.skew&&!v.spin)continue;
      // Integrate an actual sideslip and yaw after a hit. Return to the lane
      // only once the car has started moving again, never by snapping back.
      const path=v.path,offset=v.offset,skew=v.skew;
      const drive=Math.min(1,Math.abs(v.speed)/5);
      const decay=Math.exp(-dt*drive*1.22*grip);
      v.offset=Math.max(-3,Math.min(3,offset*decay+v.slip*dt));
      v.skew=Math.max(-.5,Math.min(.5,skew*decay+v.spin*dt));
      v.slip*=Math.exp(-dt*2.9*grip);v.spin*=Math.exp(-dt*3.4*grip);
      if(Math.abs(v.slip)<.003)v.slip=0;
      if(Math.abs(v.spin)<.003)v.spin=0;
      if(Math.abs(v.offset)<.001&&!v.slip)v.offset=0;
      if(Math.abs(v.skew)<.001&&!v.spin)v.skew=0;
      v.path+=v.direction*v.speed*dt;
      position(v,w);
      // The public tick function also supports a single pedestrian without
      // the session roster used by Life.step.
      const pedestrian=q=>!q.drive?.id&&!q.player.flat&&!q.player.bus&&!q.player.upstairs&&!q.player.swimming&&!q.player.transit&&
        Math.abs(q.player.x-v.x)<3.1&&Math.abs(q.player.z-v.z)<3.1&&
        !!FleetRules.vehicleContact(v,q.player,.31);
      const blocked=pedestrian(s)||peers.some(p=>pedestrian(p.state));
      if(blocked||!FleetRules.advanceTraffic(s,w,v,v)){
        v.path=path;v.offset=offset;v.skew=skew;
        if(blocked)v.speed=v.slip=v.spin=0;
        position(v,w);
      }
    }
  }
  globalThis.Tract={build,tick};
})();
