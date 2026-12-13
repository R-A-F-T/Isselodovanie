/* Sweep the actual road network before Unreal adds its vegetation and lamps.
   This test also runs in the native QuickJS rules VM. */
(() => {
  'use strict';
  function check(condition,message){if(!condition)throw Error('A-310: '+message);}
  const s=Life.create(74),w=Life.world(s);
  check(w.ringLength>6000 && w.ringLength<7000,'long ring in metres');
  check(w.ring.length>0&&w.ring.every((r,i)=>{
    const next=w.ring[(i+1)%w.ring.length];
    return r.x2===next.x1&&r.z2===next.z1&&r.length>.1;
  }),'continuous centre line with no dead ends');
  check(w.lakes.length===2,'bridge and reservoir retained');
  for(const a of w.obstacles)for(const b of [...w.obstacles,...w.boxes]){
    if(a===b)continue;
    check(Math.abs(a.x-b.x)>=(a.w+b.w)/2||Math.abs(a.z-b.z)>=(a.d+b.d)/2,
          'building footprints overlap at '+[a.x,a.z,b.x,b.z]);
  }
  for(const site of w.sites){
    if(site.kind==='landmark'||site.kind==='fish')check(FleetRules.walkable(s,w,site.x,site.z),'inaccessible point '+site.id);
  }
  // With the lanes empty, a van must fit every half metre of every road.
  const empty={...s,traffic:[],drive:{id:'probe'}};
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
