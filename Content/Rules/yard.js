// Loose training cones use the same car footprints as the driving simulation.
// Only the host integrates their motion. Artwork is generated in AlderYard.inl.
(() => {
  'use strict';
  const clamp=(n,lo,hi)=>Math.max(lo,Math.min(n,hi));
  const result=(ok,message)=>({ok,message});
  const owner=s=>s.player.id||'host';
  const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
  const held=s=>s.cones?.find(c=>c.id===s.carryCone&&c.holder===owner(s));
  function settle(c){
    Object.assign(c,{h:0,vh:0,vx:0,vz:0,tip:0,rate:0,flat:false,cooldown:0,holder:'',leaving:''});
  }
  function build(s,w){
    const old=Array.isArray(s.cones)?s.cones:[];
    s.carryCone='';
    s.cones=Array.from({length:6},(_,i)=>{
      const c={id:'cone-'+i,x:42+3.3*(i%3),z:i<3?-80:-86,heading:0};
      settle(c);
      const prev=old.find(p=>p?.id===c.id);
      if(prev&&[prev.x,prev.z].every(Number.isFinite)&&Math.max(Math.abs(prev.x),Math.abs(prev.z))<w.halfSize-.25){
        c.x=prev.x;c.z=prev.z;
        if(Number.isFinite(prev.heading))c.heading=prev.heading;
        if(prev.flat===true){c.flat=true;c.tip=1.42;}
      }
      return c;
    });
  }
  function near(s){
    if(s.drive.id||s.tennis?.active||s.bath?.seated)return null;
    const holding=held(s);
    let c=holding;
    if(!c){
      // Never replace a vehicle's targeted storage action with a nearby prop.
      for(const v of s.vehicles){
        if(!v.trunk)continue;
        if(Math.hypot(s.player.x-v.x+Math.sin(v.heading)*1.8,s.player.z-v.z-Math.cos(v.heading)*1.8)<2)return null;
      }
      let best=2.05;
      for(const cone of s.cones||[]){
        if(cone.holder)continue;
        const d=dist(s.player,cone);
        if(d<best){best=d;c=cone;}
      }
    }
    return c?{id:c.id,kind:'cone',x:c.x,z:c.z,name:holding?'Поставить конус':'Поднять конус'}:null;
  }
  function release(s){
    const c=held(s);
    if(c)settle(c);
    s.carryCone='';
  }
  function clearLine(s,w,p){
    const start=s.player,steps=Math.ceil(dist(start,p)/.1);
    for(let i=1;i<=steps;i++){
      const t=i/steps,x=start.x+(p.x-start.x)*t,z=start.z+(p.z-start.z)*t;
      if(!FleetRules.clear(s,w,x,z,.18))return false;
    }
    return true;
  }
  function action(s,w,command){
    const site=near(s);
    if(command!=='move-cone'||!site)return result(false,'Подойдите к конусу.');
    const c=s.cones.find(v=>v.id===site.id);
    if(held(s)){
      const p=s.player;
      const q={x:p.x+Math.sin(p.heading)*1.16,z:p.z-Math.cos(p.heading)*1.16};
      if(!FleetRules.walkable(s,w,q.x,q.z)||!clearLine(s,w,q)||
         s.cones.some(other=>other!==c&&dist(q,other)<.54))return result(false,'Для конуса нужно свободное место.');
      release(s);Object.assign(c,q,{heading:p.heading});
      return result(true,'Конус установлен.');
    }
    if(!clearLine(s,w,c))return result(false,'Подойдите со свободной стороны.');
    // Stow the held item. Ownership in the inventory doesn't change.
    s.held='';s.hand={};
    settle(c);c.holder=owner(s);s.carryCone=c.id;
    return result(true,'E — поставить конус перед собой.');
  }
  function strike(c,car){
    const speed=Math.hypot(car.speed,car.slip||0);
    if(speed<.35||Math.abs(c.x-car.x)>3||Math.abs(c.z-car.z)>3)return;
    const hit=FleetRules.vehicleContact(car,c,.21);
    if(!hit)return;
    const u=Math.sin(car.heading),v=Math.cos(car.heading);
    const vx=u*car.speed+v*(car.slip||0),vz=-v*car.speed+u*(car.slip||0);
    const closing=vx*hit.nx+vz*hit.nz;
    if(closing<=.2)return;
    // Small nudges rock back upright. A proper hit sends the cone tumbling.
    const impulse=Math.min(7,closing*.65+.32);
    const side=((c.x-car.x)*v+(c.z-car.z)*u<0?-1:1)*Math.min(3.2,closing*.24);
    c.vx=hit.nx*impulse+vx*.09+v*side;c.vz=hit.nz*impulse+vz*.09+u*side;
    c.heading=Math.atan2(c.vx,-c.vz);
    c.vh=Math.min(3.1,.24+closing*.23);
    c.flat=c.flat||closing>2.2;
    c.rate=Math.min(8,impulse*2.7);c.cooldown=.38;c.leaving=car.id;
  }
  function tick(s,w,dt,peers=[]){
    for(const c of s.cones||[]){
      if(c.holder){
        const p=owner(s)===c.holder?s:peers.find(q=>owner(q.state)===c.holder)?.state;
        if(!p||p.drive.id||p.held||p.tennis?.active||p.bath?.seated){
          if(p)p.carryCone='';
          settle(c);
        }else{
          const {x,z,heading}=p.player,u=Math.sin(heading),v=Math.cos(heading);
          const q={x:x+u*.58+v*.32,z:z-v*.58+u*.32};
          if(clearLine(p,w,q))Object.assign(c,q);
          else Object.assign(c,{x,z});
          c.h=p.crouched?.34:.69;c.heading=heading;
          continue;
        }
      }
      c.cooldown=Math.max(0,c.cooldown-dt);
      if(!c.cooldown)for(const list of [s.vehicles,s.traffic])for(const v of list){
        if(!c.cooldown&&Math.abs(c.x-v.x)<3&&Math.abs(c.z-v.z)<3)strike(c,v);
      }
      const target=c.flat?1.42:0;
      if(c.tip!==target||c.rate!==0){
        c.rate+=((target-c.tip)*138-c.rate*10)*dt;
        c.tip=clamp(c.tip+c.rate*dt,-.45,1.55);
        if(Math.abs(c.tip-target)+Math.abs(c.rate)<.005){c.tip=target;c.rate=0;}
      }
      if(!c.vx&&!c.vz&&!c.vh&&!c.h)continue;
      c.vh-=9.81*dt;c.h+=c.vh*dt;
      if(c.h<0){
        c.h=0;
        c.vh=c.vh<-.7?-c.vh*.34:0;
      }
      const x=c.x+c.vx*dt,z=c.z+c.vz*dt;
      if(FleetRules.clear(s,w,x,z,.14,c.leaving,c.h)){c.x=x;c.z=z;}
      else{c.vx*=-.23;c.vz*=-.23;}
      if(c.leaving&&!c.cooldown&&FleetRules.clear(s,w,c.x,c.z,.14,null,c.h))c.leaving='';
      const loss=Math.exp(-(c.h>0?.65:6)*dt);
      c.vx*=loss;c.vz*=loss;
      if(Math.hypot(c.vx,c.vz)<.05)c.vx=c.vz=0;
    }
  }
  globalThis.Yard={build,tick,near,action,release};
})();
