/* Each bottle, pack and crate keeps one identity from pocket to car to ground.
   The old count map and string cargo lists remain readable by existing saves.
   Distances are in metres, headings in radians, animation times in world seconds. */
(() => {
  'use strict';
  const ok = message => ({ok:true, message}), fail = message => ({ok:false, message});
  const clamp = (x,lo,hi) => Math.min(hi,Math.max(lo,x));
  const finite = (x,fallback=0) => Number.isFinite(x) ? x : fallback;
  const unit = x => clamp(finite(x),0,1);
  const known = id => typeof id==='string' && id!=='cash' && Object.hasOwn(Life.items,id);
  const title = id => Life.items[id].name;
  const dist = (a,b) => Math.hypot(a.x-b.x,a.z-b.z);
  const maxDrops = 80;
  const capacity = {cargo:24,glovebox:4};
  // The hand is a reference into the bag. Moving between the jacket and
  // backpack changes one attribute, never the number of items owned.
  const jacket = new Set(['cigarette','cigarettes','lighter','lamp','coupon','lucky_charm','mittens','feather','case_rod','berries']);
  const tools = new Set(['lighter','lamp','brush','folding_grill','shovel','planks','jump_leads']);
  const rescueKit=['shovel','planks','jump_leads'];
  // Cosmetic wear only. A long drive should never require grinding for repairs.
  function wear(obj) {
    if(obj&&tools.has(obj.item))obj.condition=Math.max(1,(obj.condition??100)-1);
  }
  const edible=(name,description,verb='Съесть')=>({name,description,verb,usable:true});
  const keepsake=(name,description)=>({name,description,usable:false});
  const items={
    tea:edible('Чай','Стакан горячего чая с лимоном в подстаканнике.','Выпить'),
    noodles:edible('Лапша','Лапша быстрого приготовления с курицей и зелёным луком.'),
    shawarma:edible('Шаурма','Лаваш с гриля, курица, капуста, томаты и чесночный соус. Три укуса.','Откусить'),
    tarkhun:edible('Тархун','Лимонад с эстрагоном · 0,5 л. Стеклянная бутылка с кроненпробкой.','Открыть'),
    brush:edible('Щётка со скребком','Подойдите к машине и смахните снег со стёкол и кузова.','Счистить снег'),
    shovel:keepsake('Лопата','У застрявшей машины откройте меню действий и откопайте колёса.'),
    planks:keepsake('Доски','Положите под ведущие колёса через меню у машины.'),
    jump_leads:keepsake('Провода','В меню у машины можно прикурить её от другого автомобиля.'),
    snowball:edible('Снежок','Можно слепить ещё в телефоне. На стекле останется снежный след.','Бросить снежок'),
    folding_grill:{name:'Складной мангал',description:'Ножки и прорези под шампуры. На поляне развернётся вместе с палаткой и стульями.',verb:'Поставить лагерь',usable:true},
    cross_wrench:keepsake('Баллонник','Крестовой ключ, гараж № 17. T — положить, у верстака E — вернуть.'),
    spanner17:keepsake('Ключ на 17','Накидной и рожковый концы. T — положить, у верстака E — вернуть.'),
    mallet:keepsake('Киянка','Буковая рукоять и резиновый боёк. T — положить, у верстака E — вернуть.'),
    spare:keepsake('Запаска','Стальной диск на четыре болта. Можно положить в багажник.'),
    pelmeni:edible('Пельмени','Со сметаной и укропом.'),
    cutlet:edible('Котлета с пюре','Обед из дорожной столовой.'),
    mors:edible('Ягодный морс','Смородина и лесная ягода. Можно оставить другу в бардачке.','Выпить'),
    soup:edible('Уха','Походная порция с кусочками речной рыбы.'),
    mushroom_mix:edible('Грибная похлёбка','Горячая похлёбка в эмалированной кружке.'),
    shashlik:edible('Шашлык','Мясо с мангала во дворе бани.'),
    grilled_fish:edible('Рыба на углях','С дымком, прямо с решётки.'),
    lucky_charm:keepsake('Брелок с пером','Сувенир из леса. Подарите его напарнику или оставьте в машине.'),
    mittens:keepsake('Варежки','Мягкая пара в подарок друзьям.'),
    case_rod:keepsake('Поплавок','Лёгкий поплавок из птичьего пера. Памятный сувенир с берега.')
  };
  const make=(item,ingredients)=>({item,ingredients:Object.entries(ingredients).map(([key,count])=>({item:key,count}))});
  const recipes=[
    make('mors',{berries:2,water:1}),make('soup',{fish:1,water:1}),
    make('mushroom_mix',{mushroom:2,water:1}),make('lucky_charm',{antler:1,feather:1}),
    make('mittens',{fur:2}),make('case_rod',{feather:1})
  ];
  function allRecipes(){
    return recipes.concat(globalThis.Outing?.recipes||[]).filter(r=>known(r?.item)&&Array.isArray(r.ingredients)&&r.ingredients.length&&
      r.ingredients.every(i=>known(i.item)&&Number.isInteger(i.count)&&i.count>0));
  }
  // Validate the entire transaction before touching the bag. Two rapid
  // requests can never spend the same fish or refill an empty bottle.
  function consume(s,id,count=1){
    if(!known(id)||!Number.isInteger(count)||count<=0)return false;
    const batch=s.bag.filter(o=>o.item===id&&o.left>0).slice(0,count);
    if(batch.length!==count)return false;
    for(const obj of batch)remove(s,obj);
    return true;
  }
  function craft(s,id){
    const r=allRecipes().find(row=>row.item===id);
    if(!r)return fail('Рецепт недоступен.');
    if(s.inventory[id]>=99)return fail('В карманах нет места.');
    const needed=new Map();
    for(const i of r.ingredients)needed.set(i.item,(needed.get(i.item)||0)+i.count);
    for(const [key,n] of needed){
      if(s.bag.filter(o=>o.item===key&&o.left>0).length<n)return fail('Не хватает ингредиента «'+title(key)+'».');
    }
    for(const [key,n] of needed)consume(s,key,n);
    add(s,id);
    select(s,s.bag[s.bag.length-1]);
    gesture(s,'unpack',.6);
    return ok('Готово — '+title(id));
  }
  function portions(item) {
    if(item==='tarkhun')return 4;
    if(item==='shawarma')return 3;
    if(item==='beer_crate') return 12;
    if(item==='cigarettes') return 20;
    return Life.items[item].alcohol > 25 ? 8 : Life.items[item].alcohol ? 4 : 1;
  }
  function newId(s) {
    // The host assigns each player a persistent namespace. Time alone is not unique.
    const who = String(s.itemNamespace || s.player.id || 'local').replace(/[^a-zA-Z0-9_-]/g,'_').slice(0,40);
    return 'thing-'+s.seed+'-'+who+'-'+(++s.itemSerial);
  }
  function instance(s,item,raw={},used) {
    let uid = raw.uid || raw.id;
    if(!uid || typeof uid!=='string' || uid.length>120 || uid.includes('/') || used?.has(uid)) {
      do { uid=newId(s); } while(used?.has(uid));
    }
    used?.add(uid);
    const full = portions(item);
    const left = clamp(Math.floor(finite(raw.left,full)),item==='cigarettes'||full===1 ? 1 : 0,full);
    const obj={uid,item,left,open:raw.open===true || left<full,
      pocket:typeof raw.pocket==='boolean'?raw.pocket:jacket.has(item)};
    if(raw.shaken>0)obj.shaken=clamp(finite(raw.shaken,0),0,1);
    if(tools.has(item))obj.condition=clamp(Math.trunc(finite(raw.condition,100)),1,100);
    return obj;
  }
  function select(s,obj) {
    s.hand=obj||{};
    s.held=obj?.item||'';
  }
  function add(s,id,count=1) {
    if(!known(id)||!Number.isInteger(count)||count<1||(s.inventory[id]||0)+count>99) return false;
    for(let i=0;i<count;i++) putInBag(s,instance(s,id));
    return true;
  }
  function putInBag(s,obj) {
    s.bag.push(obj);
    s.inventory[obj.item]=(s.inventory[obj.item]||0)+1;
  }
  function remove(s,obj) {
    delete obj.shortcut;
    s.bag.splice(s.bag.indexOf(obj),1);
    if(--s.inventory[obj.item]===0) {
      const index=s.quick.indexOf(obj.item);
      if(index!==-1) s.quick[index]='';
      if(obj.item==='lamp') s.effects.lamp=false;
    }
    if(s.hand.uid===obj.uid) select(s,null);
  }
  function gesture(s,kind,duration) { s.gesture={kind,start:s.elapsed,duration}; }
  function prepare(s) {
    if(s.itemSerial===undefined){
      for(const id of rescueKit)s.inventory[id]=1;
      for(const car of s.vehicles)if((car.model==='uaz'||car.model==='niva')&&!car.cargo.length)
        car.cargo=rescueKit.slice();
    }
    s.itemSerial=Number.isSafeInteger(s.itemSerial) && s.itemSerial>=0 && s.itemSerial<1e14 ? s.itemSerial : 0;
    const used=new Set();
    // In a v1 save only the count map exists. Match newer records by type and
    // preserve their order and state, filling missing entries with full items.
    const bag=Array.isArray(s.bag) ? s.bag : [];
    s.bag=[];
    for(const id of Object.keys(s.inventory)) {
      if(!known(id)) continue;
      const count=s.inventory[id]=clamp(Math.trunc(finite(s.inventory[id])),0,99);
      const old=bag.filter(o=>o?.item===id);
      for(let i=0;i<count;i++) {
        const obj=instance(s,id,old[i],used);
        if(old[i]?.shortcut===true) obj.shortcut=true;
        s.bag.push(obj);
      }
    }
    for(const car of s.vehicles) for(const key of Object.keys(capacity)) {
      const items=Array.isArray(car[key]) ? car[key] : [];
      const data=Array.isArray(car[key+'Data']) ? car[key+'Data'] : [];
      car[key]=[]; car[key+'Data']=[];
      for(let i=0;i<Math.min(capacity[key],items.length);i++) if(known(items[i])) {
        const id=items[i];
        car[key].push(id);
        car[key+'Data'].push(instance(s,id,data[i]?.item===id ? data[i] : undefined,used));
      }
    }
    s.drops=(Array.isArray(s.drops)?s.drops:[]).filter(d=>known(d?.item) && Number.isFinite(d.x) && Number.isFinite(d.z))
      .slice(0,maxDrops).map(d=>{
        const obj=instance(s,d.item,d,used);
        const car=s.vehicles.find(c=>c.id===d.roof||c.id===d.cabin);
        const item={...obj,id:obj.uid,x:d.x,z:d.z,h:clamp(finite(d.h),0,6),
          vx:clamp(finite(d.vx),-64,64),vz:clamp(finite(d.vz),-64,64),vh:clamp(finite(d.vh),-20,20),
          heading:finite(d.heading),rest:d.rest===true};
        if(car) {
          const interior=car.id===d.cabin;
          item[interior?'cabin':'roof']=car.id;
          Object.assign(item,{along:clamp(finite(d.along),-2,2),across:clamp(finite(d.across),-1,1),
            driftX:clamp(finite(d.driftX),-50,50),driftZ:clamp(finite(d.driftZ),-50,50),
            lastSpeed:car.speed,lastHeading:car.heading,rest:false});
          if(interior) {
            item.floor=!!d.floor;
            item.place=clamp(Math.trunc(finite(d.place)),0,2);
            if(['cup','dash'].includes(d.shelf))item.shelf=d.shelf;
            item.rollDegrees=clamp(finite(d.rollDegrees),-90,90);
          }
        }
        return item;
      });
    // Every default slot works at spawn. Keep an intentionally cleared
    // binding empty even after inspecting items or loading a saved game.
    const quick=Array.isArray(s.quick) ? s.quick : ['tarkhun','brush','water','lamp','rod'];
    s.quick=Array.from({length:5},(_,i)=>known(quick[i])&&quick.indexOf(quick[i])===i?quick[i]:'');
    const selected=s.bag.find(o=>o.uid===s.hand?.uid && o.item===s.held)||s.bag.find(o=>o.item===s.held);
    select(s,selected);
    const a=s.smoke||{};
    s.smoke={lit:a.lit===true && unit(a.left)>0,left:unit(a.left),ash:unit(a.ash),puff:0,exhale:0,air:unit(a.air),
      visible:a.visible!==false,stubs:clamp(Math.floor(finite(a.stubs)),0,99)};
    // Loading or reconnecting must never replay a consumption event.
    gesture(s,'',0);
    return s;
  }

  function smokeAction(s,command) {
    const a=s.smoke;
    if(command==='toggle-smoke') {
      a.visible=!a.visible;
      return ok(a.visible?'Дым включён.':'Дым скрыт.');
    }
    if(!a.lit) return fail('Сигарета не зажжена.');
    if(command==='stub') {
      a.lit=false; a.left=a.puff=a.ash=0; a.stubs=Math.min(a.stubs+1,99);
      gesture(s,'stub',.7);
      return ok('Сигарета потушена.');
    }
    if(command==='ash') {
      if(s.drive.id){const car=s.vehicles.find(c=>c.id===s.drive.id);if(car&&!car.windows)car.ashStains=Math.min(4,(car.ashStains||0)+1);}
      a.ash=0;
      gesture(s,'ash',.6);
      return ok('Пепел стряхнут.');
    }
    if(a.puff>.15) return fail('Секунду…');
    a.puff=1;
    gesture(s,'puff',1.2);
    return ok('Затяжка.');
  }
  function tickSmoke(s,dt) {
    const a=s.smoke;
    if(a.lit) {
      const burn=dt*(1/65+.035*a.puff);
      a.left=Math.max(0,a.left-burn);
      a.ash+=burn*5;
      if(a.ash>=1){a.ash=0;a.fabric=Math.min(1,(a.fabric||0)+.38);}
      const before=a.puff;
      a.puff=Math.max(0,before-dt/1.2);
      if(before>.25 && a.puff<=.25) a.exhale=1;
      if(!a.left) smokeAction(s,'stub');
    }
    a.exhale=Math.max(0,a.exhale-dt/2);
    const car=s.drive.id && s.vehicles.find(c=>c.id===s.drive.id);
    // Keep visual effect strength separate from particle count and local options.
    const loss=!car||twoWheels(car) ? 1.8 : car.windows ? .45+Math.abs(car.speed)*.05 : .035;
    a.air=clamp(a.air+dt*((car&&a.lit ? .013 : 0)+a.exhale*.25-loss*a.air),0,1);
  }
  function use(s,obj,single=false,friend=false,w=null) {
    const id=obj.item;
    if(single && id!=='cigarettes') return fail('Возьмите пачку.');
    if(id==='cigarettes'||id==='cigarette'||id==='lighter') {
      if(!single && s.smoke.lit) return smokeAction(s,'puff');
      if(id==='lighter') {
        obj=s.bag.find(o=>o.item==='cigarette') || s.bag.find(o=>o.item==='cigarettes');
        if(!obj) return fail('В кармане нет сигарет.');
      }
      if(single) {
        if(!add(s,'cigarette')) return fail('Нет места в карманах.');
      } else {
        if(!friend&&!s.inventory.lighter) return fail('Нужна зажигалка.');
        if(!friend)wear(id==='lighter'?s.hand:s.bag.find(o=>o.item==='lighter'));
        Object.assign(s.smoke,{lit:true,left:1,puff:1,ash:0,exhale:0});
      }
      obj.open=true;
      if(--obj.left===0) remove(s,obj);
      if(single) select(s,s.bag[s.bag.length-1]);
      gesture(s,single?'unpack':'light',single ? .7 : 1.3);
      return ok(obj.item==='cigarettes'?'В пачке осталось '+obj.left+' из 20.':'Сигарета зажжена.');
    }
    if(id==='beer_crate') {
      if(!obj.left) return fail('Ящик пуст.');
      if(!add(s,'okhota')) return fail('Нет места в карманах.');
      obj.left--; obj.open=true;
      select(s,s.bag[s.bag.length-1]);
      if(obj.shaken)s.hand.shaken=obj.shaken;
      gesture(s,'unpack',.7);
      return ok('Бутылка в руке. В ящике осталось '+obj.left+' из 12.');
    }
    if(Life.items[id].alcohol) {
      if(!obj.left) return fail('Бутылка пустая.');
      if(!obj.open) {
        obj.open=true;
        if(obj.shaken>.29&&['okhota','garage_lemon','baltika9'].includes(id)){
          obj.foamUntil=s.elapsed+2.3;delete obj.shaken;
          gesture(s,'open',.7);
          return ok('Пш-ш-ш! После тряски пошла пена.');
        }
        const p=s.player;
        if(!s.drive.id&&w&&['okhota','garage_lemon','baltika9'].includes(id)){
          for(let n=.4;n<1.46;n+=.1){
            const h=topAt(w,p.x+Math.sin(p.heading)*n,p.z-Math.cos(p.heading)*n);
            if(h>.55&&h<1.18){
              gesture(s,'edge',.8);s.gesture.h=h;s.gesture.reach=n;
              return ok('Открыли о край стола. E — отпить.');
            }
          }
        }
        gesture(s,'open',.7);
        return ok('Открыто. E — отпить.');
      }
      const n=portions(id);
      obj.left--;
      s.stats.intoxication=clamp(s.stats.intoxication+Life.items[id].alcohol/n,0,100);
      gesture(s,'drink',1);
      return ok(obj.left?'Осталось глотков: '+obj.left+' из '+n+'.':'Бутылка пустая.');
    }
    if(id==='brush'){
      const result=globalThis.Glass?.brush(s,w)||fail('Подойдите к машине.');
      if(result.ok)wear(obj);
      return result;
    }
    if(id==='snowball'){
      const shot=WinterLife.toss(s,w);
      if(shot.ok){remove(s,obj);gesture(s,'snow-throw',.44);}
      return shot;
    }
    if(id==='shawarma'){
      const left=--obj.left;
      gesture(s,'eat',.86);
      if(left<=0)remove(s,obj);
      else obj.open=true;
      return ok(left>0?'Шаурма · осталось '+left+' из 3':'Осталась только салфетка.');
    }
    if(id==='tarkhun'){
      if(!obj.open){obj.open=true;gesture(s,'open',.62);return ok('Пш-ш-ш! Тархун открыт.');}
      if(!obj.left)return fail('Бутылка пустая.');
      obj.left--;gesture(s,'drink',.96);
      return ok(obj.left?'Лимонад · осталось '+obj.left*125+' мл':'Бутылка пустая.');
    }
    if(id==='lamp') {
      s.effects.lamp=!s.effects.lamp;
      if(s.effects.lamp)wear(obj);
      return ok(s.effects.lamp?'Фонарь включён.':'Фонарь выключен.');
    }
    if(items[id]?.verb) {
      remove(s,obj);
      const drink=items[id].verb==='Выпить';
      gesture(s,drink?'drink':'eat',1.);
      return ok(drink?(id==='tea'?'Чай выпит.':'Морс выпит.'):'Вкусно! Осталось порций — '+s.inventory[id]+'.');
    }
    if(id==='water') {
      remove(s,obj);
      s.stats.intoxication=Math.max(0,s.stats.intoxication-10);
      gesture(s,'drink',1);
      return ok('Вы выпили воды.');
    }
    return fail('Этот предмет можно положить или передать.');
  }

  // Cargo holds an ordered list. Passing an identity allows a stale UI request
  // to fail cleanly if another player took that item or changed the order.
  function storage(s,w,car,part,index) {
    if(!car||twoWheels(car)||!Object.hasOwn(capacity,part)) return fail('Хранилище не найдено.');
    if(part==='cargo' ? !car.trunk||s.drive.id||dist(s.player,car)>4.5 : !car.glove||s.drive.id!==car.id)
      return fail(part==='cargo'?'Подойдите к открытому багажнику.':'Откройте бардачок из салона.');
    const list=car[part], data=car[part+'Data'];
    // Drop a specific instance directly, even with another item in hand.
    // A stale request must never silently deposit whatever is now selected.
    if(index?.put!==undefined || (index===undefined && s.held)) {
      const obj=s.bag.find(o=>o.uid===(index?.put??s.hand.uid));
      if(!obj) return fail('Предмета нет.');
      if(part==='glovebox'&&['spare','folding_grill','beer_crate','brush','rod','shovel','planks'].includes(obj.item))return fail('Слишком крупная вещь для бардачка.');
      if(list.length>=capacity[part]) return fail('Нет места.');
      list.push(obj.item); data.push(obj); remove(s,obj);
      return ok('Убрано: '+title(obj.item));
    }
    const i=index===undefined ? list.length-1 :
      /^\d+$/.test(String(index)) ? Number(index) : data.findIndex(o=>o.uid===index);
    if(!data[i]) return fail('Предмета здесь нет.');
    const obj=data[i];
    if(s.inventory[obj.item]>=99) return fail('В карманах нет места.');
    data.splice(i,1); list.splice(i,1); putInBag(s,obj); select(s,obj);
    return ok('Взято: '+title(obj.item));
  }
  function lineClear(s,w,start,end,ignoreCar) {
    const n=Math.ceil(dist(start,end)/.08);
    for(let i=1;i<=n;i++) {
      const t=i/n;
      if(!FleetRules.clear(s,w,start.x+(end.x-start.x)*t,start.z+(end.z-start.z)*t,.05,ignoreCar,1.3)) return false;
    }
    return true;
  }
  function give(s,w,receiver) {
    const obj=s.bag.find(o=>o.uid===s.hand.uid);
    if(!obj || !receiver || receiver===s) return fail('Возьмите вещь и выберите друга.');
    if(s.tennis?.active||receiver.tennis?.active) return fail('Сначала завершите партию.');
    const together=s.drive.id && s.drive.id===receiver.drive.id;
    if(!together && (s.drive.id || receiver.drive.id || dist(s.player,receiver.player)>2.5 ||
      !lineClear(s,w,s.player,receiver.player))) return fail('Подойдите ближе или сядьте в одну машину.');
    if(receiver.inventory[obj.item]>=99 || receiver.bag.some(o=>o.uid===obj.uid)) return fail('Передача невозможна.');
    remove(s,obj); putInBag(receiver,obj); select(receiver,obj);
    gesture(s,'place',.4); gesture(receiver,'place',.4);
    return ok('Передано: '+title(obj.item));
  }

  // Local roof geometry: height, half-length, half-width, offset towards nose.
  const roofs={lada:[1.44,.825,.67,-.15],skyline:[1.38,.775,.69,-.05],
    niva:[1.62,1.225,.77,-.56],uaz:[2.05,1.79,.87,-.18],camper:[2.45,1.6,.865,-.04],
    vaz2106:[1.45,.68,.67,-.20],vaz2105:[1.45,.68,.67,-.21],oka:[1.43,.68,.57,-.46],
    niva21213:[1.65,1.02,.72,-.63],uaz469:[1.98,1.20,.76,-.60],gaz24:[1.49,.72,.75,-.14],
    chaser:[1.40,.56,.71,-.32],e39:[1.44,.60,.75,-.29],w140:[1.49,.65,.79,-.23],
    impreza:[1.41,.56,.71,-.31],audi100:[1.43,.58,.75,-.30],mark2:[1.40,.53,.74,-.35],
    vaz2109:[1.40,.56,.69,-.34],vaz2114:[1.41,.56,.69,-.34],priora:[1.43,.54,.71,-.34],
    volga:[1.46,.75,.75,-.10],bmw:[1.41,.56,.75,-.33],
    gazelle:[2.12,.47,.91,1.16],zil130:[2.43,.58,1.07,1.04],kamaz:[2.87,.81,1.07,2.44],
    paz:[2.83,3.21,1.05,-.05],tractor:[2.52,.88,.84,-.74]};
  // Matches CabinLayout in AlderVehicles.inl: seat X,Y, seat top, floor,
  // window centre and half-width, in local vehicle coordinates.
  const cabins={mark2:[.17,.325,.52,.22,1.09,.88],lada:[.17,-.325,.52,.24,1.09,.81],skyline:[.05,.35,.53,.22,1.05,.87],
    niva:[.18,-.40,.695,.35,1.2,.86],uaz:[1.04,-.42,1.025,.58,1.55,.97],
    vaz2106:[.15,-.325,.52,.24,1.10,.805],vaz2105:[.14,-.325,.52,.24,1.10,.81],
    oka:[.11,-.30,.52,.24,1.09,.71],niva21213:[.17,-.35,.695,.35,1.23,.84],
    uaz469:[.14,-.37,.90,.53,1.45,.905],gaz24:[.12,-.34,.52,.24,1.12,.90],
    chaser:[.17,.325,.52,.22,1.07,.875],e39:[.17,-.34,.52,.24,1.11,.90],
    w140:[.27,-.36,.52,.24,1.13,.945],impreza:[.14,-.33,.52,.24,1.07,.87],
    audi100:[.15,-.34,.52,.24,1.09,.89],vaz2109:[.17,-.325,.52,.24,1.10,.825],
    vaz2114:[.17,-.325,.52,.24,1.10,.83],priora:[.17,-.325,.52,.24,1.10,.84],
    volga:[.17,-.325,.52,.24,1.11,.90],bmw:[.17,-.325,.52,.24,1.09,.88],
    gazelle:[1.26,-.46,1.05,.68,1.61,1.05],zil130:[1.13,-.46,1.39,1.02,1.98,1.25],
    kamaz:[2.48,-.54,1.79,1.42,2.38,1.25],paz:[2.56,-.55,1.22,.85,1.74,1.25],
    izh:[-.06,-.42,.52,.24,1.17,.825]};
  const twoWheels=car=>car.model==='moped'||car.model==='bike'||car.model==='quad'||car.model==='sled';
  const radius=item=>item==='beer_crate'||item==='planks'||item==='shovel' ? .23 : item==='jump_leads'?.15:item==='cross_wrench'?.205:item==='spanner17'||item==='mallet'?.163:.055;
  function carPosition(d,c,along,height) {
    const u=Math.sin(c.heading),v=Math.cos(c.heading);
    d.x=c.x+u*along+v*d.across; d.z=c.z-v*along+u*d.across;
    d.h=height+finite(c.bounce)+finite(c.shopLift)+finite(c.partyLift)+Math.PI/180*(finite(c.pitch)*along-finite(c.roll)*d.across);
    d.heading=c.heading;
  }
  function mount(d,c,shelf){
    const [seatX,driverY,seat]=cabins[c.model]||cabins.lada;
    const cup=shelf==='cup';
    Object.assign(d,{shelf,cabin:c.id,along:seatX+(cup?.037:.62),across:cup?0:-driverY,
      lastSpeed:c.speed,lastHeading:c.heading,driftX:0,driftZ:0,rollDegrees:0,floor:false});
    const pad=seat>.60||c.model==='skyline'?.407:.37;
    carPosition(d,c,d.along,seat+(cup?-.03:pad));
  }
  function slide(d,c,dt) {
    if(d.shelf){mount(d,c,d.shelf);return;}
    const r=roofs[c.model]||roofs.lada;
    if(!d.cabin&&c.shopRack&&c.shopStraps){
      d.driftX=d.driftZ=0;d.lastSpeed=c.speed;d.lastHeading=c.heading;
      carPosition(d,c,d.along+r[3],r[0]+.149);return;
    }
    const inside=!!d.cabin;
    // Load inertia in the vehicle frame. Static friction holds at gentle
    // acceleration; hard braking, impacts and fast turns can throw cargo off.
    const delta=c.heading-d.lastHeading;
    const yaw=Math.atan2(Math.sin(delta),Math.cos(delta));
    d.driftX+=d.lastSpeed-c.speed;
    d.driftZ-=c.speed*yaw;
    d.lastSpeed=c.speed; d.lastHeading=c.heading;
    const mag=Math.hypot(d.driftX,d.driftZ), friction=(inside?3.9:d.item==='beer_crate'?5.4:3)*dt;
    const damping=mag>friction ? 1-friction/mag : 0;
    d.driftX*=damping; d.driftZ*=damping;
    d.along+=d.driftX*dt; d.across+=d.driftZ*dt;
    if(inside) {
      const [seatX,driverY,seat,floor]=cabins[c.model]||cabins.lada;
      const rear=!!d.place, heavy=d.item==='beer_crate';
      const seatAlong=seatX-(rear?.82:0),seatAcross=d.place===2?driverY:-driverY;
      if(d.along>seatAlong+.22 && !heavy) d.floor=true;
      const lo=seatAlong+(d.floor?.28:-.10),hi=seatAlong+(d.floor?.56:.23);
      if(d.along<lo || d.along>hi) { d.along=clamp(d.along,lo,hi); d.driftX*=-.20; }
      if(Math.abs(d.across-seatAcross)>.16) { d.across=seatAcross+Math.sign(d.across-seatAcross)*.16; d.driftZ*=-.20; }
      const bottle=!!Life.items[d.item].alcohol||d.item==='water'||d.item==='tarkhun';
      if((bottle||heavy) && !d.rollDegrees && (d.floor||mag>(heavy?8:2.8))){
        // Tip towards the impulse. An opened bottle only spills once, even
        // when a long frame is split into many physics steps.
        d.rollDegrees=d.driftX>0?1:-1;
        if(!heavy&&d.open&&d.left)d.left--;
      }
      if(d.rollDegrees)d.rollDegrees=Math.sign(d.rollDegrees)*Math.min(90,Math.abs(d.rollDegrees)+dt*(heavy?250:415));
      const lift=Math.abs(Math.sin((d.rollDegrees||0)*Math.PI/180))*(heavy?.208:.039);
      carPosition(d,c,d.along,(d.floor?floor:seat)+lift);
      return;
    }
    carPosition(d,c,d.along+r[3],r[0]+(c.shopRack?.149:0));
    if(Math.abs(d.along)<r[1] && Math.abs(d.across)<r[2]) return;
    const u=Math.sin(c.heading),v=Math.cos(c.heading);
    d.vx=u*(c.speed+d.driftX)+v*d.driftZ;
    d.vz=-v*(c.speed+d.driftX)+u*d.driftZ;
    d.vh=.45; d.roof=''; d.leaving=c.id;
  }
  function topAt(w,x,z,margin=0) {
    for(const box of w.boxes||[]) if(box.top>0 &&
      Math.abs(x-box.x)<=box.w*.5+margin && Math.abs(z-box.z)<=box.d*.5+margin) return box.top;
    return 0;
  }
  function place(s,w,d) {
    const p=s.player,u=Math.sin(p.heading),v=Math.cos(p.heading),rad=radius(d.item);
    const free=()=>!s.drops.some(other=>Math.abs(other.h-d.h)<.4&&dist(other,d)<rad+radius(other.item));
    // Aim at the roof or a tabletop first, otherwise use clear space by the feet.
    let ground=null;
    for(let n=.55;n<=1.8;n+=.1) {
      d.x=p.x+n*u; d.z=p.z-n*v; d.h=0;
      for(const car of s.vehicles) {
        if(twoWheels(car)||car.model==='izh'||Math.abs(car.speed)>.5||dist(d,car)>3.9) continue;
        const cs=Math.cos(car.heading),sn=Math.sin(car.heading),r=roofs[car.model]||roofs.lada;
        const dx=d.x-car.x,dz=d.z-car.z;
        const along=dx*sn-dz*cs-r[3],across=dx*cs+dz*sn;
        if(Math.abs(along)>r[1]-rad||Math.abs(across)>r[2]-rad) continue;
        if(!lineClear(s,w,p,d,car.id)) continue;
        d.h=r[0]+(car.shopRack?.149:0);
        if(!free()) continue;
        Object.assign(d,{roof:car.id,along,across,driftX:0,driftZ:0,lastSpeed:car.speed,lastHeading:car.heading});
        carPosition(d,car,along+r[3],d.h);
        return true;
      }
      const top=topAt(w,d.x,d.z,-rad);
      if(top) {
        d.h=top;
        if(free()&&lineClear(s,w,p,d)) { d.rest=true; return true; }
      } else if(n<=1.1 && free() && FleetRules.walkable(s,w,d.x,d.z) && lineClear(s,w,p,d)) {
        ground={x:d.x,z:d.z};
      }
    }
    if(!ground) return false;
    Object.assign(d,ground,{h:0,rest:true});
    return true;
  }
  // Loose objects use the ground and vehicle collision layers. Keep this
  // check on the host so a late network command cannot drop an object
  // through the upper floor or collect one from below the pool.
  function groundRestriction(s) {
    const p=s.player;
    if(p.pit)return 'Сначала поднимитесь из ямы.';
    if(p.flat||p.bus||p.onLake||p.leisure||p.perch)return 'Сначала вернитесь на землю.';
    if(p.transit) return 'Дождитесь конца перехода.';
    if(p.upstairs) return 'Сначала спуститесь во двор.';
    if(p.swimming) return 'Сначала выберитесь из бассейна.';
    if(p.boat) return 'Сначала выйдите на берег.';
    if(p.riding||s.social?.follow) return 'Сначала слезьте с плеч друга.';
    return '';
  }
  function release(s,w,obj,placing,shelf) {
    const reason=groundRestriction(s);
    if(reason) return fail(reason);
    if(s.drops.length>=maxDrops) return fail('Слишком много вещей на земле. Поднимите одну.');
    const p=s.player;
    const d={...obj,id:obj.uid,x:p.x,z:p.z,h:1.28,vx:0,vz:0,vh:0,heading:p.heading,roof:'',rest:false};
    const c=s.vehicles.find(car=>car.id===s.drive.id);
    if(shelf&&(!c||s.drive.seat==='boot'))return fail('Сядьте на переднее сиденье.');
    if(c) {
      const [seatX,driverY,seat,,windowY,width]=cabins[c.model]||cabins.lada;
      if(twoWheels(c)&&placing)return fail('Здесь нет пассажирского места.');
      if(['rod','planks','shovel'].includes(obj.item)||(!placing&&obj.item==='beer_crate'))return fail('Габаритную вещь лучше убрать в багажник.');
      if(shelf){
        const drink=!!Life.items[obj.item].alcohol||obj.item==='water'||obj.item==='tarkhun';
        if(shelf==='cup'&&!drink)return fail('Подстаканник подходит для бутылки.');
        if(shelf==='dash'&&!['lamp','cigarettes','lighter','cigarette','camera','speaker'].includes(obj.item))
          return fail('На полке поместится мелочь, например зажигалка.');
        if(s.drops.some(other=>other.cabin===c.id&&other.shelf===shelf))return fail('Место уже занято.');
        mount(d,c,shelf);
      }else if(placing) {
        // A flatbed's rear wall lies just behind the seats. Do not mount
        // a second row of bottles in mid-air above the load platform.
        const singleRow=['gazelle','zil130','kamaz','izh'].includes(c.model);
        const places=singleRow?(obj.item==='beer_crate'?[]:[0]):obj.item==='beer_crate'?[1,2]:[0,1,2];
        const place=places.find(n=>!s.drops.some(other=>other.cabin===c.id&&!other.shelf&&(other.place||0)===n));
        if(place===undefined) return fail('На сиденьях нет места.');
        Object.assign(d,{cabin:c.id,place,along:seatX+.08-(place?.82:0),across:place===2?driverY:-driverY,
          rollDegrees:0,driftX:0,driftZ:0,lastSpeed:c.speed,lastHeading:c.heading});
        carPosition(d,c,d.along,seat);
      } else {
        if(!twoWheels(c)&&c.model!=='izh'&&!c.windows) return fail('Сначала опустите стекло.');
        const side=Math.sign(driverY)*(s.drive.seat==='passenger'?-1:1);
        d.across=side*(twoWheels(c)?.6:width+.22);
        carPosition(d,c,seatX,windowY);
        if(!lineClear(s,w,c,d,c.id)) return fail('Окно перекрыто.');
        const u=Math.sin(c.heading),v=Math.cos(c.heading);
        d.vx=u*c.speed+v*side*4;
        d.vz=-v*c.speed+u*side*4;
        d.vh=1.1;
      }
    } else if(placing) {
      if(!place(s,w,d)) return fail('Здесь нет свободного места.');
    } else {
      const speed=obj.item==='beer_crate'?3:5;
      d.vx=Math.sin(p.heading)*speed; d.vz=-Math.cos(p.heading)*speed; d.vh=2;
    }
    delete d.shortcut;
    s.drops.push(d); remove(s,obj); gesture(s,placing?'place':'toss',.4);
    return ok((d.cabin?'В салоне — ':placing?'Поставлено: ':'Брошено: ')+title(d.item));
  }
  function pickup(s,w,id) {
    const reason=groundRestriction(s);
    if(reason) return fail(reason);
    const i=s.drops.findIndex(d=>d.id===id),d=s.drops[i];
    if(d?.cabin) {
      if(s.drive.id!==d.cabin) return fail('Заберите вещь из салона.');
    } else if(!d||s.drive.id||dist(s.player,d)>3||!lineClear(s,w,s.player,d,d.roof||d.leaving))
      return fail('Подойдите ближе.');
    if(s.inventory[d.item]>=99) return fail('В карманах нет места.');
    const obj=instance(s,d.item,d);
    s.drops.splice(i,1); putInBag(s,obj); select(s,obj);
    return ok('Взято: '+title(obj.item));
  }
  function fall(s,w,d,dt) {
    const r=radius(d.item);
    const parts=clamp(Math.ceil(Math.hypot(d.vx,d.vz)*dt/.09),1,24);
    const step=dt/parts;
    for(let i=0;i<parts;i++) {
      d.vh-=9.81*step;
      const x=d.x+d.vx*step,z=d.z+d.vz*step;
      const hi=Math.max(0,d.h+.01);
      if(FleetRules.clear(s,w,x,z,r,d.leaving,hi)) { d.x=x; d.z=z; }
      else {
        if(FleetRules.clear(s,w,x,d.z,r,d.leaving,hi)) d.x=x; else d.vx*=-.23;
        if(FleetRules.clear(s,w,d.x,z,r,d.leaving,hi)) d.z=z; else d.vz*=-.23;
      }
      if(d.leaving && FleetRules.clear(s,w,d.x,d.z,r,null,hi)) delete d.leaving;
      d.h+=d.vh*step;
      const floor=topAt(w,d.x,d.z);
      if(d.h>floor) continue;
      d.h=floor;
      if(Math.hypot(d.vx,d.vz,d.vh)>11&&Life.items[d.item]?.alcohol&&d.item!=='beer_crate'){
        s.shatter={x:d.x,z:d.z,h:floor,time:s.elapsed};d.broken=true;return;
      }
      if(Math.abs(d.vh)<.8) {
        d.vx=d.vz=d.vh=0; d.rest=true; return;
      }
      d.vh*=-.22; d.vx*=.38; d.vz*=.38;
    }
  }
  function tickPlayer(s,w,dt) {
    tickSmoke(s,dt);
    const hand=s.hand;
    if(hand.shaken)hand.shaken=Math.max(0,hand.shaken-.03*dt);
    if(hand.foamUntil<s.elapsed)delete hand.foamUntil;
    if(s.bath?.wet>0&&s.smoke.fabric)delete s.smoke.fabric;
    if(s.season==='winter'&&hand.left&&['okhota','garage_lemon','baltika9','water','tarkhun'].includes(s.held)){
      if(!s.bath.inside&&!s.drive.id&&!s.player.flat)hand.chilled=true;
      else if(hand.chilled){hand.dewUntil=s.elapsed+30;delete hand.chilled;}
    }
    if(s.gesture.kind && s.elapsed-s.gesture.start>=s.gesture.duration) gesture(s,'',0);
  }
  // Loose luggage has a few centimetres of travel inside the boot. Integrate
  // impulses in the chassis frame, then let dry friction hold the new position.
  const loading=new WeakMap();
  function luggage(c,dt){
    if(!c.cargo.length){loading.delete(c);c.cargoX=c.cargoY=0;return;}
    let v=loading.get(c);
    if(!v){loading.set(c,{x:0,y:0,s:c.speed,h:c.heading,l:c.slip});c.cargoX=c.cargoY=0;return;}
    const turn=c.heading-v.h;
    v.x+=v.s-c.speed;
    v.y+=v.l-c.slip-c.speed*Math.sin(turn);
    const impulse=Math.abs(v.s-c.speed)+Math.abs(v.l-c.slip-c.speed*Math.sin(turn));
    if(c.cargoData&&impulse>dt*4.5)for(const obj of c.cargoData)
      if(!obj.open&&['okhota','garage_lemon','baltika9','beer_crate'].includes(obj.item))
        obj.shaken=Math.min(1,(obj.shaken||0)+.08*(impulse-4.5*dt));
    v.s=c.speed;v.h=c.heading;v.l=c.slip;
    const friction=Math.max(0,1-4.2*dt/Math.max(.001,Math.hypot(v.x,v.y)));
    v.x*=friction;v.y*=friction;
    const x=c.cargoX+v.x*dt,y=c.cargoY+v.y*dt;
    c.cargoX=clamp(x,-.055,.055);c.cargoY=clamp(y,-.073,.073);
    if(x!==c.cargoX)v.x*=-.19;
    if(y!==c.cargoY)v.y*=-.19;
  }
  function drops(s,w,dt) {
    for(const c of s.vehicles)if(c.cargo?.length||loading.has(c))luggage(c,dt);
    tickPlayer(s,w,dt);
    for(const d of s.drops) {
      if(d.rest) continue;
      if(d.roof||d.cabin) {
        const car=s.vehicles.find(c=>c.id===d.roof||c.id===d.cabin);
        if(car) { slide(d,car,dt); continue; }
        d.roof=''; delete d.cabin;
      }
      fall(s,w,d,dt);
    }
    if(s.shatter){
      for(let j=s.drops.length-1;j>=0;--j)if(s.drops[j].broken)s.drops.splice(j,1);
      if(s.elapsed-s.shatter.time>9)delete s.shatter;
    }
  }

  function item(s,w,command,id='',others=[]) {
    if(s.status!=='playing') return fail('Игра завершена.');
    if(command==='toggle-smoke') return smokeAction(s,command);
    if(s.tennis?.active) return fail('Сначала завершите партию.');
    if(command==='craft') return craft(s,id);
    if(command==='pickup') return pickup(s,w,id);
    if(command==='stash') { select(s,null); return ok('Руки свободны.'); }
    if(command==='pocket'||command==='pack') {
      const path=String(id).split('/');
      let obj;
      if(path.length>1){
        const fromCabin=path[0]==='cabin';
        if(fromCabin&&path.length!==2)return fail('Не удалось найти вещь в салоне.');
        const result=fromCabin?pickup(s,w,path[1]):item(s,w,'take',id);
        if(!result.ok)return result;
        obj=s.hand;
      }else obj=s.bag.find(o=>o.uid===id);
      if(!obj)return fail('Предмета уже нет в рюкзаке.');
      obj.pocket=command==='pocket';
      if(s.hand.uid===obj.uid)select(s,null);
      return ok((obj.pocket?'В кармане · ':'В рюкзаке · ')+title(obj.item));
    }
    if(['puff','ash','stub'].includes(command)) return smokeAction(s,command);
    if(command==='take'||command==='put') {
      const [carId,key,index,...tail]=String(id).split('/');
      if(!Object.hasOwn(capacity,key)||tail.length||index==='') return fail('Хранилище не найдено.');
      if(command==='take'&&!index) return fail('Выберите вещь.');
      if(command==='put'&&!index&&!s.held) return fail('Возьмите вещь в руку.');
      return FleetRules.action(s,w,carId,key,command==='take'?index:index?{put:index}:undefined);
    }
    if(command==='unbind'){
      if(!/^[1-5]$/.test(String(id)))return fail('Выберите слот 1–5.');
      const slot=Number(id)-1;
      for(const obj of s.bag)if(obj.item===s.quick[slot])delete obj.shortcut;
      s.quick[slot]='';
      return ok('Слот '+id+' свободен.');
    }
    if(command==='slot'||command==='bind') {
      const [key,uid,...tail]=String(id).split('/');
      if(!/^[1-5]$/.test(key)||tail.length||(command==='slot'&&uid!==undefined)) return fail('Выберите слот 1–5.');
      const slot=Number(key)-1;
      if(command==='bind') {
        // Dragging a specific bottle onto a slot must not equip it or replace
        // another half-full bottle of the same kind after loading.
        const obj=s.bag.find(o=>o.uid===(uid??s.hand.uid));
        if(!obj) return fail('Выберите предмет в карманах.');
        for(const other of s.bag) if(other.item===obj.item) delete other.shortcut;
        const old=s.quick.indexOf(obj.item);
        if(old!==-1) s.quick[old]=s.quick[slot];
        s.quick[slot]=obj.item;
        obj.shortcut=true;
        return ok('Слот '+key+': '+title(obj.item));
      }
      id=s.quick[slot];
      if(!id) return fail('Слот свободен.');
      id=s.bag.find(o=>o.item===id && o.shortcut && o.left>0)?.uid || id;
      command='hold';
    }
    if(!['hold','use','single','place','drop','place-cup','place-dash'].includes(command)) return fail('Действие недоступно.');
    if(command==='use'&&!id&&!s.held&&s.smoke.lit) return smokeAction(s,'puff');
    const key=id||s.hand.uid;
    const obj=s.bag.find(o=>o.uid===key)||s.bag.find(o=>o.item===key && o.left>0)||s.bag.find(o=>o.item===key);
    if(!obj) return fail('Сначала возьмите предмет в руку.');
    if(command==='place-cup'||command==='place-dash')return release(s,w,obj,true,command.slice(6));
    if(command==='drop'||command==='place') return release(s,w,obj,command==='place');
    select(s,obj);
    if(command==='hold') return ok('В руке: '+title(obj.item));
    if(obj.item==='folding_grill'&&command==='use'){
      if(s.player.tube||s.player.spa||s.player.flat)return fail('Нужна свободная поляна.');
      const result=Leisure.interact(s,w,'le-camp',others);
      if(result.ok){wear(obj);select(s,null);}
      return result;
    }
    return use(s,obj,command==='single',false,w);
  }
  function reclaim(s,original){
    if(!known(original.item)||s.inventory[original.item]>=99||s.bag.some(o=>o.uid===original.uid))return false;
    const obj=instance(s,original.item,original);
    putInBag(s,obj);select(s,obj);return true;
  }
  function lightFrom(s){
    const obj=s.bag.find(o=>o.uid===s.hand.uid);
    return obj&&['cigarette','cigarettes'].includes(obj.item)&&!s.smoke.lit?use(s,obj,false,true):fail('Возьмите сигарету.');
  }
  globalThis.Things={lightFrom,items,get recipes(){return allRecipes();},prepare,item,add,consume,reclaim,drops,tickPlayer,storage,give,wear};
})();
