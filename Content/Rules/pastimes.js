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
        if(sign<0)box(-2.81,.43,.18,4.42);
        else{box(2.81,-.44,.18,2.68);box(2.81,2.45,.18,.38);}
        box(sign*1.80,2.64,2.20,.18);
        box(sign*1.80,.80,2.20,.12);
      }
      box(-2.31,-.42,.74,2.02,.56);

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
      if(!u.hot)return [option('douse','Опрокинуть ведро холодной воды',s.bath.wet>1.3?'Ведро наполняется':''),
        option('bath-shoes',s.bath.bare?'Надеть ботинки':'Снять ботинки')];
      const steam=option('steam','Плеснуть из ковша на камни',s.bath.steam>9?'Подождите секунду':'');
      const seat=option('bath-sit','Сесть на полок');
      if(s.bath.seated)return [option('bath-up','Встать с полка'),steam];
      return u.x<-.55?[seat,steam]:[steam,seat];
    }
    if(site.kind!=='tennis')return [];
    const t=s.tennis;
    if(!t.active)return [option('pingpong','Матч с соперником до 11'),
      option('tennis-short','Быстрый матч до 5'),option('tennis-wall','Тренировка у стенки')];
    const wait=t.waiting||(t.mode==='duel'&&t.phase==='ready'&&t.server===1);
    const label=t.phase==='end'?'Ещё матч':t.phase==='play'?'Ударить':wait?'Подаёт соперник':t.server===1?'Принять подачу':'Подать';
    return [option('tennis-hit',label,wait?'Дождитесь подачи':['pause','fall'].includes(t.phase)?'Дождитесь следующей подачи':''),
      option('tennis-quit','Закончить игру')];
  }

  const rounds=new WeakMap();
  const wrist=()=>({dx:0,dy:0,vx:0,vy:0,drive:0,top:0,curve:0,held:false});
  const hand=(t,k)=>k===1?t.right:t.left;
  const finite=x=>Number.isFinite(x)?x:0;
  function placePlayer(s,t){
    const p=s.player,k=t.reverse?-1:1;
    p.x=t.cx-1.91*k;p.z=t.cz+(t.reverse?t.far:t.side);p.heading=k*Math.PI/2;
    p.moving=p.sprinting=false;
    const h=hand(t,-k);
    const stroke=Math.sin(Math.PI*clamp((t.reverse?t.counter:t.swing)/.33,0,1));
    t.grip={x:p.x+k*(.38+.19*stroke),z:p.z+k*(.18-.08*stroke)+h.dx,
      h:(t.reverse?t.farHeight:t.height)-.14+h.dy};
  }
  function ready(t){
    const total=t.you+t.bot;
    t.server=t.mode==='wall'||t.mode==='sun'||(total<2*(t.limit-1)?Math.floor(total/2):total)%2===0?-1:1;
    t.phase='ready';t.rally=0;t.swing=t.counter=t.buffer=t.reply=0;t.side=0;t.far=0;
    t.ball={x:t.server*CONTACT,z:0,h:1.11,vx:0,vz:0,vh:0,top:0,curve:0,roll:0,twist:0};
    t.left=wrist();t.right=wrist();t.shotInfo='';t.fault=null;t.flight=0;t.retry=false;
    t.height=t.farHeight=1.11;
    t.message=t.server===1?'Подача соперника':'Ваша подача';
    t.awayMessage=t.server===1?'Ваша подача':'Подача соперника';
  }
  function start(s,site,mode,limit=11){
    if((s.vehicles||[]).some(v=>Math.abs(v.x-site.x)<4.4&&Math.abs(v.z-site.z)<3.3))
      return no('Слишком близко к столу стоит машина.');
    const {hits,bounces,best}=s.tennis;
    const t=s.tennis={active:true,mode,limit,cx:site.x,cz:site.z,you:0,bot:0,hits,bounces,best};
    ready(t);placePlayer(s,t);
    return ok('ЛКМ + взмах мышью · вверх — накат, вниз — подрезка · удерживайте E — выйти');
  }
  // Sample mouse displacement once per rendered frame, before the physics substeps.
  // A short velocity filter makes identical strokes equivalent at 30 and 144 Hz.
  function pointer(s,input,seconds){
    if(!s?.tennis?.active||!input||!Number.isFinite(seconds)||seconds<=0)return;
    const group=rounds.get(s);
    if(group&&group.players[group.turn]!==s)return;
    const t=group?.t||(s.tennis.reverse?partners.get(s)?.tennis:s.tennis);
    if(!t)return;
    const k=group?group.side:s.tennis.reverse?1:-1;
    const h=hand(t,k),dt=clamp(seconds,.001,.12);
    const x=-k*clamp(finite(input.mouseX),-300,300),y=clamp(finite(input.mouseY),-300,300);
    const filter=1-Math.exp(-dt/.051),decay=Math.exp(-dt/.39);
    h.dx=clamp(h.dx*decay+x*.0029,-.35,.35);
    h.dy=clamp(h.dy*decay+y*.00235,-.18,.24);
    h.vx+=(clamp(x/dt,-1800,1800)-h.vx)*filter;
    h.vy+=(clamp(y/dt,-1800,1800)-h.vy)*filter;
    // Keep the most recent brush through contact, even with one lost input packet.
    const speed=Math.hypot(h.vx,h.vy);
    const force=clamp(speed/1000,0,1);
    const decayShot=Math.exp(-dt/.115);
    h.drive*=decayShot;h.top*=decayShot;h.curve*=decayShot;
    if(force>h.drive){
      h.drive=force;h.top=clamp(h.vy/620,-1,1);h.curve=clamp(h.vx/710,-1,1);
    }
    h.held=!!input.hit;
    if(h.held&&force>.13&&t.phase==='play'&&t.last===-k){
      if(k===1){t.reply=.17;t.replyShot=t.awayAim||0;}
      else {t.buffer=.17;t.shot=t.aim||0;}
    }
    if(t.phase==='ready'&&t.server===k)t.ball.z=h.dx;
  }
  function spin(t,h){
    const b=t.ball;
    b.top=h.top;b.curve=h.curve;
    const kind=Math.abs(b.curve)>.52?'Боковая':b.top>.27?'Накат':b.top<-.27?'Подрезка':'Плоский удар';
    t.shotInfo=kind+'  ·  '+Math.round(Math.hypot(b.vx,b.vz,b.vh)*3.6)+' км/ч';
  }
  function serve(t,aim){
    const b=t.ball,h=hand(t,t.server);
    const duration=.24-h.drive*.025;
    // One bounce in each half on service. Brush direction is in court space.
    Object.assign(b,{vx:-t.server*(3.13+h.drive*.78),
      vh:(TOP+R-b.h)/duration+(G+1.6*h.top)*duration*.5,
      vz:aim*.76+h.dx*.86+h.curve*.21});
    spin(t,h);
    t.phase='play';t.message=t.awayMessage='';t.last=t.server;t.landed=false;t.ownBounce=true;
    t.serving=true;t.hits++;
    if(t.server===1)t.counter=.33;else t.swing=.33;
  }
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
        !other.tennis.active||other.tennis.mode==='duel'||other.tennis.mode==='sun'||
        Math.hypot(s.player.x-site.x,s.player.z-site.z)>4.25)return no('Нужен свободный соперник за столом.');
    const r=start(other,site,'duel',other.tennis.limit);
    if(!r.ok)return r;
    partners.set(s,other);partners.set(other,s);
    mirror(other);
    return ok('Матч вдвоём. ЛКМ + взмах мышью — удар с вращением');
  }
  // Round-the-table: each player sees their own camera, but the queue, turn
  // and ball are advanced once by the first participant in the room.
  function circle(s,others,w){
    const site=find(w,'tennis'),players=[...others,s];
    if(!site||s.tennis.active||s.drive?.id||s.bath.seated||others.length<2||others.length>3||
      new Set(players).size!==players.length||others.some(p=>!p.tennis.active)||
      Math.hypot(s.player.x-site.x,s.player.z-site.z)>4.25)return no('Нужно от трёх до четырёх игроков у стола.');
    const r=start(players[0],site,'sun');
    if(!r.ok)return r;
    const group={players,t:players[0].tennis,side:-1,turn:0,trail:new Map()};
    for(const p of players){
      partners.delete(p);rounds.set(p,group);
      p.tennis={};
    }
    lineUp(group,0);syncRound(group,0);
    return ok('Солнышко · каждый удар по очереди, после удара меняемся местами.');
  }
  function lineUp(group,start){
    group.line=[[],[]];group.trail.clear();group.side=-1;
    group.turn=start;
    for(let i=0;i<group.players.length;i++)group.line[i%2].push((start+i)%group.players.length);
  }
  function rotate(group){
    const p=group.players[group.turn],i=group.side<0?0:1;
    group.trail.set(p,{x:p.player.x,z:p.player.z,from:group.side,age:0});
    group.line[1-i].push(group.line[i].shift());
    group.turn=group.line[1-i][0];group.side=-group.side;
    group.t.buffer=group.t.reply=0;
    if(group.side<0)group.t.left=wrist();else group.t.right=wrist();
  }
  function syncRound(group,dt){
    const {players,t,side,turn,trail}=group;
    for(let i=0;i<players.length;i++){
      const p=players[i],u=p.tennis;
      const k=group.line[0].includes(i)?-1:1;
      const depth=group.line[k<0?0:1].indexOf(i);
      const moving=trail.get(p),active=i===turn;
      const line=t.phase==='play'?(active?'Ваш удар!':'До удара · '+(depth*2+(k===side?0:1))):
        t.phase==='ready'?(active?'Ваша подача':'Подаёт игрок '+(turn+1)):t.message;
      Object.assign(u,t,{reverse:k===1,server:active?-1:1,message:line,waiting:!active});
      placePlayer(p,u);
      if(depth){
        p.player.x+=k*depth*.72;p.player.z+=k*.52;u.grip=null;
      }
      if(!active&&moving){
        // Alternate sides of the table. Paths pass outside the net posts.
        const f=clamp((moving.age+=dt)/(players.length===3?.91:1.55),0,1);
        p.player.x=moving.x+(p.player.x-moving.x)*clamp((f-.25)/.54,0,1);
        const outer=moving.from*1.42;
        p.player.z=f<.25?moving.z+(outer-moving.z)*f/.25:outer+(p.player.z-outer)*clamp((f-.79)/.21,0,1);
        p.player.moving=f<1;u.grip=null;
        if(f===1)trail.delete(p);
      }else if(active)trail.delete(p);
    }
  }
  function leave(s){
    if(!s)return;
    const group=rounds.get(s);
    for(const player of group?.players||[s,partners.get(s)]){
      if(!player)continue;
      partners.delete(player);rounds.delete(player);
      const t=player.tennis;
      if(t?.active)player.tennis={...waiting(),best:t.best,hits:t.hits,bounces:t.bounces};
    }
  }
  function stroke(s){
    const group=rounds.get(s);
    if(group&&group.players[group.turn]!==s)return no('Дождитесь своего удара.');
    const home=group?group.players[0]:s.tennis.reverse?partners.get(s):s;
    if(!home)return no('Соперник вышел.');
    const t=group?.t||home.tennis;
    if(t.phase==='end'){
      t.you=t.bot=0;ready(t);placePlayer(home,t);
    }else if(t.phase==='ready'){
      serve(t,t.server===1?t.awayAim||0:t.aim||0);
      if(group)rotate(group);
    }else if(group?group.side===1:s!==home){
      if(t.counter<.08){t.reply=.32;t.counter=.33;t.replyShot=t.awayAim||0;}
    }else if(t.swing<.08){
      t.buffer=.32;t.swing=.33;t.shot=t.aim||0;
    }
    if(group)syncRound(group,0);
    else if(t.mode==='duel')mirror(home);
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
      case 'bath-shoes':
        b.bare=!b.bare;
        return ok(b.bare?'Ботинки у входа.':'Ботинки надеты.');
      case 'bath-sit':
        b.seated=true;
        Object.assign(p,{x:site.x-2.27,z:site.z-.42,heading:Math.PI/2,moving:false,sprinting:false});
        return ok('E — встать · удерживайте E — поддать пару');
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
  // A fault locks the winner, but no point is recorded until a floor contact.
  // Even a netted shot has a short physical roll and fall from the table.
  function fault(t,you,reason,replay=false){
    if(t.fault)return;
    t.fault={you,reason,replay,age:0};t.phase='fall';
    t.buffer=t.reply=0;t.message=t.awayMessage=reason;
  }
  function point(t){
    if(!t.fault||t.ball.h>R)return;
    const {you,reason,replay}=t.fault;
    t.fault=null;t.phase='pause';t.delay=.57;t.bounces++;
    const b=t.ball;
    b.h=R;b.vh=Math.min(1.48,-b.vh*.42);b.vx*=.43;b.vz*=.43;
    if(replay){t.message=t.awayMessage='Сетка на подаче. Переигровка.';return;}
    if(t.mode==='wall'||t.mode==='sun'){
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
    const human=side===-1||t.mode==='duel'||t.mode==='sun';
    const h=hand(t,side);
    const aim=side===-1?t.shot:t.replyShot;
    const z=human?clamp(finite(aim)*.54+b.z*.13+h.dx*.89+h.curve*.18,-.89,.89):
      wall?b.z*.32:[-.21,.14,.29,-.32,.08][cycle%5];
    // Choose a reachable vertical launch angle, then integrate the real
    // side force, topspin and speed. Excess brush can carry a shot wide.
    const duration=.62-Math.min(.09,.007*t.rally)-.155*h.drive;
    b.vx=(targetX-b.x)/duration;b.vz=(z-b.z)/duration;
    b.vh=(TOP+R-b.h)/duration+(G+h.top*.98)*duration*.5;
    spin(t,h);
    t.last=side;t.landed=false;t.buffer=0;t.serving=false;t.flight=0;
    if(!wall)t.rally++;
    if(t.mode==='wall'||t.mode==='sun')t.best=Math.max(t.best,t.rally);
    if(side===1){t.counter=human?.18:.33;t.reply=0;}
    else t.swing=.18;
    t.hits++;
  }
  function travel(b,dt){
    const gravity=G+1.67*b.top;
    b.x+=b.vx*dt;b.z+=b.vz*dt+.74*b.curve*dt*dt;
    b.vz+=1.48*b.curve*dt;
    b.h+=b.vh*dt-gravity*dt*dt*.5;b.vh-=gravity*dt;
    b.roll=(b.roll+dt*128*b.top)%6.28318530718;
    b.twist=(b.twist+dt*91*b.curve)%6.28318530718;
    b.top*=Math.exp(-dt*.52);b.curve*=Math.exp(-dt*.4);
  }
  function advance(t,dt){
    const b=t.ball,oldX=b.x,oldH=b.h;
    travel(b,dt);t.flight+=dt;
    if(!t.fault&&oldX*b.x<=0&&Math.abs(b.z)<.92&&b.h<TOP+.1525+R){
      t.bounces++;
      if(b.h>TOP+.1525&&b.vx*t.last<0){
        // A grazing net on a serve is a let only if it lands on the correct side.
        b.vh=.34+Math.abs(b.vh)*.52;b.vx*=.78;t.retry=t.serving;
      }else{
        b.x=t.last*.027;b.vx=t.last*Math.max(1.75,Math.abs(b.vx)*.37);
        b.vh=Math.max(.35,b.vh*.26);b.vz*=.42;
        fault(t,t.last===1,'Сетка.');
      }
    }
    const on=Math.abs(b.x)<=1.37&&Math.abs(b.z)<=.7625;
    if(oldH>=TOP+R&&b.h<=TOP+R&&b.vh<0&&on){
      if(!t.fault){
        if(t.landed)fault(t,t.last===-1,'Второй отскок.');
        else if((b.x*t.last>0)!==t.ownBounce)fault(t,t.last===1,'Своя половина.');
        else if(t.ownBounce)t.ownBounce=false;
        else if(t.retry)fault(t,false,'Касание сетки.',true);
        else t.landed=true;
      }
      b.h=2*(TOP+R)-b.h;b.vh=Math.max(.12,-b.vh*(t.fault?.38:.88));t.bounces++;
      // The rubber grabs the felt. A heavy cut slows down after the bounce.
      b.vx*=1+.19*b.top;b.vz+=b.curve*.34;b.top*=.59;b.curve*=.73;
    }
    if(!t.fault&&!on&&b.h<TOP+R)
      fault(t,t.landed?t.last===-1:t.last===1,t.landed?'Мяч пропущен.':'Аут.');
    if(!t.fault&&(Math.abs(b.x)>1.65||t.flight>3))
      fault(t,t.landed?t.last===-1:t.last===1,t.landed?'Мяч пропущен.':'Аут.');
    if(t.fault){
      // Nudge a stalled ball off its nearest edge. Never award on a timer.
      if((t.fault.age+=dt)>.8&&on&&Math.abs(b.vz)<1.9)b.vz=b.z<0?-2:2;
      if(b.h<=R)point(t);
      return;
    }
    const receiver=-t.last,h=hand(t,receiver);
    const toContact=(receiver*CONTACT-b.x)/(b.vx||.001);
    const intercept=b.z+b.vz*toContact;
    const human=receiver===-1||t.mode==='duel'||t.mode==='sun';
    const x=receiver===-1?'side':'far',y=receiver===-1?'height':'farHeight';
    const shift=human?.08*receiver:0;
    t[x]=approach(t[x],clamp(intercept+shift,-1.06,1.06),dt*(human?2.8:1.65-Math.min(.35,t.rally*.03)));
    t[y]=approach(t[y],clamp(b.h,.88,1.28),dt*3);
    if(!t.landed)return;
    if(human){
      const lat=Math.abs(t[x]-shift+h.dx-b.z);
      const vertical=Math.abs(t[y]+h.dy-b.h);
      const window=receiver===-1?t.buffer:t.reply;
      if(b.x*receiver>=1.25&&window>0&&lat<.36&&vertical<.34)strike(t,receiver);
    }else if(b.x>=CONTACT&&(t.mode==='wall'?Math.abs(b.z)<1.07:Math.abs(t.far-b.z)<.24))strike(t,1);
  }
  function tick(s,w,input,dt){
    const b=s.bath;
    b.steam=Math.max(0,b.steam-dt);b.wet=Math.max(0,b.wet-dt);
    b.wetFeet=Math.max(0,b.wetFeet-dt);
    const site=find(w,'banya');
    const zone=site&&bathZone(s,site);
    b.inside=!!zone?.inside;b.hot=!!zone?.hot;
    if(b.hot)b.warmth=Math.min(1,(b.warmth||0)+dt*.22);
    else if(b.warmth)b.warmth=Math.max(0,b.warmth-dt*.063);
    if(b.bare&&(s.drive.id||!site||Math.hypot(s.player.x-site.x,s.player.z-site.z)>14))delete b.bare;
    if(b.seated&&(!b.hot||s.drive?.id))b.seated=false;
    if(b.seated){s.player.moving=s.player.sprinting=false;return true;}
    const view=s.tennis;
    if(!view.active)return false;
    const group=rounds.get(s),t=group?.t||view;
    if(group){
      if(group.players[group.turn]===s){
        if(group.side<0)t.aim=clamp(input.strafe||0,-1,1);
        else t.awayAim=-clamp(input.strafe||0,-1,1);
      }
      if(group.players[0]!==s)return true;
    }else if(t.reverse){
      const home=partners.get(s);
      if(!home){leave(s);return false;}
      home.tennis.awayAim=-clamp(input.strafe||0,-1,1);
      return true;
    }else t.aim=clamp(input.strafe||0,-1,1);
    // Substep independently of framerate so the ball cannot skip over the net.
    for(let left=dt;left>1e-8;){
      const part=Math.min(1/180,left);left-=part;
      t.buffer=Math.max(0,t.buffer-part);t.reply=Math.max(0,t.reply-part);
      t.swing=Math.max(0,t.swing-part);t.counter=Math.max(0,t.counter-part);
      if(t.phase==='play'||t.phase==='fall'){
        const before=t.hits;
        advance(t,part);
        if(group&&before!==t.hits)rotate(group);
      }else if(t.phase==='pause'){
        const ball=t.ball;
        travel(ball,part);
        if(ball.h<R){ball.h=R;ball.vh=-ball.vh*.37;}
        if((t.delay-=part)<=0){
          ready(t);
          if(group)lineUp(group,(group.turn+1)%group.players.length);
        }
      }
    }
    if(group)syncRound(group,dt);
    else {
      placePlayer(s,t);
      if(t.mode==='duel')mirror(s);
    }
    return true;
  }
  globalThis.Pastimes={prepare,boxes,pointer,tick,actions,interact,pair,circle,leave};
})();
