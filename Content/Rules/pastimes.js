/* Local match and bath state. Metres, seconds, no timers outside the simulation.
   Court axes: X points towards the opponent, Z to the player's right, H is height. */
(() => {
  'use strict';
  const clamp=(n,lo,hi)=>Math.max(lo,Math.min(n,hi));
  const ok=(message='')=>({ok:true,message}), no=message=>({ok:false,message});
  const option=(id,label,reason='')=>({id,label,enabled:!reason,reason});
  const find=(w,kind)=>w.sites.find(site=>site.kind===kind);
  const approach=(v,t,step)=>v+clamp(t-v,-step,step);
  const seconds=(value,max)=>Number.isFinite(value)?clamp(value,0,max):0;
  const TOP=.76, R=.02, G=9.81, CONTACT=1.36;
  const partners=new WeakMap();
  const waiting=()=>({active:false,hits:0,bounces:0});
  function prepare(s){
    // Loading never strands a player in a locked animation or a half-finished return.
    s.bath={inside:false,hot:false,seated:false,steam:seconds(s.bath?.steam,10),
      wet:seconds(s.bath?.wet,2),wetFeet:seconds(s.bath?.wetFeet,8)};
    s.tennis={...waiting(),best:Math.floor(seconds(s.tennis?.best,1e6))};
    return s;
  }

  // Separately collide the walls, leaving both aligned door openings walkable.
  // Keep the measurements in sync with AlderPastimes.inl.
  function boxes(w){
    const out=[];
    const b=find(w,'banya'),t=find(w,'tennis');
    if(t)out.push({x:t.x,z:t.z,w:2.74,d:1.525,top:TOP});
    if(b){
      const box=(dx,dz,width,depth,top)=>out.push({x:b.x+dx,z:b.z+dz,w:width,d:depth,...(top?{top}:{})});
      box(0,-1.78,5.8,.18);
      for(const sign of [-1,1]){
        box(sign*2.81,.43,.18,4.42);
        box(sign*1.80,2.64,2.20,.18);
        box(sign*1.80,.80,2.20,.12);
      }
      box(-2.31,-.42,.74,2.02,.56);
      box(-2.35,1.72,.59,1.44,.46);
      box(2.07,-.77,1.12,1.24);
    }
    return out;
  }
  function bathZone(s,b){
    const x=s.player.x-b.x,z=s.player.z-b.z;
    const inside=Math.abs(x)<2.72&&z>-1.69&&z<2.55;
    return {x,z,inside,hot:inside&&z<.8};
  }
  function actions(s,w,site){
    if(!site||s.drive?.id)return [];
    if(site.kind==='banya'){
      const u=bathZone(s,site);
      if(!u.inside)return [option('bath-door','Вход под вывеской «БАНЯ»','Зайдите через открытый проём со стороны двора.')];
      if(!u.hot)return [option('douse','Опрокинуть ведро холодной воды',s.bath.wet>1.3?'Ведро наполняется':'')];
      const steam=option('steam','Плеснуть из ковша на камни',s.bath.steam>9?'Подождите секунду':'');
      const seat=option('bath-sit','Сесть на полок');
      if(s.bath.seated)return [option('bath-up','Встать с полка'),steam];
      return u.x<-.55?[seat,steam]:[steam,seat];
    }
    if(site.kind!=='tennis')return [];
    const t=s.tennis;
    if(!t.active)return [option('pingpong','Матч с соперником до 11'),
      option('tennis-short','Быстрый матч до 5'),option('tennis-wall','Тренировка у стенки')];
    const wait=t.mode==='duel'&&t.phase==='ready'&&t.server===1;
    const label=t.phase==='end'?'Ещё матч':t.phase==='play'?'Ударить':wait?'Подаёт соперник':t.server===1?'Принять подачу':'Подать';
    return [option('tennis-hit',label,wait?'Дождитесь подачи':t.phase==='pause'?'Следующая подача через секунду':''),
      option('tennis-quit','Закончить игру')];
  }

  function placePlayer(s,t){
    const p=s.player,k=t.reverse?-1:1;
    p.x=t.cx-1.91*k;p.z=t.cz+(t.reverse?t.far:t.side);p.heading=k*Math.PI/2;
    p.moving=p.sprinting=false;
    const stroke=Math.sin(Math.PI*clamp((t.reverse?t.counter:t.swing)/.33,0,1));
    t.grip={x:p.x+k*(.38+.19*stroke),z:p.z+k*(.18-.08*stroke),h:(t.reverse?t.farHeight:t.height)-.14};
  }
  function ready(t){
    const total=t.you+t.bot;
    t.server=t.mode==='wall'||(total<2*(t.limit-1)?Math.floor(total/2):total)%2===0?-1:1;
    t.phase='ready';t.rally=0;t.swing=t.counter=t.buffer=t.reply=0;t.side=0;t.far=0;
    t.ball={x:t.server*CONTACT,z:0,h:1.11,vx:0,vz:0,vh:0};
    t.height=t.farHeight=1.11;
    t.message=t.server===1?'Подача соперника':'Ваша подача';
    t.awayMessage=t.server===1?'Ваша подача':'Подача соперника';
  }
  function start(s,site,mode,limit=11){
    // Both ends must be available. In particular do not seat a player inside a parked car.
    if((s.vehicles||[]).some(v=>Math.abs(v.x-site.x)<4.4&&Math.abs(v.z-site.z)<3.3))
      return no('Слишком близко к столу стоит машина.');
    const {hits,bounces,best}=s.tennis;
    const t=s.tennis={active:true,mode,limit,cx:site.x,cz:site.z,you:0,bot:0,hits,bounces,best};
    ready(t);placePlayer(s,t);
    return ok('E — подача и удар · A / D — направление · Tab — закончить');
  }
  function serve(t,aim){
    const b=t.ball;
    // Bounce once on the server's half then clear the net by about 10 cm.
    Object.assign(b,{vx:-t.server*3.13,vh:(TOP+R-b.h)/.24+G*.12,vz:aim*.76});
    t.phase='play';t.message=t.awayMessage='';t.last=t.server;t.landed=false;t.ownBounce=true;
    t.hits++;
    if(t.server===1)t.counter=.33;else t.swing=.33;
  }

  // Two views of one court. Only the first player advances the ball. External
  // links are not serialized into snapshots or save files.
  function mirror(home){
    const away=partners.get(home);
    if(!away)return;
    const t=home.tennis,u=away.tennis;
    Object.assign(u,t,{reverse:true,server:-t.server,you:t.bot,bot:t.you,message:t.awayMessage,best:u.best});
    placePlayer(away,u);
  }
  function pair(s,other,w){
    const site=find(w,'tennis');
    if(!site||!other||other===s||s.drive?.id||s.bath.seated||s.tennis.active||
        !other.tennis.active||other.tennis.mode==='duel'||
        Math.hypot(s.player.x-site.x,s.player.z-site.z)>4.25)return no('Нужен свободный соперник за столом.');
    const r=start(other,site,'duel',other.tennis.limit);
    if(!r.ok)return r;
    partners.set(s,other);partners.set(other,s);
    mirror(other);
    return ok('Матч вдвоём. E — удар · A / D — направление');
  }
  function leave(s){
    if(!s)return;
    for(const player of [s,partners.get(s)]){
      if(!player)continue;
      partners.delete(player);
      const t=player.tennis;
      if(t?.active)player.tennis={...waiting(),best:t.best,hits:t.hits,bounces:t.bounces};
    }
  }
  function stroke(s){
    const home=s.tennis.reverse?partners.get(s):s;
    if(!home)return no('Соперник вышел.');
    const t=home.tennis;
    if(t.phase==='end'){
      t.you=t.bot=0;ready(t);placePlayer(home,t);
    }else if(t.phase==='ready'){
      serve(t,t.server===1?t.awayAim||0:t.aim||0);
    }else if(s!==home){
      if(t.counter<.08){t.reply=.32;t.counter=.33;t.replyShot=t.awayAim||0;}
    }else if(t.swing<.08){
      // Buffer the input just before contact, including a slightly early press.
      t.buffer=.32;t.swing=.33;t.shot=t.aim||0;
    }
    if(t.mode==='duel')mirror(home);
    return ok();
  }
  function interact(s,w,id){
    const table=id==='pingpong'||id.startsWith('tennis-');
    const site=find(w,table?'tennis':'banya');
    if(!site||Math.hypot(s.player.x-site.x,s.player.z-site.z)>5.2)return no('Подойдите ближе.');
    const opt=actions(s,w,site).find(a=>a.id===id);
    if(!opt?.enabled)return no(opt?.reason||'Действие недоступно.');
    const b=s.bath,p=s.player;
    switch(id){
      case 'bath-sit':
        b.seated=true;
        Object.assign(p,{x:site.x-2.27,z:site.z-.42,heading:Math.PI/2,moving:false,sprinting:false});
        return ok('E — встать · Tab — поддать пару');
      case 'bath-up':
        b.seated=false;p.x=site.x-1.40;
        return ok();
      case 'steam':
        b.steam=10;
        return ok('Камни зашипели. С лёгким паром!');
      case 'douse':
        // The spray is shared, but only the person under the bucket leaves prints.
        b.wet=2;b.wetFeet=8;p.x=site.x+1.85;p.z=site.z+1.70;
        return ok('Ух, ледяная!');
      case 'pingpong':case 'tennis-short':case 'tennis-wall':
        return start(s,site,id==='tennis-wall'?'wall':'bot',id==='tennis-short'?5:11);
      case 'tennis-quit':
        leave(s);
        return ok('Ракетка на столе.');
      case 'tennis-hit':return stroke(s);
      default:return no('Действие недоступно.');
    }
  }
  function point(t,you,reason){
    t.phase='pause';t.delay=1.05;t.buffer=0;
    if(t.mode==='wall'){
      t.message='Серия из '+t.rally+' · рекорд '+t.best;
      return;
    }
    if(you)t.you++;else t.bot++;
    t.message=(you?'Ваше очко. ':'Очко соперника. ')+reason;
    t.awayMessage=(you?'Очко соперника. ':'Ваше очко. ')+reason;
    if(Math.max(t.you,t.bot)>=t.limit&&Math.abs(t.you-t.bot)>=2){
      t.phase='end';t.message=you?'Вы выиграли матч!':'Матч за соперником.';
      t.awayMessage=you?'Матч за соперником.':'Вы выиграли матч!';
    }
  }
  function strike(t,side){
    const b=t.ball,wall=side===1&&t.mode==='wall';
    const targetX=-side*.64;
    const cycle=t.rally+t.bot*3+t.you;
    const z=side===-1||t.mode==='duel'?clamp((side===-1?t.shot:t.replyShot)*.54+b.z*.13,-.65,.65):
      wall?b.z*.32:[-.21,.14,.29,-.32,.08][cycle%5];
    // Aim at the requested patch of felt. Vertical velocity is solved for the
    // requested flight time, then gravity and contacts take over again.
    const duration=.62-Math.min(.09,.007*t.rally);
    b.vx=(targetX-b.x)/duration;b.vz=(z-b.z)/duration;
    b.vh=(TOP+R-b.h)/duration+G*duration*.5;
    t.last=side;t.landed=false;t.buffer=0;
    if(!wall)t.rally++;
    if(t.mode==='wall')t.best=Math.max(t.best,t.rally);
    if(side===1){t.counter=t.mode==='duel'?.18:.33;t.reply=0;}
    else t.swing=.18;
    t.hits++;
  }
  function advance(t,dt){
    const b=t.ball,oldX=b.x;
    b.x+=b.vx*dt;b.z+=b.vz*dt;b.h+=b.vh*dt-G*dt*dt*.5;b.vh-=G*dt;
    if(oldX*b.x<=0&&Math.abs(b.z)<.92&&b.h<TOP+.1525+R){
      t.bounces++;return point(t,t.last===1,'Сетка.');
    }
    if(b.h<=TOP+R&&b.vh<0){
      const on=Math.abs(b.x)<=1.37&&Math.abs(b.z)<=.7625;
      if(t.landed)return point(t,t.last===-1,'Второй отскок.');
      if(!on||((b.x*t.last>0)!==t.ownBounce))return point(t,t.last===1,'Аут.');
      if(t.ownBounce)t.ownBounce=false;else t.landed=true;
      b.h=2*(TOP+R)-b.h;b.vh=-b.vh*.88;t.bounces++;
    }
    // Assisted footwork. A human still has to time and direct the stroke.
    const intercept=b.z+b.vz*((-t.last*CONTACT-b.x)/b.vx);
    if(t.last===1){
      t.side=approach(t.side,clamp(intercept-.08,-1.06,1.06),dt*2.8);
      t.height=approach(t.height,clamp(b.h,.88,1.28),dt*3);
      if(t.landed&&b.x<=-1.25&&t.buffer>0&&Math.abs(t.side+.08-b.z)<.32){
        strike(t,-1);return;
      }
    }else if(t.mode==='duel'){
      t.far=approach(t.far,clamp(intercept+.08,-1.06,1.06),dt*2.8);
      t.farHeight=approach(t.farHeight,clamp(b.h,.88,1.28),dt*3);
      if(t.landed&&b.x>=1.25&&t.reply>0&&Math.abs(t.far-.08-b.z)<.32){
        strike(t,1);return;
      }
    }else{
      // The bot has a finite reach and speed. Changing corners can beat it.
      t.far=approach(t.far,clamp(intercept,-.92,.92),dt*(1.65-Math.min(.35,t.rally*.03)));
      t.farHeight=approach(t.farHeight,clamp(b.h,.88,1.28),dt*3);
      if(t.landed&&b.x>=CONTACT&&(t.mode==='wall'?Math.abs(b.z)<1.07:Math.abs(t.far-b.z)<.24)){
        strike(t,1);return;
      }
    }
    if(Math.abs(b.x)>1.65)point(t,t.landed?t.last===-1:t.last===1,t.landed?'Мяч пропущен.':'Аут.');
  }
  function tick(s,w,input,dt){
    const b=s.bath,t=s.tennis;
    b.steam=Math.max(0,b.steam-dt);b.wet=Math.max(0,b.wet-dt);
    b.wetFeet=Math.max(0,b.wetFeet-dt);
    const site=find(w,'banya');
    const zone=site&&bathZone(s,site);
    b.inside=!!zone?.inside;b.hot=!!zone?.hot;
    if(b.seated&&(!b.hot||s.drive?.id))b.seated=false;
    if(b.seated){s.player.moving=s.player.sprinting=false;return true;}
    if(!t.active)return false;
    if(t.reverse){
      const home=partners.get(s);
      if(!home){leave(s);return false;}
      home.tennis.awayAim=-clamp(input.strafe||0,-1,1);
      return true;
    }
    t.aim=clamp(input.strafe||0,-1,1);
    // Substep independently of framerate so the ball cannot skip over the net.
    for(let left=dt;left>1e-8;){
      const part=Math.min(1/120,left);left-=part;
      t.buffer=Math.max(0,t.buffer-part);t.reply=Math.max(0,t.reply-part);
      t.swing=Math.max(0,t.swing-part);t.counter=Math.max(0,t.counter-part);
      if(t.phase==='play')advance(t,part);
      else if(t.phase==='pause'&&(t.delay-=part)<=0)ready(t);
    }
    placePlayer(s,t);
    if(t.mode==='duel')mirror(s);
    return true;
  }
  globalThis.Pastimes={prepare,boxes,tick,actions,interact,pair,leave};
})();
