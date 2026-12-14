// Exercise the complete fleet through the same save, showroom and seat APIs
// used by the game. Also runs in the bundled QuickJS VM.
(() => {
  'use strict';
  function check(condition,message){if(!condition)throw Error('AutoPark '+message);}
  const F=FleetRules,stock=AutoPark.entries;
  check(stock.length===16&&new Set(stock.map(v=>v[0])).size===16,'unique cars');
  const start=Life.create(245),world=Life.world(start),menu=F.dealerActions(start,world);
  const ids=new Set(start.vehicles.map(c=>c.id));
  check(ids.size===35&&start.vehicles.length===ids.size,'35 unique vehicle instances');
  for(const id of ['car-barn','car-ural','car-oka','car-oka-two','car-paz'])check(ids.has(id),id+' on map');
  for(const [model,,x,z,heading] of stock){
    const parked=start.vehicles.find(v=>v.id==='car-'+model);
    check(parked&&parked.model===model&&parked.x===x&&parked.z===z,model+' spawn clear');
    check(!F.walkable(start,world,x,z),model+' vehicle collision');
    const spec=F.specs(parked),sn=Math.sin(heading),cs=Math.cos(heading);
    check(spec.axles<spec.d&&spec.drive&&spec.mass>=300,model+' own drivetrain and size');
    check(menu.some(a=>a.id==='get-'+model&&a.enabled),model+' listed');
    for(let d=.4;d<=2.4;d+=.4){
      check(F.canMoveTraffic(start,world,Object.assign(parked,{w:spec.w,d:spec.d}),
        {x:x+sn*d,z:z-cs*d,heading}),model+' pull away from original spot');
    }
    const s=Life.create(245),w=Life.world(s),desk=w.sites.find(t=>t.id==='dealer');
    const c=s.vehicles.find(v=>v.id===parked.id);
    Object.assign(s.player,{x:desk.x,z:desk.z});
    check(F.collect(s,w,'get-'+model).ok&&Math.hypot(c.x-desk.x,c.z-desk.z)<16,model+' at dealer');
    const door=model==='chaser'?1:-1;
    Object.assign(s.player,{x:c.x+door*Math.cos(c.heading)*(spec.w*.5+.52),
                            z:c.z+door*Math.sin(c.heading)*(spec.w*.5+.52)});
    check(F.walkable(s,w,s.player.x,s.player.z),model+' approach');
    const action=part=>check(F.action(s,w,c.id,part).ok,model+' '+part);
    if(model!=='izh')action(door>0?'door_fr':'door_fl');
    action('seat');
    check(!c.door_fl&&!c.door_fr&&s.drive.id===c.id,model+' enter and close');
    action('switch-seat');check(s.drive.seat==='passenger',model+' passenger');
    action('switch-seat');check(s.drive.seat==='driver',model+' driver');
    for(const part of model==='izh'?['lights','trunk']:['lights','windows','hood','trunk']){
      const was=c[part];action(part);check(was!==c[part],model+' '+part+' responds');action(part);
    }
    action('seat');check(!s.drive.id&&F.walkable(s,w,s.player.x,s.player.z),model+' dismount');
  }
  // Old saves only know about the original vehicles.
  start.vehicles=start.vehicles.filter(c=>!AutoPark.models[c.model]);
  const restored=Life.restore(JSON.stringify(start));
  for(const [model] of stock)
    check(restored.vehicles.filter(v=>v.id==='car-'+model).length===1,model+' save migration');
})();
