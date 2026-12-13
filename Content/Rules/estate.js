// The ground, lounge and swimming lane are separate collision layers. Positions
// use the same metre grid as the road. Only the host changes the garden objects.
(() => {
  'use strict';
  const clamp=(n,a,b)=>Math.max(a,Math.min(b,n));
  const ok=message=>({ok:true,message}), no=message=>({ok:false,message});
  const option=(id,label,reason='')=>({id:'estate-'+id,label,enabled:!reason,reason});
  const close=(p,x,z,r)=>Math.hypot(p.x-x,p.z-z)<=r;
  const gate={x:103,z:-90,w:5.2,d:.17};
  const floor=2.72;
  const stations={
    entrance:[103,-90,'Откатные ворота'],
    barbecue:[97.8,-104,'Мангал'],
    fridge:[100.92,-97.42,'Холодильник'],
    steps:[109,-92.1,'На второй этаж'],
    ladder:[107.9,-108.8,'Лестница бассейна'],
    swim:[105.86,-97.36,'Выплыть во двор'],
    sofa:[100.8,-98.65,'Диван'],dining:[94,-105.45,'Беседка'],
    terrace:[108,-101.67,'Балкон над бассейном'],
    upstairs:[105,-98.72,'Второй этаж'],lane:[108,-103,'Бассейн'],
    wash:[112.85,-99.1,'Летний душ'],
    fire:[95,-94.5,'У костра']
  };
  function build(s,w){
    const e=s.estate;
    const validCook=['shashlik','grilled_fish'].includes(e?.dish);
    s.estate={open:e?.open!==false,fridge:e?.fridge===true,fire:e?.fire!==false,
      dish:validCook?e.dish:'',flipped:validCook&&e.flipped===true,
      since:validCook&&Number.isFinite(e.since)?clamp(e.since,0,s.elapsed):s.elapsed,
      tv:e?.tv===true,tvStart:Number.isFinite(e?.tvStart)?clamp(e.tvStart,0,s.elapsed):s.elapsed,
      splash:-10,splashX:108,splashZ:-104,shower:-10};
    const box=(x,z,width,depth,top)=>w.boxes.push({x,z,w:width,d:depth,...(top?{top}:{})});
    // Perimeter with an opening wide enough for a car.
    box(90,-101,.16,22);box(115,-101,.16,22);
    box(102.5,-112,25,.16);box(95.2,-90,10.4,.16);box(110.3,-90,9.4,.16);
    if(!s.estate.open)w.boxes.push(gate);
    // Pool copings and the staircase rising from the south lawn.
    box(108,-102.6,4.23,12.58,1.08);box(109,-94.5,1.55,3.8);
    box(97.8,-104,1.34,.66,.92);box(95,-94.5,1.4,1.4,.42);
    box(94,-105.45,3.07,1.03,.82);
    for(const side of [-1,1]){
      box(94,-105.45+side*1.1,3.05,.44,.47);
      box(95,-94.5+side*1.76,2.1,.38,.45);
      for(const end of [-1,1])box(94+side*2.7,-105.45+end*2.26,.16,.16);
    }
    box(112.85,-99.85,1.68,.13);box(113.62,-99.1,.14,1.56);
    box(100.9,-97.4,.67,1.25);
    for(const name of ['barbecue','steps','ladder','fire']){
      const [x,z,title]=stations[name];
      w.sites.push({kind:'landmark',id:'estate-'+name,x,z,name:title});
    }
  }
  function share(host,p){p.estate=host.estate;}
  function station(s){
    const p=s.player;
    if(!s.estate||s.drive?.id||s.tennis?.active||s.bath?.seated)return '';
    if(p.transit)return 'steps';
    if(p.swimming)return 'lane';
    if(p.upstairs){
      if(p.z<=-100.74)return 'terrace';
      if(close(p,100.95,-98.65,1.43))return 'sofa';
      return 'upstairs';
    }
    if(p.relax)return p.relax;
    if(p.x<89||p.x>116||p.z< -113||p.z> -87)return '';
    if(Math.abs(p.x-103)<3.2&&Math.abs(p.z+90)<2.16)return 'entrance';
    if(close(p,109,-92.1,1.52)&&p.z>-93)return 'steps';
    if(close(p,107.9,-108.8,2.1)&&p.z< -108.6)return 'ladder';
    if(p.z< -96.55&&p.z> -98.12&&p.x>105.08&&p.x<105.87)return 'swim';
    if(close(p,100.92,-97.42,1.19)&&p.x>100.3&&p.z< -96.56&&p.z> -98.09)return 'fridge';
    if(close(p,97.8,-104,1.85))return 'barbecue';
    if(close(p,94,-105.45,2.56))return 'dining';
    if(close(p,112.85,-99.1,1.22)&&p.x<113.65&&p.z> -99.83)return 'wash';
    if(close(p,95,-94.5,2.65))return 'fire';
    return '';
  }
  function near(s,w){
    const key=station(s);
    if(!key)return null;
    const [x,z,name]=stations[key];
    return {kind:'estate',id:'estate-'+key,x,z,name};
  }
  function actions(s,w){
    const p=s.player,e=s.estate;
    if(p.transit)return [];
    const television=()=>option('tv',e.tv?'Выключить телевизор':'Включить телевизор');
    if(p.relax==='sofa')return [
      option('watch',p.tvZoom?'Отвести взгляд':'Смотреть телевизор вблизи'),
      television(),option('stand','Встать')];
    if(p.relax)return [option('stand','Встать')];
    if(p.upstairs&&s.club?.active)return Club.actions(s);
    const key=station(s);
    if(p.upstairs){
      const out=[];
      if(key==='terrace')out.push(option('dive','Прыгнуть в бассейн'));
      if(close(p,109,-96.8,1.07))out.push(option('descend','Спуститься во двор'));
      if(key==='sofa')out.push(television(),option('sit','Сесть на диван'));
      if(globalThis.Club)out.push(...Club.actions(s));
      if(!out.length)out.push(option('lounge','Бильярд и карты · выходы на юг и север','Подойдите к столу, балкону или лестнице.'));
      return out;
    }
    if(key==='lane'){
      const out=[];
      if(p.z> -99.15)out.push(option('inside','Вылезти в предбанник'));
      if(p.z< -106.67)out.push(option('outside','Вылезти во двор'));
      out.push(option('splash','Плеснуть водой'));
      return out;
    }
    if(key==='entrance')return [option('gate',e.open?'Закрыть ворота':'Открыть ворота')];
    if(key==='steps')return [option('climb','Подняться в бильярдную')];
    if(key==='ladder'||key==='swim')return [option('enter','Залезть в бассейн · WASD — плыть')];
    if(key==='wash')return [option('shower','Включить летний душ')];
    if(key==='dining')return [option('sit','Сесть за стол')];
    if(key==='fire')return [option('flame',e.fire?'Потушить костёр':'Разжечь костёр'),option('sit','Сесть на бревно')];
    if(key==='fridge')return e.fridge?[option('water','Взять холодную воду'),option('beer','Взять пиво'),option('cool','Закрыть холодильник')]:[option('cool','Открыть холодильник')];
    if(key==='barbecue'){
      if(!e.dish){
        const choices=[option('grill','Положить шашлык на угли')];
        if(s.inventory.fish>0)choices.unshift(option('fish','Запечь пойманную рыбу'));
        return choices;
      }
      const left=Math.ceil(e.since+(e.dish==='shashlik'?7:5)-s.elapsed-1e-7);
      if(left>0)return [option('wait',(e.flipped?'Вторая сторона':'Первая сторона')+' · '+left+' с','Дайте углям немного времени.')];
      return e.flipped?[option('serve',e.dish==='shashlik'?'Снять готовый шашлык':'Забрать рыбу с углей')]:[option('turn',e.dish==='shashlik'?'Перевернуть шампуры':'Перевернуть рыбу')];
    }
    return [];
  }
  const route=(p,kind,x,z,h,duration)=>{
    p.transit={kind,x0:p.x,z0:p.z,h0:p.lift||0,x,z,h,duration,t:0};
    p.sprinting=false;
  };
  function interact(s,w,id,others=[]){
    const p=s.player,e=s.estate,key=station(s);
    const choice=actions(s,w).find(v=>v.id===id);
    if(!choice?.enabled)return no(choice?.reason||'Подойдите поближе.');
    if(id.startsWith('club-'))return Club.interact(s,w,id,others);
    if(!Array.isArray(others))others=[];
    switch(id){
      case 'estate-gate':{
        if(e.open){
          if([s,...others].some(q=>Math.abs(q.player.x-103)<2.97&&Math.abs(q.player.z+90)<.5)||
             s.vehicles.some(v=>Math.abs(v.x-103)<5.2&&Math.abs(v.z+90)<2.8))return no('В проёме кто-то есть.');
          w.boxes.push(gate);
        }else{
          const at=w.boxes.indexOf(gate);
          if(at>=0)w.boxes.splice(at,1);
        }
        e.open=!e.open;
        return ok(e.open?'Ворота открыты.':'Ворота закрыты.');
      }
      case 'estate-grill':case 'estate-fish':{
        const fish=id==='estate-fish';
        if(fish&&!Things.consume(s,'fish'))return no('Сначала поймайте рыбу.');
        e.dish=fish?'grilled_fish':'shashlik';e.flipped=false;e.since=s.elapsed;
        return ok(fish?'Рыба на решётке. Через пять секунд переверните.':'Шампуры на мангале. Через семь секунд переверните.');
      }
      case 'estate-turn':e.flipped=true;e.since=s.elapsed;return ok('Осталась вторая сторона.');
      case 'estate-serve':
        if(!Things.add(s,e.dish))return no('Освободите место в карманах.');
        e.dish='';e.flipped=false;return ok('Готово. Можно есть или поделиться.');
      case 'estate-cool':e.fridge=!e.fridge;return ok(e.fridge?'В холодильнике вода и пиво.':'Холодильник закрыт.');
      case 'estate-water':case 'estate-beer':return Things.add(s,id==='estate-water'?'water':'okhota')?ok('Холодная бутылка в кармане.'):no('Нет места.');
      case 'estate-climb':route(p,'up',109,-96.88,floor,1.75);return ok('Наверху бильярд, карты и выход на балкон.');
      case 'estate-descend':
        if(!FleetRules.walkable(s,w,109,-92.1))return no('Выход с лестницы занят.');
        route(p,'down',109,-92.1,0,1.75);return ok('Возвращаемся во двор.');
      case 'estate-dive':route(p,'dive',108,-104.82,-.38,.83);return ok('Бомбочкой!');
      case 'estate-enter':
        route(p,'enter',key==='ladder'?107.9:106.82,key==='ladder'?-108.04:-97.44,-.38,.72);
        return ok('WASD — плыть · E у лестницы — вылезти.');
      case 'estate-inside':case 'estate-outside':{
        const inside=id==='estate-inside';
        const x=inside?105.24:107.9,z=inside?-97.44:-109.6;
        if(!FleetRules.walkable(s,w,x,z))return no('Край занят, попробуйте другой выход.');
        route(p,'exit',x,z,0,.7);return ok(inside?'В предбанник.':'На свежий воздух.');
      }
      case 'estate-splash':
        if(s.elapsed-e.splash<.6)return no('Секунду…');
        splash(s,others);return ok('Брызги во все стороны.');
      case 'estate-shower':e.shower=s.elapsed;s.bath.wetFeet=8;return ok('Ледяная вода!');
      case 'estate-flame':e.fire=!e.fire;return ok(e.fire?'Поленья затрещали.':'Угли затухли.');
      case 'estate-watch':
        if(!e.tv){e.tv=true;e.tvStart=s.elapsed;}
        p.tvZoom=!p.tvZoom;return ok(p.tvZoom?'E — отвести взгляд.':'');
      case 'estate-tv':
        e.tv=!e.tv;
        if(e.tv)e.tvStart=s.elapsed;
        else for(const q of [s,...others])q.player.tvZoom=false;
        return ok(e.tv?'Если видны цветные полосы, положите видео в Content/Movies/Dacha.mp4.':'Телевизор выключен.');
      case 'estate-sit':{
        const isSofa=key==='sofa',isFire=key==='fire';
        const side=p.z<stations[key][1]?-1:1;
        const seats=[0,-1,1].map(n=>isSofa?[100.83,-98.65+n*.73]:[stations[key][0]+n*.72,stations[key][1]+side*(isFire?1.76:1.1)]);
        const spot=seats.find(([x,z])=>!others.some(q=>close(q.player,x,z,.59)));
        if(!spot)return no('Все места заняты.');
        p.returnTo=[p.x,p.z];[p.x,p.z]=spot;p.relax=key;
        p.heading=isSofa?Math.PI/2:side>0?0:Math.PI;
        p.moving=p.sprinting=false;
        return ok('E — встать');
      }
      case 'estate-stand':{
        let [x,z]=p.returnTo;
        if(!p.upstairs&&!FleetRules.walkable(s,w,x,z)){
          let found=false;
          for(let j=0;j<16;j++){
            const a=j*Math.PI/8;
            if(FleetRules.walkable(s,w,x+Math.cos(a),z+Math.sin(a))){x+=Math.cos(a);z+=Math.sin(a);found=true;break;}
          }
          if(!found)return no('Попросите отойти от скамейки.');
        }
        Object.assign(p,{x,z,relax:'',returnTo:null,tvZoom:false});return ok('');
      }
      default:return no('Действие недоступно.');
    }
  }
  function splash(s,others){
    const p=s.player;
    Object.assign(s.estate,{splash:s.elapsed,splashX:p.x,splashZ:p.z});
    for(const q of others)if(q!==s&&q?.bath&&!q.player.upstairs&&close(q.player,p.x,p.z,2.6))q.bath.wetFeet=8;
  }
  function room(x,z){
    if(x<100.52||x>109.68||z> -96.75||z< -102.28)return false;
    // Leave the doorway clear and provide railings on the overhang.
    if(z< -100.4&&(x<106.8||x>109.26))return false;
    if(z< -100.4&&z> -101.19&&Math.abs(x-108)>.62)return false;
    if(Math.abs(x-105)<1.65&&Math.abs(z+98.72)<.98)return false;
    if(Math.abs(x-108.45)<.85&&Math.abs(z+98.72)<.75)return false;
    if(x<101.51&&Math.abs(z+98.65)<1.48)return false;
    return true;
  }
  function tick(s,w,input,dt,players=[]){
    const p=s.player;
    if(!(p.upstairs||p.swimming||p.transit||p.relax))return false;
    const b=s.bath;
    b.hot=false;b.inside=p.upstairs&&p.z>=-100.8;
    s.crouched=false;
    if(p.relax){p.sprinting=p.moving=false;return true;}
    if(p.transit){
      const a=p.transit;
      a.t=Math.min(a.duration,a.t+dt);
      const f=a.t/a.duration,u=f*f*(3-2*f);
      p.x=a.x0+(a.x-a.x0)*u;p.z=a.z0+(a.z-a.z0)*u;
      const dip=a.kind==='dive';
      const walk=a.kind==='up'||a.kind==='down';
      p.lift=a.h0+(a.h-a.h0)*(dip?f*f:u)+(walk?.04:dip?.56:1.04)*Math.sin(Math.PI*f*(walk?16:1));
      p.moving=walk;
      if(f>=1){
        p.transit=null;p.upstairs=a.kind==='up';p.lift=a.h;
        p.swimming=dip||a.kind==='enter';p.moving=false;
        if(p.swimming){b.wetFeet=8;splash(s,players);}
        if(a.kind==='exit')b.wetFeet=8;
      }
      return true;
    }
    if(s.club?.active){Club.tick(s,w,input,dt);return true;}
    const f=clamp(input.forward||0,-1,1),k=clamp(input.strafe||0,-1,1),yaw=input.yaw||0;
    const pace=(p.swimming?1.74:2.86)*dt/Math.max(1,Math.hypot(f,k));
    const dx=(f*Math.sin(yaw)+k*Math.cos(yaw))*pace,dz=(-f*Math.cos(yaw)+k*Math.sin(yaw))*pace;
    const x=p.x,z=p.z;
    if(p.swimming){
      p.x=clamp(x+dx,106.34,109.64);p.z=clamp(z+dz,-108.40,-96.81);
      p.lift=-.38+.041*Math.sin(s.elapsed*3.1);
      b.wetFeet=8;b.inside=p.z>=-100.8;
    }else{
      if(room(x+dx,z))p.x=x+dx;
      if(room(p.x,z+dz))p.z=z+dz;
    }
    p.heading=yaw;p.sprinting=false;p.moving=x!==p.x||z!==p.z;
    return true;
  }
  globalThis.Estate={build,share,near,actions,interact,tick};
})();
