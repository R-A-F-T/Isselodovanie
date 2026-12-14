// Upstairs games. The host owns the hidden stock and both hands. A view contains
// only its owner's choices and the public billiard table, never opponents' cards.
(() => {
  'use strict';
  const rooms=new WeakMap();
  const ok=(message='')=>({ok:true,message}), no=message=>({ok:false,message});
  const option=(id,label,enabled=true)=>({id:'club-'+id,label,enabled,reason:''});
  const clamp=(n,lo,hi)=>Math.max(lo,Math.min(hi,n));
  const names={pool:'Бильярд',cards:'Подкидной дурак',bones:'Домино'};
  const byTable=(p,x,w,d,z=-98.72)=>Math.hypot(Math.max(0,Math.abs(p.x-x)-w),Math.max(0,Math.abs(p.z-z)-d))<1.09;
  const parlor=p=>!p.upstairs&&p.x>458.64&&p.x<469.9&&p.z>-106.84&&p.z<-95.35?(p.z<-101?1:2):0;
  function choices(s){
    const p=s.player;
    const room=parlor(p);
    if((!room&&!p.upstairs)||p.transit||p.relax||s.drive?.id||s.tennis?.active)return [];
    if(room){
      const z=room===1?-104:-98;
      if(byTable(p,463,1.4,.725,z))return [option('pool',names.pool+' · зал '+room)];
      if(byTable(p,466.45,.60,.5,z))return [option('cards',names.cards),option('bones',names.bones)];
      return [];
    }
    const result=[];
    if(byTable(p,105,1.4,.725))result.push(option('pool',names.pool));
    if(byTable(p,108.45,.6,.5))result.push(option('cards',names.cards),option('bones',names.bones));
    return result;
  }
  function shuffle(stock){
    for(let i=stock.length-1;i>0;i--){
      const n=Math.floor(Math.random()*(i+1));
      [stock[n],stock[i]]=[stock[i],stock[n]];
    }
    return stock;
  }
  function draw(g,i){g.hands[i].push(g.stock.pop());}
  const SUIT=['♠','♣','♥','♦'],RANK=['6','7','8','9','10','В','Д','К','Т'];
  const suit=c=>Math.floor(c/9), rank=c=>c%9;
  const card=c=>RANK[rank(c)]+SUIT[suit(c)];
  const trump=(g,c)=>suit(c)===g.trump;
  const beats=(g,a,b)=>suit(a)===suit(b)?a>b:trump(g,a);
  const tile=t=>'['+t[0]+' | '+t[1]+']';
  function deal(g){
    g.turn=0;g.end=false;g.win=-1;g.note='';g.idle=0;g.go=.6;
    if(g.kind==='pool'){
      g.table=rack();g.table.parlor=g.parlor;
      return;
    }
    g.hands=[[],[]];g.stock=[];
    if(g.kind==='cards'){
      g.stock=shuffle(Array.from({length:36},(_,i)=>i));
      g.trump=suit(g.stock[0]);g.bout=[];g.attacker=0;g.open=-1;g.cap=6;
    }else{
      for(let i=0;i<7;i++)for(let j=i;j<7;j++)g.stock.push([i,j]);
      shuffle(g.stock);
      g.ends=null;g.blocked=0;
    }
    for(let i=0;i<(g.kind==='cards'?6:7);i++){draw(g,0);draw(g,1);}
    if(g.kind==='cards'){
      const low=g.hands.map(h=>Math.min(...h.filter(c=>trump(g,c)),36));
      g.turn=g.attacker=low[1]<low[0]?1:0;
    }
  }
  function finish(g,win){
    g.end=true;g.win=win;
  }
  function cardActions(g){
    const h=g.hands[g.turn], defending=g.open>=0;
    const legal=h.map((c,i)=>({i,c})).filter(({c})=>defending?beats(g,c,g.open):
      !g.bout.length||g.bout.some(v=>rank(v)===rank(c)));
    legal.sort((a,b)=>(trump(g,a.c)-trump(g,b.c))||rank(a.c)-rank(b.c));
    const out=legal.map(({i,c})=>option('card-'+i,(defending?'Отбиться · ':g.bout.length?'Подкинуть · ':'Ход · ')+card(c)));
    if(defending)out.push(option('take','Взять карты'));
    else if(g.bout.length)out.push(option('done','Бито'));
    return out;
  }
  function closeBout(g,take){
    const a=g.attacker,d=1-a;
    if(take)g.hands[d].push(...g.bout);
    for(const i of [a,d])while(g.stock.length&&g.hands[i].length<6)draw(g,i);
    g.bout=[];g.open=-1;
    g.note=take?'Взято':'Бито';
    if(!g.hands[a].length||!g.hands[d].length){
      finish(g,g.hands[a].length===g.hands[d].length?-1:g.hands[a].length?d:a);return;
    }
    g.turn=g.attacker=take?a:d;
    g.cap=Math.min(6,g.hands[1-g.turn].length);
  }
  function playCard(g,id){
    if(id==='take'||id==='done'){closeBout(g,id==='take');return;}
    const c=g.hands[g.turn].splice(+id.split('-')[1],1)[0];
    g.bout.push(c);g.note=card(c);
    g.open=g.open<0?c:-1;
    g.turn=1-g.turn;
    if(g.open<0&&(g.bout.length===2*g.cap||!g.hands[g.attacker].length))closeBout(g,false);
  }
  function dominoActions(g){
    const moves=[];
    for(const [i,t] of g.hands[g.turn].entries()){
      if(!g.ends)moves.push(option('tile-'+i+'-0','Положить '+tile(t)));
      else for(let j=0;j<2;j++){
        if(j&&g.ends[0]===g.ends[1])continue;
        if(t.includes(g.ends[j]))moves.push(option('tile-'+i+'-'+j,(j?'Справа  ':'Слева  ')+tile(t)));
      }
    }
    return moves.length?moves:g.stock.length?[option('draw','Взять с базара')]:[option('pass','Пропустить ход')];
  }
  function playDomino(g,id){
    if(id==='draw'){draw(g,g.turn);return;}
    if(id==='pass'){
      if(++g.blocked>=2){
        const [a,b]=g.hands.map(h=>h.reduce((n,[x,y])=>n+x+y,0));
        finish(g,a===b?-1:a<b?0:1);return;
      }
    }else{
      g.blocked=0;
      const [,index,side]=id.split('-');
      const t=g.hands[g.turn].splice(+index,1)[0];
      if(!g.ends)g.ends=t;
      else g.ends[side]=t[+(t[0]===g.ends[side])];
      if(!g.hands[g.turn].length){finish(g,g.turn);return;}
    }
    g.turn=1-g.turn;
  }

  // Ten object balls. A turn lasts until all balls stop. Potting the cue
  // passes the turn and returns it to a free patch in the starting half.
  const R=.032,X=1.285,Z=.628;
  const pockets=[[-X,-Z],[0,-Z],[X,-Z],[-X,Z],[0,Z],[X,Z]];
  function rack(){
    const ball=(x,z)=>({x,z,vx:0,vz:0,out:false});
    const balls=[ball(-.73,0)];
    for(let row=0;row<4;row++)for(let i=0;i<=row;i++)
      balls.push(ball(.55+row*R*1.76,(i-row/2)*R*2.03));
    return {balls,power:.78,angle:0,moving:false,elapsed:0,turnRate:0,goals:[0,0],score:0};
  }
  function poolShot(t){
    const cue=t.balls[0],speed=1.25+t.power*3.85;
    cue.vx=speed*Math.cos(t.angle);cue.vz=speed*Math.sin(t.angle);
    t.moving=true;t.elapsed=0;t.score=t.turnRate=0;
  }
  function roll(t,dt){
    let motion=false;
    for(const b of t.balls){
      if(b.out)continue;
      b.x+=b.vx*dt;b.z+=b.vz*dt;
      if(pockets.some(([x,z])=>(b.x-x)**2+(b.z-z)**2<.079**2)){
        b.out=true;b.vx=b.vz=0;
        if(b!==t.balls[0])t.score++;
        continue;
      }
      if(Math.abs(b.x)>X-R){b.x=Math.sign(b.x)*(X-R);b.vx*=-.79;}
      if(Math.abs(b.z)>Z-R){b.z=Math.sign(b.z)*(Z-R);b.vz*=-.79;}
      const v=Math.hypot(b.vx,b.vz);
      if(v){
        const k=Math.max(0,1-(.34/v+.23)*dt);
        b.vx*=k;b.vz*=k;
        if(k>0)motion=true;
      }
    }
    for(let i=0;i<t.balls.length;i++){
      const a=t.balls[i];if(a.out)continue;
      for(let j=i+1;j<t.balls.length;j++){
        const b=t.balls[j];if(b.out)continue;
        const dx=b.x-a.x,dz=b.z-a.z;
        if(dx*dx+dz*dz>=4*R*R)continue;
        const d=Math.hypot(dx,dz),nx=d?dx/d:1,nz=d?dz/d:0;
        const delta=R-d/2;
        a.x-=nx*delta;a.z-=nz*delta;b.x+=nx*delta;b.z+=nz*delta;
        const force=.975*((a.vx-b.vx)*nx+(a.vz-b.vz)*nz);
        if(force>0){
          a.vx-=nx*force;a.vz-=nz*force;b.vx+=nx*force;b.vz+=nz*force;
          motion=true;
        }
      }
    }
    t.elapsed+=dt;
    return motion&&t.elapsed<9;
  }
  function settle(g){
    const t=g.table,b=t.balls[0],scratch=b.out;
    for(const o of t.balls)o.vx=o.vz=0;
    if(scratch){
      b.out=false;
      for(let i=0;i<20;i++){
        b.x=-.73-(i%4)*.1;b.z=(Math.floor(i/4)-2)*.11;
        if(!t.balls.some(o=>o!==b&&!o.out&&Math.hypot(o.x-b.x,o.z-b.z)<R*2.01))break;
      }
    }
    t.moving=false;t.goals[g.turn]+=t.score;
    if(t.goals[0]+t.goals[1]===10){
      finish(g,t.goals[0]===5?-1:t.goals[0]>5?0:1);return;
    }
    if(!t.score||scratch)g.turn=1-g.turn;
    g.go=1;
  }
  function computerShot(t){
    const b=t.balls[0];
    let best=Infinity,angle=0;
    for(const o of t.balls.slice(1)){
      if(o.out)continue;
      for(const [x,z] of pockets){
        const l=Math.hypot(o.x-x,o.z-z);
        const dx=(o.x-x)/l,dz=(o.z-z)/l;
        const u=o.x+2*R*dx-b.x,v=o.z+2*R*dz-b.z;
        const d=Math.hypot(u,v);
        const cost=l+d+2*(1+(u*dx+v*dz)/d);
        if(cost<best){best=cost;angle=Math.atan2(v,u);}
      }
    }
    t.angle=angle+.039*Math.sin(t.goals[0]*2+t.goals[1]+b.x);
    t.power=.52;poolShot(t);
  }
  function summary(g,i){
    if(g.end)return (g.win<0?'Ничья':g.win===i?'Вы победили':'Партия за соперником')+' · E — ещё раз';
    const turn=i===g.turn?'Ваш ход':g.players[1-i]?'Ход друга':'Ход соперника';
    if(g.kind==='pool'){
      const t=g.table,score=t.goals[i]+' : '+t.goals[1-i];
      return score+'   ·   '+(t.moving?'Шары в движении':turn+'   ·   '+Math.round(100*t.power)+'%   ·   A/D прицел   W/S сила   E удар');
    }
    if(g.kind==='cards')return turn+' · козырь '+SUIT[g.trump]+' · '+(g.open>=0?'отбить '+card(g.open):g.note)+' · в колоде '+g.stock.length+' · удерживайте E рука';
    return turn+' · '+(g.ends?'края '+g.ends.join(' / '):'первый камень')+' · базар '+g.stock.length+' · удерживайте E кости';
  }
  function publish(g){
    for(const [i,p] of g.players.entries()){
      if(!p)continue;
      p.club={active:true,kind:g.kind,parlor:g.parlor,hint:summary(g,i),table:g.kind==='pool'?g.table:undefined};
    }
  }
  function actions(s){
    const g=rooms.get(s);
    if(!g)return choices(s);
    const out=[];
    const i=g.players.indexOf(s);
    if(g.end)out.push(option('again','Сыграть ещё раз'));
    else if(g.turn!==i)out.push(option('wait',summary(g,i),false));
    else if(g.kind==='pool')out.push(option('shoot','Ударить кием',!g.table.moving));
    else if(g.kind==='cards')out.push(...cardActions(g));
    else out.push(...dominoActions(g));
    out.push(option('quit','Встать из-за стола'));
    if(!g.end&&g.kind!=='pool'){
      const h=g.hands[i];
      out.push(option('hand',h.map(g.kind==='cards'?card:tile).join('   ')||'Рука пуста',false));
      out.push(option('count','У соперника · '+g.hands[1-i].length,false));
    }
    return out;
  }
  function leave(s){
    const g=rooms.get(s);
    s.club=null;rooms.delete(s);
    if(!g)return;
    const i=g.players.indexOf(s);
    g.players[i]=null;
    const partner=g.players[1-i];
    if(partner){g.leader=partner;g.go=1;respond(g);publish(g);}
  }
  function play(g,id){
    if(g.kind==='cards')playCard(g,id);
    else if(g.kind==='bones')playDomino(g,id);
    else poolShot(g.table);
    g.go=.67;
  }
  // The local actions menu pauses simulation time. Resolve the computer's
  // response immediately in turn-based games so the menu never deadlocks.
  function respond(g){
    if(g.kind==='pool')return;
    for(let i=0;i<64&&!g.end&&!g.players[g.turn];i++){
      const moves=g.kind==='cards'?cardActions(g):dominoActions(g);
      play(g,moves[0].id.slice(5));
    }
  }
  function interact(s,w,id,others=[]){
    if((!s.player.upstairs&&!parlor(s.player))||!actions(s).some(a=>a.id===id&&a.enabled))return no('Этот ход недоступен.');
    const key=id.slice(5);
    let g=rooms.get(s);
    if(!g){
      const location=parlor(s.player);
      const occupied=(others||[]).map(p=>rooms.get(p)).find(r=>r&&r.parlor===location&&(r.kind==='pool')===(key==='pool'));
      if(occupied){
        if(occupied.kind!==key||occupied.players.every(Boolean))return no('Этот стол уже занят.');
        g=occupied;g.players[g.players.indexOf(null)]=s;rooms.set(s,g);
      }else{
        g={players:[s,null],kind:key,leader:s,parlor:location};rooms.set(s,g);deal(g);
      }
      respond(g);publish(g);
      return ok(names[key]+(occupied?' · вдвоём':' · за второй стул может сесть друг'));
    }
    if(key==='quit'){leave(s);return ok('Вы встали из-за стола.');}
    if(key==='again')deal(g);
    else play(g,key);
    respond(g);publish(g);return ok();
  }
  function tick(s,w,input,dt){
    const g=rooms.get(s);
    if(!g){s.club=null;return;}
    s.player.moving=s.player.sprinting=false;
    if(g.end)return;
    const t=g.table;
    if(t&&!t.moving&&g.players[g.turn]===s){
      const k=clamp(input.strafe||0,-1,1);
      t.turnRate=k?Math.min(1,t.turnRate+dt*1.93):0;
      t.angle=(t.angle+k*(.43+t.turnRate*t.turnRate*2.29)*dt)%(Math.PI*2);
      t.power=clamp(t.power+clamp(input.forward||0,-1,1)*dt*.48,0,1);
      if(k||input.forward)publish(g);
    }
    if(g.leader!==s)return;
    if(t?.moving){
      let left=dt;
      while(left>1e-8){
        const part=Math.min(1/240,left);left-=part;
        if(!roll(t,part)){settle(g);publish(g);break;}
      }
    }else if(!g.players[g.turn]&&(g.go-=dt)<=0){
      if(t)computerShot(t);
      else respond(g);
      publish(g);
    }
  }
  globalThis.Club={actions,interact,tick,leave};
})();
