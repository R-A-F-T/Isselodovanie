/* Local vehicle dynamics and physical-item state. Metres, seconds, radians. */
(() => {
const clamp=(v,a,b)=>Math.max(a,Math.min(b,v));
const ok=message=>({ok:true,message}),fail=message=>({ok:false,message});
const distance=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
const defaults={steer:0,slip:0,wheelAngle:0,gear:0,rpm:850,impact:0,lastImpact:-10,damage:0,
  door_fl:false,door_fr:false,door_rl:false,door_rr:false,trunk:false,hood:false,glove:false,windows:false,lights:false};
function prepare(s){
  for(const car of s.vehicles){for(const [k,v] of Object.entries(defaults))if(typeof car[k]!==typeof v||typeof v==='number'&&!Number.isFinite(car[k]))car[k]=v;
    for(const k of ['cargo','glovebox'])if(!Array.isArray(car[k]))car[k]=[];
  }
  if(!Array.isArray(s.drops))s.drops=[];
  if(typeof s.held!=='string')s.held='';
  return s;
}
function segmentDistance(p,a,b){const x=b.x-a.x,z=b.z-a.z,t=clamp(((p.x-a.x)*x+(p.z-a.z)*z)/(x*x+z*z||1),0,1);return Math.hypot(p.x-a.x-x*t,p.z-a.z-z*t);}
function point(car,along,across=0){return {x:car.x+Math.sin(car.heading)*along+Math.cos(car.heading)*across,z:car.z-Math.cos(car.heading)*along+Math.sin(car.heading)*across};}
function blocked(s,w,car,next){
  for(const along of [-1.25,0,1.25]){
    const a=point(car,along),b=point(next,along);
    if(Math.abs(b.x)>133||Math.abs(b.z)>133)return true;
    for(const solid of w.solids||[])if(segmentDistance(solid,a,b)<solid.radius+.78)return true;
    for(const obstacle of w.obstacles||[])if(Math.abs(b.x-obstacle.x)<obstacle.w/2+.8&&Math.abs(b.z-obstacle.z)<obstacle.d/2+.8)return true;
    for(const other of s.vehicles)if(other!==car)for(const d of [-1.1,1.1])if(segmentDistance(point(other,d),a,b)<1.6)return true;
    if(Math.hypot(b.x-65,b.z-105)<5.2)return true; // monument traffic island
    for(const lake of w.lakes||[])if(((b.x-lake.x)/lake.rx)**2+((b.z-lake.z)/lake.rz)**2<1.02&&!(b.x>35&&b.x<43&&b.z< -29&&b.z> -53))return true;
  }
  return false;
}
function drive(s,w,input,dt){
  const c=s.vehicles.find(v=>v.id===s.drive.id);if(!c)return;
  const forward=clamp(input.forward||0,-1,1),side=clamp(input.strafe||0,-1,1),handbrake=!!input.handbrake;
  const fast=c.model==='skyline',max=fast?48:36,oldSpeed=c.speed;
  c.steer+=(side-c.steer)*(1-Math.exp(-7*dt));
  const braking=forward<0&&c.speed>.5||forward>0&&c.speed<-.5;
  const traction=(s.weather==='rain'?.62:s.weather==='snow'?.38:.94)*(handbrake?.22:1);
  let acceleration=braking?-Math.sign(c.speed)*11.5:forward*(fast?8.3:5.2);
  if(c.health<=0)acceleration=0;
  acceleration-=Math.sign(c.speed)*(.35+Math.abs(c.speed)*.06+c.speed*c.speed*.003);
  if(handbrake)acceleration-=Math.sign(c.speed)*7;
  c.speed=clamp(c.speed+acceleration*dt,-7,c.health>0?max*(.35+.65*c.health/100):Math.max(0,c.speed));
  if(!forward&&Math.abs(c.speed)<.08)c.speed=0;
  const steering=c.steer*.52/(1+Math.abs(c.speed)*.023);
  const yaw=c.speed/2.5*Math.tan(steering)*(handbrake?1.35:1);
  c.slip+=(-c.steer*Math.abs(c.speed)*Math.abs(yaw)*(.12+(1-traction)*.75)-c.slip*traction*4.4)*dt;
  c.slip=clamp(c.slip,-12,12);
  const heading=c.heading+yaw*dt;
  const next={x:c.x+(Math.sin(heading)*c.speed+Math.cos(heading)*c.slip)*dt,
    z:c.z+(-Math.cos(heading)*c.speed+Math.sin(heading)*c.slip)*dt,heading};
  if(blocked(s,w,c,next)){
    if(Math.abs(oldSpeed)>.7&&s.elapsed-c.lastImpact>.3){
      const harm=clamp(Math.abs(oldSpeed)**1.35*1.6,1,65);c.health=clamp(c.health-harm,0,100);c.damage=clamp(c.damage+harm,0,100);
      c.impact++;c.lastImpact=s.elapsed;
      s.events.push(c.name+': столкновение, состояние '+Math.round(c.health)+'%.');s.events=s.events.slice(-35);
    }
    c.speed=-oldSpeed*.16;c.slip*=.1;
  }else Object.assign(c,next);
  c.wheelAngle=(c.wheelAngle+c.speed*dt/(fast?.354:.287))%(Math.PI*2);
  const speed=Math.abs(c.speed),limits=[0,7,13,21,30];
  if(c.speed<-.1)c.gear=-1;else if(speed<.1)c.gear=0;
  else{let gear=Math.max(1,c.gear);if(gear<5&&speed>limits[gear]+1)gear++;if(gear>1&&speed<limits[gear-1]-.8)gear--;c.gear=gear;}
  const gear=Math.max(1,c.gear);c.rpm=clamp(850+Math.max(0,speed-limits[gear-1])*400+Math.abs(forward)*450,850,6500);
  Object.assign(s.player,{x:c.x,z:c.z,heading:c.heading,moving:speed>.2,sprinting:false});
}
function action(s,w,id,part){
  const car=s.vehicles.find(v=>v.id===id);
  if(!car||s.status!=='playing'||distance(s.player,car)>5.8)return fail('Подойдите к машине.');
  if(part==='seat'){
    if(s.drive.id){s.drive.id=null;car.speed=car.slip=0;const side=car.model==='skyline'?1:-1;Object.assign(s.player,point(car,0,side*1.9));return ok('Вы вышли из машины.');}
    if(car.health<=0)return fail('Машина повреждена. Нужен ремонт в гараже.');
    s.drive.id=car.id;car.speed=car.slip=0;car.door_fl=car.door_fr=false;
    Object.assign(s.player,{x:car.x,z:car.z,heading:car.heading});return ok('W/S — газ/тормоз · Space — ручник · Q — камера · R — радио');
  }
  if(['door_fl','door_fr','door_rl','door_rr','trunk','hood','glove','windows','lights'].includes(part)){
    if(['door_fl','door_fr','trunk','hood'].includes(part)&&Math.abs(car.speed)>1)return fail('Сначала остановитесь.');
    car[part]=!car[part];return ok(part==='lights'?(car.lights?'Фары включены.':'Фары выключены.'):part==='windows'?(car.windows?'Стёкла опущены.':'Стёкла подняты.'):(car[part]?'Открыто.':'Закрыто.'));
  }
  if(part==='cargo'||part==='glovebox'){
    if(!(part==='cargo'?car.trunk:car.glove))return fail('Сначала откройте крышку.');
    const store=car[part],capacity=part==='cargo'?24:4;
    if(s.held&&s.inventory[s.held]>0){if(store.length>=capacity)return fail('Нет места.');store.push(s.held);s.inventory[s.held]--;return ok('Убрано: '+Life.items[s.held].name);}
    if(!store.length)return fail('Пусто. Выберите предмет «В руку» в рюкзаке.');
    const item=store[store.length-1];if(s.inventory[item]>=99)return fail('Рюкзак полон.');store.pop();s.inventory[item]++;s.held=item;return ok('Взято: '+Life.items[item].name);
  }
  return fail('Недоступно.');
}
function item(s,w,command,id){
  if(command==='hold'){if(!Life.items[id]||!(s.inventory[id]>0))return fail('Предмета нет.');s.held=id;return ok('В руке: '+Life.items[id].name+' · F — использовать · G — бросить');}
  if(command==='pickup'){
    const i=s.drops.findIndex(v=>v.id===id&&distance(v,s.player)<3);if(i<0)return fail('Подойдите ближе.');
    const drop=s.drops[i];if(s.inventory[drop.item]>=99)return fail('Рюкзак полон.');s.inventory[drop.item]++;s.held=drop.item;s.drops.splice(i,1);return ok('Взято: '+Life.items[drop.item].name);
  }
  if(!s.held||s.inventory[s.held]<=0)return fail('Сначала выберите предмет «В руку» в рюкзаке.');
  if(command==='use'){
    if(s.held==='beer_crate'){s.inventory.beer_crate--;s.inventory.okhota=clamp(s.inventory.okhota+12,0,99);return ok('Открыт ящик: 12 бутылок «Охоты».');}
    return Life.use(s,w,s.held);
  }
  if(command==='drop'){
    for(const car of s.vehicles)if(car.trunk&&distance(s.player,point(car,-1.7))<2.8&&car.cargo.length<24){car.cargo.push(s.held);s.inventory[s.held]--;return ok('Предмет брошен в багажник.');}
    if(s.drops.length>=80)return fail('Слишком много предметов на земле.');
    s.inventory[s.held]--;s.drops.push({id:'drop-'+Math.round(s.elapsed*1000)+'-'+s.drops.length,item:s.held,x:s.player.x+Math.sin(s.player.heading)*.7,z:s.player.z-Math.cos(s.player.heading)*.7,h:1.2,vh:2,vx:Math.sin(s.player.heading)*5,vz:-Math.cos(s.player.heading)*5});return ok('Брошено.');
  }
  return fail('Недоступно.');
}
function drops(s,dt){for(const d of s.drops){if(d.h<=0&&Math.abs(d.vh)<.1)continue;d.vh-=9.81*dt;d.h+=d.vh*dt;d.x=clamp(d.x+d.vx*dt,-132,132);d.z=clamp(d.z+d.vz*dt,-132,132);if(d.h<0){d.h=0;d.vh=Math.abs(d.vh)>.8?-d.vh*.23:0;d.vx*=.3;d.vz*=.3;}}}
window.FleetRules={prepare,drive,action,item,drops};
})();
