// Cars available at the same desk as the first seven. A car has one
// persistent world identity. Collecting it moves that car, cargo and wear.
(() => {
  'use strict';
  //                                  body m, wheelbase/radius m, mass kg,
  //                                  max m/s, launch m/s², steering radians,
  //                                  rough road, roll, effective kW, drive.
  const stock=[
    ['vaz2106','ВАЗ-2106',           1.61,4.17,2.42,.287,1110,40,2.96,.565,.72,1.10, 38,'rwd'],
    ['vaz2105','ВАЗ-2105',           1.62,4.13,2.42,.287,1070,39,2.75,.565,.71,1.04, 34,'rwd'],
    ['oka','ВАЗ-1111 «Ока»',         1.42,3.20,2.18,.252, 725,33,2.70,.615,.72,1.19, 20,'fwd'],
    ['niva21213','ВАЗ-21213 Нива',   1.68,3.74,2.20,.344,1290,37,2.85,.585,.98,1.29, 46,'awd'],
    ['uaz469','УАЗ-469',             1.81,4.08,2.38,.384,1770,30,2.47,.530,.99,1.46, 49,'awd'],
    ['gaz24','ГАЗ-24 «Волга»',       1.80,4.74,2.80,.337,1510,40,2.78,.555,.79,1.36, 54,'rwd'],
    ['gazelle','ГАЗель 3302',        2.10,5.48,2.90,.342,1940,33,2.52,.535,.76,1.34, 67,'rwd'],
    ['zil130','ЗИЛ-130',             2.50,6.68,3.80,.492,4450,25,1.96,.510,.88,1.27, 85,'rwd'],
    ['kamaz','КамАЗ-4310',           2.50,7.40,4.00,.601,8590,24,1.83,.530,  1,1.32,115,'awd'],
    ['chaser','Toyota Chaser JZX100',1.75,4.72,2.73,.316,1550,60,6.01,.575,.62, .83,153,'rwd'],
    ['e39','BMW 540i E39',           1.80,4.78,2.83,.328,1720,65,5.94,.565,.65, .89,155,'rwd'],
    ['w140','Mercedes-Benz S600 W140',1.89,5.21,3.14,.344,2280,67,5.45,.565,.66,1.14,213,'rwd'],
    ['impreza','Subaru Impreza WRX', 1.74,4.41,2.53,.316,1440,60,6.68,.555,.83, .91,144,'awd'],
    ['audi100','Audi 100 C4',        1.78,4.79,2.69,.314,1420,53,4.45,.540,.68,1.05, 83,'fwd'],
    ['izh','ИЖ Планета-5 с коляской',1.65,2.22,1.45,.336, 339,27,3.83,.595,.70,1.32, 13,'rwd'],
    ['paz','ПАЗ-3205',               2.50,7.00,3.60,.469,5250,24,1.76,.555,.78,1.49, 74,'rwd']
  ];
  // Away from the main lanes. Banks and foliage use the same site registry.
  const parking=[
    [-143,62,2],[-139.5,62,2],[-119,61,2],[-334,-206,0],
    [295,-163,2],[313,-40,1],[186,-110,0],
    [-424,1004,3],[-413,1004,1],[1659,847,2],
    [186,-104,2],[1658,855,2],[401,83,0],[77,78,2],
    [14,63,2],[315,-32,2]
  ];
  const entries=[],models={};
  stock.forEach(([model,name,w,d,axles,wheel,mass,max,accel,turn,rough,lean,power,drive],index)=>{
    const [x,z,quarter]=parking[index];
    entries.push([model,name,x,z,quarter*Math.PI/2]);
    models[model]={w,d,axles,wheel,mass,max,accel,turn,rough,lean,power,drive};
  });
  globalThis.AutoPark={entries,models};
})();
