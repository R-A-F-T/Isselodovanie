/* Local driving model. World coordinates are metres, heading 0 points toward -Z.
 * The renderer consumes pitch/roll in degrees, bounce in metres, all other
 * angles in radians. A driver and any future passengers share one car body.
 */
(() => {
'use strict';
const clamp=(x,a,b)=>Math.max(a,Math.min(x,b));
const ease=(a,b,k,dt)=>a+(b-a)*(1-Math.exp(-k*dt));
const distance=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
const groundSpeed=c=>Math.hypot(c.speed,c.slip);
const ok=message=>({ok:true,message}), fail=message=>({ok:false,message});
const pedestrian=.31;
const small=c=>c.model==='bike'||c.model==='moped'||c.model==='quad'||c.model==='sled';
// Measured mass includes driver. "power" is effective wheel power in kW,
// separate from first-gear traction and the mechanical top speed.
const models={
  bike:    {w:.69,d:1.82,axles:1.10,wheel:.345,mass:95,max:9.4,accel:2.1,turn:.64,rough:.69,lean:1.00},
  moped:   {w:.75,d:1.93,axles:1.29,wheel:.304,mass:162,max:17,accel:3.85,turn:.58,rough:.71,lean:1.00},
  quad:    {w:1.24,d:2.09,axles:1.34,wheel:.322,mass:369,max:22,accel:5.4,turn:.54,rough:.98,lean:1.25,power:17},
  sled:    {w:1.12,d:2.94,axles:1.55,wheel:.145,mass:348,max:25,accel:5.8,turn:.47,rough:1,lean:1.06,power:28},
  tractor: {w:2.15,d:4.75,axles:2.43,wheel:.72,mass:3820,max:10.4,accel:2.3,turn:.54,rough:1,lean:1.04,power:61},
  camper:  {w:2.10,d:4.20,axles:2.15,wheel:.302,mass:780,max:24,accel:0,turn:.00,rough:.51,lean:1.00},
  lada:    {w:1.66,d:4.15,axles:2.44,wheel:.287,mass:1050,max:41,accel:3.16,turn:.54,rough:.69,lean:1.00,power:39},
  skyline: {w:1.86,d:4.65,axles:2.77,wheel:.354,mass:1550,max:57,accel:7.7,turn:.52,rough:.52,lean:.68,power:168},
  niva:    {w:1.80,d:3.98,axles:2.32,wheel:.310,mass:1250,max:38,accel:3.17,turn:.58,rough:.95,lean:1.23,power:43},
  uaz:     {w:2.02,d:4.68,axles:2.76,wheel:.360,mass:1950,max:31,accel:2.76,turn:.57,rough:.88,lean:1.48,power:55},
  vaz2114: {w:1.66,d:4.12,axles:2.46,wheel:.286,mass:1060,max:45,accel:3.6,turn:.52,rough:.67,lean:.93,power:47},
  vaz2109: {w:1.65,d:4.02,axles:2.46,wheel:.283,mass:990,max:43,accel:3.44,turn:.54,rough:.70,lean:1.05,power:40},
  priora:  {w:1.68,d:4.36,axles:2.49,wheel:.290,mass:1160,max:50,accel:3.92,turn:.53,rough:.67,lean:.94,power:59},
  volga:   {w:1.80,d:4.88,axles:2.80,wheel:.327,mass:1490,max:45,accel:3.17,turn:.55,rough:.72,lean:1.32,power:64},
  bmw:     {w:1.76,d:4.72,axles:2.76,wheel:.319,mass:1485,max:58,accel:4.96,turn:.57,rough:.58,lean:.82,power:112},
  mark2:   {w:1.76,d:4.76,axles:2.73,wheel:.321,mass:1490,max:54,accel:5.62,turn:.56,rough:.64,lean:1.1,power:131}
};
if(globalThis.AutoPark)Object.assign(models,AutoPark.models);
// The axles share body velocity but not traction. Auto torque split:
// 2107, Volga, Mark II and BMW drive the rear axle, the Samaras and
// Priora pull with their front wheels, Skyline is rear-biased AWD.
const drivetrain=model=>models[model]?.drive||(['vaz2114','vaz2109','priora'].includes(model)?'fwd':
  ['skyline','niva','uaz','quad','tractor'].includes(model)?'awd':'rwd');
const chassis=new WeakMap();
function controls(c){
  let a=chassis.get(c);
  if(!a){
    a={buried:0,rock:0,stroke:0,sign:0,boost:0,angle:0,tipTime:0};
    chassis.set(c,a);
  }
  return a;
}
const rightHand=c=>c.model==='skyline'||c.model==='mark2'||c.model==='chaser';
const showroom=[
  ['vaz2114','ВАЗ-2114'],['priora','Лада Приора'],['vaz2109','ВАЗ-2109'],['volga','ГАЗ-3110 «Волга»'],
  ['bmw','BMW 525i E34'],['mark2','Toyota Mark II'],['quad','Квадроцикл «Урал»']
].map(([model,name],i)=>[model,name,44.1+3.3*i,-112,Math.PI]).concat(globalThis.AutoPark?.entries||[]);
const spring={x:1230,z:-669};
function build(w){
  w.sites.push({kind:'landmark',id:'out-ice-hole',name:'Тонкий лёд · Камышовое',...spring,
    hint:'Зимой над ключом лёд держит лишь несколько секунд. При треске уезжайте к берегу. Если застряли, вызовите помощь по K.'});
  w.sites.push({kind:'dealer',id:'dealer',name:'Автосалон «Южный Урал»',hint:'Подойдите к стойке и выберите машину бесплатно.',x:54,z:-106});
  w.roads.push({x1:54,z1:-97,x2:54,z2:-101,name:'Сервисный проезд',width:7},{x1:42,z1:-107.2,x2:69,z2:-107.2,name:'Автосалон',width:7});
  w.boxes.push({x:54,z:-116,w:24,d:.18},{x:54,z:-104.6,w:3,d:.74,top:1});
  for(const x of [45.75,66])for(const z of [-115.6,-109])w.boxes.push({x,z,w:.2,d:.2});
}
function dealerActions(s,w){
  return showroom.map(([model,name])=>({id:'get-'+model,label:'Взять бесплатно · '+name,enabled:true,reason:''}));
}
function collect(s,w,id,others=[]){
  const desk=w.sites.find(t=>t.id==='dealer');
  const c=s.vehicles.find(v=>id==='get-'+v.model&&showroom.some(a=>a[0]===v.model));
  if(!desk||!c||s.drive.id||distance(s.player,desk)>4.25||aboveRoad(s.player)||s.player.boat||s.player.relax||s.bath?.seated||s.tennis?.active)return fail('Подойдите к стойке автосалона.');
  if(c.shopRaise>0||c.shopLift>0||c.barnFind||others.some(p=>p.drive.id===c.id)||groundSpeed(c)>.3||c.tow||s.vehicles.some(v=>v.tow===c.id))return fail('Эту машину уже используют.');
  const grid=index(w);
  for(const x of [59,49,63,45,68,39]){
    const p={x,z:specs(c).d>5.5?-101.45:-102.5,heading:Math.PI};
    if(contact(s,w,grid,c,p)||[s,...others].some(q=>!q.drive.id&&circleBox(q.player,pedestrian,rect(p,specs(c)))))continue;
    park(c);Object.assign(c,p);syncSite(w,c);
    roadContact(s,w,c,surface(grid,c.x,c.z));
    return ok(c.name+' · на выдаче '+(x>54?'к востоку':'к западу')+' от стойки, за рядами машин.');
  }
  return fail('Освободите одно из мест перед автосалоном.');
}
const letters='АВЕКМНОРСТУХ',digits='0123456789',regions=['74','174','02','102','45','56','66','96','196','72','77','777','99','116','159','54','55','163'];
const validPlate=p=>typeof p==='string'&&/^[АВЕКМНОРСТУХ][0-9]{3}[АВЕКМНОРСТУХ]{2}[0-9]{2,3}$/.test(p)&&p.slice(1,4)!=='000';
function initialPlate(i){
  return letters[(i+7)%12]+(103+(i*137)%893)+letters[(i*3+2)%12]+letters[(i*5+9)%12]+regions[i%regions.length];
}
const specs=c=>models[c.model]||models.lada;
const defaults={
  engineHeat:0,manual:false,clutch:false,shifter:0,mirrorYaw:0,mirrorPitch:0,
  ignition:true,blower:false,wipers:0,hazards:false,interior:false,tint:false,tree:false,alloys:false,
  fog:0,mud:0,stripe:0,tow:'',crush:0,yawKick:0,windowOpen:0,
  signal:0,blink:false,indicatorAt:0,turned:false,washTime:0,wetBody:0,
  frontDamage:0,rearDamage:0,leftDamage:0,rightDamage:0,brokenL:false,brokenR:false,cracked:false,plateIndex:0,
  impactSide:0,impactEnd:0,impactSpeed:0,
  spring:0,pitchRate:0,rollRate:0,swing:0,swingRate:0,sway:0,swayRate:0,load:0,
  speed:0,steer:0,slip:0,wheelAngle:0,gear:0,rpm:850,impact:0,lastImpact:-10,damage:0,
  snowBank:0,snowDepth:0,iceFactor:0,
  tyres:'summer',chains:false,boards:0,rut:0,towEnd:-1,targetEnd:1,tension:0,towBroken:-99,
  yawRate:0,steerAngle:0,frontSpin:0,rearSpin:0,spin:0,flipped:false,stuck:false,towReady:false,
  door_fl:false,door_fr:false,door_rl:false,door_rr:false,trunk:false,hood:false,glove:false,windows:false,lights:false,
  pitch:0,roll:0,bounce:0,bounceRate:0,odometer:0,braking:false,throttle:0,brake:0,surface:'asphalt'
};

// Num / Flag already decode missing attributes as 0 / false on distant
// proxies. Keep explicit values for active cars, and preserve non-zero
// defaults, doors in motion, cargo, plates and all damage. Never used by
// saves or simulation. A remote player can still see the entire car park.
const sparseKeys=new Set(Object.keys(defaults).filter(k=>k!=='speed'&&(defaults[k]===0||defaults[k]===false)));
function activeCar(s,busy,c){
  if((c.x-s.player.x)**2+(c.z-s.player.z)**2<=56**2||c.speed||c.slip||c.spin||c.tow||c.anchor||c.bedRide||
     c.shopLift||c.shopRaise||c.partyLift||c.submersion||c.lakeStress||c.starter||c.copilotBrake||c.washTime||
     c.door_fl||c.door_fr||c.door_rr||c.door_rl||c.hood||c.glove||c.trunk||c.hazards||c.signal||
     c.windowOpen!==+c.windows||c.glass?.phase||c.glass?.slide||s.drive.id===c.id)return true;
  return busy.has(c.id);
}
function viewVehicles(s,w){
  const busy=new Set();
  for(const q of participants.get(w)||empty)if(q.drive.id)busy.add(q.drive.id);
  for(const c of s.vehicles)if(c.tow)busy.add(c.tow);
  return s.vehicles.map(c=>{
    if(activeCar(s,busy,c))return c;
    const view={};
    for(const k in c)if(c[k]||!sparseKeys.has(k))view[k]=c[k];
    return view;
  });
}

function prepare(s){
  for(const car of s.vehicles){
    const legacyDamage=!Number.isFinite(car.frontDamage);
    for(const [key,value] of Object.entries(defaults)){
      if(typeof car[key]!==typeof value||typeof value==='number'&&!Number.isFinite(car[key]))car[key]=value;
    }
    for(const k of ['cargo','glovebox'])if(!Array.isArray(car[k]))car[k]=[];
    car.health=Number.isFinite(car.health)?clamp(car.health,0,100):100;
    car.speed=clamp(car.speed,-7,specs(car).max);
    car.slip=clamp(car.slip,-specs(car).max,specs(car).max);
    car.drivetrain=drivetrain(car.model);
    car.clutch=false;car.shifter=0;
    car.engineHeat=clamp(car.engineHeat,0,1);
    car.mirrorYaw=clamp(car.mirrorYaw,-.32,.32);car.mirrorPitch=clamp(car.mirrorPitch,-.21,.21);
    for(const k of ['starter','copilotBrake','copilotUntil','lakeStress','submersion','winterShake','fissure'])delete car[k];
    if(car.barnFind)car.ignition=false;
    if(car.bedRide){delete car.bedRide;delete car.lift;}
    if(!Object.hasOwn(tyreSets,car.tyres))car.tyres='summer';
    car.boards=car.rut=car.tension=0;
    car.towBroken=-99;
    car.towEnd=car.towEnd===1?1:-1;car.targetEnd=car.targetEnd===-1?-1:1;
    if(car.model==='tractor')car.plough=false;
    chassis.delete(car);
    if(car.flipped)park(car); // resume a parked car right side up
    car.stuck=car.towReady=false;
    car.frontSpin=car.rearSpin=car.yawRate=car.spin=0;
    car.damage=clamp(car.damage,0,100);
    car.wipers=clamp(Math.trunc(car.wipers),0,3);
    car.mud=clamp(car.mud,0,1);car.fog=clamp(car.fog,0,1);
    car.stripe=clamp(Math.trunc(car.stripe),0,3);
    car.yawKick=car.snowBank=car.snowDepth=car.iceFactor=0;
    for(const k of ['windowOpen','wetBody'])car[k]=clamp(car[k],0,1);
    car.washTime=0;
    car.signal=Math.sign(car.signal);
    car.plateIndex=clamp(Math.trunc(car.plateIndex),0,6);
    if(!validPlate(car.plate))car.plate=initialPlate(s.vehicles.indexOf(car));
    if(car.dents){
      if(!Array.isArray(car.dents))delete car.dents;
      else car.dents=car.dents.slice(-12).filter(d=>Array.isArray(d)&&d.length===4&&d.every(Number.isFinite)&&Math.abs(d[0])<=1&&Math.abs(d[1])<=1&&d[2]>=0&&d[2]<=66&&d[3]>=0);
    }
    if(legacyDamage&&car.damage>0){
      car.frontDamage=car.damage;car.brokenL=car.damage>=46;car.brokenR=car.damage>=82;
    }
    for(const k of ['frontDamage','rearDamage','leftDamage','rightDamage'])car[k]=clamp(car[k],0,100);
    car.impactSide=Math.sign(car.impactSide);car.impactEnd=Math.sign(car.impactEnd);
    car.impactSpeed=clamp(car.impactSpeed,0,120);
    for(const k of ['frontBar','rearBar'])if(!car[k]||![car[k].x,car[k].z,car[k].heading,car[k].born].every(Number.isFinite))delete car[k];
    if(car.id===car.tow||!s.vehicles.some(v=>v.id===car.tow&&!v.tow))car.tow='';
  }
  if(!s.drive)s.drive={id:null};
  const current=s.vehicles.find(v=>v.id===s.drive.id);
  s.drive.armOut=false;s.drive.rest=false;
  if(current?.model==='camper')s.drive.id=null;
  if(!s.drive.id||!['passenger','boot'].includes(s.drive.seat)||current&&(small(current)||current.model==='tractor'))s.drive.seat='driver';
  if(current&&s.drive.seat==='boot')current.trunk=true;
  return s;
}

function point(p,along,across=0){
  const u=Math.sin(p.heading),v=Math.cos(p.heading);
  return {x:p.x+u*along+v*across,z:p.z-v*along+u*across};
}

// A static index is kept out of snapshots and rebuilt when Unreal supplies
// the vegetation. A margin larger than the longest truck’s half diagonal
// means a query only needs the bucket containing the moving body's centre.
const indices=new WeakMap(),participants=new WeakMap(), CELL=16, SPAN=65536, empty=[];
// One live roster per host world, never serialized or retained across saves.
function setPlayers(w,states){participants.set(w,states);}
const key=(x,z)=>Math.floor(x/CELL)*SPAN+Math.floor(z/CELL);
function insert(map,item,x,z,rx,rz){
  const right=Math.floor((x+rx)/CELL),top=Math.floor((z+rz)/CELL);
  for(let i=Math.floor((x-rx)/CELL);i<=right;i++)for(let j=Math.floor((z-rz)/CELL);j<=top;j++){
    const k=i*SPAN+j;
    let arr=map.get(k);
    if(!arr){arr=[];map.set(k,arr);}
    if(arr[arr.length-1]!==item)arr.push(item);
  }
}
function rect(p,size=p){
  return {x:p.x,z:p.z,u:Math.sin(p.heading||0),v:Math.cos(p.heading||0),a:size.w*.5,b:size.d*.5};
}
function index(w){
  const boxes=w.boxes||empty,obstacles=w.obstacles||empty,solids=w.solids||empty,roads=w.roads||empty;
  const prev=indices.get(w);
  if(prev&&prev.solids===solids&&prev.boxes===boxes&&prev.obstacles===obstacles&&prev.roads===roads&&
     prev.n===solids.length+boxes.length+obstacles.length+roads.length)return prev;
  const objects=new Map(),lanes=new Map();
  function add(p){
    if(p.radius>0)insert(objects,p,p.x,p.z,p.radius+5,p.radius+5);
    else if(p.w>0&&p.d>0){
      const r=rect(p);
      if(p.top>0)r.top=p.top;
      insert(objects,r,p.x,p.z,Math.abs(r.a*r.v)+Math.abs(r.b*r.u)+5,Math.abs(r.a*r.u)+Math.abs(r.b*r.v)+5);
    }
  }
  for(const list of [boxes,obstacles,solids])for(const p of list){
    if(p.kind==='stop'){
      // Match the shelter's open front, seat and three walls in TractBuilding.
      add({x:p.x,z:p.z-p.d*.41,w:p.w,d:.2});
      add({x:p.x,z:p.z-.44,w:p.w-.6,d:.51,top:.58});
      for(const side of [-1,1])add({x:p.x+side*(p.w*.5-.1),z:p.z,w:.21,d:p.d});
    }else if(p.kind==='tower')add({x:p.x,z:p.z,radius:2.55});
    else add(p);
  }
  for(const p of w.sites||empty){
    if(p.kind==='monument')add({x:p.x,z:p.z,radius:5.2});
  }
  for(const r of roads){
    const dx=r.x2-r.x1,dz=r.z2-r.z1,len=Math.hypot(dx,dz);
    if(len<.001)continue;
    const lane={x:r.x1,z:r.z1,u:dx/len,v:dz/len,len,width:r.width,start:(r.ring||r.width===9.75)?r.start:null};
    const steps=Math.ceil(len/CELL),extent=CELL*.5+r.width*.5+1;
    for(let i=0;i<steps;i++){
      const t=(i+.5)/steps;
      insert(lanes,lane,r.x1+dx*t,r.z1+dz*t,extent,extent);
    }
  }
  const result={objects,lanes,boxes,solids,obstacles,roads,n:solids.length+boxes.length+obstacles.length+roads.length};
  indices.set(w,result);
  return result;
}
function laneDistanceSq(r,x,z){
  const dx=x-r.x,dz=z-r.z,t=clamp(dx*r.u+dz*r.v,0,r.len);
  return (dx-t*r.u)**2+(dz-t*r.v)**2;
}
function ploughedYard(x,z){
  return Math.abs(x)<8.7&&z>56&&z<82||x>39&&x<70&&z>-118&&z<-76;
}
function surface(grid,x,z){
  if(ploughedYard(x,z))return 'asphalt';
  // The truck courts and runway extend past the narrow approach roads.
  if((x>=-51&&x<=-10&&Math.abs(z-349)<31)||(x>=-1621&&x<=-1580&&Math.abs(z+186)<31)||
     (x>=150&&x<=650&&Math.abs(z+148)<=7))return 'asphalt';
  let road=false;
  for(const r of grid.lanes.get(key(x,z))||empty){
    const dist2=laneDistanceSq(r,x,z);
    if(r.width>=9&&dist2<=(r.width===16?7.2:3.6)**2)return 'asphalt';
    if(dist2<=(r.width===16?8.6:r.width>=9?5.1:r.width*.39)**2)road=true;
  }
  return road?'dirt':'grass';
}

// Shared by the renderer and the tyres. Keep these metre-space circles on
// the map, never in the save or in a frame snapshot. Sample each chord of
// the actual road so the ploughed edges follow bends and leave turnoffs open.
function buildWinter(s,w){
  const grid=index(w),cm=n=>Math.round(n*100)/100;
  let seed=s.seed^0x738a4ef1;
  const random=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296);
  w.banks=[];w.ice=[];
  function bank(x,z,r,drift=false){
    if(inWater(w,x,z)||onBridge(x,z)||ploughedYard(x,z))return;
    const k=key(x,z);
    for(const lane of grid.lanes.get(k)||empty){
      const shoulder=drift?(lane.width===16?5.8:2.16):lane.width===16?7.5:lane.width>=9?Math.max(3.6,lane.width*.42):lane.width*.39;
      if(laneDistanceSq(lane,x,z)<(shoulder+r)**2)return;
    }
    for(const b of grid.objects.get(k)||empty){
      if(b.radius?Math.hypot(x-b.x,z-b.z)<r+b.radius:circleBox({x,z},r,b))return;
    }
    w.banks.push([cm(x),cm(z),cm(r)]);
  }
  // A visible patch on the way out of the starter courtyard on every seed.
  const camp=w.sites?.find(t=>t.id==='camp');
  if(camp)for(let j=-1;j<=1;j++){
    const z=camp.z-14+j*1.9;
    bank(camp.x-4.45,z,1.9-.3*Math.abs(j));
    w.ice.push([camp.x+.55,z,2.1-.25*Math.abs(j)]);
  }
  // Ploughed windrows are visible from the first drive. Keep driveways,
  // the ice patch itself and the intersection mouths free.
  if(camp)for(const side of [-1,1])for(let i=0;i<11;i++){
    bank(camp.x+side*(4.68+.21*Math.sin(i)),camp.z-18-i*1.95,1.52+.34*Math.cos(i*.91));
  }
  for(const road of w.roads){
    const dx=road.x2-road.x1,dz=road.z2-road.z1,len=Math.hypot(dx,dz);
    if(len<14)continue;
    const u=dx/len,v=dz/len,wide=road.width>=9;
    const count=Math.max(1,Math.round(len/31));
    for(let i=0;i<count;i++){
      const t=(i+.33+.34*random())*len/count,sign=random()<.5?-1:1;
      const x=road.x1+u*t,z=road.z1+v*t;
      const shoulder=road.width*(wide?.46:.45)+.32*random();
      const n=3+Math.floor(random()*5);
      for(let j=0;j<n;j++){
        const a=(j-(n-1)*.5)*1.8,r=1.16+random()*1.47,b=sign*(shoulder+r*.96);
        bank(x+u*a-v*b,z+v*a+u*b,r);
      }
      if(wide&&road.ring&&Math.max(Math.abs(x),Math.abs(z))>450&&random()<.1){
        // A packed snow lip reaches a metre into the outside lane.
        for(let j=-1;j<=1;j++){
          const a=j*1.32,r=1.52-.38*Math.abs(j),b=sign*((road.width===16?7.2:3.6)+.18);
          bank(x+u*a-v*b,z+v*a+u*b,r,true);
        }
      }
      if(random()>(wide?.24:.15)||onBridge(x,z)||inWater(w,x,z))continue;
      const offset=sign*(wide?1.18:.45),radius=wide?2.8:1.75;
      for(let j=-2;j<=2;j++){
        const a=j*radius,b=offset+.36*random()-.18;
        w.ice.push([cm(x+u*a-v*b),cm(z+v*a+u*b),cm(radius*(1.12-.12*Math.abs(j)))]);
      }
    }
  }
}

// Buckets cover the longest bumper sweep. Build them lazily so clear
// weather has no per-frame winter queries, even when streaming vegetation.
const winterMaps=new WeakMap();
function winterMap(w){
  const banks=w.banks||empty,ice=w.ice||empty,prev=winterMaps.get(w);
  if(prev&&prev.banks===banks&&prev.ice===ice&&prev.n===banks.length+ice.length)return prev;
  const map={banks,ice,n:banks.length+ice.length,drifts:new Map(),patches:new Map()};
  for(const p of banks)insert(map.drifts,p,p[0],p[1],p[2]+5,p[2]+5);
  for(const p of ice)insert(map.patches,p,p[0],p[1],p[2]+3.2,p[2]+3.2);
  winterMaps.set(w,map);
  return map;
}
// Host-only quarter-metre height deltas. One tile covers a 4 m square.
// A positive value cuts into virgin snow, a negative one raises a windrow.
// Old tracks fill from a common snowfall clock, without ticking every cell.
// Evict the least recently stamped tiles on long trips, including LAN games.
const snowFields=new WeakMap();
function snowField(s,w){
  let f=snowFields.get(w);
  if(!f){f={tiles:new Map(),fall:0,blanket:0,time:s.elapsed};snowFields.set(w,f);}
  if(s.elapsed>f.time){
    const rate=s.weather==='blizzard'?.38:s.weather==='snow'?.062:.009;
    const dt=s.elapsed-f.time;
    f.fall+=dt*rate;
    f.blanket=clamp(f.blanket+dt*(s.weather==='blizzard'?.154:s.weather==='snow'?.048:-.011),0,17);
    f.time=s.elapsed;
  }
  return f;
}
const tileKey=(x,z)=>(x>>4)*SPAN+(z>>4);
const cellIndex=(x,z)=>(x&15)+((z&15)<<4);
function currentCut(f,t,i){
  const cut=t.cut[i],fill=f.fall-t.fall[i];
  return cut>0?Math.max(0,cut-fill):Math.min(0,cut+fill);
}
function cutAt(f,x,z){
  const t=f.tiles.get(tileKey(x,z));
  return t?currentCut(f,t,cellIndex(x,z)):0;
}
function stamp(f,x,z,goal,pressure=1,polish=0){
  const k=tileKey(x,z),i=cellIndex(x,z);
  let t=f.tiles.get(k);
  if(!t){
    if(f.tiles.size>=160)f.tiles.delete(f.tiles.keys().next().value);
    t={x:x&~15,z:z&~15,cut:new Float32Array(256),fall:new Float32Array(256),glaze:new Uint8Array(256)};
  }else{
    // Do not fill the neighbouring wheel track with one's own side ridge.
    const prev=currentCut(f,t,i);
    // Melting from the tread and refreezing require repeated passes over
    // an already compacted lane. A brush of virgin snow cannot produce ice.
    if(!prev)t.glaze[i]=0;
    else if(polish&&prev>1.3)t.glaze[i]=Math.min(255,t.glaze[i]+Math.round(polish*28));
    if(goal>0?prev>=goal:prev>0||prev<=goal)return;
    goal=prev+(goal-prev)*pressure;
    f.tiles.delete(k);
    pressure=1;
  }
  f.tiles.set(k,t);
  t.cut[i]=goal*pressure;t.fall[i]=f.fall;
}
function depthCm(f,base){
  return base==='asphalt'?4+f.blanket*.31:base==='dirt'?10+f.blanket*.68:22+f.blanket;
}
function iceAt(f,x,z){
  const t=f.tiles.get(tileKey(x,z));
  if(!t)return 0;
  const i=cellIndex(x,z);
  if(t.glaze[i]<55||currentCut(f,t,i)<.8)return 0;
  return Math.min(.82,(t.glaze[i]-55)/216);
}
function tileRows(f,t){
  const rows=[];
  for(let i=0;i<256;i++){
    if(!t.cut[i])continue;
    const cut=Math.round(currentCut(f,t,i));
    if(cut)rows.push([t.x+(i&15),t.z+(i>>4),cut]);
  }
  return rows;
}
// Display meshes update at about 12 Hz. Vehicle physics always samples
// the live field; nearby observers share already packed tiles in between.
// Selection is by distance, but stable output order avoids rebuilding a
// stationary mesh just because the viewer crossed a tile bisector.
function snowView(s,w,packed=false){
  if(s.season!=='winter'){snowFields.delete(w);return packed?'':[];}
  const f=snowField(s,w),x=s.player.x*4,z=s.player.z*4,near=[],chunks=[];
  if(!f.tiles.size)return packed?'':[];
  if(packed){
    const frame=Math.floor(12*s.elapsed);
    if(f.frame!==frame){f.frame=frame;f.views=new WeakMap();f.chunks=new Map();}
    const prev=f.views.get(s.player);
    if(prev&&(prev.x-x)**2+(prev.z-z)**2<12**2)return prev.data;
  }
  for(const t of f.tiles.values()){
    const d=(t.x+8-x)**2+(t.z+8-z)**2;
    if(d<=172**2)near.push({t,d});
  }
  near.sort((a,b)=>a.d-b.d);
  let remaining=1100;
  for(const {t,d} of near){
    let cols;
    if(packed){
      cols=f.chunks.get(t);
      if(!cols){cols={rows:tileRows(f,t)};f.chunks.set(t,cols);}
    }else cols={rows:tileRows(f,t)};
    let rows=cols.rows;
    if(!rows.length)continue;
    if(d>148**2)rows=rows.filter(q=>(q[0]-x)**2+(q[1]-z)**2<=160**2);
    if(rows.length>remaining)rows=rows.slice(0,remaining);
    if(!rows.length)continue;
    let data=rows;
    if(packed){
      if(rows===cols.rows){
        if(!cols.text)cols.text=Rescue.pack(rows);
        data=cols.text;
      }else data=Rescue.pack(rows);
    }
    chunks.push({key:tileKey(t.x,t.z),data});
    remaining-=rows.length;
    if(!remaining)break;
  }
  chunks.sort((a,b)=>a.key-b.key);
  if(!packed)return chunks.flatMap(q=>q.data);
  const data=chunks.map(q=>q.data).join('');
  f.views.set(s.player,{x,z,data});
  return data;
}
function packedSnow(s,w){return snowView(s,w,true);}
// Same profile as the snow surface mesh. Intersections use the higher
// bank, never a sum. Height is in centimetres above the flat snow layer.
function bankCm(banks,x,z){
  let h=0;
  if(banks)for(const p of banks){
    const r=p[2],d2=(p[0]-x)**2+(p[1]-z)**2;
    if(d2<r*r)h=Math.max(h,clamp(61*r,34,150)*(1-d2/(r*r)));
  }
  return h;
}
const footprints=new WeakMap();
// The settlement, roadside stops, paths and activity grounds are cleared
// by foot traffic. Keep their footprints shallow without slowing a player.
function trampled(w,p){
  if(p.x>-190&&p.x<410&&p.z>-216&&p.z<207)return true;
  if(p.x>-1705&&p.x< -1535&&p.z>195&&p.z<357)return true;
  for(const t of w.sites||empty){
    if(t.kind!=='vehicle'&&Math.abs(t.x-p.x)<18&&Math.abs(t.z-p.z)<18)return true;
  }
  return false;
}
function walkSnow(s,w,actor){
  const p=actor.player;
  if(actor.bath?.inside||(p.x>=436&&p.x<=470&&p.z>=-107&&p.z<=-93)||(p.x>=480&&p.x<=490&&p.z>=-104&&p.z<=-96)){
    footprints.delete(p);delete p.snowSink;return;
  }
  if(actor.drive.id||aboveRoad(p)||p.boat||p.riding||p.tube||p.perch||p.spa||p.relax||p.lift>.12||!p.moving){
    if(actor.drive.id||p.lift>.12||aboveRoad(p)||p.boat||p.relax||p.spa||p.perch||p.tube)delete p.snowSink;
    footprints.delete(p);
    return;
  }
  const stride=footprints.get(p);
  if(!stride){footprints.set(p,{x:p.x,z:p.z,side:1});return;}
  const span=distance(stride,p);
  if(span<(p.sprinting?.94:.61))return;
  stride.x=p.x;stride.z=p.z;
  if(span>2||inWater(w,p.x,p.z)||globalThis.WinterLife?.cleared(s,p.x,p.z)){delete p.snowSink;return;}
  const field=snowField(s,w);
  const base=surface(index(w),p.x,p.z);
  const depth=base!=='grass'||trampled(w,p)?4:depthCm(field,base);
  const step=Math.min(13,Math.round((p.sprinting?1:.75)*(2+.39*depth)));
  p.snowSink=.01*step;
  stride.side*=-1;
  const x=p.x+.14*stride.side*Math.cos(p.heading),z=p.z+.14*stride.side*Math.sin(p.heading);
  const ix=Math.round(4*x),iz=Math.round(4*z);
  stamp(field,ix,iz,step);
  if(depth>13)stamp(field,ix+Math.round(.92*Math.sin(p.heading)),iz-Math.round(.92*Math.cos(p.heading)),step*.65);
}
function axleSnow(f,c,m,depth){
  if(!f.tiles.size||c.iceFactor>.94)return {sink:0,pitch:0,roll:0,driven:0};
  const u=Math.sin(c.heading),v=Math.cos(c.heading),a=.5*m.axles,b=m.w<1?0:.5*m.w-.105;
  let hardLeft=0,hardRight=0;
  // Bilinear sampling prevents jumps on oblique passes over a rut.
  const height=(along,side)=>{
    const x=(c.x+u*along+v*side)*4,z=(c.z-v*along+u*side)*4;
    const i=Math.floor(x),j=Math.floor(z),dx=x-i,dz=z-j;
    const polish=iceAt(f,Math.round(x),Math.round(z));
    if(side<0)hardLeft+=polish;else hardRight+=polish;
    return clamp((cutAt(f,i,j)*(1-dx)+cutAt(f,i+1,j)*dx)*(1-dz)+
      (cutAt(f,i,j+1)*(1-dx)+cutAt(f,i+1,j+1)*dx)*dz,-38,depth);
  };
  const fl=height(a,-b),fr=b?height(a,b):fl,rl=height(-a,-b),rr=b?height(-a,b):rl;
  const front=(fl+fr)*.5,rear=(rl+rr)*.5;
  const belly=depth>12?clamp((front+rear)*.5-cutAt(f,Math.round(c.x*4),Math.round(c.z*4)),0,depth):0;
  return {sink:(front+rear)*.005,hardLeft:.5*hardLeft,hardRight:.5*hardRight,belly,pitch:(rear-front)*.573/m.axles,roll:(fr+rr-fl-rl)*.2865/m.w,
    driven:(c.drivetrain==='rwd'?rear:c.drivetrain==='fwd'?front:(front+rear)*.5)/depth};
}
function bladeStroke(f,banks,x,z,u,v,depth){
  for(let i=-6;i<=6;i++){
    const ix=Math.round(4*x+v*i),iz=Math.round(4*z+u*i);
    if(Math.abs(i)===6){
      const pile=Math.min(55,depth*1.35+7+bankCm(banks,ix*.25,iz*.25)*.41);
      stamp(f,ix,iz,-pile);
      stamp(f,ix+Math.round(v*Math.sign(i)),iz+Math.round(u*Math.sign(i)),-pile*.61);
    }
    else stamp(f,ix,iz,bankCm(banks,ix*.25,iz*.25)+depth);
  }
}
function sledTrace(s,w,sled,u,v){
  if(s.season!=='winter'||inWater(w,sled.x,sled.z))return;
  const field=snowField(s,w);
  for(const side of [-1,1]){
    const x=Math.round(4*(sled.x+.41*side*v)),z=Math.round(4*(sled.z+.41*side*u));
    stamp(field,x,z,4,.65);
  }
}
function pressSnow(c,m,a,snow,travel,dt){
  if(!snow||c.iceFactor>.94||!snow.field)return;
  // Rolling works per metre, wheelspin per second. Front wheels cut their
  // own line on a corner. Only the powered axle can dig while stationary.
  const digging=!c.plough&&c.spin>.27&&c.throttle>.3&&groundSpeed(c)<2;
  if(!travel&&!digging)return;
  a.stampTravel=(a.stampTravel||0)+travel;
  a.stampTime=(a.stampTime||0)+dt;
  if(a.stampTravel<.14&&(!digging||a.stampTime<.085))return;
  const f=snow.field,u=Math.sin(c.heading),v=Math.cos(c.heading);
  const blade=c.plough&&c.speed>.05;
  const load=clamp((m.mass+c.load)/1300,.51,1.35);
  const pressure=clamp(a.stampTravel*2.9*load,0,.82);
  const churn=digging?Math.min(.6,a.stampTime*2.5*c.spin):0;
  a.stampTime=a.stampTravel=0;
  if(c.model==='sled'){
    // Narrow ski cuts and a single broad powered track. A snowmobile
    // spreads its weight over the belt instead of digging two wheel wells.
    for(let i=-2;i<=2;i++){
      const ski=Math.abs(i)===2,along=ski?.775:-.775,side=i*(ski?.237:.18);
      const x=Math.round(4*(c.x+along*u+side*v)),z=Math.round(4*(c.z-along*v+side*u));
      const limit=snow.depth+bankCm(snow.banks,x*.25,z*.25);
      stamp(f,x,z,limit*(ski?.37:.64),Math.min(1,2*pressure+(ski?0:churn)));
      if(ski)stamp(f,x-Math.round(6*u),z+Math.round(6*v),-Math.min(6,.25*limit),pressure);
    }
    return;
  }
  const track=m.w<1?0:m.w*.5-.105;
  for(let axle=-1;axle<=1;axle+=2){
    const powered=c.drivetrain==='awd'||(axle>0?c.drivetrain==='fwd':c.drivetrain==='rwd');
    if(!pressure&&!(powered&&churn))continue;
    const dig=powered?churn:0,along=axle*m.axles*.5;
    for(let side=-1;side<=1;side+=2){
      const x=4*(c.x+u*along+v*track*side),z=4*(c.z-v*along+u*track*side);
      const ix=Math.round(x),iz=Math.round(z);
      const covering=bankCm(snow.banks,x*.25,z*.25);
      const limit=snow.depth+covering;
      const goal=limit*(dig?.99:.57);
      // A sloping shoulder and a narrow low point, with kicked-up snow
      // ejected to the outside of the tyre instead of a flat decal.
      for(let dx=-1;dx<=1;dx++)for(let dz=-1;dz<=1;dz++){
        const d2=(ix+dx-x)**2+(iz+dz-z)**2;
        if(d2<1.17)stamp(f,ix+dx,iz+dz,goal*(1-.72*d2),Math.min(1,pressure+dig),pressure);
      }
      const lip=Math.min(9,limit*(dig?.32:.14));
      stamp(f,Math.round(x+1.48*v*side),Math.round(z+1.48*u*side),-lip,Math.min(1,pressure+dig));
      if(!track)break;
    }
  }
  if(pressure&&blade){
    bladeStroke(f,snow.banks,c.x+2.55*u,c.z-2.55*v,u,v,snow.depth);
  }else if(pressure&&c.snowBank>.02){
    const end=Math.sign(c.speed)*m.d*.5;
    const width=m.w*.5;
    for(let i=-Math.floor(width*4);i<=Math.floor(width*4);i++){
      const x=Math.round(4*(c.x+end*u)+v*i),z=Math.round(4*(c.z-end*v)+u*i);
      const h=bankCm(snow.banks,x*.25,z*.25);
      if(h>8)stamp(f,x,z,Math.max(1,h-13)*.68,pressure);
    }
  }
}
function roadContact(s,w,c,base,m=specs(c)){
  if(s.season!=='winter'){
    c.surface=base;delete c.coverCm;
    c.iceFactor=c.snowBank=c.snowDepth=c.rut=0;
    if(!m.traffic)snowFields.delete(w);
    return null;
  }
  const map=winterMap(w),paved=base==='asphalt',dirt=base==='dirt';
  const k=key(c.x,c.z),banks=map.drifts.get(k),ice=map.patches.get(k);
  const field=!m.traffic?snowField(s,w):null;
  let bank=0,catchSide=0,catchEnd=0,left=0,right=0,front=0,rear=0,packedBank=0;
  if(banks||ice){
    const b=rect(c,m);
    // Closest point on the *body*, including overhangs. Overlapping
    // drifts are one mound, never several stacked collision impulses.
    if(banks)for(const p of banks){
      const x=p[0]-b.x,z=p[1]-b.z,r=p[2];
      const side=x*b.v+z*b.u,along=z*b.v-x*b.u;
      const dx=Math.max(0,Math.abs(side)-b.a),dz=Math.max(0,Math.abs(along)-b.b);
      const d2=dx*dx+dz*dz;
      if(d2>=r*r)continue;
      const depth=(1-Math.sqrt(d2)/r)*Math.min(1,r*.6);
      if(depth>bank){
        bank=depth;catchSide=clamp(side/b.a,-1,1);catchEnd=clamp(-along/b.b,-1,1);
        if(field&&field.tiles.size){
          const x0=c.x+b.v*catchSide*b.a+b.u*catchEnd*b.b;
          const z0=c.z+b.u*catchSide*b.a-b.v*catchEnd*b.b;
          const h=bankCm(banks,x0,z0);
          packedBank=clamp(cutAt(field,Math.round(x0*4),Math.round(z0*4))/Math.max(1,h),0,1);
        }
      }
    }
    if(ice){
      // Friction changes tyre by tyre, even if the body centre misses
      // the patch. A soft rim avoids a sudden kick across a seam.
      const tyre=(along,side)=>{
        const x=b.x+b.u*along+b.v*side,z=b.z-b.v*along+b.u*side;
        let amount=0;
        for(const p of ice){
          const d2=(x-p[0])**2+(z-p[1])**2;
          amount=Math.max(amount,Math.min(1,3*(1-d2/(p[2]*p[2]))));
        }
        return amount;
      };
      const a=m.axles*.5,t=m.w<1?0:b.a-.105;
      const fl=tyre(a,-t),rl=tyre(-a,-t),fr=t?tyre(a,t):fl,rr=t?tyre(-a,t):rl;
      left=(fl+rl)*.5;right=(fr+rr)*.5;
      front=(fl+fr)*.5;rear=(rl+rr)*.5;
    }
  }
  if(!m.traffic&&inWater(w,c.x,c.z))front=rear=left=right=1;
  c.iceFactor=(left+right)*.5;
  const swept=(bank>0||!m.traffic)&&globalThis.WinterLife?.cleared(s,c.x,c.z);
  if(swept||packedBank>.94)bank=0;
  const depth=swept?1:field?depthCm(field,base):paved?4:dirt?10:22;
  const rut=field?axleSnow(field,c,m,depth):null;
  if(rut){
    c.rut=clamp(100*rut.sink/depth,0,1);
    bank*=1-.14*packedBank;
    if(rut.hardLeft||rut.hardRight){
      left=Math.max(left,rut.hardLeft);right=Math.max(right,rut.hardRight);
      c.iceFactor=(left+right)*.5;
      front=Math.max(front,c.iceFactor);rear=Math.max(rear,c.iceFactor);
    }
    const clearance=m.rough>.8?21:13;
    if(rut.belly>clearance)bank=Math.max(bank,clamp((rut.belly-clearance)/8,0,1));
    if(rut.sink<-.07)bank=Math.max(bank,clamp(-rut.sink*2.7,0,.84));
    if(!m.traffic)c.coverCm=Math.round(depth);

  }
  const loose=(swept?.025:paved?.14+.028*(depth-4):dirt?.42+.022*(depth-10):Math.min(1,.78+.014*(depth-22)))*(1-c.iceFactor);
  c.snowBank=bank;
  c.snowDepth=Math.max(bank,loose*(1-.5*(c.rut||0)));
  c.surface=bank>.24?'deep':c.iceFactor>=.25?'ice':swept||paved?'packed':dirt?'slush':'deep';
  return {catchSide,catchEnd,split:right-left,front,rear,field,banks,depth,rut,loose,packedBank};
}

// Match AlderRoadbed::Scar. Evaluate the four tyre contacts, subtract
// the centre sample already supplied by GroundAt and let the springs carry
// the shell. Approaching the same patch the other way swaps left and right.
function axleRoad(grid,c,m){
  let lane,along=0,across=0,nearest=32;
  for(const r of grid.lanes.get(key(c.x,c.z))||empty){
    if(!Number.isFinite(r.start))continue;
    const dx=c.x-r.x,dz=c.z-r.z,t=clamp(dx*r.u+dz*r.v,0,r.len);
    const d=(dx-t*r.u)**2+(dz-t*r.v)**2;
    if(d>=nearest)continue;
    nearest=d;lane=r;along=r.start+t;across=dz*r.u-dx*r.v;
  }
  if(!lane)return null;
  const i=Math.floor(along/69),a=along-i*69-24-9*Math.sin(i*1.83);
  if(Math.abs(a)>4)return null;
  const b=across-(i%2?-1:1)*(i%3?2.45:1.12),patch=i%4===0,heave=i%4===1;
  const len=patch?2.16:heave?1.86:1.04,width=patch?1.04:heave?1.5:.80,rise=patch?.035:heave?.075:-.089;
  const sin=Math.sin(c.heading),cos=Math.cos(c.heading);
  const u=sin*lane.u-cos*lane.v,v=cos*lane.u+sin*lane.v;
  const sample=(x,z)=>rise*Math.max(0,1-((a+u*x+v*z)/len)**2-((b-v*x+u*z)/width)**2)**2;
  const f=m.axles*.5,r=m.w<1?0:m.w*.5-.105;
  const fl=sample(f,-r),fr=sample(f,r),rl=sample(-f,-r),rr=sample(-f,r);
  return {centre:sample(0,0),body:(fl+fr+rl+rr)*.25,pitch:(fl+fr-rl-rr)*28.65/m.axles,roll:(fl+rl-fr-rr)*28.65/m.w};
}

// Return the minimum translation normal from the obstacle towards the mover.
// Width is along (cos,sin), length along (-sin,cos).
function boxContact(a,b){
  const dx=a.x-b.x,dz=a.z-b.z;
  if(Math.abs(dx)>a.a+a.b+b.a+b.b||Math.abs(dz)>a.a+a.b+b.a+b.b)return null;
  const dot=Math.abs(a.v*b.v+a.u*b.u),cross=Math.abs(a.u*b.v-a.v*b.u);
  let min=Infinity,nx=0,nz=0;
  function axis(x,z,size){
    const projection=dx*x+dz*z,depth=size-Math.abs(projection);
    if(depth<=0)return false;
    if(depth<min){const sign=projection<0?-1:1;min=depth;nx=x*sign;nz=z*sign;}
    return true;
  }
  if(!axis(a.v,a.u,a.a+b.a*dot+b.b*cross)||!axis(-a.u,a.v,a.b+b.a*cross+b.b*dot)||
     !axis(b.v,b.u,b.a+a.a*dot+a.b*cross)||!axis(-b.u,b.v,b.b+a.a*cross+a.b*dot))return null;
  return {nx,nz};
}
function circleBox(p,r,b){
  const x=p.x-b.x,z=p.z-b.z;
  if(Math.abs(x)>b.a+b.b+r||Math.abs(z)>b.a+b.b+r)return null;
  const i=x*b.v+z*b.u,j=-x*b.u+z*b.v;
  let di=i-clamp(i,-b.a,b.a),dj=j-clamp(j,-b.b,b.b);
  const d2=di*di+dj*dj;
  if(d2>=r*r)return null;
  if(d2<1e-12){
    if(b.a-Math.abs(i)<b.b-Math.abs(j))di=i<0?-1:1;
    else dj=j<0?-1:1;
  }else{
    const inv=1/Math.sqrt(d2);di*=inv;dj*=inv;
  }
  return {nx:di*b.v-dj*b.u,nz:di*b.u+dj*b.v};
}
function onBridge(x,z){return x>=34.8&&x<=43.2&&z>=-53&&z<=-29;}
function onDock(x,z){
  return (x>=-20&&x<=-13.5&&z>=16.25&&z<=17.75)||
         (x>=61.25&&x<=62.75&&z>=-35.5&&z<=-29);
}
function inWater(w,x,z){
  if(onBridge(x,z))return null;
  if(w.winterFord&&Math.abs(x+610)<5.2){
    const bank=z-804-5*Math.sin((x+520)*.042);
    if(Math.abs(bank)<12)return {nx:0,nz:Math.sign(bank)||1};
  }
  for(const lake of w.lakes||empty){
    if(Math.abs(x-lake.x)>lake.rx||Math.abs(z-lake.z)>lake.rz)continue;
    const dx=(x-lake.x)/lake.rx,dz=(z-lake.z)/lake.rz;
    if(dx*dx+dz*dz<1){
      const nx=dx/lake.rx,nz=dz/lake.rz,n=Math.hypot(nx,nz)||1;
      return {nx:nx/n,nz:nz/n};
    }
  }
  return null;
}
function aboveRoad(p){return p.pit||p.flat||p.bus||p.upstairs||p.transit||p.swimming||p.riding;}
function clear(s,w,x,z,r=pedestrian,ignoreCarId=null,above=0){
  if(w.crossing?.(s.elapsed,x,z,r))return false;
  if(Math.max(Math.abs(x),Math.abs(z))+r>=w.halfSize)return false;
  const p={x,z};
  for(const b of index(w).objects.get(key(x,z))||empty){
    if(b.top>0&&above>=b.top)continue;
    if(b.radius?(x-b.x)**2+(z-b.z)**2<(b.radius+r)**2:circleBox(p,r,b))return false;
  }
  for(const list of [s.vehicles,s.traffic||empty,s.town?.traffic||empty]){
    for(const car of list){
      if(car.bedRide||car.id===ignoreCarId||Math.abs(x-car.x)>5+r||Math.abs(z-car.z)>5+r)continue;
      if(circleBox(p,r,rect(car,list===s.vehicles?specs(car):car)))return false;
    }
  }
  return true;
}
function walkable(s,w,x,z){
  if(s.season==='winter'&&s.winterLife?.figures)for(const f of s.winterLife.figures){
    if(f.hit||Math.abs(f.x-x)>1.5||Math.abs(f.z-z)>1.5)continue;
    const dx=x-f.x,dz=z-f.z,u=Math.sin(f.heading),v=Math.cos(f.heading);
    if(f.wall?(Math.abs(v*dx+u*dz)<1.16&&Math.abs(u*dx-v*dz)<.58):dx*dx+dz*dz<.49)return false;
  }
  for(const other of participants.get(w)||empty){
    if(other!==s&&!other.drive.id&&!aboveRoad(other.player)&&(x-other.player.x)**2+(z-other.player.z)**2<(2*pedestrian)**2)return false;
  }
  return clear(s,w,x,z)&&(s.season==='winter'||onDock(x,z)||!inWater(w,x,z));
}
function contact(s,w,grid,car,p){
  const a=rect(p,car.w&&car.d?car:specs(car)),{x,z}=p;
  if(w.crossing?.(s.elapsed,x,z,a.b))return {nx:0,nz:Math.sign(z+455)||1};
  if(Math.abs(x)+Math.abs(a.v)*a.a+Math.abs(a.u)*a.b>=w.halfSize)return {nx:-Math.sign(x),nz:0};
  if(Math.abs(z)+Math.abs(a.u)*a.a+Math.abs(a.v)*a.b>=w.halfSize)return {nx:0,nz:-Math.sign(z)};
  for(const b of grid.objects.get(key(x,z))||empty){
    if(b.radius){
      const hit=circleBox(b,b.radius,a);
      if(hit)return {nx:-hit.nx,nz:-hit.nz};
    }else{
      const hit=boxContact(a,b);
      if(hit)return hit;
    }
  }
  for(const list of [s.vehicles,s.traffic||empty,s.town?.traffic||empty]){
    for(const other of list){
      if(other.bedRide||other===car||Math.abs(x-other.x)>10||Math.abs(z-other.z)>10)continue;
      const hit=boxContact(a,rect(other,list===s.vehicles?specs(other):other));
      if(hit)return {...hit,other,traffic:list!==s.vehicles};
    }
  }
  for(const actor of participants.get(w)||empty){
    if(actor.drive.id||aboveRoad(actor.player))continue;
    const hit=circleBox(actor.player,pedestrian,a);
    if(hit)return {nx:-hit.nx,nz:-hit.nz,person:true};
  }
  if(s.season==='winter'&&!(car.w&&car.d))return null;
  return atWaterline(w,a);
}
function atWaterline(w,a){
  const {x,z}=a;
  if(w.winterFord&&Math.abs(x+610)<10&&Math.abs(z-804)<24){
    for(const along of [-a.b,0,a.b])for(const across of [-a.a,a.a]){
      const hit=inWater(w,x+a.u*along+a.v*across,z-a.v*along+a.u*across);
      if(hit)return hit;
    }
  }
  for(const lake of w.lakes||empty){
    if(Math.abs(x-lake.x)>lake.rx+5||Math.abs(z-lake.z)>lake.rz+5)continue;
    for(const along of [-a.b,0,a.b]){
      for(const across of [-a.a,a.a]){
        const hit=inWater(w,x+a.u*along+a.v*across,z-a.v*along+a.u*across);
        if(hit)return hit;
      }
    }
  }
  return null;
}

function canMoveTraffic(s,w,vehicle,p){
  if(!s.drive.id&&!aboveRoad(s.player)&&circleBox(s.player,pedestrian,rect(p,vehicle)))return false;
  return !contact(s,w,index(w),vehicle,p);
}
function vehicleContact(car,p,radius){
  return circleBox(p,radius,rect(car,car.w&&car.d?car:specs(car)));
}
function occupy(s,c){
  Object.assign(s.player,{x:c.x,z:c.z,heading:c.heading,moving:groundSpeed(c)>.2,sprinting:false});
}
function park(c,keepSnow=false){
  // Changing seats must not lift a buried car out of its wheel wells.
  const support=keepSnow?controls(c).boost:0;
  chassis.delete(c);
  if(support)controls(c).boost=support;
  c.clutch=false;c.shifter=0;delete c.starter;delete c.copilotBrake;
  Object.assign(c,{yawRate:0,steerAngle:0,spin:0,stuck:keepSnow&&c.stuck,towReady:false,flipped:false,yawKick:0});
  Object.assign(c,{speed:0,slip:0,steer:0,gear:0,rpm:c.ignition?850:0,braking:false,brake:0,throttle:0,pitch:0,roll:0,spring:0,pitchRate:0,rollRate:0,bounce:0,bounceRate:0});
}
function syncSite(w,c){
  const site=(w.sites||empty).find(t=>t.id===c.id);
  if(site)Object.assign(site,{x:c.x,z:c.z,heading:c.heading});
}
function repair(c){
  if(c.barnFind)return;
  delete c.missingWheel;
  delete c.lakeStress;delete c.submersion;delete c.fissure;delete c.dents;
  Object.assign(c,{health:100,damage:0,frontDamage:0,rearDamage:0,leftDamage:0,rightDamage:0,
    brokenL:false,brokenR:false,cracked:false,crush:0,impactEnd:0,impactSide:0,impactSpeed:0});
  delete c.frontBar;delete c.rearBar;
}
function impactZone(c,nx,nz,other){
  const u=Math.sin(c.heading),v=Math.cos(c.heading);
  const forward=-nx*u+nz*v,side=-nx*v-nz*u;
  const offset=other?(other.x-c.x)*v+(other.z-c.z)*u:0;
  c.impactEnd=Math.abs(forward)>.43?Math.sign(forward):0;
  c.impactSide=Math.abs(side)>.32?Math.sign(side):Math.abs(offset)>.31?Math.sign(offset):0;
}
function damage(s,c,normalSpeed,nx,nz,other){
  // A low-speed parking tap is harmless. A glancing scrape is rated by the
  // speed into the wall, never by the parallel component or elapsed frames.
  if(normalSpeed<1.6||s.elapsed-c.lastImpact<.32)return;
  c.lastImpact=s.elapsed;c.impact++;
  const amount=clamp(Math.round(.29*(normalSpeed-1)**2),1,66);
  impactZone(c,nx,nz,other);
  // A bounded history, separate from the latest impact animation. Store
  // signed local contact plus strength so a later impact cannot move a dent.
  if(!c.dents)c.dents=[];
  if(c.dents.length>=12)c.dents.shift();
  c.dents.push([c.impactEnd,c.impactSide,amount,Math.round(c.odometer*10)]);
  c.impactSpeed=normalSpeed;
  // The collision normal, not the gear, identifies which end was struck.
  const forward=-nx*Math.sin(c.heading)+nz*Math.cos(c.heading);
  const side=c.impactSide;
  if(side){
    const sideKey=side<0?'leftDamage':'rightDamage';
    c[sideKey]=Math.min(100,c[sideKey]+Math.round(amount*(c.impactEnd?.46:1)));
  }
  if(normalSpeed>=11.5&&c.impactEnd>=0&&!small(c))c.cracked=true;
  if(normalSpeed>=10&&!small(c)){
    c.hazards=true;c.signal=0;c.indicatorAt=s.elapsed;
  }
  c.crush=Math.sign(forward);
  if(!small(c)&&c.model!=='camper'&&Math.abs(forward)>.28){
    const front=forward>0,k=front?'frontDamage':'rearDamage',bar=front?'frontBar':'rearBar';
    c[k]=clamp(c[k]+amount,0,100);
    if(front&&c[k]>=24){
      if(side<=0||c[k]>=48)c.brokenL=true;
      if(side>=0||c[k]>=48)c.brokenR=true;
    }
    if(c[k]>=45&&!c[bar]){
      const at=point(c,Math.sign(forward)*specs(c).d*.5);
      c[bar]={...at,heading:c.heading,born:s.elapsed,side:side<0?-1:1};
    }
  }
  c.health=Math.max(0,c.health-amount);
  c.damage=Math.min(100,c.damage+amount);
  c.pitch=clamp(c.pitch-Math.sign(c.speed)*Math.min(3,normalSpeed*.18),-5,5);
  c.bounceRate=-Math.min(.7,normalSpeed*.04);
}
// Collision response on a moving traffic car. Velocities are resolved along
// the contact normal, with only a small fraction of elastic rebound. The
// lane follower integrates longitudinal and lateral energy before steering back.
function trafficImpact(s,w,car,npc,nx,nz,closing){
  if(closing<=.001)return 0;
  const m=specs(car).mass,n=npc.mass||1610;
  const impulse=closing*(closing>1.5?1.035:1);
  const delta=impulse*m/(m+n);
  const sin=Math.sin(npc.heading),cos=Math.cos(npc.heading);
  npc.speed=clamp((npc.speed||0)-delta*(nx*sin-nz*cos),-13,43);
  npc.slip=clamp((npc.slip||0)-delta*(nx*cos+nz*sin),-9,9);
  if(closing>1.6){
    const moment=clamp(((car.x-npc.x)*nz-(car.z-npc.z)*nx)*.5,-1,1);
    npc.spin=clamp((npc.spin||0)-moment*delta*.13,-1.7,1.7);
    if(npc.lastImpact==null||s.elapsed-npc.lastImpact>.32){
      impactZone(npc,-nx,-nz,car);
      npc.lastImpact=s.elapsed;npc.impactSpeed=delta;
      npc.dent=clamp((npc.dent||0)+delta*.036,0,1);
    }
    npc.shock=Math.min(3,.45+closing*.12);
    npc.braking=true;
    car.yawKick=clamp(car.yawKick-moment*(impulse-delta)*.085,-1.25,1.25);
    damage(s,car,impulse-delta,nx,nz,npc);
  }
  return impulse-delta;
}

// The traffic car may be the one to arrive at the contact first. Test
// against the same hulls used by players instead of erasing its speed.
function advanceTraffic(s,w,npc,next){
  const grid=index(w),hit=contact(s,w,grid,npc,next);
  if(!hit)return true;
  if(!hit.other||hit.traffic){
    if(!hit.other||!globalThis.Tract?.bump?.(s,npc,hit.other,hit.nx,hit.nz))npc.speed=npc.slip=npc.spin=0;
    return false;
  }
  const car=hit.other,nx=-hit.nx,nz=-hit.nz;
  const sin=Math.sin(car.heading),cos=Math.cos(car.heading);
  const u=Math.sin(npc.heading),v=Math.cos(npc.heading);
  const nc=(sin*nx-cos*nz)*car.speed+(cos*nx+sin*nz)*car.slip;
  const nv=(u*nx-v*nz)*npc.speed+(v*nx+u*nz)*(npc.slip||0);
  const delta=trafficImpact(s,w,car,npc,nx,nz,nv-nc);
  if((participants.get(w)||empty).some(q=>q.drive.id===car.id&&q.drive.seat==='driver')){
    car.speed=clamp(car.speed+(sin*nx-cos*nz)*delta,-7,specs(car).max);
    car.slip=clamp(car.slip+(cos*nx+sin*nz)*delta,-12,12);
  }else{
    // Momentum against a parked car is dissipated by its tyres.
    const d=Math.min(.46,delta*.044);
    const pushed={x:car.x+nx*d,z:car.z+nz*d,heading:car.heading};
    if(!contact(s,w,grid,car,pushed)){Object.assign(car,pushed);syncSite(w,car);}
    car.yawKick=0;
  }
  return false;
}
function move(s,w,grid,c,dx,dz,angle,dt){
  const at=t=>({x:c.x+dx*t,z:c.z+dz*t,heading:c.heading+angle*t});
  const next=at(1),hit=contact(s,w,grid,c,next);
  if(!hit){Object.assign(c,next);return;}
  // Keep the last clear pose. Only colliding substeps pay for this search.
  let lo=0,hi=1;
  for(let i=0;i<7;i++){
    const mid=(lo+hi)*.5;
    if(contact(s,w,grid,c,at(mid)))hi=mid;
    else lo=mid;
  }
  Object.assign(c,at(lo));
  const {nx,nz,other,traffic}=hit;
  const vx=dx/dt,vz=dz/dt,normal=vx*nx+vz*nz;
  const sin=other?Math.sin(other.heading):0,cos=other?Math.cos(other.heading):1;
  const forward=sin*nx-cos*nz,across=cos*nx+sin*nz;
  const otherNormal=other?forward*(other.speed||0)+across*(other.slip||0):0;
  const closing=Math.max(0,otherNormal-normal);
  const moving=other&&!traffic&&Math.hypot(other.speed,other.slip)>.05;
  const ratio=other&&!traffic?specs(c).mass/(specs(other).mass+specs(c).mass):0;
  const rebound=closing>1.6&&!hit.person?.14:0;
  const old=c.impact;
  const roadDelta=traffic&&!other.route?trafficImpact(s,w,c,other,nx,nz,closing):0;
  if((!traffic||other.route)&&!hit.person)damage(s,c,closing*(moving?1-ratio:1),nx,nz,other);
  if(c.impact!==old&&Array.isArray(s.events)){
    s.events.push(c.name+' · удар, кузов '+Math.round(c.health)+'%');
    if(s.events.length>35)s.events.shift();
  }
  if(other&&!traffic)damage(s,other,closing*ratio,-nx,-nz,c);
  if(moving){
    // Two driven cars exchange momentum along the contact normal. Never
    // teleport a peer or write to the peer's controls, gear or seat.
    const impulse=closing*(1+rebound)*ratio;
    other.speed=clamp(other.speed-forward*impulse,-7,specs(other).max);
    other.slip=clamp(other.slip-across*impulse,-12,12);
  }else if(other&&!traffic&&closing>1.6){
    // Handbrake set on a parked vehicle. A short shove can displace it but
    // must not push it through another car, post or garage wall.
    const delta=Math.min(.35,closing*ratio*.035);
    const pushed={x:other.x-nx*delta,z:other.z-nz*delta,heading:other.heading};
    if(!contact(s,w,grid,other,pushed)){
      Object.assign(other,pushed);
      syncSite(w,other);
    }
  }
  const friction=1-clamp(closing*.012,.025,.32);
  const after=traffic&&!other.route?normal+roadDelta:moving?normal+closing*(1+rebound)*(1-ratio):Math.max(0,normal)+closing*rebound;
  const x=(vx-nx*normal)*friction+nx*after;
  const z=(vz-nz*normal)*friction+nz*after;
  const u=Math.sin(c.heading),v=Math.cos(c.heading);
  c.speed=clamp(x*u-z*v,-specs(c).max,specs(c).max);
  c.slip=clamp(x*v+z*u,-specs(c).max,specs(c).max);
  if(!hit.person&&Math.abs(nx*v+nz*u)>.76&&closing>16/specs(c).lean)
    startRoll(c,-(nx*v+nz*u));
  // A side swipe should slide along the fence rather than reversing the car.
  const glide={x:c.x+x*dt*(1-lo),z:c.z+z*dt*(1-lo),heading:c.heading};
  if(!contact(s,w,grid,c,glide))Object.assign(c,glide);
}
// The selected ratio and clutch are owned by the driver's car on the host.
// Command pairs are idempotent. Releasing Shift after exiting is harmless.
const gearLetters=['R','N','1','2','3','4','5'];
function shift(c,key){
  const a=controls(c);
  if(key==='manual'){
    if(groundSpeed(c)>.35)return fail('Сначала остановитесь.');
    c.manual=!c.manual;c.clutch=false;c.shifter=0;a.stall=0;
    return ok(c.manual?'Механика · Shift сцепление, запятая и точка меняют передачу.':'Включён автомат.');
  }
  if(!c.manual)return fail('Механика выключена.');
  if(key==='clutch'||key==='unclutch'){
    c.clutch=key==='clutch';
    return ok(c.clutch?'Сцепление выжато.':'Сцепление отпущено.');
  }
  if(!c.clutch)return fail('Выжмите сцепление · левый Shift.');
  const next=clamp(c.shifter+(key==='up'?1:-1),-1,5);
  if(next<0&&c.speed>.65||next>0&&c.speed<-.65)return fail('Остановитесь для смены направления.');
  if(next&&Math.abs(c.speed)>gearTop(specs(c),next)*1.24)return fail('Слишком высокая скорость для этой передачи.');
  c.shifter=next;
  return ok('Передача · '+gearLetters[next+1]);
}
function gearTop(m,n){return n<0?7:([0,.222,.407,.624,.837,1][n]||1)*m.max;}
function idle(c){return 850+Math.round(475*Math.max(0,1-1.6*c.engineHeat));}
function instruments(c,m){
  if(!c.ignition){c.gear=0;c.rpm=0;return;}
  const speed=Math.abs(c.speed);
  if(c.starter>0){c.rpm=230+Math.round(50*Math.sin(c.starter*53));c.gear=0;return;}
  if(c.manual){
    c.gear=c.shifter;
    const free=c.clutch||!c.shifter;
    const rpm=free?idle(c)+c.throttle*4750:Math.max(idle(c),speed/gearTop(m,c.shifter)*5200+410*c.throttle+3000*c.spin);
    c.rpm=clamp(rpm,630,6450);return;
  }
  const limits=[0,6.6,13,19,25],ratio=m.power?Math.min(1.38,m.max/41):m.max/36;
  if(c.speed<-.08)c.gear=-1;
  else if(speed<.08)c.gear=0;
  else{
    let gear=clamp(Math.trunc(c.gear),1,5);
    while(gear<5&&speed>limits[gear]*ratio+.7)gear++;
    while(gear>1&&speed<limits[gear-1]*ratio-.8)gear--;
    c.gear=gear;
  }
  const top=(c.gear===5?m.max:limits[Math.max(1,c.gear)]*ratio);
  if(!c.gear&&c.spin>.1)c.gear=1;
  c.rpm=clamp(850+speed/top*4250+550*c.throttle+3550*c.spin,850,6500);
  if(!small(c)&&c.model!=='tractor')c.rpm=Math.max(idle(c),c.rpm);
}
// Separate compound / tread response on hard snow, loose snow and ice.
// Summer tyres retain the base handling. Studs favour ice, off-road tyres
// and chains pull better through deep snow. All sets are free at service.
const tyreSets={
  summer:{name:'Летние',packed:1,deep:1,ice:1},
  winter:{name:'Зимние',packed:1.31,deep:1.34,ice:1.86},
  studded:{name:'Шипованные',packed:1.24,deep:1.18,ice:2.55},
  offroad:{name:'Внедорожные',packed:1.09,deep:1.65,ice:1.17}
};
function serviceable(s,c){
  return s.status==='playing'&&c&&s.vehicles.includes(c)&&!small(c)&&c.model!=='camper'&&!c.flipped&&
    groundSpeed(c)<.35&&!aboveRoad(s.player)&&distance(s.player,c)<4.4&&
    (!s.drive.id||s.drive.id===c.id&&s.drive.seat==='driver');
}
function changeTyres(s,w,c,type){
  if(!serviceable(s,c)||s.drive.id!==c.id||!atService(w,c))return fail('Остановитесь за рулём в боксе или в гаражном дворе.');
  if(!Object.hasOwn(tyreSets,type))return fail('Нет такого комплекта шин.');
  c.tyres=type;c.chains=false;
  return ok(tyreSets[type].name+' шины установлены.');
}
function chains(s,w,c){
  if(!serviceable(s,c))return fail('Остановитесь у машины.');
  if(s.season!=='winter'&&!c.chains)return fail('Цепи пригодятся зимой.');
  c.chains=!c.chains;
  if(c.chains&&c.stuck)release(c,1.3);
  return ok(c.chains?'Цепи на ведущих колёсах. Трогайтесь плавно.':'Цепи сняты.');
}
function release(c,assist){
  const a=controls(c);
  c.stuck=false;
  a.rock=a.buried=a.sign=a.stroke=0;
  a.boost=Math.max(a.boost,assist);
}
function boards(s,w,c){
  if(!serviceable(s,c)||s.drive.id||s.season!=='winter')return fail('Подойдите пешком к застрявшей машине.');
  if(c.boards>0)return fail('Под колёсами уже есть настил.');
  c.boards=4;
  release(c,.7);
  return ok('Доски под ведущими колёсами. Трогайтесь без рывков.');
}
function personSide(s,c){
  return (s.player.x-c.x)*Math.sin(c.heading)-(s.player.z-c.z)*Math.cos(c.heading);
}
function push(s,w,c){
  if(!serviceable(s,c)||s.drive.id)return fail('Подойдите к бамперу остановившейся машины.');
  const along=personSide(s,c);
  if(Math.abs(along)<specs(c).d*.35)return fail('Упритесь в передний или задний бампер.');
  const driver=(participants.get(w)||empty).find(p=>p.drive.id===c.id&&p.drive.seat==='driver');
  if(!driver)return fail('Друг должен сесть за руль.');
  const a=controls(c);
  if(!a.helpers)a.helpers=new Map();
  const dir=-Math.sign(along);
  a.helpers.set(s.player,{remaining:2.5,dir});
  release(c,.75);
  return ok(dir>0?'Толкаете вперёд. Другу пора дать газ.':'Толкаете назад. Другу пора сдать назад.');
}
function wheelTarget(s,c){
  const m=specs(c),end=personSide(s,c)>=0?1:-1;
  const across=(s.player.x-c.x)*Math.cos(c.heading)+(s.player.z-c.z)*Math.sin(c.heading);
  const side=across>0?1:-1;
  const at=point(c,end*m.axles*.5,side*(m.w*.5-.105));
  return {end,side,at,name:(end>0?'переднее':'заднее')+(side>0?' правое':' левое')};
}
function digWheel(s,w,c){
  if(!serviceable(s,c)||s.drive.id||s.season!=='winter')return fail('Встаньте у нужного колеса.');
  const q=wheelTarget(s,c);
  if(distance(s.player,q.at)>2.1)return fail('Подойдите к колесу.');
  const f=snowField(s,w),banks=winterMap(w).drifts.get(key(c.x,c.z)),grid=index(w);
  for(let i=-1;i<=5;i++)for(let j=-1;j<=2;j++){
    const p=point({...q.at,heading:c.heading},q.end*i*.25,q.side*j*.25);
    const x=Math.round(4*p.x),z=Math.round(4*p.z);
    const base=surface(grid,x*.25,z*.25);
    const h=bankCm(banks,x*.25,z*.25)+depthCm(f,base);
    stamp(f,x,z,j===2?-Math.min(14,h*.6):h);
  }
  f.frame=-1;
  if(c.drivetrain==='awd'||(c.drivetrain==='rwd'?q.end<0:q.end>0))release(c,.58);
  return ok('Расчищено '+q.name+' колесо.');
}
function dig(s,w,c){
  if(!serviceable(s,c)||s.drive.id||s.season!=='winter')return fail('Встаньте у машины со стороны сугроба.');
  const f=snowField(s,w),m=specs(c),end=personSide(s,c)>=0?1:-1;
  const u=Math.sin(c.heading),v=Math.cos(c.heading),width=Math.ceil(m.w*2);
  const banks=winterMap(w).drifts.get(key(c.x,c.z));
  const grid=index(w);
  // Clear a ramp beneath the near axle, including enough width for the
  // bumper to come out. The displaced snow piles up outside the exit.
  for(let i=0;i<=Math.ceil((m.d*.5+1.25)*4);i++){
    for(let j=-width-2;j<=width+2;j++){
      const x=Math.round(4*c.x+end*i*u+j*v),z=Math.round(4*c.z-end*i*v+j*u);
      const base=surface(grid,x*.25,z*.25);
      const h=bankCm(banks,x*.25,z*.25)+depthCm(f,base);
      stamp(f,x,z,Math.abs(j)>width+1?-Math.min(16,h*.64):h);
    }
  }
  release(c,1.15);
  f.frame=-1;
  roadContact(s,w,c,surface(grid,c.x,c.z));
  return ok(end>0?'Путь перед машиной расчищен.':'Снег за машиной убран. Можно сдать назад.');
}
function tyreForces(c,snow){
  if(c.model==='sled'){
    snow.stability=.25;snow.sideGrip=1;snow.dug=0;
    return 1.65;
  }
  const set=tyreSets[c.tyres]||tyreSets.summer;
  const deep=clamp((Math.max(snow.loose,c.snowBank)-.18)*1.6,0,1);
  const tread=set.packed+(set.deep-set.packed)*deep;
  const compound=tread+(set.ice-tread)*c.iceFactor;
  const footing=c.chains?1.12+.35*deep+.28*c.iceFactor:1;
  // Running in compact tracks is efficient until the driven axle spins
  // through hardpack. Then wheel wells deepen and the floor bottoms out.
  const dug=deep*clamp((snow.rut.driven-.58)*3.1,0,1);
  snow.dug=dug;
  snow.sideGrip=Math.min(1.34,1+.47*(compound-1)+(c.chains?.14:0));
  snow.stability=clamp(1.35*(compound-1)+(c.chains?.27:0),0,.76);
  return c.boards>0?2.45:compound*footing*(1+.19*c.rut-dug*(c.chains?.12:.49));
}
// Contact with a deep bank while still spinning the wheels packs snow
// under the floor. A reversing car has a clear path along its own tracks.
// Require several real changes of direction, not simultaneous W+S inputs.
function rockCar(c,a,snow,pedal,dt){
  // Steered front wheels plough sideways through loose snow. A low car
  // starting on full lock can dig itself in even outside a marked bank.
  const scrub=snow&&snow.loose>.68&&Math.abs(c.steer)>.65&&c.spin>.4;
  if(!snow||c.plough||c.boards||c.snowBank<.35&&(snow.loose<.68||!c.stuck&&snow.dug<.13&&!scrub)){
    c.stuck=false;
    a.driveIn=a.rock=a.stroke=a.sign=a.buried=0;
    return;
  }
  if(a.boost>0)return;
  if(!c.stuck){
    if(!a.driveIn&&Math.abs(c.speed)>.45)a.driveIn=Math.sign(c.speed);
    if(pedal*a.driveIn<0&&Math.abs(c.speed)<.25){a.boost=1.65;return;}
    const belly=c.snowBank>.65&&pedal*snow.catchEnd>-.15;
    const spinning=scrub||snow.loose>.68&&snow.dug>.22&&c.spin>.32;
    const sinking=(belly||spinning)&&groundSpeed(c)<1.28&&Math.abs(pedal)>.68;
    const resistance=(c.drivetrain==='awd'?1.66:1)*(c.tyres==='summer'?1:1.28)*(c.chains?1.6:1);
    a.buried=clamp(a.buried+dt*(sinking?(1+.56*snow.dug)/resistance:-1.35),0,3);
    if(a.buried>.78){
      c.stuck=true;
      a.sign=Math.sign(pedal);a.stroke=.22;
    }
  }
  if(!c.stuck)return;
  const dir=Math.sign(pedal);
  if(dir&&dir!==a.sign){
    if(a.stroke>.15&&a.stroke<1.6)a.rock++;
    else a.rock=0;
    a.sign=dir;a.stroke=0;
    if(a.rock>=3){
      a.boost=2.9;
      a.rock=a.buried=a.sign=0;c.stuck=false;
      c.speed=dir*2.15;
      return;
    }
  }
  a.stroke+=dt;
  c.speed=ease(c.speed,dir*.31*Math.exp(-a.stroke*4.8),18,dt);
  c.slip=ease(c.slip,0,20,dt);
  c.yawRate=ease(c.yawRate,0,16,dt);
  if(!dir&&Math.abs(c.speed)<.04)c.speed=0;
}
function startRoll(c,side){
  if(c.flipped||small(c)||c.model==='camper'||!side)return;
  const a=controls(c);
  a.angle=180*Math.sign(side);a.tipTime=0;
  c.flipped=true;c.ignition=false;c.stuck=false;
  c.throttle=c.spin=c.yawRate=c.steer=c.steerAngle=0;
  if(c.model==='tractor')c.plough=false;
  c.braking=true;c.hazards=true;c.blower=false;
  c.speed*=.46;c.slip*=.32;
}
const roofHeight={tractor:2.52,uaz:2.05,niva:1.62,niva21213:1.65,uaz469:1.98,
  kamaz:2.87,paz:2.83,gazelle:2.12,zil130:2.43,skyline:1.41,oka:1.43};
function rollCar(s,w,grid,c,dt){
  const a=controls(c);
  a.tipTime=Math.min(1,a.tipTime+dt/.95);
  const t=a.tipTime,side=a.angle<0?-1:1;
  c.roll=side*(180*t*t*(3-2*t)+4*Math.sin(t*5*Math.PI)*t);
  c.pitch=ease(c.pitch,0,7,dt);
  // Rotate about the lower outside contact edge, not the centre at road
  // level. The roof touches the ground at 180 degrees.
  const roll=c.roll*Math.PI/180,height=roofHeight[c.model]||1.43;
  c.bounce=specs(c).w*.5*Math.abs(Math.sin(roll))+height*Math.max(0,-Math.cos(roll))+.11*Math.sin(t*Math.PI);
  const u=Math.sin(c.heading),v=Math.cos(c.heading);
  c.speed*=Math.exp(-5*dt);c.slip*=Math.exp(-5*dt);
  if(groundSpeed(c)<.1||t===1){c.speed=c.slip=0;return;}
  move(s,w,grid,c,(u*c.speed+v*c.slip)*dt,(-v*c.speed+u*c.slip)*dt,0,dt);
}
// Dynamic bicycle model. Velocity components are in body axes. The front
// and rear contact patches have independent grip, slip and torque demand.
// This gives a real lateral impulse *before* rotating the local coordinates.
function slide(c,m,a,snow,weather,rough,hand,steering,power,side,dt){
  const u=c.speed,v=c.slip,rate=c.yawRate,speed=Math.hypot(u,v);
  const fwd=c.drivetrain==='fwd',awd=c.drivetrain==='awd';
  const bias=fwd?1:awd?(c.model==='skyline'?.33:.5):0;
  const weight=fwd?.6:awd?.54:.51;
  const frontDist=m.axles*(1-weight),rearDist=m.axles*weight;
  const normal=(snow?8.8-3.1*c.snowDepth:12.3*weather)*rough;
  const gripF=snow?(normal+(5.1-normal)*snow.front)*snow.sideGrip:normal;
  const gripR=snow?(normal+(5.1-normal)*snow.rear)*snow.sideGrip*(c.shopDrift&&!fwd&&!awd?.76:1):normal;
  const load=clamp(weight+.052*c.brake-.025*power,.39,.69);
  const sa=Math.sin(steering),ca=Math.cos(steering);
  // The wheel's local transverse speed vanishes when it rolls freely.
  const frontSlip=u*sa-(v+frontDist*rate)*ca;
  const rearSlip=rearDist*rate-v;
  // Partial slip consumes a fraction of the driven axle's friction circle.
  // Locking the rear tyres leaves the steering axle free to turn.
  const throttleLoss=power*(snow?.73*(1-.5*snow.stability):weather<1?.52:.32);
  const steeringLoad=clamp((Math.abs(c.steer)*speed-3)/6,0,1);
  // Hard turn-in on a slippery surface unloads the back axle. With
  // countersteer it recovers as the front wheels line up with the slide.
  const release=snow?steeringLoad*(.57+.41*c.iceFactor)*(1-bias*.94)*(1-snow.stability):0;
  // An aggressive sustained handbrake spin on glassy ice can lock both
  // ends. The steering tyres then skate until the handbrake is released.
  a.spinning=hand&&c.iceFactor>.5&&speed>6&&(a.spinning||Math.abs(rate)>2.85);
  const frontLimit=gripF*load*(1-throttleLoss*bias*.7-(hand?0:.32*c.brake))*(1+.54*release)*(a.spinning?.18:1);
  const rearLimit=gripR*(1-load)*(hand?.045:Math.max(.055,(1-throttleLoss*(1-bias)-.46*c.brake)*(1-release)));
  const steeringGrip=clamp(7.5/(1+.044*speed),2.7,7.5);
  const front=clamp(frontSlip*steeringGrip,-frontLimit,frontLimit);
  const rear=clamp(rearSlip*steeringGrip,-rearLimit,rearLimit);
  // Forward effort in a steered driven wheel pulls the nose around.
  const latF=front*ca+power*bias*sa*1.35*Math.sign(u),latR=rear;
  const moment=(latF*frontDist-latR*rearDist)/(.18*m.axles*m.axles);
  const catching=u>0&&side*v>.13&&!hand&&rate*side<0;
  const damper=hand?.24:catching?7:power>0&&!fwd?1.86:2.25;
  // Stabilising torque for keyboard countersteer. It changes angular
  // velocity only. Grip is still required to redirect the car's path.
  const correction=catching?clamp(v*2.,-7,7)*Math.abs(side):0;
  let yaw=clamp((rate+(moment+correction)*dt)*Math.exp(-damper*dt),-3.8,3.8);
  if(snow){
    yaw+=clamp(u*.17,-1,1)*(1.28*c.snowBank*snow.catchSide+snow.split*(.48*power-1.11*c.brake))*dt*5.7;
  }
  // Fade tyre dynamics into parking geometry. This also keeps turning the
  // wheel at a complete stop from injecting any angular momentum.
  const low=clamp((4-speed)/2.8,0,1);
  yaw+=(u/m.axles*Math.tan(steering)-yaw)*low;
  c.yawRate=yaw;
  yaw+=c.yawKick;
  // Apply tyre forces in the current body frame; then transform the same
  // world velocity into the rotated frame. Do not clamp a sliding body's
  // inertial reverse speed to the engine reverse-gear limit during a spin.
  const resistance=(snow?.85*c.snowDepth:0)+a.drag;
  const longitudinal=u-front*sa*dt;
  const lateral=(v+(latF+latR)*dt)*Math.exp(-resistance*dt);
  const turnSin=Math.sin(yaw*dt),turnCos=Math.cos(yaw*dt);
  c.speed=longitudinal*turnCos+lateral*turnSin;
  c.slip=lateral*turnCos-longitudinal*turnSin;
  const limit=Math.min(m.max,speed);
  if(groundSpeed(c)>limit+.00001){
    const ratio=limit/groundSpeed(c);
    c.speed*=ratio;c.slip*=ratio;
  }
  if(speed<.08&&Math.abs(c.slip)<.08)c.slip=0;
  return yaw;
}
function integrate(s,w,grid,c,input,dt){
  if(c.flipped){rollCar(s,w,grid,c,dt);return;}
  const m=specs(c),a=controls(c),old=c.speed,speed=Math.abs(old);
  a.boost=Math.max(0,a.boost-dt);
  const raw=clamp(input.forward||0,-1,1),side=clamp(input.strafe||0,-1,1);
  // In manual mode S is always the brake. W supplies throttle in both
  // directions; no throttle reaches the tyres in neutral or while clutching.
  const neutral=c.starter>0||c.manual&&(c.clutch||!c.shifter);
  const pedal=neutral?0:c.manual?Math.max(0,raw)*Math.sign(c.shifter):raw;
  const braking=c.manual&&raw<0||neutral&&!c.manual&&raw*old<0;
  if(c.manual){
    const strain=c.ignition&&!neutral&&speed<.55&&
      (raw<.18||c.shifter>=3||c.shifter===2&&raw<.68);
    a.stall=strain?(a.stall||0)+dt:0;
    if(a.stall>.39){
      c.ignition=false;c.blower=false;c.rpm=0;a.stall=0;
      s.events.push('Заглохли · выжмите сцепление или включите нейтраль и поверните ключ.');
      if(s.events.length>12)s.events.shift();
    }
  }
  const contest=s.winterLife?.tug;
  const pulling=contest?.start&&contest.start<=s.elapsed&&(contest.a===c.id||contest.b===c.id);
  // Forward throttle against a taut rope keeps producing wheel torque
  // even when a stronger rival pulls the car backwards.
  const brake=braking||pedal*old<0&&speed>.12&&!(pulling&&pedal>0),hand=!!input.handbrake||c.copilotBrake>0;
  c.steer=ease(c.steer,side,side?7:9,dt);
  c.braking=brake||hand;
  c.brake=hand?1:brake?Math.abs(raw):0;
  c.throttle=c.braking||c.starter>0?0:c.manual?Math.max(0,raw):Math.abs(pedal);
  const base=surface(grid,c.x,c.z),snow=roadContact(s,w,c,base);
  const paved=base==='asphalt',dirt=base==='dirt';
  const rough=paved||snow&&c.iceFactor>.95?1:dirt?.5+.5*m.rough:m.rough;
  const compound=snow?tyreForces(c,snow):1;
  if(!small(c))rockCar(c,a,snow,hand||!c.ignition?0:pedal,dt);
  const weather=(s.weather==='rain'||s.weather==='storm')?.77:1;
  const grip=snow?Math.min(1,compound*((.61-.15*c.snowDepth)*rough*(1-c.iceFactor)+.135*c.iceFactor)):rough*weather;
  const load=1+c.load/m.mass;
  // F=P/v after first gear. At the mechanical limit the wheel force
  // balances drag, with the full torque curve available for hill starts.
  const sled=c.model==='sled';
  const limit=sled&&!snow?1.8:pedal<0?(small(c)?1.8:7):m.max;
  const power=(m.power||0)*1000/m.mass;
  const rolling=m.power?.17:.32;
  const air=m.power?(power/m.max-rolling)/m.max**2:.0012;
  // Ploughing snow dissipates energy, increasingly so at speed. There
  // is no static barrier or damage event: reverse still has purchase.
  const plough=c.snowBank?c.snowBank*(.62+.23*groundSpeed(c))*(1.38-.63*m.rough)*
    (c.plough?.08:sled?.21:a.boost||c.boards?.14:1+c.snowBank*(2.25-1.42*m.rough))*(1-.6*snow.packedBank):0;
  const churn=snow?c.snowDepth*(.28+speed*(.12+.21*(1-m.rough)))*(c.plough?.22:sled?.42:1):0;
  const drag=(rolling+air*speed**2/load+(1-rough)*(.65+.16*speed)+churn)*(snow?Math.min(1,speed):1)+plough*speed+(sled&&!snow?1.4*speed:0);
  const ratio=c.manual&&c.shifter>0?[1,1,.76,.55,.44,.38][c.shifter]:1;
  const redline=c.manual&&!neutral?clamp((1.06-speed/gearTop(m,c.shifter))*10,0,1):1;
  const tuned=c.shopDrift&&c.drivetrain==='rwd'?1.14:1;
  const engine=m.power?Math.min(m.accel*ratio,power/Math.max(1,speed))*redline*tuned:m.accel;
  const limiter=pedal<0||!m.power||sled&&!snow?Math.max(0,1-(speed/limit)**3):1;
  const awd=c.drivetrain==='awd',assist=awd?1.20:1;
  const tyreGrip=snow?clamp(grip*1.43*assist,.19,1):Math.min(1,grip*1.22);
  const push=Math.min(engine*limiter*(a.boost?1:tyreGrip),snow&&!a.boost?(awd?6.05:5.4)*grip:Infinity)/load;
  let assistPush=0;
  if(a.helpers?.size){
    for(const [p,h] of a.helpers){
      const helper=(participants.get(w)||empty).find(actor=>actor.player===p);
      if(!helper||helper.drive.id||distance(p,c)>4.4||h.remaining<=0){a.helpers.delete(p);continue;}
      h.remaining-=dt;
      if(!hand&&speed<2&&Math.sign(personSide(helper,c))===-h.dir)assistPush+=h.dir*590/m.mass;
    }
  }
  const limp=1-Math.max(0,c.frontDamage-30)*.005;
  const effort=(c.braking||!c.ignition?0:pedal*push*limp)+assistPush;
  const loss=drag+(hand?7.4:brake?11.2*Math.abs(raw):0)*(snow?grip:.38+.62*grip);
  if(!c.stuck){
    const reverseSpeed=Math.max(7,-old);
    c.speed=clamp(Math.sign(c.speed)*Math.max(0,Math.abs(c.speed)-loss*dt)+effort*dt,-reverseSpeed,m.max);
    if(!effort&&!a.towed&&Math.abs(c.speed)<.08)c.speed=0;
  }
  const motion=groundSpeed(c);
  const burnout=hand&&Math.abs(pedal)>.1&&motion<1&&c.drivetrain!=='rwd';
  const wheelspin=!c.ignition||neutral?0:burnout||c.stuck&&pedal?1:
    c.throttle*((1-tyreGrip)*(1.12-.06*Math.min(11,motion))+(pulling?c.tension*.8:0));
  c.spin=ease(c.spin,clamp(wheelspin,0,1),wheelspin>c.spin?8:5,dt);
  if(c.spin<.001)c.spin=0;

  // Low speed follows the wheelbase. At speed limit lateral force and
  // retain side velocity briefly, particularly on a loose or wet surface.
  if(c.signal){
    if(c.steer*c.signal>.6&&speed>1)c.turned=true;
    if(c.turned&&c.steer*c.signal<.15){c.signal=0;c.turned=false;}
  }
  const steering=c.steer*m.turn/(1+(motion*.048)**2);
  c.steerAngle=steering;
  const powered=c.throttle&&c.ignition&&!neutral?c.throttle:0;
  const dynamic=!small(c)&&(snow||hand||Math.abs(c.slip)>2||Math.abs(c.yawRate)>.05);
  let yaw=0;
  if(dynamic&&!c.stuck){
    a.drag=plough;
    yaw=slide(c,m,a,snow,weather,rough,hand,steering,powered,side,dt);
  }else if(!c.stuck){
    // Firm pavement retains the precise small-angle steering and the
    // different geometry of a bicycle, moped or ATV.
    const requested=c.speed/m.axles*Math.tan(steering);
    const turnLimit=(13*grip/(speed+2)+.18)*(hand?1.52:1);
    yaw=clamp(requested*(hand?1.45:1),-turnLimit,turnLimit)+c.yawKick;
    c.yawRate=0;
    const damping=(hand?1.85:7.6)*grip;
    const drift=clamp(-yaw*c.speed/damping,-speed*.52,speed*.52);
    c.slip=ease(c.slip,drift,damping,dt);
  }
  c.yawKick*=Math.exp(-4.2*dt);if(Math.abs(c.yawKick)<.0001)c.yawKick=0;
  if(speed<.08&&Math.abs(c.slip)<.08)c.slip=0;
  if(snow&&c.snowBank>.35&&c.slip*snow.catchSide>13/m.lean)startRoll(c,snow.catchSide);
  const heading=c.heading+yaw*dt,u=Math.sin(heading),v=Math.cos(heading);
  const dx=(u*c.speed+v*c.slip)*dt,dz=(-v*c.speed+u*c.slip)*dt;
  const fromX=c.x,fromZ=c.z;
  if(dx||dz||yaw)move(s,w,grid,c,dx,dz,yaw*dt,dt);
  const travelled=Math.hypot(c.x-fromX,c.z-fromZ);
  c.odometer+=travelled;
  if(c.boards>0)c.boards=Math.max(0,c.boards-travelled);
  if(snow)pressSnow(c,m,a,snow,travelled,dt);
  const rotation=((c.x-fromX)*u-(c.z-fromZ)*v)/m.wheel;
  const wheelSlip=c.spin*dt*33*Math.sign(pedal||c.speed);
  c.wheelAngle=(c.wheelAngle+rotation)%(Math.PI*2);
  if(!small(c)){
    const radiusCorrection=c.model==='tractor'?rotation*(m.wheel/.47-1):0;
    c.frontSpin=(c.frontSpin+radiusCorrection+(awd||c.drivetrain==='fwd'?wheelSlip:0))%(Math.PI*2);
    c.rearSpin=(c.rearSpin+(hand?-rotation:awd||c.drivetrain==='rwd'?wheelSlip:0))%(Math.PI*2);
  }
  // Damped sprung mass, driven by distance rather than an idle time loop.
  if(!paved&&!snow)c.mud=Math.min(1,c.mud+travelled*((s.weather==='rain'||s.weather==='storm')?.008:.0017));
  const phase=c.odometer;
  const amp=(paved?.002:dirt?.02:.037)*Math.min(1,speed*.18);
  const scar=paved?axleRoad(grid,c,m):null;
  const bump=amp*(Math.sin(phase*1.15)+.43*Math.sin(phase*2.7))+(scar?.body||0)+.07*c.snowBank-(snow?.rut.sink||0)*.62;
  c.bounceRate+=((bump-.00016*c.load-c.spring)*160/load-17*c.bounceRate)*dt;
  c.spring=clamp(c.spring+c.bounceRate*dt,-.083,.083);
  c.bounce=c.spring-(scar?.centre||0);
  const acceleration=clamp((c.speed-old)/dt,-12,8);
  if(yaw*old>4&&c.door_fl)c.door_fl=false;
  if(yaw*old< -4&&c.door_fr)c.door_fr=false;
  if(acceleration>3.7){c.door_rl=false;c.door_rr=false;}
  const bike=c.model==='bike'||c.model==='moped';
  const bank=bike?clamp(yaw*old*2.85,-23,23):clamp(-yaw*old*.24*m.lean,-5.5,5.5);
  const pitch=acceleration*.17*m.lean+(scar?.pitch||0)+(snow?.rut.pitch||0)+amp*12*Math.sin(phase*1.15+m.axles);
  const stiffness=96/(load*m.lean);
  c.pitchRate+=((pitch-c.pitch)*stiffness-11*c.pitchRate)*dt;
  c.rollRate+=((bank+(scar?.roll||0)+(snow?.rut.roll||0)+amp*13*Math.cos(phase*1.95)-c.roll)*stiffness-10*c.rollRate)*dt;
  c.pitch=clamp(c.pitch+c.pitchRate*dt,-6,6);
  c.roll=clamp(c.roll+c.rollRate*dt,-26,26);
  if(c.tree){
    c.swingRate+=((clamp(-acceleration*4,-36,36)-c.swing)*46-4.1*c.swingRate)*dt;
    c.swayRate+=((clamp(-yaw*old*4,-40,40)-c.sway)*46-4.1*c.swayRate)*dt;
    c.swing=clamp(c.swing+c.swingRate*dt,-55,55);
    c.sway=clamp(c.sway+c.swayRate*dt,-55,55);
  }
}
function drive(s,w,input,dt){
  const car=s.vehicles.find(v=>v.id===s.drive.id);
  if(!car||!(dt>0)||!Number.isFinite(dt))return;
  if(s.drive.seat!=='driver'){occupy(s,car);return;}
  // A submerged driven car must still integrate cable impulses. Otherwise
  // the driver's frame would erase the tow force before the next step.
  const grounded=car.submersion>=1&&!s.vehicles.some(v=>v.tow===car.id);
  if(car.missingWheel||car.shopRaise>0||car.shopLift>0||grounded){
    car.speed=car.slip=car.spin=0;occupy(s,car);return;
  }
  const tug=s.winterLife?.tug;
  if(tug?.start>s.elapsed&&(tug.a===car.id||tug.b===car.id)){
    car.speed=car.slip=car.yawRate=car.throttle=car.spin=0;
    instruments(car,specs(car));occupy(s,car);return;
  }
  if(car.towReady){
    const attached=s.vehicles.find(v=>v.tow===car.id);
    if(input.handbrake){
      car.towReady=false;
      if(attached)unhook(s,attached); // The driver's own brakes now take over.
    }
    else if(!attached&&input.forward)car.towReady=false;
  }
  if(s.drive.rest&&(input.forward||groundSpeed(car)>.3))s.drive.rest=false;
  if(thaw(s,w,car))return;
  const riders=(participants.get(w)||[s]).filter(q=>q.drive.id===car.id&&q.drive.seat!=='driver').length;
  car.load=74*riders+car.cargo.length*2.5;
  const grid=index(w);
  // A high-speed frame is split by both time and distance, so a pole
  // cannot be skipped on a slow machine or after a frame hitch.
  const hz=s.season==='winter'||input.handbrake?120:60;
  const steps=Math.ceil(Math.max(dt*hz,dt*(groundSpeed(car)+8)/.3));
  for(let i=0;i<steps;i++)integrate(s,w,grid,car,input,dt/steps);
  instruments(car,specs(car));
  occupy(s,car);
}

function passage(s,w,c,from,to){
  // The endpoint alone is insufficient: a thin fence between the door
  // and a valid walking position must prevent getting out on that side.
  const steps=Math.ceil(distance(from,to)/.17);
  for(let i=1;i<=steps;i++){
    const t=i/steps,x=from.x+(to.x-from.x)*t,z=from.z+(to.z-from.z)*t;
    if(!clear(s,w,x,z,pedestrian,c.id)||(s.season!=='winter'&&inWater(w,x,z)))return false;
  }
  return true;
}
function exitPoint(s,w,c){
  if(s.drive.seat==='boot'){
    for(const across of [0,-.7,.7]){
      const p=point(c,-(specs(c).d*.5+.7),across);
      if(walkable(s,w,p.x,p.z)&&passage(s,w,c,c,p))return p;
    }
  }
  const side=(rightHand(c)?1:-1)*(s.drive.seat==='passenger'?-1:1);
  const reach=specs(c).w*.5+.58;
  for(const sign of [side,-side])for(const offset of [.08,-.7,.78]){
    const p=point(c,offset,sign*reach);
    if(walkable(s,w,p.x,p.z)&&passage(s,w,c,c,p))return p;
  }
  for(const sign of [-1,1]){
    const p=point(c,(specs(c).d*.5+.6)*sign);
    if(walkable(s,w,p.x,p.z)&&passage(s,w,c,c,p))return p;
  }
  return null;
}
function nearby(origin,limit,accept){
  for(let r=.5;r<=limit;r+=.5){
    const count=Math.ceil(Math.PI*2*r/.7);
    for(let i=0;i<count;i++){
      const angle=Math.PI*2*i/count;
      const p={x:origin.x+Math.sin(angle)*r,z:origin.z-Math.cos(angle)*r,heading:origin.heading||0};
      if(accept(p))return p;
    }
  }
  return null;
}
// A season change can strand the whole party on a former ice road.
// Prefer the nearest open lane. In a roadless clearing use the bank.
function thaw(s,w,c){
  if(s.season==='winter'||!(c.snowDepth||c.iceFactor)||!atWaterline(w,rect(c,specs(c))))return false;
  detached(s,c);
  if(!relocate(s,w,c,false))return false;
  for(const actor of participants.get(w)||empty)if(actor.drive.id===c.id)occupy(actor,c);
  return true;
}
function relocate(s,w,c,manual){
  const grid=index(w),roads=[];
  const onLake=(s.season!=='winter'||manual&&c.iceFactor>.8)&&atWaterline(w,rect(c,specs(c)));
  for(const r of w.roads||empty){
    const dx=r.x2-r.x1,dz=r.z2-r.z1,len=Math.hypot(dx,dz);
    if(len<.1)continue;
    const u=dx/len,v=dz/len;
    const t=clamp((c.x-r.x1)*u+(c.z-r.z1)*v,0,len);
    const dist=Math.hypot(c.x-r.x1-t*u,c.z-r.z1-t*v);
    if(dist<=80||onLake)roads.push({x:r.x1,z:r.z1,len,t,u,v,dist,paved:r.width>=9});
  }
  roads.sort((a,b)=>a.dist-b.dist);
  function safe(p){
    if(contact(s,w,grid,c,p))return false;
    const b=rect(p,specs(c));
    if(!s.drive.id&&circleBox(s.player,pedestrian,b))return false;
    return [-1,1].some(sign=>{
      const q=point(p,0,sign*(b.a+.58));
      return clear(s,w,q.x,q.z,pedestrian,c.id)&&!inWater(w,q.x,q.z)&&passage(s,w,c,p,q);
    });
  }
  let target=null,best=Infinity;
  for(const r of roads){
    if(r.dist>best+1.72)break;
    // Keep the driver's previous direction and use the correct lane rather
    // than dropping a recovered car across both lanes of oncoming traffic.
    const sign=Math.sin(c.heading)*r.u-Math.cos(c.heading)*r.v<0?-1:1;
    const heading=Math.atan2(r.u*sign,-r.v*sign),offset=r.paved?sign*1.72:0;
    for(const delta of [0,3,-3,6,-6,9,-9,12,-12,16,-16,20,-20]){
      const t=r.t+delta;
      if(t<0||t>r.len)continue;
      const p={x:r.x+t*r.u-r.v*offset,z:r.z+t*r.v+r.u*offset,heading};
      const d=distance(c,p);
      if(d<best&&safe(p)){target=p;best=d;}
    }
  }
  if(onLake&&!target)for(const lake of w.lakes||empty){
    if(Math.abs(c.x-lake.x)>lake.rx+5||Math.abs(c.z-lake.z)>lake.rz+5)continue;
    for(let i=0;i<64;i++){
      const angle=Math.PI*i/32;
      const p={x:lake.x+(lake.rx+6)*Math.sin(angle),z:lake.z-(lake.rz+6)*Math.cos(angle),heading:c.heading};
      const d=distance(c,p);
      if(d<best&&safe(p)){target=p;best=d;}
    }
  }
  target=target||nearby(c,14,safe);
  if(!target)return false;
  park(c);
  Object.assign(c,target,{door_fl:false,door_fr:false,door_rl:false,door_rr:false,trunk:false,hood:false});
  if(manual){repair(c);c.tow='';c.ignition=!c.barnFind;c.battery=1;c.rpm=c.ignition?850:0;c.anchor=null;}
  roadContact(s,w,c,surface(grid,c.x,c.z));
  syncSite(w,c);
  if(s.drive.id===c.id)occupy(s,c);
  if((participants.get(w)||empty).some(q=>q.drive.id===c.id&&q.drive.seat==='boot')||(s.drive.id===c.id&&s.drive.seat==='boot'))c.trunk=true;
  return true;
}

// Load-time recovery is idempotent and preserves every valid parked position,
// cosmetic damage and stored item. The explicit roadside assistance action
// below also repairs the body and can be used if the car is wedged.
function recover(s,w){
  const grid=index(w);
  for(const car of s.vehicles){
    if(contact(s,w,grid,car,car))relocate(s,w,car,false);
    roadContact(s,w,car,surface(grid,car.x,car.z));
  }
  const car=s.vehicles.find(v=>v.id===s.drive.id);
  if(car)occupy(s,car);
  else{
    s.drive.id=null;
    const p=s.player;
    if(!walkable(s,w,p.x,p.z)){
      const target=nearby(p,32,q=>walkable(s,w,q.x,q.z));
      if(target)Object.assign(p,target);
    }
  }
  return s;
}
function unhook(s,car,broken=false){
  const target=s.vehicles.find(v=>v.id===car.tow);
  car.tow='';car.tension=0;
  if(target){
    target.towReady=false;target.tension=0;controls(target).towed=false;
    if(target.model==='camper'||!controls(target).driven)target.speed=target.slip=0;
    if(broken)target.towBroken=car.towBroken=s.elapsed;
  }
}
function detached(s,car){
  if(car.tow)unhook(s,car);
  car.towReady=false;
  for(const other of s.vehicles)if(other.tow===car.id)unhook(s,other);
}
function disconnectDriver(s){
  if(!s.drive.id||s.drive.seat!=='driver')return;
  const c=s.vehicles.find(car=>car.id===s.drive.id);
  if(!c)return;
  detached(s,c);
  c.anchor=null;
  c.clutch=false;c.shifter=0;delete c.starter;delete c.copilotBrake;
  c.speed=c.slip=c.steer=c.gear=c.throttle=c.spin=c.tension=0;
  c.rpm=c.ignition?850:0;
}
function towPoints(car,target,from=car.towEnd,to=car.targetEnd){
  const hitch=point(car,from*specs(car).d*.5);
  const nose=point(target,to*specs(target).d*.5);
  return {hitch,nose,len:distance(hitch,nose)};
}
function blockedLine(w,hitch,nose,len){
  const dx=hitch.x-nose.x,dz=hitch.z-nose.z,grid=index(w);
  for(let i=1;i<len*6;i++){
    const p={x:nose.x+dx*i/(len*6),z:nose.z+dz*i/(len*6)};
    for(const o of grid.objects.get(key(p.x,p.z))||empty){
      if(o.radius?distance(o,p)<o.radius:circleBox(p,.02,o))return true;
    }
  }
  return false;
}
function towable(s,w,c,other){
  if(c.submersion||c.shopRaise>0||c.shopLift>0||other.shopRaise>0||other.shopLift>0||small(other)||other===c||other.flipped||other.tow||c.anchor||other.anchor||groundSpeed(other)>.3||
    s.winterLife?.tubes?.some(t=>t.car===c.id||t.car===other.id)||s.vehicles.some(v=>v.tow===other.id||v.tow===c.id))return null;
  if(!other.towReady&&(participants.get(w)||empty).some(q=>q.drive.id===other.id&&q.drive.seat==='driver'))return null;
  // The anchors must face into the clear space between the cars. A ditch
  // rescue may need two rear hooks; a caravan still needs a rear drawbar.
  const trailer=other.model==='camper';
  for(const from of [-1,1])for(const to of [1,-1]){
    if(trailer&&(from===1||to===-1||Math.cos(c.heading-other.heading)<.2))continue;
    const {hitch,nose,len}=towPoints(c,other,from,to);
    if(len>5.5||len<.2)continue;
    const dx=hitch.x-nose.x,dz=hitch.z-nose.z;
    if(-from*(dx*Math.sin(c.heading)-dz*Math.cos(c.heading))<len*.13||
      to*(dx*Math.sin(other.heading)-dz*Math.cos(other.heading))<len*.13||blockedLine(w,hitch,nose,len))continue;
    return {from,to,len,other};
  }
  return null;
}
function tugStart(s,w,c,other){
  if(c.tow||other.towReady||c.towReady||small(c)||c.flipped||groundSpeed(c)>.3)return false;
  other.towReady=true;
  const line=towable(s,w,c,other);
  if(!line||line.from!==-1||line.to!==-1){other.towReady=false;return false;}
  c.tow=other.id;c.towEnd=c.targetEnd=-1;
  c.tension=other.tension=0;
  controls(c).ropeLength=line.len;
  return true;
}
function tugEnd(s,c,other){
  if(c&&other&&c.tow===other.id)unhook(s,c);
}
function towForce(c,end,nx,nz,impulse){
  const m=specs(c),u=Math.sin(c.heading),v=Math.cos(c.heading);
  const dv=impulse/(m.mass+c.load),side=dv*(v*nx+u*nz);
  c.speed=clamp(c.speed+dv*(nx*u-nz*v),-m.max,m.max);
  c.slip=clamp(c.slip+side,-16,16);
  c.yawRate=clamp(c.yawRate+end*side*.92/m.axles,-2.5,2.5);
}
function pull(s,w,c,dt){
  const target=s.vehicles.find(v=>v.id===c.tow);
  const driven=target&&(participants.get(w)||empty).some(q=>q.drive.id===target.id&&q.drive.seat==='driver');
  if(!target||target===c||target.tow||target.flipped||c.flipped||!target.towReady&&driven){unhook(s,c);return;}
  if(!(dt>0)||thaw(s,w,target))return;
  const {hitch,nose,len}=towPoints(c,target);
  const trailer=target.model==='camper';
  if(len>7.5||blockedLine(w,hitch,nose,len)){unhook(s,c,!trailer);return;}
  const dx=hitch.x-nose.x,dz=hitch.z-nose.z,grid=index(w);
  if(!trailer){
    // Solve once after every driver's inputs. A slack line transmits no
    // force. The spring and damper exchange opposite impulses, so a car
    // without purchase can itself be pulled backwards or spin its wheels.
    const a=controls(c),stretch=len-(a.ropeLength||2.9);
    controls(target).driven=driven;controls(target).towed=true;
    let tension=0;
    if(stretch>0){
      const nx=dx/len,nz=dz/len;
      const speed=v=>(v.speed*Math.sin(v.heading)+v.slip*Math.cos(v.heading))*nx+
        (v.slip*Math.sin(v.heading)-v.speed*Math.cos(v.heading))*nz;
      const separating=speed(c)-speed(target);
      tension=Math.max(0,10400*stretch+2250*separating);
      if(tension>16300||stretch>1.55){unhook(s,c,true);return;}
      if(target.stuck&&tension>1200+1050*target.snowBank)release(target,.55);
      if(c.stuck&&tension>1200+1050*c.snowBank)release(c,.55);
      const impulse=tension*Math.min(.05,dt);
      if(!c.stuck)towForce(c,c.towEnd,-nx,-nz,impulse);
      if(!target.stuck)towForce(target,c.targetEnd,nx,nz,impulse);
    }
    target.tension=c.tension=Math.round(100*tension/16300)/100;
    if(!driven){
      // A seated player was integrated earlier and can assist with steering
      // and throttle. An empty car needs the same collisions and snow load.
      const steps=Math.ceil(dt*120);
      for(let i=0;i<steps;i++)integrate(s,w,grid,target,{},dt/steps);
    }
  }else{
    target.speed=target.slip=0;
    if(len<=.45)return;
    const limit=Math.min(45,Math.abs(c.speed)+1.85);
    const amount=Math.min(limit*dt,(len-.45)*dt*40);
    const yaw=clamp((dx*Math.cos(target.heading)+dz*Math.sin(target.heading))*amount/(len*specs(target).axles),-dt,dt);
    const steps=Math.ceil(amount/.13),x=target.x,z=target.z;
    for(let i=0;i<steps;i++){
      const p={x:target.x+dx*amount/(steps*len),z:target.z+dz*amount/(steps*len),heading:target.heading+yaw/steps};
      if(contact(s,w,grid,target,p)){c.speed*=Math.exp(-12*dt);if(len>5.8)unhook(s,c);break;}
      Object.assign(target,p);
      target.wheelAngle=(target.wheelAngle+amount/(steps*specs(target).wheel))%(Math.PI*2);
    }
    if(c.tow){
      const u=Math.sin(target.heading),v=Math.cos(target.heading);
      target.speed=((target.x-x)*u-(target.z-z)*v)/dt;
      target.slip=((target.x-x)*v+(target.z-z)*u)/dt;
    }
  }
  roadContact(s,w,target,surface(grid,target.x,target.z));
  for(const actor of participants.get(w)||empty)if(actor.drive.id===target.id)occupy(actor,target);
  syncSite(w,target);
}
// Push a parked car or let it coast downhill. Party owns the coasting
// velocity, this pass resolves contacts just like a car under power.
function rollStep(s,w,c,dt,amount){
  if(!(dt>0)||!Number.isFinite(dt)||!Number.isFinite(amount)||!amount||!c||c.tow||c.anchor||
     c.flipped||c.stuck||c.shopLift||c.shopRaise||c.missingWheel||c.bedRide||c.submersion)return 0;
  const grid=index(w),m=specs(c),a=controls(c),u=Math.sin(c.heading),v=Math.cos(c.heading);
  const steps=Math.max(1,Math.ceil(Math.abs(amount)/.18)),step=amount/steps;
  let travel=0;
  c.speed=amount/dt;
  for(let i=0;i<steps;i++){
    const x=c.x,z=c.z;
    move(s,w,grid,c,step*u,-step*v,0,dt/steps);
    const ds=Math.hypot(c.x-x,c.z-z);
    const snow=roadContact(s,w,c,surface(grid,c.x,c.z));
    pressSnow(c,m,a,snow,ds,dt/steps);
    travel+=ds;
    if(ds<Math.abs(step)-.0001||c.flipped||c.snowBank>.64)break;
  }
  c.odometer+=travel;
  c.wheelAngle=(c.wheelAngle+Math.sign(amount)*travel/m.wheel)%(2*Math.PI);
  c.speed=c.slip=0;
  syncSite(w,c);
  return travel;
}
function winchStep(s,w,c,dt){
  const anchor=c?.anchor;
  if(!anchor||!Number.isFinite(anchor.x)||!Number.isFinite(anchor.z)||!(dt>0)||c.flipped||c.tow)return 0;
  const dx=anchor.x-c.x,dz=anchor.z-c.z,len=Math.hypot(dx,dz);
  const amount=Math.min(.91*Math.min(.1,dt),len-specs(c).d*.5-.28);
  if(!(amount>0))return 0;
  const x=c.x,z=c.z,grid=index(w),m=specs(c);
  move(s,w,grid,c,dx/len*amount,dz/len*amount,0,dt);
  const step=Math.hypot(c.x-x,c.z-z);
  if(!step)return 0;
  release(c,.32);
  const snow=roadContact(s,w,c,surface(grid,c.x,c.z));
  pressSnow(c,m,controls(c),snow,step,dt);
  c.wheelAngle=(c.wheelAngle+((c.x-x)*Math.sin(c.heading)-(c.z-z)*Math.cos(c.heading))/m.wheel)%(Math.PI*2);
  for(const actor of participants.get(w)||[s])if(actor.drive.id===c.id)occupy(actor,c);
  syncSite(w,c);
  return step;
}
// Spring water under Kamyshovoe keeps a small oval region thin. The
// crossing and ice race stay open. Sustained load cracks the surface before
// it gives way. A cable/winch can pull a sunken car back onto solid ice.
function iceLoad(s,w,c,dt){
  // A recovery vehicle can park on the outer edge, within cable reach.
  const dx=c.x-spring.x,dz=c.z-spring.z;
  const water=s.season==='winter'&&Math.abs(dx)<9&&Math.abs(dz)<9;
  const r=water?(dx/5.3)**2+(dz/5.7)**2:2;
  if(r>=1&&!c.lakeStress&&!c.submersion)return;
  if(r<1&&inWater(w,c.x,c.z)){
    if(!c.fissure||!c.submersion&&distance(c.fissure,c)>1.6){
      c.fissure={x:c.x,z:c.z,heading:c.heading};
    }
    const mass=specs(c).mass+c.load;
    if(c.submersion&&distance(c.fissure,c)>3.25){
      // A tug has pulled both axles over the lip of the broken plate.
      delete c.submersion;c.lakeStress=.13;
      c.fissure={x:c.x,z:c.z,heading:c.heading};c.bounce=c.spring;
      return;
    }
    c.lakeStress=clamp((c.lakeStress||0)+dt*(.075+.00012*mass)*(.5+.5*(1-r)),0,1);
    if(c.lakeStress>=1){
      if(!c.submersion){c.ignition=false;c.hazards=true;delete c.starter;}
      c.submersion=clamp((c.submersion||0)+dt*.85,0,1);
      const drag=s.vehicles.some(v=>v.tow===c.id)?.81:5;
      c.speed*=Math.exp(-dt*drag);c.slip*=Math.exp(-dt*drag);
    }
  }else{
    c.lakeStress=Math.max(0,(c.lakeStress||0)-dt);
    if(c.submersion)c.submersion=Math.max(0,c.submersion-dt*1.25);
    if(!c.lakeStress&&!c.submersion){delete c.lakeStress;delete c.submersion;delete c.fissure;c.bounce=c.spring;}
  }
  if(c.submersion){
    c.bounce=-.72*c.submersion;c.pitch=-8*c.submersion;
    c.roll=2.8*c.submersion;
  }
}
function engineState(s,c,count,dt){
  if(c.copilotBrake){c.copilotBrake-=dt;if(c.copilotBrake<=0)delete c.copilotBrake;}
  const powered=c.ignition&&(count||groundSpeed(c)>.55);
  const frost=s.season==='winter';
  if(c.starter){
    if(c.ignition&&count){
      c.starter-=dt;
      if(c.starter<=0){delete c.starter;c.rpm=idle(c);}
    }else delete c.starter;
  }
  if(powered&&!c.starter){
    c.engineHeat=clamp(c.engineHeat+dt*(.013+.018*c.throttle)*(frost?1:1.75),0,1);
    if(c.gear===0&&!c.manual)c.rpm=idle(c)+(frost?Math.round(15*Math.sin(13*s.elapsed)):0);
    if(c.model==='lada'||c.model==='vaz2106'||c.model==='vaz2105'||c.model==='oka'||c.model==='niva'){
      c.winterShake=(.32+.54*(1-c.engineHeat))*(.73*Math.sin(90*s.elapsed)+.27*Math.sin(43*s.elapsed))*(1-.5*c.throttle);
      c.bounce+=.00145*c.winterShake;
    }
  }else{
    if(c.engineHeat)c.engineHeat=Math.max(0,c.engineHeat-dt*(frost?.006:.003));
    if(c.winterShake)delete c.winterShake;
  }
}
function tickCabins(s,w,dt){
  const occupants=participants.get(w)||[s];
  if(s.season==='winter'){
    for(const actor of occupants)walkSnow(s,w,actor);
  }else{
    snowFields.delete(w);
    for(const actor of occupants)delete actor.player.snowSink;
  }
  for(const actor of occupants){
    const p=actor.player;
    if(p.splashedSnow){
      p.splashedSnow=Math.max(0,p.splashedSnow-dt*.42);
      if(!p.splashedSnow||s.season!=='winter')delete p.splashedSnow;
    }
  }
  for(const c of s.vehicles){
    if(s.season!=='winter'&&(c.snowDepth||c.iceFactor)){
      thaw(s,w,c);
      c.stuck=false;
    }
    if(c.tow)pull(s,w,c,dt);
    if((s.season==='winter')!==!!(c.snowDepth||c.iceFactor))
      roadContact(s,w,c,surface(index(w),c.x,c.z));
    if(small(c)||c.model==='camper')continue;
    c.blink=!!(c.hazards||c.signal)&&((s.elapsed-c.indicatorAt)%.68)<.34;
    c.windowOpen=clamp(c.windowOpen+(c.windows?1:-1)*dt*1.4,0,1);

    const wet=['rain','storm','snow','blizzard','fog'].includes(s.weather);
    if(c.washTime>0)c.washTime=groundSpeed(c)>.55?0:Math.max(0,c.washTime-dt);
    c.wetBody=wet||c.washTime>0?1:Math.max(0,c.wetBody-dt*.043);
    if(wet&&c.mud&&c.surface==='asphalt')c.mud=Math.max(0,c.mud-dt*.0009);
    let count=0,smoke=0;
    for(const actor of occupants)if(actor.drive.id===c.id){if(!c.windows)actor.drive.armOut=false;count++;smoke+=actor.smoke?.air||0;}
    if(c.ignition&&count||c.engineHeat||c.starter||c.copilotBrake||c.winterShake)engineState(s,c,count,dt);
    if(count||c.lakeStress||c.submersion||c.iceFactor>.8)iceLoad(s,w,c,dt);
    if(s.season==='winter'&&c.spin>.32&&c.snowDepth>.23){
      const m=specs(c);
      for(const actor of occupants){
        if(actor.drive.id||distance(actor.player,c)>4.8)continue;
        const p=actor.player,along=personSide(actor,c);
        const dx=(p.x-c.x)*Math.cos(c.heading)+(p.z-c.z)*Math.sin(c.heading);
        const relative=Math.abs(dx)-m.w*.5;
        if(relative<-.1||relative>2.65)continue;
        const fw=c.drivetrain!=='rwd'&&Math.abs(along-m.axles*.5)<1.07;
        const rear=c.drivetrain!=='fwd'&&Math.abs(along+m.axles*.5)<1.27;
        if(!(fw||rear))continue;
        p.splashedSnow=Math.min(1,(p.splashedSnow||0)+dt*(3.25-.82*relative)*c.spin);
      }
    }
    if(c.model==='izh'){c.fog=0;continue;}
    // Snow deposition on unseen parked vehicles is a slow process. Batch
    // it at 5 Hz. All live controls, approaching players, weather transitions
    // and active wiper strokes still receive the full-rate update.
    const a=controls(c);
    let elapsed=dt;
    const remote=!count&&!c.speed&&!c.slip&&!c.washTime&&!c.glass?.phase&&!c.glass?.slide&&
      (s.season!=='winter'||c.glass)&&a.weather===s.weather&&a.season===s.season&&
      !occupants.some(q=>(q.player.x-c.x)**2+(q.player.z-c.z)**2<=56**2);
    if(remote){
      elapsed+=a.deferred||0;
      if(elapsed<.2){a.deferred=elapsed;continue;}
    }else if(a.deferred&&a.weather===s.weather&&a.season===s.season){
      globalThis.Glass?.tick(s,c,false,a.deferred);
    }
    a.deferred=0;a.weather=s.weather;a.season=s.season;
    globalThis.Glass?.tick(s,c,count>0,elapsed);
    const fresh=c.windowOpen>.04||c.door_fl||c.door_fr||c.door_rl||c.door_rr;
    const vent=fresh?.6+Math.abs(c.speed)*.06:c.blower&&c.ignition?.75:0;
    const fog=vent?0:Math.min(.92,(wet?.39*count:s.season==='winter'?.24*count:0)+smoke*.58+(c.windowSnow||0)*.26);
    c.fog=ease(c.fog,fog,.057+vent,elapsed);
    if(c.fog<.0001)c.fog=0;
  }
}
const wipeNames=['Авто','Выкл.','Медленно','Быстро'];
// Traffic stays on a lane spline. Sample its own wheelbase and body width,
// but do not replicate extra weather fields for each background vehicle.
function trafficSnow(s,w,v){
  const lane={x:v.x,z:v.z,heading:v.heading};
  const contact=roadContact(s,w,lane,'asphalt',{w:v.w,d:v.d,axles:v.d*.6,traffic:true});
  if(v.model==='plough'&&v.speed>.3&&s.player&&(participants.get(w)||[s]).some(q=>distance(q.player,v)<59)){
    const a=controls(v);
    if(!a.sweep||distance(a.sweep,v)>.15){
      a.sweep=point(v,0);
      const u=Math.sin(v.heading),b=Math.cos(v.heading);
      const f=snowField(s,w);
      bladeStroke(f,contact.banks,v.x+3.54*u,v.z-3.54*b,u,b,depthCm(f,'asphalt'));
    }
  }
  return {ice:lane.iceFactor,bank:lane.snowBank,side:contact.catchSide,split:contact.split};
}
function openSeat(c,player){
  if(!c||(!c.door_fl&&!c.door_fr)||small(c)||c.model==='camper')return '';
  const right=(player.x-c.x)*Math.cos(c.heading)+(player.z-c.z)*Math.sin(c.heading)>0;
  if(!(right?c.door_fr:c.door_fl))return '';
  return right===rightHand(c)?'enter-car':'passenger';
}
function cabinActions(s,w){
  const c=s.vehicles.find(v=>v.id===s.drive.id);
  if(!c||c.flipped||s.drive.seat==='boot')return [];
  const out=[],add=(id,label,enabled=true,reason='')=>out.push({id,label,enabled,reason:enabled?'':reason});
  const stopped=groundSpeed(c)<.55,driver=s.drive.seat!=='passenger';
  if(driver&&c.model!=='bike')add('ignition',c.ignition?'Заглушить двигатель':'Повернуть ключ',stopped,'Сначала остановитесь.');
  if(small(c)||c.model==='tractor'||c.model==='izh')return out;
  if(stopped||s.drive.rest)add('recline',s.drive.rest?'Поднять спинку':'Откинуть спинку сиденья');
  if(driver&&stopped&&!c.tow)add('tow-ready',c.towReady?'Отказаться от помощи':'Разрешить буксировку');
  if(driver){
    add('left-signal',c.signal===-1?'Погасить левый поворотник':'Левый поворотник');
    add('right-signal',c.signal===1?'Погасить правый поворотник':'Правый поворотник');
  }
  if(s.held){
    add('place-dash','На полку торпеды');
    add('place-cup','В подстаканник');
  }
  add('arm-out',s.drive.armOut?'Убрать руку':'Высунуть руку в окно',c.windows&&c.windowOpen>.8,'Опустите стекло.');
  add('wipers','Дворники · '+wipeNames[c.wipers]);
  add('blower',c.blower?'Выключить обдув':s.season==='winter'?'Обогрев стёкол':'Обдув ветрового стекла',c.ignition,'Заведите двигатель.');
  add('hazards',c.hazards?'Погасить аварийку':'Включить аварийку');
  add('interior',c.interior?'Выключить плафон':'Зажечь плафон');
  add('glove',c.glove?'Закрыть бардачок':'Открыть бардачок');
  if(driver&&stopped&&!c.towReady){
    const trailer=s.vehicles.find(v=>v.model==='camper');
    const nearby=trailer&&distance(trailer,c)<10;
    add('tow',c.tow?'Расцепить':nearby?'Подцепить прицеп или машину':'Зацепить трос за ближайшую проушину');
  }
  if(stopped){
    add('tree',c.tree?'Снять ёлочку':'Повесить ёлочку');
    add('tint',c.tint?'Снять тонировку':'Затонировать стёкла');
    add('stripe','Полоса на кузове · '+['Без полосы','Белая','Красная','Чёрная'][c.stripe]);
    add('alloys',c.alloys?'Поставить штатные диски':'Поставить литые диски');
    add('wash','Мойка · пена и вода',atWashBay(w,c),'Заедьте в бокс мойки или автосервиса.');
    if(driver){
      const piece=c.plateIndex===6?'регион':'знак '+(c.plateIndex+1);
      add('plate-focus','Номер '+c.plate+' · выбрать поле ('+piece+')');
      add('plate-next','Поменять '+piece+' · '+c.plate);
    }
  }
  return out;
}
function atWashBay(w,c){
  return (w.sites||empty).some(t=>t.kind==='garage'?Math.abs(c.x-t.x)<3.15&&Math.abs(c.z-t.z)<3.5:
    (t.id==='tract-wash'||t.kind==='wash')&&Math.abs(c.x-t.x)<2.05&&Math.abs(c.z-t.z)<4.4);
}
function atService(w,c){
  return atWashBay(w,c)||(w.sites||empty).some(t=>(t.kind==='garage'||t.kind==='camp'||t.id==='town-tyres')&&
    Math.abs(c.x-t.x)<5.2&&Math.abs(c.z-t.z)<7.5);
}
function cabin(s,w,c,part){
  if(s.drive.id!==c.id)return fail('Сначала сядьте в машину.');
  const option=cabinActions(s,w).find(a=>a.id===part);
  if(!option?.enabled)return fail(option?.reason||'Действие недоступно.');
  if(part==='ignition'&&c.manual&&!c.ignition&&!c.clutch&&c.shifter)return fail('Выжмите сцепление или включите нейтраль.');
  if(c.battery<=0&&!c.ignition&&part==='ignition')return fail('Сел аккумулятор. Нужна помощь с запуском.');
  if(part==='recline'){
    s.drive.rest=!s.drive.rest;
    return ok(s.drive.rest?'Спинка откинута.':'Спинка поднята.');
  }
  if(part==='tow-ready'){
    if(c.towReady){detached(s,c);return ok('Буксировка отменена.');}
    c.towReady=true;
    return ok('Друг может зацепить трос. Ручник — отцепиться.');
  }
  if(part==='tow'){
    if(c.tow){unhook(s,c);return ok('Трос снят.');}
    const connection=s.vehicles.map(v=>towable(s,w,c,v)).filter(Boolean).sort((a,b)=>a.len-b.len)[0];
    if(!connection)return fail('До 5 м между бамперами. Второй водитель должен разрешить буксировку или выйти.');
    const {other:target,from,to,len}=connection;
    c.tow=target.id;c.towEnd=from;c.targetEnd=to;
    controls(c).ropeLength=Math.max(2.9,len);
    c.tension=target.tension=0;
    return ok('На тросе · '+target.name);
  }
  if(part==='wipers'){c.wipers=(c.wipers+1)%4;return ok('Дворники · '+wipeNames[c.wipers]);}
  if(part==='wash'){c.mud=0;c.wetBody=1;c.washTime=5;return ok('Пена и ополаскивание · кузов чистый.');}
  if(part==='plate-focus'||part==='plate-next'){
    if(part==='plate-focus')c.plateIndex=(c.plateIndex+1)%7;
    else{
      const k=c.plateIndex,current=k===6?c.plate.slice(6):c.plate[k];
      const pool=k===6?regions:k===0||k>3?letters:digits;
      let i=pool.indexOf(current);
      do{
        i=(i+1)%pool.length;
        c.plate=c.plate.slice(0,k)+pool[i]+(k===6?'':c.plate.slice(k+1));
      }while(!validPlate(c.plate));
    }
    return ok('Номер · '+c.plate);
  }
  if(part==='place-dash'||part==='place-cup')return Things.item(s,w,part);
  if(part==='arm-out'){s.drive.armOut=!s.drive.armOut;return ok(option.label+' · готово');}
  if(part==='left-signal'||part==='right-signal'){
    const side=part==='left-signal'?-1:1;
    c.signal=c.signal===side?0:side;c.turned=false;c.indicatorAt=s.elapsed;
    c.hazards=false;c.blink=!!c.signal;
    return ok(c.signal?option.label:'Поворотники выключены.');
  }
  if(part==='hazards'){c.indicatorAt=s.elapsed;c.signal=0;c.blink=!c.hazards;}
  if(part==='tree')c.swing=c.sway=c.swingRate=c.swayRate=0;
  if(part==='stripe'){c.stripe=(c.stripe+1)%4;return ok('Полоса на кузове изменена.');}
  c[part]=!c[part];
  if(part==='ignition'){
    const cold=s.season==='winter'&&c.engineHeat<.6&&!small(c)&&c.model!=='tractor'&&c.model!=='izh';
    c.rpm=c.ignition?850:0;
    if(c.ignition&&cold){c.starter=.44+.028*Math.max(0,-(s.temperature??-15))*(1-c.engineHeat);c.rpm=230;}
    else delete c.starter;
    if(!c.ignition){c.blower=false;if(c.model==='tractor')c.plough=false;}
    return ok(c.starter?'Стартер · холодный пуск':c.ignition?'Двигатель работает.':'Двигатель заглушён.');
  }
  return ok(option.label+' · готово');
}
function action(s,w,id,part,slot){
  const c=s.vehicles.find(v=>v.id===id);
  if(c?.bedRide)return fail('Сначала выгрузите транспорт.');
  if(c?.shopRaise>0||c?.shopLift>0)return fail('Сначала опустите машину.');
  if(c?.submersion&&part==='ignition')return fail('Сначала вытащите машину из воды.');
  if(c?.barnFind&&part==='ignition')return fail('Сначала восстановите находку в гараже № 17.');
  if(!c||s.status!=='playing'||distance(s.player,c)>5.8)return fail('Подойдите к машине.');
  if(s.drive.id&&s.drive.id!==id)return fail('Сначала выйдите из своей машины.');
  if(s.player.relax||aboveRoad(s.player))return fail('Сначала выйдите во двор.');
  if(s.tennis?.active||s.bath?.seated)return fail('Сначала встаньте или завершите партию.');
  const moving=groundSpeed(c)>.55;
  if(c.flipped&&part!=='recover')return fail('Машина перевернулась. Нажмите P для помощи на дороге.');
  if(s.drive.seat==='boot'&&part!=='seat')return fail('Сначала вылезьте из багажника.');
  if(part==='trunk'&&c.trunk&&(participants.get(w)||empty).some(q=>q.drive.id===c.id&&q.drive.seat==='boot'))
    return fail('В багажнике сидит друг.');
  if((small(c)||c.model==='tractor')&&!['ignition','seat','recover','lights'].includes(part))return fail('Здесь только одно место.');
  if(c.model==='camper'&&!['trunk','cargo','recover'].includes(part))return fail('Нужен тягач. Подгоните машину багажником к дышлу и выберите трос в меню водителя.');
  if(['tow-ready','recline','place-cup','place-dash','arm-out','plate-focus','plate-next','left-signal','right-signal','wipers','blower','interior','hazards','ignition','tint','tree','stripe','alloys','wash','tow'].includes(part))return cabin(s,w,c,part);
  if(part==='station'){
    if(s.drive.id!==id)return fail('Сначала сядьте в машину.');
    c.station=!c.station;
    return ok(c.station?'В эфире «Радио двора»':'Радио выключено.');
  }
  if(part==='recover'){
    if(moving)return fail('Для помощи на дороге сначала остановитесь.');
    detached(s,c);
    return relocate(s,w,c,true)?ok('Машина снова на ходу. Вещи на месте.'):fail('Не нашёл свободную площадку рядом.');
  }
  if(!s.drive.id&&!passage(s,w,c,s.player,c))return fail('Подойдите к машине без преграды.');
  if(part==='brush'){
    if(s.drive.id||s.held!=='brush'||distance(s.player,c)>3.4||s.player.boat||s.player.riding||s.player.bus||s.player.flat||s.player.swimming)
      return fail('Подойдите к машине со щёткой в руке.');
    if(moving)return fail('Дождитесь остановки.');
    if(s.season!=='winter'||!globalThis.Glass)return fail('На машине нет снега.');
    if(!c.glass)Glass.prepare(s);
    Glass.clean(c);
    return ok('Снег сметён. Лёд со стёкол снят скребком.');
  }
  if(part==='close-door_fl'||part==='close-door_fr'){
    if(moving)return fail('Сначала остановитесь.');
    c[part.slice(6)]=false;
    return ok('Дверь закрыта.');
  }
  if(part.startsWith('door_')&&!s.drive.id&&!c[part]&&c.glass?.handle>.89){
    c.glass.handle=.43;
    return ok('Ручка примёрзла · потяните ещё раз.');
  }
  if(part==='boot'){
    if(s.drive.id||!c.trunk)return fail('Откройте багажник снаружи.');
    if(moving)return fail('Сначала остановитесь.');
    if(distance(s.player,point(c,-specs(c).d*.5))>2.65)return fail('Подойдите к заднему бамперу.');
    if((participants.get(w)||empty).some(q=>q.drive.id===c.id&&q.drive.seat==='boot'))return fail('Место уже занято.');
    Object.assign(s.drive,{id:c.id,seat:'boot'});occupy(s,c);
    return ok('Вы в багажнике · E — вылезти после остановки.');
  }
  if(part==='seat'||part==='passenger'||part==='switch-seat'){
    if(moving)return fail('Сначала остановитесь.');
    if(part==='switch-seat'){
      if(!s.drive.id)return fail('Сначала сядьте в машину.');
      park(c,true);
      s.drive.armOut=false;s.drive.rest=false;
      s.drive.seat=s.drive.seat==='driver'?'passenger':'driver';
    }else if(s.drive.id){
      const p=exitPoint(s,w,c);
      if(!p)return fail('Выход перекрыт. Переставьте машину или вызовите помощь.');
      if(s.drive.seat==='driver')park(c,true);
      Object.assign(s.drive,{id:null,seat:'driver',armOut:false,rest:false});
      Object.assign(s.player,p,{moving:false,sprinting:false});
      return ok('Вы вышли из машины.');
    }else{
      if(part==='seat'){
        park(c,true);
        for(const v of s.vehicles)if(v.tow===c.id)unhook(s,v);
      }
      Object.assign(s.drive,{id:c.id,rest:false,seat:part==='passenger'?'passenger':'driver'});
      c.door_fl=c.door_fr=false;
      occupy(s,c);
    }
    if(c.model==='sled'&&s.drive.id&&s.season!=='winter')return ok('Без снега — только тихий ход. Зима включается в меню.');
    if(small(c))return ok('W — вперёд · A / D — руль · S — тормоз · Q — вид');
    return ok(s.drive.seat==='driver'?'W/S — газ и тормоз · Space — ручник · Q — вид · F1 — помощь':'Пассажирское место · удерживайте E — пересесть за руль');
  }
  if(['door_fl','door_fr','door_rl','door_rr','trunk','hood','glove','windows','lights'].includes(part)){
    if(moving&&!['glove','windows','lights'].includes(part))return fail('Сначала остановитесь.');
    c[part]=!c[part];
    if(part==='lights')return ok(c.lights?'Фары включены.':'Фары выключены.');
    if(part==='windows'&&!c.windows)s.drive.armOut=false;
    if(part==='windows')return ok(c.windows?'Стёкла опущены.':'Стёкла подняты.');
    return ok(c[part]?'Открыто.':'Закрыто.');
  }
  if(part==='cargo'||part==='glovebox'){
    if(part==='cargo'&&(moving||s.drive.id))return fail('Остановитесь и подойдите к багажнику.');
    if(!(part==='cargo'?c.trunk:c.glove))return fail('Сначала откройте крышку.');
    return Things.storage(s,w,c,part,slot);
  }
  return fail('Недоступно.');
}

window.FleetRules={rollStep,viewVehicles,wheelTarget,digWheel,shift,specs,passage,atService,snowView,packedSnow,changeTyres,chains,boards,push,dig,winchStep,sledTrace,tugStart,tugEnd,disconnectDriver,showroom,trafficSnow,openSeat,build,buildWinter,collect,dealerActions,repair,cabinActions,tickCabins,advanceTraffic,prepare,drive,action,walkable,clear,recover,canMoveTraffic,setPlayers,vehicleContact};
})();
