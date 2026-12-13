/* Sweep the actual road network before Unreal adds its vegetation and lamps.
   This test also runs in the native QuickJS rules VM. */
(() => {
  'use strict';
  function check(condition,message){if(!condition)throw Error('A-310: '+message);}
  const s=Life.create(74),w=Life.world(s);
  check(w.ringLength>15000 && w.ringLength<20000,'long ring in metres');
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
})();
