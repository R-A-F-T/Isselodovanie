// The host owns the snowpack, heater and wiper phase. Guests receive the same
// compact state per car. No glass textures or particles cross the network.
(() => {
  'use strict';
  const unit=(x,initial=0)=>Number.isFinite(x)?Math.max(0,Math.min(1,x)):initial;
  const cabin=c=>!['bike','moped','quad','camper','tractor','sled','izh'].includes(c.model);
  const covered=c=>c.x>=42&&c.x<=68&&c.z>=-116&&c.z<=-109||
    Math.abs(c.x+109)<5.7&&Math.abs(c.z-64)<3.7||Math.abs(c.x+97)<4&&Math.abs(c.z-64)<3.7||
    Math.abs(c.x-312)<14&&Math.abs(c.z+179)<9;
  function starting(s,c){
    const parked=!(Math.hypot(c.speed||0,c.slip||0)>.55||s.drive?.id===c.id);
    const settled=covered(c)?0:parked?(s.weather==='blizzard'?.9:.68):.18;
    return {roof:settled,hood:settled*.8,screen:settled*.84,ice:settled*.81,side:settled*.9,
      handle:0,powder:0,parked:0,slide:0,arm:0,phase:0,reach:0,clear:0,heat:0,splat:0,pass:0,low:0,hitX:.5,hitY:.66};
  }
  function prepare(s){
    for(const c of s.vehicles){
      if(!cabin(c)||s.season!=='winter'){delete c.glass;delete c.windowSnow;delete c.mirrorIce;continue;}
      const g=starting(s,c),old=c.glass;
      if(old&&typeof old==='object'){
        for(const key of Object.keys(g))g[key]=unit(old[key],g[key]);
      }
      g.arches=[0,1,2,3].map(i=>unit(old?.arches?.[i]));
      c.mirrorIce=unit(c.mirrorIce,g.side*.53);
      c.windowSnow=unit(c.windowSnow);
      c.glass=g;
    }
  }
  function tick(s,c,occupied,dt){
    if(s.season!=='winter'||!cabin(c)){if(c.glass){delete c.glass;delete c.windowSnow;delete c.mirrorIce;}return;}
    const g=c.glass||(c.glass=starting(s,c));
    const speed=Math.hypot(c.speed||0,c.slip||0);
    const storm=s.weather==='blizzard',snow=storm||s.weather==='snow';
    const cold=unit(-(s.temperature??-14)/20);
    const flakes=covered(c)?0:storm?.032:snow?.013:0;
    const wind=unit((speed-3)/19);
    const running=c.ignition&&(occupied||speed>.55);
    if(!g.arches)g.arches=[0,0,0,0];
    const exposure=occupied||speed>.55;
    // In the evening the snow stays loose for longer on unheated cars.
    // The effect follows game time, not the computer clock or the save age.
    const night=s.hour>=21||s.hour<6;
    const powder=flakes>0?(storm?.025:.007)*(night&&!exposure?1.32:1):0;
    // Leave room inside the cabin and at the driver's window. A lowered
    // pane admits snow; a moving car collects extra snow in its arches.
    c.windowSnow=unit((c.windowSnow||0)+dt*(powder*c.windowOpen*(1+wind*3.4)-.11*g.heat-.005));
    c.mirrorIce=unit((c.mirrorIce||0)+dt*(cold*.004+powder*(.5+wind)-.076*g.heat));
    g.parked=unit(g.parked+dt*(exposure?-.21:powder*(.87+cold*.38)));
    g.handle=unit(g.handle+dt*(exposure?-.16:powder*.52-.068*g.heat));
    g.powder=unit(g.powder+dt*(exposure?-.17:.5*powder));
    g.slide=unit(g.slide-dt*1.57);
    // Transfer only the loose slab. Blades must sweep it again after a
    // hard stop; holding the brake at zero speed cannot trigger a slide.
    if(c.brake>.78&&c.speed>5&&g.roof>.21&&!g.slide){
      const loose=g.roof*.78;
      g.roof-=loose;g.slide=1;
      g.screen=unit(g.screen+loose);
      g.clear=g.reach=0;
    }
    if(!g.slide&&g.kickTime!=null&&s.elapsed-g.kickTime>1.2){delete g.kickTime;delete g.kick;}
    if(exposure||c.washTime>0)for(let i=0;i<4;i++){
      const spin=c.drivetrain==='awd'||(i>=2?c.drivetrain==='rwd':c.drivetrain==='fwd')?c.spin:0;
      const road=Math.min(16,speed)*.00165*(.22+c.snowDepth*1.21);
      const churn=.073*spin*c.snowDepth;
      g.arches[i]=unit(g.arches[i]+dt*(road+churn-.003*wind*wind-.034*g.heat));
    }
    g.heat=unit(g.heat+dt*(running&&c.blower?.19:-.055));
    // Loose bonnet snow blows off first. Airflow has little effect on ice.
    g.hood=unit(g.hood+dt*(flakes*(1-wind)-g.hood*(.74*wind+(running?.025:0))));
    g.roof=unit(g.roof+dt*(flakes*(1-.82*wind)-g.roof*.16*wind));
    g.side=unit(g.side+dt*(cold*.004+flakes*.35-g.heat*.15-(c.windowOpen>.1?.52:0)));
    g.ice=unit(g.ice+dt*(cold*.0036-g.heat*.21));
    g.screen=unit(g.screen+dt*(flakes*(1+wind*.81)-g.heat*.145-g.screen*.02*wind));
    g.splat=unit(g.splat-dt*(.013+g.heat*.33));
    // Auto cannot clear the whole parked fleet. The first stroke starts
    // when the driver boards. The blades always finish their return stroke.
    const auto=snow||g.splat>0||g.screen>.1&&g.clear<.6;
    const motor=running&&(c.wipers>1||(c.wipers===0&&auto));
    const advance=motor||g.phase>0;
    if(advance){
      const rate=c.wipers===3||(c.wipers===0&&storm)?8.2:c.wipers===2?3.4:5.2;
      const next=g.phase+rate*dt/(Math.PI*2);
      const peak=g.phase<=.5&&next>=.5||next>=1.5;
      g.phase=next>=1&&!motor?0:next%1;
      g.arm=.5-.5*Math.cos(g.phase*Math.PI*2);
      g.reach=Math.max(g.reach,peak?1:g.arm);
      // A newly thrown snowball disappears only when the rubber travels
      // over the impact, even on a previously clean screen.
      if(g.splat>0){
        g.pass=Math.max(g.pass,peak?1:g.arm);
        g.low=Math.min(g.low,next>=1?0:g.arm);
        if(g.pass>=.98&&g.low<.02)g.splat=g.pass=g.low=0;
      }
      g.clear=1;
    }else{
      g.clear=unit(g.clear-dt*flakes*1.95);
      if(!g.clear)g.reach=0;
    }
    if(c.washTime>0)clean(c);
  }
  function clean(c){
    if(!c.glass)return;
    const g=c.glass;
    g.hood=g.roof=g.ice=g.side=g.screen=g.pass=g.low=g.splat=g.handle=g.parked=g.powder=g.slide=0;
    c.mirrorIce=c.windowSnow=0;
    if(c.washTime>0&&g.arches)g.arches.fill(0);
  }
  function brush(s,w){
    if(s.drive?.id)return {ok:false,message:'Выйдите из машины со щёткой.'};
    const near=c=>Math.hypot(s.player.x-c.x,s.player.z-c.z);
    const closest=s.vehicles.filter(cabin).sort((a,b)=>near(a)-near(b))[0];
    if(!closest||near(closest)>3.4)return {ok:false,message:'Встаньте рядом с машиной.'};
    return FleetRules.action(s,w,closest.id,'brush');
  }
  function splat(s,w,id,lateral,height){
    const c=s.vehicles.find(car=>car.id===id);
    if(!c||s.season!=='winter'||!cabin(c))return false;
    const g=c.glass||(c.glass=starting(s,c));
    // Preserve the contact point in car-local metres and the range that
    // has actually been traversed since impact, including return strokes.
    g.hitX=unit(.5+lateral*.5,.5);
    g.hitY=unit(height*.5,.66);
    g.splat=1;g.low=g.pass=g.arm;
    return true;
  }
  globalThis.Glass={prepare,tick,clean,brush,splat};
})();
