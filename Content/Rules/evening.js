// Device choices belong to a person. The host owns the album and the radio
// tuning of each car. No path, screenshot filename or peer pose crosses LAN.
(() => {
  'use strict';
  const waves=['Радио двора','Урал FM','Ночной тракт'];
  const channels=['15 · дальнобой','19 · город','27 · своя компания'];
  const bands=[15,19,27];
  const tones=['Классика','Капля','Рифф','Тихо'];
  const ok=message=>({ok:true,message}),fail=message=>({ok:false,message});
  const validPhoto=t=>typeof t==='string'&&t.length===960&&/^[0-9A-Za-z_-]+$/.test(t);
  const event=(s,text)=>{s.events.push(text);if(s.events.length>12)s.events.shift();};
  function init(s,old){
    s.pager={band:0,tone:0,log:[],ring:0,unread:0,revision:0};
    if(old?.pager){
      const o=old.pager;
      if(channels[o.band]&&Number.isInteger(o.band))s.pager.band=o.band;
      if(tones[o.tone]&&Number.isInteger(o.tone))s.pager.tone=o.tone;
    }
    const a=old?.album;
    const shots=Array.isArray(a?.shots)?a.shots.filter(v=>v&&validPhoto(v.art)&&typeof v.author==='string'&&
      /^(host|p\d{1,8})$/.test(v.author)&&Number.isSafeInteger(v.day)&&Number.isSafeInteger(v.serial)).slice(-8):[];
    s.album={shots:shots.map(({art,author,day,serial})=>({art,author,day,serial})),counter:Math.max(0,...shots.map(v=>v.serial)),
      pins:Array.isArray(a?.pins)?a.pins.filter(id=>shots.some(v=>v.serial===id)).slice(-4):[]};
    for(const c of s.vehicles)if(!Number.isInteger(c.wave)||!waves[c.wave])c.wave=0;
  }
  function sameBand(a,b){return (a.pager?.band||0)===(b.pager?.band||0);}
  function action(s,w,key,others){
    const p=s.pager;
    const car=s.drive.id&&s.vehicles.find(c=>c.id===s.drive.id);
    if(key==='band'){
      p.band=(p.band+1)%channels.length;
      s.walkie=true;
      return ok('Рация · '+channels[p.band]);
    }
    if(key==='tone'){
      p.tone=(p.tone+1)%tones.length;p.ring++;
      return ok('Мелодия · '+tones[p.tone]);
    }
    if(key==='read'){p.unread=0;return ok('');}
    if(key==='wave'){
      if(!car)return fail('Сядьте в машину.');
      car.wave=((car.wave||0)+1)%waves.length;car.station=true;
      return ok(waves[car.wave]);
    }
    if(key.startsWith('pin-')){
      const serial=Number(key.slice(4)),book=s.album;
      if(!book.shots.some(v=>v.serial===serial))return fail('Карточка уже изъята из альбома.');
      if(s.drive.id||s.player.x< -111.86||s.player.x> -103.14||s.player.z<59.2||s.player.z>67.88)return fail('Зайдите в гараж № 17.');
      const i=book.pins.indexOf(serial);
      if(i>=0){book.pins.splice(i,1);return ok('Снимок снят со стены.');}
      if(book.pins.length>=4)return fail('На стене четыре снимка. Сначала снимите один.');
      book.pins.push(serial);return ok('На стене гаража · снимок № '+serial);
    }
    if(key.startsWith('mark-')){
      const pin=key.slice(5);
      const m=/^pin_(-?\d{1,4})_(-?\d{1,4})$/.exec(pin);
      if(!car||s.drive.seat!=='passenger'||!(m?Math.abs(Number(m[1]))<=1800&&Math.abs(Number(m[2]))<=1800:
          w.sites.some(v=>v.id===pin)))return fail('Поставьте метку на карте с места пассажира.');
      const q=others.find(o=>o.drive.id===car.id&&o.drive.seat==='driver');
      if(!q)return fail('В машине нет водителя.');
      q.pager.waypoint=pin;q.pager.from=s.player.id;
      event(q,'Штурман отметил путь · K — поставить маршрут');
      return ok('Метка отправлена водителю.');
    }
    if(key.startsWith('sms-')){
      const split=key.indexOf('|'),id=key.slice(4,split),text=key.slice(split+1).trim();
      const receiver=others.find(q=>q.player.id===id);
      if(split<5||!receiver||!text||text.length>112||/[\u0000-\u001f\u007f\u202a-\u202e\u2066-\u2069]/.test(text))
        return fail('Выберите друга и введите до 112 символов.');
      if(p.sent!=null&&s.elapsed-p.sent<.75)return fail('Подождите секунду.');
      p.sent=s.elapsed;
      const sms={from:s.player.id,to:id,body:text,hour:Math.floor(s.hour*60)};
      for(const q of [s,receiver]){
        q.pager.log.push(sms);q.pager.revision++;
        if(q.pager.log.length>12)q.pager.log.shift();
      }
      receiver.pager.ring++;receiver.pager.unread++;
      event(receiver,'SMS от '+s.player.id+' · K — прочитать');
      return ok('SMS доставлено.');
    }
    return fail('Телефон недоступен.');
  }
  function print(s,art,others){
    if(!validPhoto(art))return fail('Снимок не прочитан.');
    if(s.pager.printed!=null&&s.elapsed-s.pager.printed<1)return fail('Дождитесь следующего кадра.');
    s.pager.printed=s.elapsed;
    const a=s.album;
    // The four pins always stay on the wall even as the album rolls over.
    if(a.shots.length>=8)a.shots.splice(a.shots.findIndex(v=>!a.pins.includes(v.serial)),1);
    a.shots.push({art,author:s.player.id,day:s.day,serial:++a.counter});
    for(const q of others)event(q,'Новый снимок в общем альбоме · K');
    return ok('Снимок № '+a.counter+' · общий альбом');
  }
  function view(s,state,w){
    const p=s.pager;
    const car=s.drive.id&&s.vehicles.find(c=>c.id===s.drive.id);
    state.pager={...p,frequency:bands[p.band],channel:channels[p.band],melody:tones[p.tone],wave:car?waves[car.wave]:''};
    state.powerCut=['blizzard','storm'].includes(s.weather)&&(s.elapsed+11)%78>.31&&(s.elapsed+11)%78<4.2;
    if(car?.station){
      const accident=s.vehicles.find(c=>s.elapsed-c.lastImpact<7&&c.impactSpeed>7);
      if(accident){
        let near=null,closest=Infinity;
        for(const v of w.sites)if(v.kind==='landmark'){
          const d=(accident.x-v.x)**2+(accident.z-v.z)**2;
          if(d<closest){closest=d;near=v.name;}
        }
        state.bulletin='Сводка · ДТП'+(near?' у «'+near+'»':'')+' · '+accident.name;
        state.radioCue=12;state.alertAt=accident.lastImpact;
      }else if(car.wave)state.bulletin=s.elapsed%30<3?waves[car.wave]:'';
    }
  }
  globalThis.Evening={init,action,print,view,sameBand};
})();
