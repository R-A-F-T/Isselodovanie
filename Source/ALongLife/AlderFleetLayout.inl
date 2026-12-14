// Centimetres. The showroom uses left-hand drive except the Mark II.
if(Model==TEXT("sled"))return {{-5,0,151},{42,0,108},147.,56.,86.,94.,16.,142.};
if(Model==TEXT("quad"))return {{-5,0,151},{42,0,108},104.5,62.,72.,97.,0.,151.};
if(Model==TEXT("vaz2109"))return {{17,-32.5,116},{62,-32.5,81},201.,82.5,80.,97.,56.,140.};
if(Model==TEXT("vaz2114"))return {{17,-32.5,116},{62,-32.5,81},206.,83.,82.,97.,58.,141.};
if(Model==TEXT("priora"))return {{17,-32.5,116},{62,-32.5,81},218.,84.,94.,94.,75.,143.};
if(Model==TEXT("volga"))return {{17,-32.5,116},{62,-32.5,81},244.,90.,104.,93.,34.,146.};
if(Model==TEXT("bmw"))return {{17,-32.5,116},{62,-32.5,81},236.,88.,91.,85.,65.,141.};
if(Model==TEXT("mark2"))return {{17,32.5,116},{62,32.5,81},238.,88.,110.,98.,89.,140.};
// The second collection uses the same metric dimensions as autos.js.
// A load deck has its own rear wall, floor and cargo datum.
if(Model==TEXT("vaz2106"))return {{15,-32.5,116},{60,-32.5,81},208.5,80.5,90.,91.,39.,145.};
if(Model==TEXT("vaz2105"))return {{14,-32.5,116},{59,-32.5,81},206.5,81.,89.,91.,39.,145.};
if(Model==TEXT("oka"))return {{11,-30.,115},{53,-30.,81},160.,71.,73.,91.,48.,143.};
if(Model==TEXT("niva21213"))return {{17,-35.,134},{62,-35.,102},187.,84.,94.,108.,48.,165.,false,true};
if(Model==TEXT("uaz469"))return {{14,-37.,154},{60,-37.,123},204.,90.5,80.,125.,16.,198.,false,true,false,53.,67.};
if(Model==TEXT("gaz24"))return {{12,-34.,119},{57,-34.,84},237.,90.,97.,91.,42.,149.};
if(Model==TEXT("chaser"))return {{17,32.5,115},{62,32.5,81},236.,87.5,104.,93.,79.,140.};
if(Model==TEXT("e39"))return {{17,-34.,117},{62,-34.,82},239.,90.,99.,93.,68.,144.};
if(Model==TEXT("w140"))return {{27,-36.,119},{72,-36.,84},260.5,94.5,109.,95.,65.,149.};
if(Model==TEXT("impreza"))return {{14,-33.,115},{59,-33.,80},220.5,87.,93.,91.,65.,141.};
if(Model==TEXT("audi100"))return {{15,-34.,116},{60,-34.,81},239.5,89.,97.,90.,63.,143.};
if(Model==TEXT("gazelle"))return {{126,-46.,169},{172,-46.,137},274.,105.,219.,137.,51.,212.,true,false,false,68.,94.,64.};
if(Model==TEXT("zil130"))return {{113,-46.,203},{159,-46.,172},334.,125.,187.,177.,21.,243.,true,false,false,102.,128.,42.};
if(Model==TEXT("kamaz"))return {{248,-54.,243},{294,-54.,210},370.,125.,353.,208.,18.,287.,true,false,false,142.,146.,158.};
if(Model==TEXT("paz"))return {{256,-55.,186},{302,-55.,154},350.,125.,338.,143.,19.,283.,true,false,false,85.,89.};
if(Model==TEXT("izh"))return {{-6.,-42.,148.},{37.,-42.,110.},111.,82.5,72.,94.,17.,148.};
