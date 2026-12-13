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
const small=c=>c.model==='bike'||c.model==='moped'||c.model==='quad';
// Measured mass includes driver. "power" is effective wheel power in kW,
// separate from first-gear traction and the mechanical top speed.
const models={
  bike:    {w:.69,d:1.82,axles:1.10,wheel:.345,mass:95,max:9.4,accel:2.1,turn:.64,rough:.69,lean:1.00},
  moped:   {w:.75,d:1.93,axles:1.29,wheel:.304,mass:162,max:17,accel:3.85,turn:.58,rough:.71,lean:1.00},
  quad:    {w:1.24,d:2.09,axles:1.34,wheel:.322,mass:369,max:22,accel:5.4,turn:.54,rough:.98,lean:1.25,power:17},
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
const rightHand=c=>c.model==='skyline'||c.model==='mark2';
const showroom=[
  ['vaz2114','ВАЗ-2114'],['priora','Лада Приора'],['vaz2109','ВАЗ-2109'],['volga','ГАЗ-3110 «Волга»'],
  ['bmw','BMW 525i E34'],['mark2','Toyota Mark II'],['quad','Квадроцикл «Урал»']
].map(([model,name],i)=>[model,name,44.1+3.3*i,-112,Math.PI]);
function build(w){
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
  if(others.some(p=>p.drive.id===c.id)||groundSpeed(c)>.3||c.tow||s.vehicles.some(v=>v.tow===c.id))return fail('Эту машину уже используют.');
  const grid=index(w);
  for(const x of [59,49,63,45]){
    const p={x,z:-102.5,heading:Math.PI};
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
  ignition:true,blower:false,wipers:0,hazards:false,interior:false,tint:false,tree:false,alloys:false,
  fog:0,mud:0,stripe:0,tow:'',crush:0,yawKick:0,windowOpen:0,
  signal:0,blink:false,indicatorAt:0,turned:false,washTime:0,wetBody:0,
  frontDamage:0,rearDamage:0,brokenL:false,brokenR:false,plateIndex:0,
  spring:0,pitchRate:0,rollRate:0,swing:0,swingRate:0,sway:0,swayRate:0,load:0,
  speed:0,steer:0,slip:0,wheelAngle:0,gear:0,rpm:850,impact:0,lastImpact:-10,damage:0,
  snowBank:0,snowDepth:0,iceFactor:0,
  door_fl:false,door_fr:false,door_rl:false,door_rr:false,trunk:false,hood:false,glove:false,windows:false,lights:false,
  pitch:0,roll:0,bounce:0,bounceRate:0,odometer:0,braking:false,throttle:0,brake:0,surface:'asphalt'
};

function prepare(s){
  for(const car of s.vehicles){
    const legacyDamage=!Number.isFinite(car.frontDamage);
    for(const [key,value] of Object.entries(defaults)){
      if(typeof car[key]!==typeof value||typeof value==='number'&&!Number.isFinite(car[key]))car[key]=value;
    }
    for(const k of ['cargo','glovebox'])if(!Array.isArray(car[k]))car[k]=[];
    car.health=Number.isFinite(car.health)?clamp(car.health,0,100):100;
    car.speed=clamp(car.speed,-7,specs(car).max);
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
    if(legacyDamage&&car.damage>0){
      car.frontDamage=car.damage;car.brokenL=car.damage>=46;car.brokenR=car.damage>=82;
    }
    for(const k of ['frontDamage','rearDamage'])car[k]=clamp(car[k],0,100);
    for(const k of ['frontBar','rearBar'])if(!car[k]||![car[k].x,car[k].z,car[k].heading,car[k].born].every(Number.isFinite))delete car[k];
    if(car.id===car.tow||!s.vehicles.some(v=>v.id===car.tow&&!v.tow))car.tow='';
  }
  if(!s.drive)s.drive={id:null};
  const current=s.vehicles.find(v=>v.id===s.drive.id);
  s.drive.armOut=false;
  if(current?.model==='camper')s.drive.id=null;
  if(!s.drive.id||!['passenger','boot'].includes(s.drive.seat)||current&&small(current))s.drive.seat='driver';
  if(current&&s.drive.seat==='boot')current.trunk=true;
  return s;
}

function point(p,along,across=0){
  const u=Math.sin(p.heading),v=Math.cos(p.heading);
  return {x:p.x+u*along+v*across,z:p.z-v*along+u*across};
}

// A static index is kept out of snapshots and rebuilt when Unreal supplies
// the vegetation. A margin larger than the biggest vehicle's half diagonal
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
    if(p.radius>0)insert(objects,p,p.x,p.z,p.radius+3,p.radius+3);
    else if(p.w>0&&p.d>0){
      const r=rect(p);
      if(p.top>0)r.top=p.top;
      insert(objects,r,p.x,p.z,Math.abs(r.a*r.v)+Math.abs(r.b*r.u)+3,Math.abs(r.a*r.u)+Math.abs(r.b*r.v)+3);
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
    const lane={x:r.x1,z:r.z1,u:dx/len,v:dz/len,len,width:r.width,start:r.ring?r.start:null};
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
function surface(grid,x,z){
  // The truck courts and runway extend past the narrow approach roads.
  if((x>=-51&&x<=-10&&Math.abs(z-349)<31)||(x>=-1621&&x<=-1580&&Math.abs(z+186)<31)||
     (x>=150&&x<=650&&Math.abs(z+148)<=7))return 'asphalt';
  let road=false;
  for(const r of grid.lanes.get(key(x,z))||empty){
    const dist2=laneDistanceSq(r,x,z);
    if(r.width>=9&&dist2<=3.6**2)return 'asphalt';
    if(dist2<=(r.width>=9?5.1:r.width*.39)**2)road=true;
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
  function bank(x,z,r){
    if(inWater(w,x,z)||onBridge(x,z)||Math.abs(x)<9&&z>59&&z<82)return;
    const k=key(x,z);
    for(const lane of grid.lanes.get(k)||empty){
      const shoulder=lane.width>=9?Math.max(3.6,lane.width*.42):lane.width*.39;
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
  for(const road of w.roads){
    const dx=road.x2-road.x1,dz=road.z2-road.z1,len=Math.hypot(dx,dz);
    if(len<14)continue;
    const u=dx/len,v=dz/len,wide=road.width>=9;
    const count=Math.max(1,Math.round(len/31));
    for(let i=0;i<count;i++){
      const t=(i+.33+.34*random())*len/count,sign=random()<.5?-1:1;
      const x=road.x1+u*t,z=road.z1+v*t;
      const shoulder=road.width*(wide?.46:.45)+.32*random();
      const n=2+Math.floor(random()*4);
      for(let j=0;j<n;j++){
        const a=(j-(n-1)*.5)*1.8,r=1.16+random()*1.1,b=sign*(shoulder+r*.92);
        bank(x+u*a-v*b,z+v*a+u*b,r);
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
  for(const p of banks)insert(map.drifts,p,p[0],p[1],p[2]+3,p[2]+3);
  for(const p of ice)insert(map.patches,p,p[0],p[1],p[2]+2,p[2]+2);
  winterMaps.set(w,map);
  return map;
}
function roadContact(s,w,c,base,m=specs(c)){
  if(s.season!=='winter'){
    c.surface=base;
    c.iceFactor=c.snowBank=c.snowDepth=0;
    return null;
  }
  const map=winterMap(w),paved=base==='asphalt',dirt=base==='dirt';
  const k=key(c.x,c.z),banks=map.drifts.get(k),ice=map.patches.get(k);
  let bank=0,catchSide=0,left=0,right=0;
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
      if(depth>bank){bank=depth;catchSide=clamp(side/b.a,-1,1);}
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
      left=(tyre(a,-t)+tyre(-a,-t))*.5;
      right=t?(tyre(a,t)+tyre(-a,t))*.5:left;
    }
  }
  c.iceFactor=(left+right)*.5;
  c.snowBank=bank;
  c.snowDepth=Math.max(bank,(paved?.14:dirt?.42:.78)*(1-c.iceFactor));
  c.surface=bank>.24?'deep':c.iceFactor>=.25?'ice':paved?'packed':dirt?'slush':'deep';
  return {catchSide,split:right-left};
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
  const len=patch?1.8:heave?1.55:.88,width=patch?.91:heave?1.3:.66,rise=patch?.023:heave?.042:-.054;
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
function aboveRoad(p){return p.flat||p.bus||p.upstairs||p.transit||p.swimming||p.riding;}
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
      if(car.id===ignoreCarId||Math.abs(x-car.x)>3+r||Math.abs(z-car.z)>3+r)continue;
      if(circleBox(p,r,rect(car,list===s.vehicles?specs(car):car)))return false;
    }
  }
  return true;
}
function walkable(s,w,x,z){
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
      if(other===car||Math.abs(x-other.x)>6||Math.abs(z-other.z)>6)continue;
      const hit=boxContact(a,rect(other,list===s.vehicles?specs(other):other));
      if(hit)return {...hit,other,traffic:list!==s.vehicles};
    }
  }
  for(const actor of participants.get(w)||empty){
    if(actor.drive.id||aboveRoad(actor.player))continue;
    const hit=circleBox(actor.player,pedestrian,a);
    if(hit)return {nx:-hit.nx,nz:-hit.nz,person:true};
  }
  for(const lake of w.lakes||empty){
    if(Math.abs(x-lake.x)>lake.rx+3||Math.abs(z-lake.z)>lake.rz+3)continue;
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
function park(c){
  Object.assign(c,{speed:0,slip:0,steer:0,gear:0,rpm:850,braking:false,brake:0,throttle:0,pitch:0,roll:0,spring:0,pitchRate:0,rollRate:0,bounce:0,bounceRate:0});
}
function syncSite(w,c){
  const site=(w.sites||empty).find(t=>t.id===c.id);
  if(site)Object.assign(site,{x:c.x,z:c.z,heading:c.heading});
}
function repair(c){
  Object.assign(c,{health:100,damage:0,frontDamage:0,rearDamage:0,brokenL:false,brokenR:false,crush:0});
  delete c.frontBar;delete c.rearBar;
}
function damage(s,c,normalSpeed,nx,nz){
  // A low-speed parking tap is harmless. A glancing scrape is rated by the
  // speed into the wall, never by the parallel component or elapsed frames.
  if(normalSpeed<1.6||s.elapsed-c.lastImpact<.32)return;
  c.lastImpact=s.elapsed;c.impact++;
  const amount=clamp(Math.round(.22*(normalSpeed-1)**2),1,52);
  // The collision normal, not the gear, identifies which end was struck.
  const forward=-nx*Math.sin(c.heading)+nz*Math.cos(c.heading);
  const side=-nx*Math.cos(c.heading)-nz*Math.sin(c.heading);
  c.crush=Math.sign(forward);
  if(!small(c)&&c.model!=='camper'&&Math.abs(forward)>.28){
    const front=forward>0,k=front?'frontDamage':'rearDamage',bar=front?'frontBar':'rearBar';
    c[k]=clamp(c[k]+amount,0,100);
    if(front&&c[k]>=24){
      if(side<=0||c[k]>=48)c.brokenL=true;
      if(side>0||c[k]>=48)c.brokenR=true;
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
    npc.shock=Math.min(3,.45+closing*.08);
    npc.dent=clamp((npc.dent||0)+delta*.019,0,1);
    npc.braking=true;
    car.yawKick=clamp(car.yawKick-moment*(impulse-delta)*.085,-1.25,1.25);
    damage(s,car,impulse-delta,nx,nz);
  }
  return impulse-delta;
}

// The traffic car may be the one to arrive at the contact first. Test
// against the same hulls used by players instead of erasing its speed.
function advanceTraffic(s,w,npc,next){
  const grid=index(w),hit=contact(s,w,grid,npc,next);
  if(!hit)return true;
  if(!hit.other||hit.traffic){npc.speed=npc.slip=npc.spin=0;return false;}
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
  if((!traffic||other.route)&&!hit.person)damage(s,c,closing*(moving?1-ratio:1),nx,nz);
  if(c.impact!==old&&Array.isArray(s.events)){
    s.events.push(c.name+' · удар, кузов '+Math.round(c.health)+'%');
    if(s.events.length>35)s.events.shift();
  }
  if(other&&!traffic)damage(s,other,closing*ratio,-nx,-nz);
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
  c.speed=clamp(x*u-z*v,-7,specs(c).max);
  c.slip=clamp(x*v+z*u,-12,12);
  // A side swipe should slide along the fence rather than reversing the car.
  const glide={x:c.x+x*dt*(1-lo),z:c.z+z*dt*(1-lo),heading:c.heading};
  if(!contact(s,w,grid,c,glide))Object.assign(c,glide);
}
function instruments(c,m){
  if(!c.ignition){c.gear=0;c.rpm=0;return;}
  const speed=Math.abs(c.speed);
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
  c.rpm=clamp(850+speed/top*4250+550*c.throttle,850,6500);
}
function integrate(s,w,grid,c,input,dt){
  const m=specs(c),old=c.speed,speed=Math.abs(old);
  const pedal=clamp(input.forward||0,-1,1),side=clamp(input.strafe||0,-1,1);
  const brake=pedal*old<0&&speed>.12,hand=!!input.handbrake;
  c.steer=ease(c.steer,side,side?7:9,dt);
  c.braking=brake||hand;
  c.brake=hand?1:brake?Math.abs(pedal):0;
  c.throttle=c.braking?0:Math.abs(pedal);
  const base=surface(grid,c.x,c.z),snow=roadContact(s,w,c,base);
  const paved=base==='asphalt',dirt=base==='dirt';
  const rough=paved?1:dirt?.5+.5*m.rough:m.rough;
  const weather=(s.weather==='rain'||s.weather==='storm')?.77:1;
  const grip=snow?(.61-.15*c.snowDepth)*rough*(1-c.iceFactor)+.135*c.iceFactor:rough*weather;
  const load=1+c.load/m.mass;
  // F=P/v after first gear. At the mechanical limit the wheel force
  // balances drag, with the full torque curve available for hill starts.
  const limit=pedal<0?(small(c)?1.8:7):m.max;
  const power=(m.power||0)*1000/m.mass;
  const rolling=m.power?.17:.32;
  const air=m.power?(power/m.max-rolling)/m.max**2:.0012;
  // Ploughing snow dissipates energy, increasingly so at speed. There
  // is no static barrier or damage event: reverse still has purchase.
  const plough=c.snowBank?c.snowBank*(.62+.23*groundSpeed(c))*(1.38-.63*m.rough):0;
  const churn=snow?c.snowDepth*(.28+speed*(.12+.21*(1-m.rough))):0;
  const drag=(rolling+air*speed**2/load+(1-rough)*(.65+.16*speed)+churn)*(snow?Math.min(1,speed):1)+plough*speed;
  const engine=m.power?Math.min(m.accel,power/Math.max(1,speed)):m.accel;
  const limiter=pedal<0||!m.power?Math.max(0,1-(speed/limit)**3):1;
  const push=engine*limiter*Math.min(1,grip*1.22)/load;
  const effort=c.braking||!c.ignition?0:pedal*push*(c.tow?.53:1);
  const loss=drag+(hand?7.4:brake?11.2*Math.abs(pedal):0)*(snow?grip:.38+.62*grip);
  c.speed=clamp(Math.sign(old)*Math.max(0,speed-loss*dt)+effort*dt,-7,m.max);
  if(!effort&&Math.abs(c.speed)<.08)c.speed=0;

  // Low speed follows the wheelbase. At speed limit lateral force and
  // retain side velocity briefly, particularly on a loose or wet surface.
  if(c.signal){
    if(c.steer*c.signal>.6&&speed>1)c.turned=true;
    if(c.turned&&c.steer*c.signal<.15){c.signal=0;c.turned=false;}
  }
  const steering=c.steer*m.turn/(1+(speed*.048)**2);
  const requested=c.speed/m.axles*Math.tan(steering);
  const turnLimit=((snow?5+5*grip:13*grip)/(speed+2)+.18)*(hand?1.52:1);
  let yaw=clamp(requested*(hand?1.45:1),-turnLimit,turnLimit)+c.yawKick;
  c.yawKick*=Math.exp(-4.2*dt);if(Math.abs(c.yawKick)<.0001)c.yawKick=0;
  if(snow){
    // Drag at one corner pulls the nose towards a bank. Split traction
    // pulls towards the grippier tyre under braking, away under power.
    yaw+=clamp(old*.17,-1,1)*(.51*c.snowBank*snow.catchSide+
      snow.split*(Math.min(.4,.14*Math.abs(effort))-.32*c.brake));
    // Re-project the existing *world* velocity into the new body axes.
    // Steering across the slide recovers it naturally. Only the unused
    // lateral tyre force can bend the path, especially under hard braking.
    const sin=Math.sin(yaw*dt),cos=Math.cos(yaw*dt);
    const lateral=c.slip*cos-c.speed*sin;
    c.speed=clamp(c.speed*cos+c.slip*sin,-7,m.max);
    const traction=grip*(1-(hand?.64:.49*c.brake)*Math.min(1,speed*.3)-.17*c.throttle);
    const scrub=traction*dt*Math.min(9.2,Math.abs(lateral)*7);
    c.slip=clamp((lateral-Math.sign(lateral)*scrub)*Math.exp(-(plough+.85*c.snowDepth)*dt),-12,12);
  }else{
    const damping=(hand?1.85:7.6)*grip;
    const drift=clamp(-yaw*c.speed/damping,-speed*.52,speed*.52);
    c.slip=ease(c.slip,drift,damping,dt);
  }
  if(speed<.08&&Math.abs(c.slip)<.08)c.slip=0;
  const heading=c.heading+yaw*dt,u=Math.sin(heading),v=Math.cos(heading);
  const dx=(u*c.speed+v*c.slip)*dt,dz=(-v*c.speed+u*c.slip)*dt;
  const fromX=c.x,fromZ=c.z;
  if(dx||dz||yaw)move(s,w,grid,c,dx,dz,yaw*dt,dt);
  const travelled=Math.hypot(c.x-fromX,c.z-fromZ);
  c.odometer+=travelled;
  c.wheelAngle=(c.wheelAngle+Math.sign(old||c.speed)*travelled/m.wheel)%(Math.PI*2);
  // Damped sprung mass, driven by distance rather than an idle time loop.
  if(!paved&&!snow)c.mud=Math.min(1,c.mud+travelled*((s.weather==='rain'||s.weather==='storm')?.008:.0017));
  const phase=c.odometer;
  const amp=(paved?.002:dirt?.02:.037)*Math.min(1,speed*.18);
  const scar=paved?axleRoad(grid,c,m):null;
  const bump=amp*(Math.sin(phase*1.15)+.43*Math.sin(phase*2.7))+(scar?.body||0)+.07*c.snowBank;
  c.bounceRate+=((bump-.00016*c.load-c.spring)*160/load-17*c.bounceRate)*dt;
  c.spring=clamp(c.spring+c.bounceRate*dt,-.083,.083);
  c.bounce=c.spring-(scar?.centre||0);
  const acceleration=clamp((c.speed-old)/dt,-12,8);
  const bike=small(c)&&c.model!=='quad';
  const bank=bike?clamp(yaw*old*2.85,-23,23):clamp(-yaw*old*.24*m.lean,-5.5,5.5);
  const pitch=acceleration*.17*m.lean+(scar?.pitch||0)+amp*12*Math.sin(phase*1.15+m.axles);
  const stiffness=96/(load*m.lean);
  c.pitchRate+=((pitch-c.pitch)*stiffness-11*c.pitchRate)*dt;
  c.rollRate+=((bank+(scar?.roll||0)+amp*13*Math.cos(phase*1.95)-c.roll)*stiffness-10*c.rollRate)*dt;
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
  const riders=(participants.get(w)||[s]).filter(q=>q.drive.id===car.id&&q.drive.seat!=='driver').length;
  car.load=74*riders+car.cargo.length*2.5;
  const grid=index(w);
  // A high-speed frame is split by both time and distance, so a pole
  // cannot be skipped on a slow machine or after a frame hitch.
  const steps=Math.ceil(Math.max(dt*60,dt*(Math.abs(car.speed)+Math.abs(car.slip)+8)/.3));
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
function relocate(s,w,c,manual){
  const grid=index(w),roads=[];
  for(const r of w.roads||empty){
    const dx=r.x2-r.x1,dz=r.z2-r.z1,len=Math.hypot(dx,dz);
    if(len<.1)continue;
    const u=dx/len,v=dz/len;
    const t=clamp((c.x-r.x1)*u+(c.z-r.z1)*v,0,len);
    const dist=Math.hypot(c.x-r.x1-t*u,c.z-r.z1-t*v);
    if(dist<=80)roads.push({x:r.x1,z:r.z1,len,t,u,v,dist,paved:r.width>=9});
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
  target=target||nearby(c,14,safe);
  if(!target)return false;
  park(c);
  Object.assign(c,target,{door_fl:false,door_fr:false,door_rl:false,door_rr:false,trunk:false,hood:false});
  if(manual){repair(c);c.tow='';c.ignition=true;}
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
function detached(s,car){
  car.tow='';
  for(const other of s.vehicles)if(other.tow===car.id)other.tow='';
}
function towPoints(car,target){
  const hitch=point(car,-specs(car).d*.5);
  const nose=point(target,specs(target).d*.5);
  return {hitch,nose,len:distance(hitch,nose)};
}
function towable(s,w,c,other){
  if(small(other)||other===c||other.tow||groundSpeed(other)>.3||s.vehicles.some(v=>v.tow===other.id||v.tow===c.id))return false;
  if((participants.get(w)||empty).some(q=>q.drive.id===other.id&&q.drive.seat==='driver'))return false;
  const {hitch,nose,len}=towPoints(c,other);
  if(len>5.5||len<.2||Math.cos(c.heading-other.heading)<.2)return false;
  const dx=hitch.x-nose.x,dz=hitch.z-nose.z;
  if(dx*Math.sin(c.heading)-dz*Math.cos(c.heading)<len*.43)return false;
  for(let i=1;i<len*6;i++){
    const p={x:nose.x+dx*i/(len*6),z:nose.z+dz*i/(len*6)};
    for(const o of index(w).objects.get(key(p.x,p.z))||empty){
      if(o.radius?distance(o,p)<o.radius:circleBox(p,.02,o))return false;
    }
  }
  return true;
}
function pull(s,w,c,dt){
  const target=s.vehicles.find(v=>v.id===c.tow);
  if(!target||target===c||target.tow||(participants.get(w)||empty).some(q=>q.drive.id===target.id&&q.drive.seat==='driver')){
    c.tow='';return;
  }
  const {hitch,nose,len}=towPoints(c,target);
  if(len>7.5){c.tow='';return;}
  const trailer=target.model==='camper',slack=trailer?.45:2.9;
  if(len<=slack)return;
  // Use a low take-up speed while hitching at rest. The drawbar then
  // follows the towing car's road speed, with enough slack for corners.
  const limit=Math.min(trailer?45:18,Math.abs(c.speed)+1.85);
  const amount=Math.min(limit*dt,(len-slack)*dt*(trailer?40:14)),grid=index(w);
  const dx=hitch.x-nose.x,dz=hitch.z-nose.z;
  const yaw=clamp((dx*Math.cos(target.heading)+dz*Math.sin(target.heading))*amount/(len*specs(target).axles),-dt,dt);
  const steps=Math.ceil(amount/.13);
  for(let i=0;i<steps;i++){
    const p={x:target.x+dx*amount/(steps*len),z:target.z+dz*amount/(steps*len),heading:target.heading+yaw/steps};
    if(contact(s,w,grid,target,p)){c.speed*=Math.exp(-12*dt);if(len>5.8)c.tow='';break;}
    Object.assign(target,p);
    target.wheelAngle=(target.wheelAngle+amount/(steps*specs(target).wheel))%(Math.PI*2);
  }
  syncSite(w,target);
}
function tickCabins(s,w,dt){
  const occupants=participants.get(w)||[s];
  for(const c of s.vehicles){
    if(c.tow)pull(s,w,c,dt);
    if((s.season==='winter')!==!!(c.snowDepth||c.iceFactor))
      roadContact(s,w,c,surface(index(w),c.x,c.z));
    if(small(c)||c.model==='camper')continue;
    c.blink=!!(c.hazards||c.signal)&&((s.elapsed-c.indicatorAt)%.68)<.34;
    c.windowOpen=clamp(c.windowOpen+(c.windows?1:-1)*dt*1.4,0,1);

    const wet=(s.weather==='rain'||s.weather==='storm')||s.weather==='snow'||s.weather==='fog';
    if(c.washTime>0)c.washTime=groundSpeed(c)>.55?0:Math.max(0,c.washTime-dt);
    c.wetBody=wet||c.washTime>0?1:Math.max(0,c.wetBody-dt*.043);
    if(wet&&c.mud&&c.surface==='asphalt')c.mud=Math.max(0,c.mud-dt*.0009);
    let count=0,smoke=0;
    for(const actor of occupants)if(actor.drive.id===c.id){if(!c.windows)actor.drive.armOut=false;count++;smoke+=actor.smoke?.air||0;}
    const fresh=c.windowOpen>.04||c.door_fl||c.door_fr||c.door_rl||c.door_rr;
    const vent=fresh?.6+Math.abs(c.speed)*.06:c.blower&&c.ignition?.75:0;
    const fog=vent?0:Math.min(.92,(wet?.48*count:0)+smoke*.58);
    c.fog=ease(c.fog,fog,.057+vent,dt);
    if(c.fog<.0001)c.fog=0;
  }
}
const wipeNames=['Авто','Выкл.','Медленно','Быстро'];
// Traffic stays on a lane spline. Sample its own wheelbase and body width,
// but do not replicate extra weather fields for each background vehicle.
function trafficSnow(s,w,v){
  const lane={x:v.x,z:v.z,heading:v.heading};
  const contact=roadContact(s,w,lane,'asphalt',{w:v.w,d:v.d,axles:v.d*.6});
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
  if(!c||s.drive.seat==='boot')return [];
  const out=[],add=(id,label,enabled=true,reason='')=>out.push({id,label,enabled,reason:enabled?'':reason});
  const stopped=groundSpeed(c)<.55,driver=s.drive.seat!=='passenger';
  if(driver&&c.model!=='bike')add('ignition',c.ignition?'Заглушить двигатель':'Повернуть ключ',stopped,'Сначала остановитесь.');
  if(small(c))return out;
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
  add('blower',c.blower?'Выключить обдув':'Обдув ветрового стекла',c.ignition,'Заведите двигатель.');
  add('hazards',c.hazards?'Погасить аварийку':'Включить аварийку');
  add('interior',c.interior?'Выключить плафон':'Зажечь плафон');
  add('glove',c.glove?'Закрыть бардачок':'Открыть бардачок');
  if(driver&&stopped){
    const trailer=s.vehicles.find(v=>v.model==='camper');
    const nearby=trailer&&distance(trailer,c)<10;
    add('tow',c.tow?'Расцепить':nearby?'Подцепить прицеп или машину':'Прицепить машину сзади');
  }
  if(stopped){
    add('tree',c.tree?'Снять ёлочку':'Повесить ёлочку');
    add('tint',c.tint?'Снять тонировку':'Затонировать стёкла');
    add('stripe','Полоса на кузове · '+['Без полосы','Белая','Красная','Чёрная'][c.stripe]);
    add('alloys',c.alloys?'Поставить штатные диски':'Поставить литые диски');
    add('wash','Мойка · пена и вода',atService(w,c),'Заедьте в бокс мойки или автосервиса.');
    if(driver){
      const piece=c.plateIndex===6?'регион':'знак '+(c.plateIndex+1);
      add('plate-focus','Номер '+c.plate+' · выбрать поле ('+piece+')');
      add('plate-next','Поменять '+piece+' · '+c.plate);
    }
  }
  return out;
}
function atService(w,c){
  return (w.sites||empty).some(t=>t.kind==='garage'?Math.abs(c.x-t.x)<3.15&&Math.abs(c.z-t.z)<3.5:
    (t.id==='tract-wash'||t.kind==='wash')&&Math.abs(c.x-t.x)<2.05&&Math.abs(c.z-t.z)<4.4);
}
function cabin(s,w,c,part){
  if(s.drive.id!==c.id)return fail('Сначала сядьте в машину.');
  const option=cabinActions(s,w).find(a=>a.id===part);
  if(!option?.enabled)return fail(option?.reason||'Действие недоступно.');
  if(part==='tow'){
    if(c.tow){c.tow='';return ok('Трос снят.');}
    const target=s.vehicles.filter(v=>towable(s,w,c,v)).sort((a,b)=>distance(c,a)-distance(c,b))[0];
    if(!target)return fail('Поставьте вторую машину носом к багажнику, оставьте зазор до 5 метров и освободите руль.');
    c.tow=target.id;park(target);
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
    c.rpm=c.ignition?850:0;
    if(!c.ignition)c.blower=false;
    return ok(c.ignition?'Двигатель работает.':'Двигатель заглушён.');
  }
  return ok(option.label+' · готово');
}
function action(s,w,id,part,slot){
  const c=s.vehicles.find(v=>v.id===id);
  if(!c||s.status!=='playing'||distance(s.player,c)>5.8)return fail('Подойдите к машине.');
  if(s.drive.id&&s.drive.id!==id)return fail('Сначала выйдите из своей машины.');
  if(s.player.relax||aboveRoad(s.player))return fail('Сначала выйдите во двор.');
  if(s.tennis?.active||s.bath?.seated)return fail('Сначала встаньте или завершите партию.');
  const moving=groundSpeed(c)>.55;
  if(s.drive.seat==='boot'&&part!=='seat')return fail('Сначала вылезьте из багажника.');
  if(part==='trunk'&&c.trunk&&(participants.get(w)||empty).some(q=>q.drive.id===c.id&&q.drive.seat==='boot'))
    return fail('В багажнике сидит друг.');
  if(small(c)&&!['ignition','seat','recover','lights'].includes(part))return fail('Здесь только одно место.');
  if(c.model==='camper'&&!['trunk','cargo','recover'].includes(part))return fail('Нужен тягач. Подгоните машину багажником к дышлу и выберите трос в меню водителя.');
  if(['place-cup','place-dash','arm-out','plate-focus','plate-next','left-signal','right-signal','wipers','blower','interior','hazards','ignition','tint','tree','stripe','alloys','wash','tow'].includes(part))return cabin(s,w,c,part);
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
  if(part==='close-door_fl'||part==='close-door_fr'){
    if(moving)return fail('Сначала остановитесь.');
    c[part.slice(6)]=false;
    return ok('Дверь закрыта.');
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
      park(c);
      s.drive.armOut=false;
      s.drive.seat=s.drive.seat==='driver'?'passenger':'driver';
    }else if(s.drive.id){
      const p=exitPoint(s,w,c);
      if(!p)return fail('Выход перекрыт. Переставьте машину или вызовите помощь.');
      if(s.drive.seat==='driver')park(c);
      Object.assign(s.drive,{id:null,seat:'driver',armOut:false});
      Object.assign(s.player,p,{moving:false,sprinting:false});
      return ok('Вы вышли из машины.');
    }else{
      if(part==='seat'){
        park(c);
        for(const v of s.vehicles)if(v.tow===c.id)v.tow='';
      }
      Object.assign(s.drive,{id:c.id,seat:part==='passenger'?'passenger':'driver'});
      c.door_fl=c.door_fr=false;
      occupy(s,c);
    }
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

window.FleetRules={showroom,trafficSnow,openSeat,build,buildWinter,collect,dealerActions,repair,cabinActions,tickCabins,advanceTraffic,prepare,drive,action,walkable,clear,recover,canMoveTraffic,setPlayers,vehicleContact};
})();
