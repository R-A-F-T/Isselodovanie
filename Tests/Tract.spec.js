/* Sweep the actual road network before Unreal adds its vegetation and lamps.
   This test also runs in the native QuickJS rules VM. */
(() => {
  'use strict';
  function check(condition,message){if(!condition)throw Error('A-310: '+message);}
  const s=Life.create(74),w=Life.world(s);
  check(w.ringLength>25000 && w.ringLength<30000,'long ring in metres');
  check(w.ring.length>0&&w.ring.every((r,i)=>{
    const next=w.ring[(i+1)%w.ring.length];
    return r.x2===next.x1&&r.z2===next.z1&&r.length>.1;
  }),'continuous centre line with no dead ends');
  check(w.lakes.length===5,'three roadside lakes plus both original bodies of water');
  check(w.obstacles.filter(h=>h.kind==='cottage').length>=40,'extended village');
  check(w.sites.filter(t=>t.kind==='fish').length===5,'accessible beaches and piers');
  check(w.sites.some(t=>t.id==='field-shop'&&FleetRules.walkable(s,w,t.x,t.z)),'counter by starter garages');
  check(w.crossing(26,-520,-461,.31)&&!w.crossing(26,-520,-455,.31),'gates close before train arrives');
  check(w.crossing(31,-520,-455,.31)&&!w.crossing(31,-520,-451,.31),'train body and safe waiting area');
  check(!w.crossing(38,-520,-461,.31)&&!w.crossing(60,124,-455,2.4),'crossing reopens and highway underpass stays clear');
  check(!FleetRules.walkable({...s,elapsed:31},w,-520,-455),'pedestrians stop beside a passing train');
  check(FleetRules.walkable({...s,elapsed:48},w,-520,-455),'pedestrians can cross the empty track');
  check(w.residents.length>=25,'people near stops, shops, garages and lakes');
  for(const resident of w.residents){
    if(resident.role==='bench'||resident.role==='wait'){
      check(w.obstacles.some(b=>b.kind===(resident.role==='bench'?'bench':'stop')&&
        Math.abs(resident.x-b.x)<=b.w/2&&Math.abs(resident.z-b.z)<=b.d/2),'proper seat');
      continue;
    }
    const n=Math.max(1,Math.ceil(Math.hypot(resident.dx,resident.dz)*4));
    for(let i=0;i<=n;i++){
      const x=resident.x+i*resident.dx/n,z=resident.z+i*resident.dz/n;
      check(FleetRules.walkable(s,w,x,z),'walking route blocked at '+[x,z]);
    }
  }
  for(const a of w.obstacles)for(const b of [...w.obstacles,...w.boxes]){
    if(a===b)continue;
    check(Math.abs(a.x-b.x)>=(a.w+b.w)/2||Math.abs(a.z-b.z)>=(a.d+b.d)/2,
          'building footprints overlap at '+[a.x,a.z,b.x,b.z]);
  }
  for(const site of w.sites){
    if(site.id.startsWith('estate-')){
      // Estate pins sit on real solid furniture. A nearby walkable spot must
      // actually offer that interaction, not allow walking through its centre.
      let reachable=false;
      for(const r of [.0,.55,1.,1.5])for(let i=0;i<8;i++){
        const x=site.x+r*Math.sin(i*Math.PI/4),z=site.z+r*Math.cos(i*Math.PI/4);
        const probe={...s,player:{...s.player,x,z}};
        if(FleetRules.walkable(s,w,x,z)&&Estate.near(probe,w)?.id===site.id)reachable=true;
      }
      check(reachable,'unreachable activity '+site.id);
    }else if(site.kind==='landmark'||site.kind==='fish')check(FleetRules.walkable(s,w,site.x,site.z),'inaccessible point '+site.id);
  }
  // With the lanes empty, a van must fit every half metre of every road.
  const empty={...s,traffic:[],town:null,drive:{id:'probe'}};
  const van={d:4.7,w:2.05};
  for(const r of w.roads){
    const dx=r.x2-r.x1,dz=r.z2-r.z1;
    const heading=Math.atan2(dx,-dz),count=Math.ceil(2*Math.hypot(dx,dz));
    for(let i=0;i<=count;i++){
      const p={x:r.x1+dx*i/count,z:r.z1+dz*i/count,heading};
      if(!FleetRules.canMoveTraffic(empty,w,van,p))
        throw Error('A-310: blocked road at '+[p.x,p.z]);
    }
  }
  for(let d=0;d<=6.5;d+=.25){
    check(FleetRules.walkable(s,w,-13.5-d,17),'western fishing pier');
    check(FleetRules.walkable(s,w,62,-29-d),'eastern fishing pier');
  }
  for(let z=-94;z>=-99;z-=.25)
    check(FleetRules.walkable(s,w,103,z),'bath access through both doorways');
  for(const x of [76.1,79.9])
    check(FleetRules.walkable(s,w,x,-96),'tennis player clearance');
  const playerTraffic=s.traffic[0],stallAt=playerTraffic.z-22;
  Object.assign(s.player,{x:playerTraffic.x,z:stallAt});
  for(let i=0;i<220;i++)Tract.tick(s,w,.02);
  check(playerTraffic.z>stallAt+2.6&&playerTraffic.speed<.05,'van brakes for player');
  s.player.x+=10;
  for(let i=0;i<120;i++)Tract.tick(s,w,.02);
  check(playerTraffic.z<stallAt,'traffic resumes once clear');
  const restored=Life.restore(JSON.stringify(s));
  Life.world(restored);
  check(Math.abs(restored.traffic[0].path-playerTraffic.path)<.001,'traffic survives loading');
  const dual=w.ring.filter(r=>r.width===16&&r.back===0);
  check(dual.length>=2&&dual.every(r=>r.length+r.ahead>700),'passing lane lengths');
  check(w.ring.filter(r=>Math.abs(r.curve)>.009).length>100,'distinct bends with approach speed limits');
  check(FleetRules.walkable(s,w,-520,804)&&!FleetRules.walkable(s,w,-515.92,804)&&
    !FleetRules.walkable(s,w,-503,804),'Kamenka bridge, rails and river banks');
  check(s.traffic.length===48&&new Set(s.traffic.map(q=>q.model)).size>=16,'mixed default fleet');
  const lead=s.traffic[0],local=s.traffic[1];
  for(const [density,count] of [['light',24],['busy',60],['normal',48]]){
    s.settings.traffic=density;
    Tract.tick(s,w,.02);
    check(s.traffic.length===count&&lead===s.traffic[0]&&local===s.traffic[1],'density preserves active vehicles');
    check(new Set(s.traffic.map(q=>q.id)).size===count,'one stable ID per car');
  }
  {
    const heavy=s.traffic.find(q=>q.model==='haul'),fast=s.traffic.find(q=>q.model==='bmw'&&!q.local);
    const start=dual[0].start;
    const run={...s,season:'summer',town:null,traffic:[
      {...heavy,direction:1,path:start+228,speed:13,outer:1},
      {...fast,direction:1,path:start+172,speed:21,outer:1}
    ]};
    let left=false,right=false,clear=false;
    for(let i=0;i<460;i++){
      Tract.tick(run,w,.05);
      const [lorry,saloon]=run.traffic;
      left||=saloon.signal<0;right||=saloon.signal>0;
      if(Math.abs(lorry.path-saloon.path)<3)clear||=Math.abs(lorry.outer-saloon.outer)>.92;
    }
    check(left&&right&&clear&&run.traffic[1].outer>.95&&run.traffic[1].path>run.traffic[0].path,
      'pass the lorry on the inside, signal and return to the outer lane');
  }
  for(const model of ['minibus','plough']){
    const bus=model==='minibus',q=w.ring.find(r=>r.bay?.kind===(bus?'bus':'truck')&&r.bay.dir===(bus?-1:1)).bay;
    const npc={...s.traffic.find(v=>v.model===model),path:q.station-q.dir*64,direction:q.dir,speed:8};
    const run={...s,season:'winter',town:null,traffic:[npc]};
    let stopped=false;
    for(let i=0;i<540;i++){
      Tract.tick(run,w,.05);
      if(npc.waiting>0&&npc.speed<.05&&Math.abs(npc.path-q.station)<1.2&&
         Math.abs(npc.x-(bus?131.2:-17))<.24)stopped=true;
    }
    check(stopped&&npc.waiting===0&&(npc.path-q.station)*q.dir>24,'turnout, stop and rejoin '+model);
  }
  {
    // Trace an actual pedestrian from the lake road up all six flights, out
    // onto the roof and back. A collision box on the landing fails the test.
    const guest={...s,traffic:[],town:null,player:{x:577,z:748,lift:0}};
    const p=guest.player;
    function walkTo(x,z){
      const dx=x+577-p.x,dz=z+757-p.z,n=Math.ceil(Math.hypot(dx,dz)*7);
      for(let i=0;i<n;i++){
        p.x+=dx/n;p.z+=dz/n;
        check(FleetRules.walkable(guest,w,p.x,p.z),'sanatorium route at '+[p.x,p.z]);
        Tract.stairs(guest);
      }
    }
    walkTo(0,-5.4);walkTo(12.5,-5.4);
    for(let n=1;n<=3;n++){
      walkTo(12.5,5.4);walkTo(16.1,5.4);walkTo(16.1,-5.4);walkTo(12.5,-5.4);
      check(Math.abs(p.lift-.12-n*3.6)<.01,'stairs to level '+n);
    }
    walkTo(-7,-5.4);walkTo(-7,1);walkTo(-7,-5.4);walkTo(12.5,-5.4);
    for(let n=2;n>=0;n--){
      walkTo(16.1,-5.4);walkTo(16.1,5.4);walkTo(12.5,5.4);walkTo(12.5,-5.4);
      check(Math.abs(p.lift-.12-n*3.6)<.01,'stairs down to '+n);
    }
    walkTo(0,-5.4);walkTo(0,-8);
    check(!p.spa&&!p.lift,'leave the main entrance on foot');
  }
})();
