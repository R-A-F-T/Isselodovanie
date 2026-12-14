// The same host validates dashboard, phone and roadside actions, including
// direct interaction RPCs. Friends only send choices, never positions.
(() => {
  'use strict';
  const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
  const still=c=>Math.hypot(c.speed,c.slip)<.35;
  const car=c=>c&&!['bike','moped','quad','camper','tractor','sled','izh'].includes(c.model);
  const wheels={summer:'Летние',winter:'Зимние',studded:'Шипованные',offroad:'Внедорожные'};
  const kit={digWheel:'shovel',dig:'shovel',boards:'planks',jump:'jump_leads'};
  const tool=(s,c,k)=>s.bag.find(o=>o.item===k)||(c.trunk&&c.cargoData?.find(o=>o.item===k));
  const ok=message=>({ok:true,message}),fail=message=>({ok:false,message});
  function hint(s,w){
    if(!s.drive.id||s.drive.seat!=='driver')return '';
    const c=s.vehicles.find(v=>v.id===s.drive.id);
    if(!car(c)||c.flipped)return '';
    if(c.submersion)return 'Лёд проломился   ·   K — помощь или P — вернуть на дорогу';
    if(c.lakeStress>.025)return 'Трещины! Уезжайте к берегу   ·   '+Math.round(c.lakeStress*100)+'%';
    if(c.starter>0)return 'Холодный пуск   ·   стартер';
    if(c.copilotBrake>0)return 'Пассажир дёрнул ручник!';
    if(c.anchor)return 'Лебёдка   ·   Пробел — остановить';
    if(c.tow||s.vehicles.some(v=>v.tow===c.id)){
      const strain=Math.round(100*c.tension);
      return (strain>=80?'Сбавьте газ!':'Трос')+'   ·   натяжение '+strain+'%'+(c.tow?'   ·   удерживайте E':'   ·   Пробел — отцепить');
    }
    if(!c.ignition&&c.battery<=0)return 'Сел аккумулятор   ·   провода от соседней машины или помощь по K';
    if(c.stuck)return 'Увязли   ·   W / S в раскачку, лопата снаружи или помощь по K';
    if(c.manual)return (c.ignition?'МКПП':'Заглохли')+'   ·   '+(c.shifter<0?'R':c.shifter||'N')+'   ·   Shift — сцепление, «,» и «.» — передачи';
    if(still(c)&&FleetRules.atService(w,c))return (wheels[c.tyres]||wheels.summer)+' шины'+(c.chains?' с цепями':'')+'   ·   удерживайте E для смены';
    return '';
  }
  const waiting=(s,c)=>car(c)&&!c.flipped&&dist(s.player,c)<4.4&&still(c);
  function options(s,w,c){
    if(!car(c)||c.shopRaise>0||c.shopLift>0||c.bedRide||s.drive.id&&s.drive.id!==c.id||s.drive.seat==='boot'&&s.drive.id)return [];
    const rows=[],add=(id,label,reason='')=>rows.push({id:'rescue-'+id,label,enabled:!reason,reason});
    const driver=s.drive.id===c.id&&s.drive.seat==='driver',walk=!s.drive.id;
    if(!walk&&c.model==='bmw')add('sunroof',c.sunroof?'Закрыть люк':'Открыть люк');
    if(s.drive.id===c.id&&s.drive.seat==='passenger')add('copilot','Дёрнуть ручник',c.copilotUntil>s.elapsed?'Дайте водителю выровнять машину.':'');
    if(driver&&c.anchor)add('winch','Отцепить лебёдку');
    if(!waiting(s,c)||!driver&&!walk)return rows;
    if(walk&&!FleetRules.passage(s,w,c,s.player,c))return rows;
    if(c.dents?.length)add('inspect','Осмотреть кузов · '+Math.round(c.health)+'%');
    if(s.season==='winter'||c.chains)add('chains',c.chains?'Снять цепи':'Надеть цепи');
    if(driver){
      if(FleetRules.atService(w,c)){
        for(const [type,title] of Object.entries(wheels))
          add('tyres-'+type,title+' шины'+(type===c.tyres?'   ✓':''),type===c.tyres?'Уже стоят':'');
      }
      if(!c.anchor&&['niva','uaz','niva21213','uaz469','kamaz'].includes(c.model))add('winch','Лебёдка · за дерево впереди');
      add('manual',c.manual?'Включить автомат':'Включить механическую коробку');
      add('mirror-left','Зеркала · повернуть влево');
      add('mirror-right','Зеркала · повернуть вправо');
      add('mirror-up','Зеркала · поднять');
      add('mirror-down','Зеркала · опустить');
      add('mirror-reset','Зеркала · заводское положение');
      add('bass',c.subwoofer?'Выключить сабвуфер':'Включить сабвуфер');
    }else{
      const missing=id=>tool(s,c,kit[id])?'':'Возьмите в гараже или откройте багажник с инструментом.';
      if(s.season==='winter'){
        const near=FleetRules.wheelTarget(s,c);
        if(dist(s.player,near.at)<=2.1){
          add('digWheel','Лопата · '+near.name+' колесо',missing('digWheel'));
          add('kick-ice','Сбить наледь ногой · '+near.name+' колесо');
        }
        add('dig','Лопата · расчистить выезд',missing('dig'));
        add('boards','Подложить доски под колёса',missing('boards'));
      }
      add('push','Толкнуть с этой стороны');
      if(!c.ignition&&!c.barnFind&&!c.submersion)add('jump','Прикурить от соседней машины',missing('jump'));
    }
    return rows;
  }
  function toggleWinch(s,w,c){
    if(c.anchor){c.anchor=null;return ok('Трос лебёдки смотан.');}
    if(!c.ignition||c.tow||s.vehicles.some(v=>v.tow===c.id))return fail('Сначала заведите двигатель и снимите буксировочный трос.');
    let best=null,score=Infinity;
    for(const t of w.solids||[]){
      if(!t.tree)continue;
      const d=dist(t,c);
      const forward=((t.x-c.x)*Math.sin(c.heading)-(t.z-c.z)*Math.cos(c.heading))/d;
      if(d<3.1||d>19||forward<.67)continue;
      const cost=.24*d+12*(1-forward);
      if(cost<score){score=cost;best=t;}
    }
    if(!best)return fail('Нужно дерево в пределах 19 м перед капотом.');
    c.anchor={x:best.x,z:best.z,until:s.elapsed+15};
    return ok('Лебёдка тянет · пробел для остановки.');
  }
  function action(s,w,c,id){
    if(['rescue-clutch','rescue-unclutch','rescue-up','rescue-down'].includes(id)){
      if(!car(c)||s.drive.id!==c.id||s.drive.seat!=='driver'||c.flipped||c.shopRaise>0||c.shopLift>0)return fail('Нужно быть за рулём.');
      return FleetRules.shift(c,id.slice(7));
    }
    const row=options(s,w,c).find(r=>r.id===id);
    if(!row?.enabled)return fail(row?.reason||'Действие сейчас недоступно.');
    const key=id.slice(7);
    if(key.startsWith('tyres-'))return FleetRules.changeTyres(s,w,c,key.slice(6));
    if(key==='manual')return FleetRules.shift(c,key);
    if(key==='copilot'){c.copilotBrake=.91;c.copilotUntil=s.elapsed+5;return ok('Ручник схвачен на секунду!');}
    if(key==='inspect'){
      const [end,side,,at]=c.dents[c.dents.length-1];
      const where=[end>0?'спереди':end<0?'сзади':'',side>0?'справа':side<0?'слева':''].filter(Boolean).join(' ');
      const report='Удар '+where+' · '+Math.max(0,Math.round(c.odometer-at*.1))+' м назад';
      return ok(report+' · повреждения '+c.frontDamage+'% спереди, '+c.rearDamage+'% сзади, '+c.leftDamage+'% слева, '+c.rightDamage+'% справа.');
    }
    if(key.startsWith('mirror-')){
      if(key==='mirror-reset')c.mirrorYaw=c.mirrorPitch=0;
      else if(key==='mirror-up'||key==='mirror-down')c.mirrorPitch=Math.max(-.21,Math.min(.21,c.mirrorPitch+(key==='mirror-up'?.0525:-.0525)));
      else c.mirrorYaw=Math.max(-.32,Math.min(.32,c.mirrorYaw+(key==='mirror-left'?.053:-.053)));
      return ok('Зеркала · по горизонтали '+Math.round(c.mirrorYaw*57.2958)+'°, по вертикали '+Math.round(c.mirrorPitch*57.2958)+'°');
    }
    if(key==='kick-ice'){
      const q=FleetRules.wheelTarget(s,c),i=(q.end<0?2:0)+(q.side>0?1:0);
      if(!c.glass?.arches?.[i])return fail('Арка уже чистая.');
      c.glass.arches[i]=0;c.glass.kick=i;c.glass.kickTime=s.elapsed;
      return ok('Сбили лёд · '+q.name+' колесо.');
    }
    if(key==='winch')return toggleWinch(s,w,c);
    if(key==='bass'){c.subwoofer=!c.subwoofer;return ok(c.subwoofer?'Сабвуфер включён.':'Сабвуфер выключен.');}
    if(key==='sunroof'){c.sunroof=!c.sunroof;return ok(c.sunroof?'Люк открыт.':'Люк закрыт.');}
    let answer;
    if(key==='jump'){
      const donor=s.vehicles.find(v=>v!==c&&car(v)&&v.ignition&&still(v)&&dist(v,c)<6.5);
      if(!donor)return fail('Поставьте рядом вторую машину с работающим двигателем.');
      c.battery=.45;c.ignition=true;c.rpm=1050;
      answer=ok('Двигатель запущен от '+donor.name+'.');
    }else answer=FleetRules[key](s,w,c);
    if(answer.ok&&kit[key])Things.wear(tool(s,c,kit[key]));
    return answer;
  }
  function tick(s,w,dt,players){
    snowplay(s,w);
    for(const c of s.vehicles){
      if(!car(c))continue;
      if(c.battery==null)c.battery=1;
      if(c.ignition&&c.battery<1)c.battery=Math.min(1,c.battery+dt/95);
      if(!c.ignition&&(c.lights||c.interior||c.station)){
        c.battery=Math.max(0,c.battery-dt/(s.season==='winter'?180:360));
        if(!c.battery)c.lights=c.interior=c.station=false;
      }
      if(c.anchor){
        if(!c.ignition||c.flipped||c.tow||s.elapsed>c.anchor.until||dist(c,c.anchor)<3||dist(c,c.anchor)>20||
          !players.some(q=>q.drive.id===c.id&&q.drive.seat==='driver'))c.anchor=null;
        else FleetRules.winchStep(s,w,c,dt);
      }
    }
    for(const p of players)if(p.player.sos&&p.player.sos<=s.elapsed)p.player.sos=0;
  }
  function servicePhone(s,w,key,others){
    if(key==='sos'){
      const cancel=s.player.sos>s.elapsed;
      s.player.sos=cancel?0:s.elapsed+120;
      if(!cancel)for(const q of others){
        q.events.push('SOS · '+s.player.id+' просит помощи · метка на карте');
        if(q.events.length>12)q.events.shift();
      }
      return ok(cancel?'Вызов отменён.':'Друзья видят вас на карте две минуты.');
    }
    if(key==='truck'&&!others.length&&s.drive.id&&s.drive.seat==='driver'){
      const c=s.vehicles.find(v=>v.id===s.drive.id);
      if(!c||!still(c))return fail('Остановитесь для эвакуации.');
      const result=FleetRules.action(s,w,c.id,'recover');
      if(result.ok){c.battery=1;c.anchor=null;}
      return result;
    }
    return fail('Помощь недоступна.');
  }
  // 7 printable bytes per cell. A flat string avoids creating thousands
  // of FJsonValue objects per frame. Coordinates are quarter metres.
  function pack(rows){
    let out='';
    for(const [x,z,cut] of rows){
      const X=x+8192,Z=z+8192,H=cut+128;
      if(X<0||X>=16384||Z<0||Z>=16384||H<0||H>=512)continue;
      out+=String.fromCharCode(48+(X>>8),48+((X>>2)&63),48+((X&3)<<4)+(Z>>10),
        48+((Z>>4)&63),48+((Z&15)<<2)+(H>>7),48+((H>>1)&63),48+(H&1));
    }
    return out;
  }
  // The host chooses the actual spot. Snow structures last for this winter
  // session and are capped, so four players cannot fill the whole map.
  function build(s,w){
    s.winterLife.figures=[];
    const pin=(name,x,z,title,hint)=>w.sites.push({kind:'landmark',id:'out-'+name,x,z,name:title,hint});
    const trail=(name,width,points)=>{
      for(let i=1;i<points.length;i++){
        const [x1,z1]=points[i-1],[x2,z2]=points[i];
        w.roads.push({x1,z1,x2,z2,width,name});
      }
    };
    trail('Еловый лог',3.3,[[-312,-283],[-345,-263],[-359,-220],[-376,-211],[-369,-177],
      [-389,-140],[-427,-153],[-443,-126],[-480,-119],[-520,-177]]);
    trail('К лагерю',3.4,[[-359,-220],[-340,-219],[-325,-211],[-325,-202]]);
    trail('За цехами',6,[[-404,1010],[-404,1027]]);
    trail('Каменский спуск',4.4,[[-520,740],[-577,733],[-610,756],[-610,785]]);
    trail('Каменский спуск',4.4,[[-610,829],[-610,897],[-574,939],[-520,1010]]);
    pin('logging',-369,-177,'Бездорожье · Еловый лог','Из Соснового бора по узкой лесной петле. У гаражей возьмите лопату и доски.');
    pin('camp',-325,-202,'Пионерлагерь «Кедр»','Сверните у Елового лога. Старый лагерь стоит на поляне к востоку от развилки.');
    pin('pad',-404,1046,'Дрифт · за цехами','Въезд с Промышленной. Зимой в середине площадки намёрз лёд.');
    pin('ford',-610,783,'Зимник · Каменка','По вешкам между берегами. Летом выбирайте мост восточнее переправы.');
    w.winterFord=true;
    // AlderWinterStops.inl. Open hangar, pioneer camp and drift court.
    function stopBox(x,z,width,depth,top){
      w.boxes.push({x,z,w:width,d:depth,top});
    }
    const hangar=(x,z,a,b,h)=>stopBox(312+x,-179+z,a,b,h);
    const cedar=(x,z,a,b,h)=>stopBox(-325+x,-180+z,a,b,h);
    const pad=(x,z,a,b,h)=>stopBox(-404+x,1046+z,a,b,h);
    hangar(0,-9.84,30,.32,6);
    hangar(-10,-8.84,6,1.66,1.5);
    hangar(12.1,-8.9,4.7,1.76,2.1);
    for(const side of [-1,1]){
      hangar(side*14.77,0,.46,20,5.9);
      hangar(side*11,9.76,8,.50,5.9);
      cedar(side*5,-19.8,.72,.72,5);
      cedar(side*13.4,-19.8,16,.22,1.4);
      // Two sleeping huts with walkable central aisles.
      cedar(side*18.5,-1,.21,14.4,3);
      for(const end of [-1,1]){
        cedar(side*15,-1+end*7.1,7.2,.22,3);
        cedar(side*11.5,-1+end*4.12,.21,6.12,3);
        cedar(side*17.27,-1+end*4,2.07,5.28,1);
      }
      cedar(side*3.55,9,4.6,.61,.8);
      cedar(side*3.55,11.4,4.6,.61,.8);
      pad(side*27.64,0,.72,43,1);
      pad(side*17,-21.64,22,.72,1);
      pad(side*17,21.64,22,.72,1);
    }
    cedar(0,17.4,12,5.8,2.8);
    cedar(15,13,5.4,2.2,2.7);

  }
  function sculpt(s,w,type,others){
    const g=s.winterLife;
    if(!g||s.season!=='winter'||s.drive.id)return fail('Выйдите на снег.');
    const p=s.player;
    if(type==='remove'){
      const nearest=g.figures.filter(f=>!f.hit&&dist(f,p)<3).sort((a,b)=>dist(p,a)-dist(p,b))[0];
      if(!nearest)return fail('Подойдите к постройке.');
      nearest.hit=s.elapsed||.001;return ok('Снег осыпался.');
    }
    const u=Math.sin(p.heading),v=Math.cos(p.heading),wall=type==='wall';
    const f={x:p.x+u*1.65,z:p.z-v*1.65,heading:p.heading,wall,owner:p.id};
    if(g.figures.length>=24)return fail('Уже построено 24 фигуры. Разберите одну у себя рядом.');
    if(Math.abs(f.x)>1795||Math.abs(f.z)>1795||!FleetRules.clear(s,w,f.x,f.z,wall?.98:.56)||
       others.some(q=>dist(q.player,f)<1.36)||g.figures.some(q=>!q.hit&&dist(q,f)<(q.wall&&wall?1.66:1.04)))
      return fail('Здесь тесно. Попробуйте на шаг в сторону.');
    g.figures.push(f);
    return ok(wall?'Стенка готова · поставьте следующую рядом.':'Снеговик готов!');
  }
  function snowplay(s,w){
    const g=s.winterLife;
    if(!g?.figures?.length)return;
    if(s.season!=='winter'){g.figures.length=0;return;}
    for(const f of g.figures){
      if(f.hit)continue;
      if(f.wall){
        // A wall shelters both teams. The ball passes over its parapet.
        const u=Math.sin(f.heading),v=Math.cos(f.heading);
        for(const b of g.snowballs){
          if(b.h>1.17)continue;
          const dx=b.x-f.x,dz=b.z-f.z;
          if(Math.abs(v*dx+u*dz)<1&&Math.abs(u*dx-v*dz)<.34)b.h=-1;
        }
      }
      for(const list of [s.vehicles,s.traffic])for(const c of list){
        if(f.hit||Math.abs(c.x-f.x)>6||Math.abs(c.z-f.z)>6||Math.abs(c.speed)<.35)continue;
        if(!FleetRules.vehicleContact(c,f,f.wall?.76:.41))continue;
        c.speed*=f.wall?.88:.97;
        f.hit=s.elapsed;
        f.direction=c.heading+(c.speed<0?Math.PI:0);
        f.speed=Math.min(8,Math.abs(c.speed)*.38);
      }
    }
    for(let i=g.figures.length-1;i>=0;i--)
      if(g.figures[i].hit&&s.elapsed-g.figures[i].hit>1.1)g.figures.splice(i,1);
  }
  globalThis.Rescue={build,sculpt,options,action,tick,servicePhone,pack,hint};
})();
