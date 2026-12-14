(() => {
  'use strict';
  function check(condition,message){if(!condition)throw Error('Посад · '+message);}
  const s=Life.create(74),w=Life.world(s),p=s.player;
  const guest=Life.create(74,'other'),third=Life.create(74,'third');
  for(const q of [guest,third])Life.share(s,q);
  function at(x,z,q=s){
    check(FleetRules.walkable(s,w,x,z),'преграда '+[x,z]);
    Object.assign(q.player,{x,z});
  }
  function act(id,q=s){
    const answer=Life.interact(q,w,id,[s,guest,third].filter(person=>person!==q));
    check(answer.ok,id+' '+answer.message+' '+[q.player.x,q.player.z]);
  }
  function step(n,controls={}){
    for(let i=0;i<n;i++){
      s.elapsed+=.05;
      for(const actor of [s,guest,third]){
        actor.elapsed=s.elapsed;
        Town.tick(actor,w,actor===s?controls:{},.05,[s,guest,third]);
      }
    }
  }
  for(const name of ['orbit','billiards','parcel','trains','cinema','shopfloor','subway','sledhill','poolside','lift333','lift391']){
    const t=w.sites.find(o=>o.id==='town-'+name);
    check(t&&FleetRules.walkable(s,w,t.x,t.z),'точка '+name);
  }
  // Follow the routes through the actual collision map. This catches
  // an accessible marker with a wall separating it from the entrance.
  function path(...via){
    for(let i=1;i<via.length;i++){
      const [x,z]=via[i-1],dx=via[i][0]-x,dz=via[i][1]-z;
      const n=Math.ceil(Math.hypot(dx,dz)*5);
      for(let j=0;j<=n;j++)at(x+dx*j/n,z+dz*j/n);
    }
  }
  path([453,-90],[453,-95.31],[442,-95.31],[442,-104.24],[438,-104.24],[438,-99.3]);
  path([453,-95.31],[467,-95.31],[467.31,-96.8],[466.45,-96.8],[463,-96.8]);
  path([460,-95.31],[460,-100],[466.45,-100],[466.45,-102.81],[463,-102.81]);
  path([485,-94],[485,-100.9],[487.15,-100.9],[487.15,-101.33]);
  path([486,-107],[486,-117]);
  at(184.45,46.13);act('town-take-tea');check(s.held==='tea','чайная на Купеческой');
  at(204.45,46.13);act('town-leaflet');act('town-leaflet');check(p.leaflet===2,'буклет');
  at(224.45,46.13);act('town-take-camera');check(s.held==='camera','фотосалон');
  at(333,-113.49);at(333.62,-113.51,guest);
  act('town-board-lift');act('town-board-lift',guest);
  check(p.x!==guest.player.x,'разные места в кабине');
  check(!Town.interact(s,w,'town-level-11').ok,'этаж вне дома');
  act('town-level-8');step(50);
  check(p.inCabin&&p.lift>1&&p.lift<23&&p.lift===guest.player.lift,'общая кабина в движении');
  check(!Town.interact(guest,w,'town-out').ok,'двери между этажами');
  step(149);at(333,-113.48,third);
  check(!Town.interact(third,w,'town-call',[s,guest]).ok,'нельзя отозвать занятую кабину');
  const save=Life.restore(JSON.stringify(s));check(save,'прочитать сохранение лифта');
  const savedMap=Life.world(save);
  check(!save.player.flat&&!save.player.inCabin&&FleetRules.walkable(save,savedMap,save.player.x,save.player.z),'безопасный выход после загрузки');
  act('town-out');act('town-out',guest);
  check(!p.inCabin&&p.level===8&&guest.player.x!==p.x,'верхняя площадка');
  step(30,{forward:1,yaw:Math.PI});
  check(p.z<=-111.47,'не пройти сквозь окно');
  at(333,-113.48,third);act('town-call',third);step(180);
  act('town-call');step(180);act('town-board-lift');act('town-level-0');step(180);act('town-out');
  check(!p.flat&&!p.lift,'возврат со смотровой');
  act('town-stairs',guest);
  at(250,-43);act('town-descend');check(p.lift< -3,'внизу');
  step(70,{forward:1,yaw:0});act('town-take-water');step(85,{forward:1,yaw:0});act('town-ascend');
  check(!p.flat&&p.z===-69,'выйти на противоположной стороне');
  at(445,-87.49);
  s.season='summer';check(!Town.interact(s,w,'town-slide').ok,'горка только зимой');
  s.season='winter';act('town-slide');step(54);
  check(!p.flat&&p.z> -70&&!p.lift,'ледяная горка');
  at(438,-104.24);act('town-power-pc');act('town-message');check(s.town.terminals===1&&guest.events.length,'клуб');
  at(438.7,-99.3);act('town-play');check(s.town.movie,'проектор');
  at(438.71,-99.3,guest);act('town-watch');act('town-watch',guest);
  check(p.z!==guest.player.z,'разные кресла');
  act('town-play',guest);check(!s.town.movie,'пульт работает из кресла');
  act('town-rise');act('town-rise',guest);
  at(485,-100.9);act('town-take-planks');
  at(487.15,-101.33);const prev=p.outfit||0;act('town-try');check(p.outfit!==prev,'смена куртки');
  at(-379,-446);act('town-departure');
  at(-360,998.4);act('town-power');check(s.town.shops,'цех');
  for(let z=982;z<1004;z+=.4)for(const x of [-362,-360,-358])check(FleetRules.walkable(s,w,x,z),'свободный заезд в цех');
  at(463,-102.81);at(463,-105.23,guest);at(463,-96.8,third);
  act('club-pool');act('club-pool',guest);act('club-pool',third);
  check(s.club.table===guest.club.table&&third.club.table!==s.club.table,'столы не пересекаются');
  check(s.club.table.parlor===1&&third.club.table.parlor===2,'номера залов');
  act('club-shoot');step(12);
  check(!third.club.table.moving,'свой матч');
  act('club-quit');act('club-quit',guest);act('club-quit',third);
  at(340,-86.68);at(340.1,-86.69,guest);act('town-swing');
  check(!Town.interact(guest,w,'town-swing',[s]).ok,'место на качелях занято');
  step(14,{forward:1});check(p.lift>.03&&p.z> -88,'подъём качелей');
  act('town-rise');check(!p.lift&&!p.townSeat,'встать с качелей');
  at(485.1,-117);p.heading=Math.PI/2;
  check(!Town.interact(third,w,'town-kick').ok,'удар из другого зала');
  const ball=s.town.streetBall;act('town-kick');step(20);
  check(ball.score[0]===1&&ball.lock>0,'гол');
  step(40);check(ball.x===486&&ball.z===-117&&!ball.dx,'розыгрыш после гола');
  p.heading=0;act('town-kick');step(17);
  check(ball.dz>0&&ball.score[0]===1,'отскок от борта');
  act('town-centre');act('town-layoff');step(6);
  check(ball.h<.2&&ball.dz<0,'низкий пас');
  at(250,-43);act('town-descend');Life.step(s,w,{forward:1,yaw:0},.2);
  check(p.lift< -3&&p.z< -46.6,'переход в полном игровом кадре');
  act('town-ascend');
})();
