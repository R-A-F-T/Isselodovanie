/* A compressed A-310 loop. Metres, x east, z south. Visuals, traffic, map and
   the surface/obstacle queries consume the same centre lines and footprints. */
(() => {
  'use strict';
  function ringRoad(w){
    // Leave the short route over the bridge open. Each outer bend is a
    // tangent quadratic; neighbouring segments share a miter in the renderer.
    const corners=[
      // First approach to the southern truck stop, then the old pine road.
      [0,190,0],[0,528,87],[-130,620,64],[-330,572,104],[-412,811,107],[-210,934,82],
      [136,948,81],[265,1105,71],[463,1091,112],[320,760,148],[740,655,98],
      [869,469,69],[787,259,92],[554,218,87],[290,470,90],[124,441,71],
      [93,225,96],[308,130,94],[619,86,106],[865,118,109],[976,310,78],[1190,330,92],
      // Birch hillside and the wide southern bypass.
      [1540,400,170],[1640,1010,104],[1561,1183,68],[1326,1314,103],[1266,1133,77],
      [1425,885,94],[1350,617,88],[1096,520,79],[945,764,115],[1071,1045,103],[907,1169,87],
      [682,1118,76],[526,1253,92],[662,1353,72],[1196,1422,94],[1387,1548,91],[1260,1708,113],
      [576,1715,140],[258,1510,142],[-130,1435,120],[-525,1060,99],[-1000,1060,140],
      [-1210,1560,135],[-1580,1540,135],[-1670,1150,144],
      // Western lakes and the spruce pass.
      [-1570,700,110],[-1283,613,73],[-1080,860,96],[-791,877,95],[-679,687,98],
      [-956,578,84],[-1306,391,122],[-1134,223,105],[-792,380,112],[-627,257,93],
      [-702,56,86],[-997,63,94],[-1310,205,101],[-1570,141,64],[-1570,-460,119],
      // Long surface changes around the northern watershed.
      [-1240,-974,170],[-670,-1050,120],[-188,-1050,170],[100,-1350,140],
      [500,-1570,155],[1100,-1600,165],[1590,-1250,180],[1630,-870,164],
      [1410,-430,175],[850,-245,140],[570,-320,92],[465,-538,67],[601,-722,97],[868,-576,88],
      [971,-690,55],[1013,-1031,87],[1193,-1160,87],[999,-1342,103],[652,-1263,114],
      [748,-1045,84],[504,-944,91],[370,-1167,90],[132,-1077,86],[304,-828,112],[124,-690,98],
      [124,66,21],[80,105,5],[74,116,5],[57,116,5],[50,105,5],[0,105,16]
    ];
    const main=makePath(corners,w);
    const local=makePath([[124,-56,9],[236,-56,8],[236,5,8],[124,5,9]]);
    w.ringLength=main.length;
    // The parking aisle and bus pockets are all on straight links. Record
    // true station offsets here so further changes to bends cannot move them.
    for(const [x,z,dir,side,kind] of [[0,349,1,17,'truck'],[-1570,-186,-1,17,'truck'],
        [-795,1060,1,6.9,'bus'],[124,-200,-1,7.2,'bus']]){
      const r=main.road.find(r=>r.length>100&&x>=Math.min(r.x1,r.x2)&&x<=Math.max(r.x1,r.x2)&&
        z>=Math.min(r.z1,r.z2)&&z<=Math.max(r.z1,r.z2));
      if(r)r.bay={station:r.start+Math.hypot(x-r.x1,z-r.z1),dir,side,kind};
    }
    // Keep extra path data and NPC navigation out of the initial JSON.
    Object.defineProperty(w,'ring',{value:main.road,configurable:true});
    Object.defineProperty(w,'loops',{value:[main,local],configurable:true});
  }
  function makePath(corners,w){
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
      const count=Math.max(4,Math.ceil(Math.sqrt(r)*.68));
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
      // A four-lane bypass in the south and the open northern highway.
      const centreX=(x1+x2)*.5,centreZ=(z1+z2)*.5;
      const wide=w&&((centreZ>1470&&centreX>0)||(centreZ< -1460&&centreX>270));
      const road={x1,z1,x2,z2,width:wide?16:10.2,ring:true,name:'А-310',start:metres,length};
      if(w)w.roads.push(road);
      ring.push({...road,from:offsets[i],to:offsets[(i+1)%points.length]});metres+=length;
    }
    // Distances to both lane drops. The approach transitions run along the
    // same stationing as the rendered dashed centre and shoulder markings.
    let available=0;
    for(const segment of ring){
      segment.back=available;
      available=segment.width===16?available+segment.length:0;
    }
    available=0;
    for(let i=ring.length-1;i>=0;i--){
      const segment=ring[i];
      segment.ahead=available;
      available=segment.width===16?available+segment.length:0;
    }
    // Estimate comfortable lateral acceleration from the signed curvature
    // at each joint. A long approach brakes before reaching a tightening bend.
    for(let i=0;i<ring.length;i++){
      const r=ring[i],q=ring[(i+1)%ring.length];
      const cross=((r.x2-r.x1)*(q.z2-q.z1)-(r.z2-r.z1)*(q.x2-q.x1))/(r.length*q.length);
      r.curve=cross*2/(r.length+q.length);
      r.limit=Math.max(24,Math.min(900,4.2/Math.max(.00001,Math.abs(r.curve))));
      q.reverse=r.limit;
    }
    for(let j=0;j<2;j++)for(let i=0;i<ring.length;i++){
      const a=ring.length-1-i,b=(a+1)%ring.length,k=(i+ring.length-1)%ring.length;
      ring[a].limit=Math.min(ring[a].limit,ring[b].limit+5.6*ring[b].length);
      ring[i].reverse=Math.min(ring[i].reverse,ring[k].reverse+5.6*ring[k].length);
    }
    return {road:ring,length:metres};
  }
  function lane(v,w){
    const loop=w.loops[v.local?1:0];
    const length=loop.length;
    v.path=(v.path%length+length)%length;
    let r=loop.road[v.segment];
    if(!r||v.path<r.start||v.path>=r.start+r.length){
      let lo=0,hi=loop.road.length-1;
      while(lo<hi){
        const mid=(lo+hi)>>1,part=loop.road[mid];
        if(v.path<part.start+part.length)hi=mid;else lo=mid+1;
      }
      v.segment=lo;r=loop.road[lo];
    }
    return r;
  }
  function layBy(v,r){
    const q=r.bay;
    if(!q||v.direction!==q.dir)return null;
    const bus=q.kind==='bus';
    if(bus?v.model!=='minibus':v.d<6)return null;
    const ahead=(q.station-v.path)*q.dir,abs=Math.abs(ahead);
    const inner=bus?22:24,span=bus?25:32;
    if(abs>inner+span+32)return null;
    const u=Math.max(0,Math.min(1,1-(abs-inner)/span)),dx=q.side-1.72;
    return {ahead,shift:dx*u*u*(3-2*u),slope:Math.sign(ahead)*dx*6*u*(1-u)/span,inner,bus};
  }
  function position(v,w){
    const r=lane(v,w),u=(v.path-r.start)/r.length;
    const bay=layBy(v,r);
    const side=v.direction*(1.72+(v.outer||0)*3.56+v.offset+(bay?.shift||0));
    const nx=r.from.x+(r.to.x-r.from.x)*u,nz=r.from.z+(r.to.z-r.from.z)*u;
    v.x=r.x1+(r.x2-r.x1)*u+nx*side;
    v.z=r.z1+(r.z2-r.z1)*u+nz*side;
    // Only ease rotation in the six metres around a joint. On long straight
    // sections both the body and its braking probe stay parallel to the lane.
    const dx=(r.x2-r.x1)/r.length,dz=(r.z2-r.z1)/r.length;
    const a=Math.max(0,1-u*r.length/6),b=Math.max(0,1-(1-u)*r.length/6);
    const ex=dx*(1-a-b)+r.from.z*a+r.to.z*b,ez=dz*(1-a-b)-r.from.x*a-r.to.x*b;
    v.heading=Math.atan2(ex*v.direction,-ez*v.direction)+v.skew+(v.steer||0)+Math.atan(bay?.slope||0);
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
    // The local road used before the new pass was blasted through the
    // hills stays open and reconnects the village and its farm turnoffs.
    street('Старое шоссе',7.4,[-1573,751],[-1570,410],[-1570,130],[-1570,64]);
    street('Западный обход',10,[0,226],[-95,212],[-177,122],[-194,-196],[-133,-258],[124,-258]);
    street('Сосновый бор',5.2,[-194,-196],[-312,-283],[-429,-244],[-520,-177]);
    street('Старый тракт',5.8,[-520,320],[-412,409],[-371,663],[-206,736],[-118,727],[-18,519]);
    street('Санаторный дублёр',6,[423,1001],[362,909],[361,761],[471,627],[526,565],[609,554],[779,596]);
    street('Береговая',6,[646,721],[715,717],[816,753],[852,813],[858,909],[834,964],[736,1029],[681,1097],[632,1162]);
    street('Старый каменный мост',7,[124,-356],[265,-352],[376,-295],[473,-269],[753,-273]);
    street('Лесной перевал',6,[-1096,-993],[-1228,-1139],[-1510,-1172],[-1606,-981],[-1559,-802],[-1494,-579]);
    // Slip roads split the through stream from local vehicles in both
    // directions. Gores and directional boards are authored in AlderRoadbed.
    street('Южный съезд',9.2,[0,210],[-22,195],[-43,206],[-43,233],[-16,256],[0,284]);
    street('Подъезд к озеру',7.5,[581,695],[607,695],[631,701],[646,721]);
    street('Съезд на Нагорный',6.5,[729,1713],[764,1690],[819,1606],[862,1548],[882,1516],[884,1469],[916,1436]);
    street('Северная развязка',9.6,[631,-1576],[666,-1555],[687,-1510],[717,-1495],[815,-1497],[897,-1523],[958,-1592]);
    street('Заимка',5.5,[715,-1495],[648,-1502],[640,-1502]);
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
    if(!globalThis.Town)house('garageCafe',27,345,12,16,4); // Town supplies the walk-in dining room.
    for(const [x,z] of [[0,349],[-1570,-186]]){
      road(x,z-51,x-17,z-29,8);road(x-17,z-29,x-17,z+29,8);road(x-17,z+29,x,z+51,8);
      for(const row of [-1,1])for(const dx of [27,33,45])house('parkedSemi',x-dx,z+row*16,2.52,16.3,4);
      poi('truck-'+x,x-20,z,'Стоянка фур');
    }
    street('Полевой проезд',5,[0,256],[-92,218],[-194,225],[-380,316],[-520,320]);
    street('Лесной объезд',5,[-520,-672],[-705,-636],[-829,-759],[-998,-814],[-1096,-993]);
    house('pump',10,337,1.3,1.2,5);house('pump',10,353,1.3,1.2,5);
    poi('fuel',15,347,'АЗС · кафе');
    street('Карман Нагорного',6,[-748,1060],[-773,1053.1],[-817,1053.1],[-842,1060]);
    street('Автобусный карман',6,[124,-153],[131.2,-178],[131.2,-222],[124,-247]);
    house('stop',139,-203,8,2.5,3);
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
    road(-520,-1050,-520,-455,6);road(-520,-455,-520,740,6);
    road(-520,740,-520,865,9.2,'Мост через Каменку');road(-520,865,-520,1081,6);
    // Guard rails and steep stream banks. The bridge deck remains clear for
    // both lanes, with exactly the same abutments as in AlderCrossing.
    for(const side of [-1,1])box(-520+4.08*side,804,.26,51.4);
    for(let i=-15;i<=5;i++){
      if(!i||i===-9)continue;
      const x=-520+i*10;
      box(x,804+5*Math.sin((x+520)*.042),10.02,16);
    }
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
    settlement(525,-1488,6);road(525,-1502,493,-1550,6);
    settlement(766,1450,6);road(881,1436,916,1436,6);road(916,1436,947,1394,6);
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
    sanatorium(box);
    house('ruin',548,758,16,10,6);
    house('gazebo',605,750,4.6,4.6,3);
    street('Кооперативная',6,[-524,-1050],[-524,-1079],[-407,-1079],[-407,-1050]);
    house('garages',-492,-1090,30,7,3);house('garages',-445,-1090,33,7,3);
    house('garages',-429,-1066,29,7,3);

    poi('chapel',175,-70,'Старый посад');
    // Truck stops, repair works and landmarks on the outer loop.
    if(!globalThis.Town)house('motel',1632,845,21,11,6.5);
    house('garageCafe',1651,845,12,16,4);
    house('garages',1645,889,22,6,3);
    road(1602,782,1632,811,7);road(1632,811,1667,811,7);
    road(1667,811,1667,915,7);road(1667,915,1627,950,7);
    road(1632,864,1667,864,7);
    poi('motel',1632,861,'Мотель «Южный»');
    house('ruin',-458,1053,28,12,8);house('ruin',-453,1072,32,14,12);
    house('tower',-471,1037,5,5,20);poi('ruin',-452,1062,'Старая фабрика');
    house('panel',-701,-1012,27,9,15);house('panel',-742,-1012,31,9,15);
    house('garages',-738,-1026,24,7,3);
    house('chapel',409,-1468,9,14,10);
    house('school',1555,-873,30,12,8.2);
    house('panel',1555,-916,30,10,15);house('panel',1555,-946,30,10,15);
    house('panel',1581,-890,24,10,15);house('garages',1585,-924,23,7,3);
    road(1616,-991,1604,-961,7);road(1604,-961,1604,-860,7);
    road(1604,-860,1598,-833,7);road(1604,-906,1524,-906,6);
    poi('district',1567,-905,'Квартал Берёзовый');
    house('roadworks',-1559,8,5,15,2.8);house('roadworks',135,-268,5,15,2.8);
    house('roadworks',-695,-1063,5,15,2.8);
    house('broken',-1580,48,1.9,4.4,1.56);house('broken',-17,483,1.9,4.4,1.56);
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
    setDensity(s,w,true);
    return w;
  }
  function sanatorium(box){
    // Collision follows the exterior, the open entrance and a switchback
    // stairwell. All rooms have the same circulation footprint on each floor.
    const wall=(x,z,a,b)=>box(577+x,757+z,a,b);
    for(const side of [-1,1]){
      wall(side*17.85,0,.3,13);
      wall(side*9.5,-6.36,17,.28);
      wall(side*3.74,-8.44,.32,.32);
    }
    wall(0,6.36,36,.28);
    wall(11,.9,.26,11.2);
    wall(14.5,0,.16,9.4);
    // West wing, lobby, and the shuttered kiosk. Openings stay over 1.8 m wide.
    wall(-9,-4.32,.22,4.36);
    wall(-9,4.32,.22,4.36);
    wall(-14,-1.77,8,.22);
    wall(-14,1.77,8,.22);
    wall(5.3,-1.77,5.25,.22);
    wall(5.3,1.77,5.25,.22);
    wall(-4.3,-3.3,4.4,.74);
    for(const x of [-16.6,-13.9,-11.2])wall(x,-4.76,1,2);
  }
  function stairs(s){
    const p=s.player;
    if(s.drive?.id||p.bus||p.leisure||p.transit||p.flat){if(p.spa)delete p.spa;return;}
    const x=p.x-577,z=p.z-757;
    if(Math.abs(x)>18||Math.abs(z)>6.5){
      if(p.spa){p.lift=0;delete p.spa;}
      return;
    }
    let h=p.spa?Math.max(0,Math.min(3,(p.lift-.12)/3.6)):0;
    // Two full-length stair flights per level, half-level landing at south end.
    // Upper openings are walled, the ground-level doorway is the only exit.
    if(z< -5.8&&h>.05){p.z=751.2;return;}
    if(z> -4.7&&x>11&&((h>=3&&x<14.5)||(h===0&&x>14.5))){p.z=752.3;return;}
    if(x>11&&z> -4.7){
      const t=Math.min(1,(z+4.7)/9.4);
      if(z>4.7)h=Math.min(2.5,Math.floor(h)+.5);
      else if(x<14.5)h=Math.min(3,Math.floor(h+.06)+t*.5);
      else h=Math.max(0,Math.ceil(h-.06)-t*.5);
    }else h=Math.round(h);
    p.spa=true;p.lift=.12+3.6*h;
  }
  const types=[
    ['van',1.98,4.7,2180,18],['saloon',1.72,4.29,1150,22],
    ['wagon',1.80,4.63,1460,20],['minibus',2.02,4.70,2320,17],
    ['hatch',1.68,4.03,1030,21],['pickup',1.88,4.67,1700,20],
    ['haul',2.49,9.6,11200,15],['plough',2.49,7.44,8300,11],
    ['tanker',2.48,8.85,9800,16],
    ['uaz',1.94,4.44,1940,16],['niva',1.72,3.74,1280,18],['bmw',1.76,4.72,1520,25],
    ['priora',1.68,4.36,1180,21],['vaz2109',1.65,4.02,990,19],
    ['vaz2114',1.66,4.12,1020,20],['mark2',1.76,4.76,1530,23]
  ];
  function setDensity(s,w,load){
    const old=Array.isArray(s.traffic)?s.traffic:[],density=s.settings?.traffic||'normal';
    const count=density==='light'?24:density==='busy'?60:48;
    const ring=w.ringLength,localPath=w.loops[1].length;
    // Keep IDs and model assignments stable on density changes. A couple of
    // convoys start nose-to-tail. Other groups have long, quiet stretches.
    const townSlots=[1,4,9,13,16,24,31,37,44,49,54,58];
    const starts=[163,0,ring-174,53,0,ring-436,ring-493,ring-554,ring-600,0,ring-56];
    const cars=[];
    const occupied=body=>cars.some(q=>Math.hypot(body.x-q.x,body.z-q.z)<(body.d+q.d)*.5+3)||
       s.vehicles?.some(q=>Math.hypot(body.x-q.x,body.z-q.z)<body.d*.5+3)||
       Math.hypot(body.x-s.player.x,body.z-s.player.z)<body.d*.5+1;
    for(let i=0;i<count;i++){
      const id='traffic-'+i,place=townSlots.indexOf(i),local=place>=0;
      const prior=old.find(o=>o&&o.id===id&&o.edition===2);
      if(prior&&!load){cars.push(prior);continue;}
      const limit=local?localPath:ring;
      let path=local?localPath*((.0625+place*.38196601125)%1):
        (starts[i]??(700+(ring-1700)*((i*.61803398875+.19)%1)));
      if(i===14)path=ring*.405;
      if(i===12)path=ring*.405+37;
      if(i===18)path=ring*.405+64;
      const type=local?[12,11,13,9,10,14,1,15,2,5][place%10]:
        i===6||i===14||i===30||i===47?6:i===3||i===33?7:i===22||i===50?8:
        i===2||i===25?3:i===12||i===18?11:[0,1,2,10,4,9,13,14,12,15,5,11][(i+Math.floor(i/6))%12];
      const [model,width,d,mass,cruise]=types[type];
      const read=(k,lo,hi,val=0)=>Number.isFinite(prior?.[k])?Math.max(lo,Math.min(hi,prior[k])):val;
      const direction=local?1:i%2?1:-1;
      const v={id,edition:2,model,local,direction,w:width,d,mass,
        cruise:local?8:cruise+(i%5-2)*.58,path:read('path',0,limit,path),speed:read('speed',-13,43,local?5:d>6?10:14),
        offset:read('offset',-3,3),skew:read('skew',-.5,.5),slip:read('slip',-9,9),dent:read('dent',0,1),
        shock:read('shock',0,3),spin:read('spin',-1.7,1.7),braking:false,
        outer:read('outer',0,1),signal:0,waiting:read('waiting',0,6),cooldown:read('cooldown',0,45)};
      position(v,w);
      // A density increase beside a previously parked player must not put
      // the new cars inside an existing vehicle, the player, or a queue.
      for(let j=0;!prior&&j<32&&occupied(v);j++){
        v.path+=local?8.6:19.2;
        position(v,w);
      }
      cars.push(v);
    }
    s.traffic=cars;
    w.loops[0].density=density;
  }
  function stopAtBay(v,bay,dt){
    if(v.waiting>0){
      v.waiting=Math.max(0,v.waiting-dt);v.cooldown=24;
      return 0;
    }
    if(v.cooldown>0)v.cooldown=Math.max(0,v.cooldown-dt);
    if(!bay)return Infinity;
    const {ahead,inner,bus}=bay;
    if(ahead>inner-1)v.signal=1;
    else if(ahead< -inner+4)v.signal=-1;
    const turnSpeed=bus?8:6.7;
    const approach=Math.max(0,Math.abs(ahead)-inner-25);
    const corner=Math.sqrt(turnSpeed*turnSpeed+approach*5.2);
    if(v.cooldown>0||ahead< -2)return corner;
    if(ahead<.6&&v.speed<1.6){v.waiting=bus?4.5:8;return 0;}
    return Math.min(corner,Math.sqrt(Math.max(0,ahead*6.4)));
  }
  // Cruising traffic keeps to the outside of dual carriageways. Passing
  // takes place on the inside, never in the opposing lane or on the verge.
  function lanes(v,r,traffic,dt){
    if(v.local)return;
    const enter=v.direction===1?r.back+v.path-r.start:r.ahead+r.start+r.length-v.path;
    const leave=v.direction===1?r.ahead+r.start+r.length-v.path:r.back+v.path-r.start;
    const wide=r.width===16;
    let outer=wide&&enter>15&&leave>110;
    if(wide){
      let occupied=false;
      for(const q of traffic){
        if(v===q||q.local||v.direction!==q.direction)continue;
        const ahead=(q.path-v.path)*v.direction;
        if(ahead< -22||ahead>69)continue;
        if(ahead>0&&q.outer>.5&&q.speed<v.cruise-1.9&&leave>180&&v.d<6){
          outer=false;v.passing=4.2;
        }
      }
      if(v.passing>0&&leave>108){outer=false;v.passing=Math.max(0,v.passing-dt);}
      else v.passing=0;
      for(const q of traffic){
        if(v===q||q.local||v.direction!==q.direction)continue;
        const along=(q.path-v.path)*v.direction;
        if(along> -14&&along<17&&Math.abs(q.outer-Number(outer))<.55){occupied=true;break;}
      }
      if(occupied&&leave>53)outer=v.outer>.5;
    }
    if(!wide)v.passing=0;
    const change=Number(outer)-v.outer;
    v.signal=Math.abs(change)<.01?0:Math.sign(change);
    v.outer+=Math.max(-dt*.47,Math.min(dt*.47,change));
  }
  function tick(s,w,dt,peers=[]){
    if(!w.loops||!s.traffic)return;
    if(w.loops[0].density!==(s.settings?.traffic||'normal'))setDensity(s,w,false);
    // Keep distant traffic in the same measured path space. Only update
    // off-camera, unoccupied countryside at 8 Hz. Urban crosswalks, players,
    // impacts and overtaking all receive the full simulation rate.
    const roster=[s,...peers.map(p=>p.state)];
    for(const v of s.traffic){
      const centre=Math.max(Math.abs(v.x),Math.abs(v.z));
      const distant=!v.local&&centre>440&&!v.shock&&!v.passing&&s.traffic.length>12&&
        !roster.some(p=>Math.max(Math.abs(v.x-p.player.x),Math.abs(v.z-p.player.z))<465);
      if(distant){
        v.acc=(v.acc||0)+dt;
        if(v.acc<.12)continue;
      }
      const step=distant?v.acc:dt+(v.acc||0);
      if(v.acc)v.acc=0;
      advance(s,w,v,roster,step,distant,centre);
    }
  }
  function advance(s,w,v,roster,dt,distant,centre){
    const vx=Math.sin(v.heading),vz=-Math.cos(v.heading);
    const path=v.path,offset=v.offset,skew=v.skew,outer=v.outer;
    const segment=lane(v,w);
    lanes(v,segment,s.traffic,dt);
    if(v.model==='plough'&&!distant)globalThis.WinterLife?.sweep(s,w,v);
    const contact=s.season==='winter'?FleetRules.trafficSnow(s,w,v):null;
    const grip=contact ? .68-.35*contact.ice : 1;
    let target=v.local?7:centre<145?6:Math.min(v.cruise,6+(centre-145)*.32);
    if(contact)target*=s.weather==='blizzard'?.59:.80-.17*contact.ice;
    const brake=(q,clearance)=>{
      if(q===v)return;
      const x=q.x-v.x,z=q.z-v.z;
      if(Math.abs(x)>75||Math.abs(z)>75||Math.abs(x*vz-z*vx)>2.12)return;
      const front=x*vx+z*vz;
      if(front>0)target=Math.min(target,Math.sqrt(Math.max(0,(front-clearance)*12*grip)));
    };
    for(const car of s.vehicles)brake(car,4+v.d*.5);
    for(const p of roster)if(!p.drive?.id&&!p.player.flat&&!p.player.bus)brake(p.player,1.3+v.d*.5);
    const merging=v.local&&v.x>133&&v.x<161&&v.z>1&&vx<-.65;
    const northbound=!v.local&&v.direction<0&&v.x>124&&v.x<128&&v.z>4&&v.z<47;
    for(const other of s.traffic){
      // Local cars yield on the straight, before their nose reaches the
      // northbound lane. Stopping on the fillet would block both drivers.
      if(merging&&!other.local&&other.direction<0&&other.x>124&&other.x<128&&
         other.z> -3&&other.z<11+other.speed*1.95){
        target=Math.min(target,Math.sqrt(Math.max(0,(v.x-136)*6.1)));
      }
      if(northbound&&other.local&&other.x<133.3&&other.z> -3&&other.z<4)
        target=Math.min(target,Math.sqrt(Math.max(0,(v.z-7.5-v.d*.5)*7.8)));
      brake(other,1.84+(v.d+other.d)*.5);
    }
    if(centre<350){
      for(const other of s.town?.traffic||[])brake(other,1.8+(v.d+other.d)*.5);
      if(globalThis.Town?.yieldSpeed)target=Math.min(target,Town.yieldSpeed(s,w,v));
    }
    const bay=layBy(v,segment);
    if(bay||v.waiting||v.cooldown)target=Math.min(target,stopAtBay(v,bay,dt));
    const remaining=v.direction>0?segment.start+segment.length-path:path-segment.start;
    const bend=v.direction>0?segment.limit:segment.reverse;
    target=Math.min(target,Math.sqrt((bend+5.6*remaining)*Math.max(.42,grip)));
    if(v.shock>0){target=0;v.shock=Math.max(0,v.shock-dt);}
    v.braking=v.speed>target+.2||v.shock>0||v.waiting>0;
    v.speed=v.speed<0?Math.min(0,v.speed+dt*6.8*grip):Math.min(v.speed+dt*2.35*grip,Math.max(target,v.speed-dt*9*grip));
    if(contact){
      v.speed*=Math.exp(-dt*contact.bank*(.65+.19*Math.abs(v.speed)));
      const edge=contact.bank*contact.side+(v.braking?-.35*contact.split:0);
      v.spin+=edge*Math.min(1,Math.abs(v.speed)*.18)*dt;
    }
    if(!v.speed&&!v.slip&&!v.offset&&!v.skew&&!v.spin){v.outer=outer;return;}
    const drive=Math.min(1,Math.abs(v.speed)/5);
    const decay=Math.exp(-dt*drive*1.22*grip);
    v.offset=Math.max(-3,Math.min(3,offset*decay+v.slip*dt));
    v.skew=Math.max(-.5,Math.min(.5,skew*decay+v.spin*dt));
    v.slip*=Math.exp(-dt*2.9*grip);v.spin*=Math.exp(-dt*3.4*grip);
    if(Math.abs(v.slip)<.003)v.slip=0;
    if(Math.abs(v.spin)<.003)v.spin=0;
    if(Math.abs(v.offset)<.001&&!v.slip)v.offset=0;
    if(Math.abs(v.skew)<.001&&!v.spin)v.skew=0;
    v.steer=Math.atan2((v.outer-outer)*3.56,Math.max(14,v.speed)*dt||1);
    v.path+=v.direction*v.speed*dt/Math.hypot(1,bay?.slope||0);
    position(v,w);
    const pedestrian=q=>!q.drive?.id&&!q.player.flat&&!q.player.bus&&!q.player.upstairs&&!q.player.swimming&&!q.player.transit&&
      Math.abs(q.player.x-v.x)<v.d*.5+1.6&&Math.abs(q.player.z-v.z)<v.d*.5+1.6&&
      !!FleetRules.vehicleContact(v,q.player,.31);
    const blocked=!distant&&roster.some(pedestrian);
    if(blocked||!FleetRules.advanceTraffic(s,w,v,v)){
      v.path=path;v.offset=offset;v.skew=skew;v.outer=outer;
      if(blocked)v.speed=v.slip=v.spin=0;
      position(v,w);
    }
  }
  globalThis.Tract={build,tick,stairs};
})();
