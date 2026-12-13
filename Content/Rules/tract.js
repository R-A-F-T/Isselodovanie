/* A compressed A-310 loop. Metres, x east, z south. Visuals, traffic, map and
   the surface/obstacle queries consume the same centre lines and footprints. */
(() => {
  'use strict';
  function ringRoad(w){
    // Leave the short route over the bridge open. Each outer bend is a
    // tangent quadratic; neighbouring segments share a miter in the renderer.
    const corners=[
      [0,190,0],[0,765,180],[-525,1060,164],[-1000,1060,140],
      [-1570,700,175],[-1570,-460,160],[-1240,-974,170],[-670,-1050,120],
      [-188,-1050,170],[124,-690,115],[124,66,21],[80,105,5],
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
      const road={x1,z1,x2,z2,width:10.2,ring:true,start:metres,length};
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
    const u=(v.path-r.start)/r.length,side=v.direction*1.72;
    const nx=r.from.x+(r.to.x-r.from.x)*u,nz=r.from.z+(r.to.z-r.from.z)*u;
    v.x=r.x1+(r.x2-r.x1)*u+nx*side;
    v.z=r.z1+(r.z2-r.z1)*u+nz*side;
    // Only ease rotation in the six metres around a joint. On long straight
    // sections both the body and its braking probe stay parallel to the lane.
    const dx=(r.x2-r.x1)/r.length,dz=(r.z2-r.z1)/r.length;
    const a=Math.max(0,1-u*r.length/6),b=Math.max(0,1-(1-u)*r.length/6);
    const ex=dx*(1-a-b)+r.from.z*a+r.to.z*b,ez=dz*(1-a-b)-r.from.x*a-r.to.x*b;
    v.heading=Math.atan2(ex*v.direction,-ez*v.direction);
  }
  function build(s,w){
    w.halfSize=1800;
    w.boxes=w.boxes||[];
    w.roads=[];w.obstacles=[];
    w.lakes=[{x:-48,z:14,rx:32,rz:24},{x:67,z:-41,rx:49,rz:9}];
    const box=(x,z,width,depth)=>w.boxes.push({x,z,w:width,d:depth});
    const house=(kind,x,z,width,depth,h)=>w.obstacles.push({x,z,w:width,d:depth,h,kind});
    const poi=(id,x,z,name)=>w.sites.push({kind:'landmark',id:'tract-'+id,x,z,name});
    const road=(x1,z1,x2,z2,width=7)=>w.roads.push({x1,z1,x2,z2,width});
    // A drive-through bay with two open gates. The store counter faces north.
    box(49.9,-84,.20,7);box(58.1,-84,.20,7);box(88,-76.75,8.7,3.8);
    box(34.9,-41,.30,24);box(43.1,-41,.30,24);
    // Place houses and roads together. The former house at (52,-61)
    // covered the north approach to the bridge, and the one at (52,-81)
    // occupied both the service bay and the UAZ starting space.
    house('shed',-11,68,8,7,3.8);house('shed',16,71,7,5,3);
    house('house',-37,-31,10,9,5);house('house',-58,-40,9,12,4);
    house('shed',-31,-12,7,6,3);house('shed',49,-24,6,6,3);
    house('house',88,-89,10,7,6);house('house',34,-101,12,9,6);
    house('shed',-86,53,7,6,3.6);
    // The short run from the courtyard crosses the timber bridge. The
    // old mill is reachable without driving across its raised sluice gates.
    road(0,87,0,49,6);road(0,49,12,38,5);road(12,38,37,-12,6);
    road(37,-12,39,-28,6);road(39,-28,39,-54,6);road(39,-54,69,-68);
    road(69,-68,107,-68,6);road(0,49,-11,20,5);road(-11,20,-11,-10,4);
    road(-11,-10,-47,-26,5);road(-47,-26,-79,-8,5);road(-79,-8,-86,3,4);
    road(-11,-10,-10,-49,5);road(-10,-49,10,-66,5);road(10,-66,39,-54,4);
    road(0,49,-14,39,4);road(-14,39,-72,44,4);road(-72,44,-94,40,4);
    road(0,87,0,105);road(0,80,25,105);
    road(50,105,58,94,8);road(58,94,72,94,8);road(72,94,80,105,8);
    road(69,-68,69,-107);road(69,-107,91,-107,5);
    road(124,-82,69,-82);road(69,-82,54,-75);road(54,-75,54,-97);
    road(107,-68,111,-82,6);road(111,-82,111,-107,6);
    // Cross-streets lead to the front of the bath and the tennis court.
    road(111,-92,96,-92,5);road(96,-92,96,-103,5);
    road(0,66,-17,58);road(-17,58,-34,58,6);
    ringRoad(w);
    house('garages',-21,50,21,6,3);house('panel',-22,83,27,9,15);
    house('panel',24,54,24,9,15);house('garages',-16,95,16,6,3);
    house('bench',-16,76,2.4,.65,.87);house('bench',17,61,2.4,.65,.87);
    house('bench',78,-101,2.4,.65,.87);house('bench',99,-95,2.4,.65,.87);
    house('kiosk',-19,68,4.2,3.8,3.12);
    house('pipes',-39,74,.86,23,1.14);
    house('fence',75,-115,.15,9.,1.62);house('fence',89,-115,.15,9.,1.62);
    house('fence',97,-115,.15,10.,1.82);
    house('arcade',88,-61,24,7,7.8);house('tower',103,-61,5,5,20);
    house('cottage',81,-114,9,6,4.2);house('cottage',109,-115,9,7,4.6);
    poi('troitsk',103,-65,'Троицк · водонапорная башня');
    // Roadside service areas have open bays and a separate exit.
    road(0,290,15,320);road(15,320,15,390,8);road(15,390,0,420);
    house('garageCafe',27,345,12,16,4);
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
    const old=Array.isArray(s.traffic)?s.traffic:[];
    s.traffic=Array.from({length:6},(_,i)=>{
      const id='traffic-'+i,prior=old.find(o=>o&&o.id===id);
      const path=Number.isFinite(prior?.path)?prior.path:w.ringLength*((i+.2)/6);
      const v={id,model:'van',direction:i%2?1:-1,w:2,d:4.7,speed:Math.max(0,Math.min(23,Number.isFinite(prior?.speed)?prior.speed:14)),path};
      position(v,w);return v;
    });
    return w;
  }
  function tick(s,w,dt,peers=[]){
    if(!w.ring||!s.traffic)return;
    for(const v of s.traffic){
      const vx=Math.sin(v.heading),vz=-Math.cos(v.heading);
      const centre=Math.max(Math.abs(v.x),Math.abs(v.z));
      let target=centre<145?6:Math.min(19,6+(centre-145)*.32);
      const brake=(q,clearance)=>{
        if(q===v)return;
        const x=q.x-v.x,z=q.z-v.z;
        if(Math.abs(x)>45||Math.abs(z)>45||Math.abs(x*vz-z*vx)>2.05)return;
        const front=x*vx+z*vz;
        if(front>0)target=Math.min(target,Math.sqrt(Math.max(0,(front-clearance)*12)));
      };
      for(const car of s.vehicles)brake(car,6.3);
      if(!s.drive?.id)brake(s.player,3.65);
      for(const peer of peers)if(!peer.state.drive.id)brake(peer.state.player,3.65);
      for(const other of s.traffic)brake(other,6.3);
      v.speed=Math.max(0,Math.min(v.speed+dt*2.35,Math.max(target,v.speed-dt*9)));
      if(v.speed<=0)continue;
      const path=v.path;
      v.path+=v.direction*v.speed*dt;
      position(v,w);
      // A late obstruction can be closer than the normal braking distance.
      const blocked=peers.some(peer=>!peer.state.drive.id &&
        Math.abs(peer.state.player.x-v.x)<3.1&&Math.abs(peer.state.player.z-v.z)<3.1&&
        !FleetRules.canMoveTraffic(peer.state,w,v,v));
      if(blocked||!FleetRules.canMoveTraffic(s,w,v,v)){
        v.path=path;v.speed=0;position(v,w);
      }
    }
  }
  globalThis.Tract={build,tick};
})();
