// Five aluminium runabouts, each tied to its own landing. The host integrates
// thrust and rudder once, and projects both occupants from the same hull pose.
(() => {
  'use strict';
  const safe=(n,lo,hi)=>Number.isFinite(n)?Math.max(lo,Math.min(n,hi)):0;
  const ok=message=>({ok:true,message}), no=message=>({ok:false,message});
  const option=(id,label,reason='')=>({id,label,enabled:!reason,reason});
  const docks=[
    // berth centre, launch bearing, landing point (metres)
    [-22.4,17,-Math.PI/2,-19.35,17],
    [62,-38,0,62,-34.9],
    [660,771,Math.PI,660,766.25],
    [-1455,-75,Math.PI/2,-1460,-75],
    [1230,-571,0,1230,-566.25]
  ];
  const own=s=>s.boats?.find(o=>o.id===s.player.boat);
  const berth=b=>Math.hypot(b.x-b.bx,b.z-b.bz)<.05;
  function park(b){
    Object.assign(b,{x:b.bx,z:b.bz,heading:b.bearing,speed:0,rudder:0,back:false,hold:false});
  }
  function build(s,w){
    s.boats=docks.slice(0,w.lakes.length).map(([bx,bz,bearing,dx,dz],lake)=>{
      const b={id:'boat-'+lake,lake,bx,bz,bearing,dx,dz,driver:'',guest:''};
      park(b);
      return b;
    });
    s.player.boat='';
  }
  function share(host,p){p.boats=host.boats;}
  function near(s,w){
    const p=s.player;
    if(s.season==='winter'||s.drive.id||s.tennis?.active||s.bath?.seated||s.fishing?.active||
       s.carryCone||p.relax||p.swimming||p.upstairs||p.transit)return null;
    const boat=own(s)||s.boats?.find(b=>Math.hypot(p.x-b.dx,p.z-b.dz)<2.34);
    return boat?{id:boat.id,x:boat.x,z:boat.z,kind:'boat',name:'Моторная лодка'}:null;
  }
  function actions(s,w,t=near(s,w)){
    const b=s.boats?.find(v=>v.id===t?.id);
    if(!b)return [];
    const list=[];
    if(!own(s)){
      if(berth(b)&&!b.speed)list.push(option('boat-enter',b.driver?'Сесть пассажиром':'Сесть за румпель',b.driver&&b.guest?'Оба места заняты':''));
      else list.push(option('boat-busy','Лодка на воде','Дождитесь возвращения лодки'));
    }else{
      if(berth(b)&&Math.abs(b.speed)<.35)list.push(option('boat-exit','Выйти на настил'));
      if(b.driver===s.player.id&&!berth(b)){
        list.push(option('boat-back',b.back?'Перейти на ручное управление':'Вернуться к причалу'));
        list.push(option('boat-hold',b.hold?'Снять с якоря':'Встать на якорь'));
      }
    }
    if(!b.back&&(!own(s)||Math.abs(b.speed)<.5))
      list.push(option('cast-start','Достать удочку',!s.inventory.rod?'Возьмите удочку':''));
    return list;
  }
  function seat(s,b){
    const p=s.player;
    const along=b.driver===p.id?-.61:.69;
    p.x=b.x+along*Math.sin(b.heading);
    p.z=b.z-along*Math.cos(b.heading);
    p.lift=.10+.027*Math.sin(s.elapsed*2.7+b.lake);
    p.moving=p.sprinting=false;
  }
  function leave(s,w){
    const b=own(s),p=s.player;
    if(!b)return;
    if(b.driver===p.id){b.driver=b.guest;b.guest='';b.speed=b.rudder=0;}
    else b.guest='';
    if(!b.driver)park(b);
    let at={x:b.dx,z:b.dz};
    for(let i=0;i<8;i++){
      const x=b.dx-Math.sin(b.bearing)*i*.67,z=b.dz+Math.cos(b.bearing)*i*.67;
      if(FleetRules.walkable(s,w,x,z)){at={x,z};break;}
    }
    Object.assign(p,at,{boat:'',lift:0,moving:false,sprinting:false});
    delete p.dockX;delete p.dockZ;
    if(s.fishing?.active)s.fishing={active:false};
  }
  function interact(s,w,id,others=[]){
    const t=near(s,w);
    if(!t||!actions(s,w,t).some(v=>v.id===id&&v.enabled))return no('Подойдите к причалу.');
    const b=s.boats.find(o=>o.id===t.id);
    if(id==='cast-start'){
      const res=Nature.interact(s,w,id);
      if(res.ok&&own(s)){b.speed=0;b.hold=!berth(b);}
      return res;
    }
    if(id==='boat-enter'){
      const p=s.player;
      if(b.driver)b.guest=p.id;else b.driver=p.id;
      Object.assign(p,{boat:b.id,dockX:b.dx,dockZ:b.dz,heading:b.heading});
      s.crouched=false;seat(s,b);
      return ok(b.driver===p.id?'W/S — тяга · A/D — руль · удерживайте E — причал и удочка':'Пассажир · на стоянке можно рыбачить');
    }
    if(id==='boat-exit'){leave(s,w);return ok('На берегу.');}
    if(others.some(q=>q.player.boat===b.id&&q.fishing?.active))return no('Друг рыбачит. Дождитесь, пока он уберёт удочку.');
    if(id==='boat-hold'){
      b.back=false;b.speed=0;b.hold=!b.hold;
      return ok(b.hold?'Якорь опущен.':'Якорь поднят.');
    }
    b.hold=false;b.back=!b.back;
    return ok(b.back?'Держим курс на причал.':'Ручное управление.');
  }
  function clear(b,l,x,z){
    // Leave room for both extremities. The channel cannot pass through the
    // bridge piers. Keep to the eastern pool where the pontoon is located.
    if(b.lake===1&&x<45.15)return false;
    if(b.lake===0&&x> -22&&Math.abs(z-17)<1.9)return false;
    if(b.lake===1&&z> -37.5&&Math.abs(x-62)<2)return false;
    const rx=l.rx-1.94,rz=l.rz-1.94;
    return ((x-l.x)/rx)**2+((z-l.z)/rz)**2<=1;
  }
  function tick(s,w,input,dt,players=[s]){
    const b=own(s);
    if(!b)return false;
    if(s.season==='winter'){leave(s,w);return true;}
    const p=s.player;
    if(Number.isFinite(input.yaw))p.heading=input.yaw;
    if(b.driver===p.id){
      const lock=players.some(q=>q.player.boat===b.id&&q.fishing?.active);
      if(b.hold||lock){b.speed=0;b.rudder=0;}
      else if(b.back){
        const x=b.bx-b.x,z=b.bz-b.z,d=Math.hypot(x,z);
        const speed=Math.min(6.8,Math.sqrt(4*d));
        if(d<=Math.max(.06,speed*dt))park(b);
        else{b.heading=Math.atan2(x,-z);b.x+=speed*dt*x/d;b.z+=speed*dt*z/d;b.speed=speed;}
      }else{
        const throttle=safe(input.forward,-1,1);
        const speed=throttle>0?(b.lake<2?4.7:8.6):2.7;
        b.speed+=(throttle*speed-b.speed)*(1-Math.exp(-dt*(throttle?1.32:1.75)));
        b.rudder+=(safe(input.strafe,-1,1)-b.rudder)*(1-Math.exp(-5.4*dt));
        const turn=b.rudder*(.85+.8*Math.min(1,Math.abs(b.speed)*.34))*(b.speed<-.1?-1:1);
        b.heading=(b.heading+turn*dt)%(Math.PI*2);
        const x=b.x+Math.sin(b.heading)*dt*b.speed,z=b.z-Math.cos(b.heading)*dt*b.speed;
        if(clear(b,w.lakes[b.lake],x,z)){b.x=x;b.z=z;}
        else b.speed*=.23;
      }
      for(const q of players)if(q.player.boat===b.id)seat(q,b);
    }
    seat(s,b);return true;
  }
  globalThis.Boat={build,share,near,actions,interact,tick,leave};
})();
