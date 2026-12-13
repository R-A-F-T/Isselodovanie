// Inside ImportVehicle. Control centres below agree with UseTarget. All
// physical switches face the seats, including on the right-hand-drive car.
{
    const FVector Stack(D.Hub.X+9.,0.,D.Hub.Z);
    const auto Ivory=Ink(0xEFE6CC),Red=Ink(0xCA351E),Back=Ink(0x171C1F),Amber=Ink(0xFFAB49);
    FBatch Console,Radio,Warning,Cooling,LampPanel,Switch,Hooks;
    Console.Box(Rust,{0,-.021,-.021},{.29,.047,.254},Trim);
    Console.Box(Rust,{0,.006,.014},{.263,.014,.078},Back);
    Console.Box(Rust,{0,.007,-.087},{.266,.016,.083},Back);
    Console.Box(Glass,{0,.014,.014},{.134,.009,.041},Ink(0x2C4539));
    for(double Side:{-1.,1.}){
        Console.Rod(Zinc,{Side*.099,.009,.013},{Side*.099,.031,.013},.025,.025,12,Steel);
        Console.Rod(Rust,{Side*.099,.031,.013},{Side*.099,.039,.013},.022,.022,12,Trim);
        Console.Box(Paper,{Side*.099,.04,.027},{.005,.004,.014},Ivory);
        for(int I=0;I<5;I++)
            Console.Box(Rust,{Side*.091,.004,.076+.008*I},{.078,.016,.004},Back);
    }
    // Red triangular hazard switch, fan dial, blue/red temperature arc.
    Console.Box(Rust,{0,.011,.09},{.065,.024,.044},Trim);
    for(double Side:{-1.,1.})
        Console.Rod(Oxide,{Side*.018,.027,.077},{0,.027,.107},.003,.003,5,Red);
    Console.Rod(Oxide,{-.018,.027,.077},{.018,.027,.077},.003,.003,5,Red);
    Warning.Face(Glass,{-.013,.03,.08},{.013,.03,.08},{0,.03,.102},{0,1,0},Ink(0xFF5029));
    Console.Rod(Rust,{0,.012,-.083},{0,.034,-.083},.03,.03,15,Steel);
    for(int I=0;I<11;I++){
        const double T=-1.52+.305*I;
        Console.Box(Canvas,{.036*FMath::Sin(T),.033,-.083+.036*FMath::Cos(T)},{.006,.005,.006},I<6?Ink(0x457FB8):Red);
        if(I%2==0){
            Console.Box(Zinc,{(I-5)*.021,.021,-.024},{.029,.015,.009},Trim);
            Radio.Box(Glass,{(I-5)*.01,.021,.012},{.011,.005,.008+.005*(I%4)},Amber);
        }
    }
    Cooling.Box(Paper,{0,.036,.014},{.005,.005,.021},Ivory);
    PartAt(TEXT("console"),Console,Stack);
    PartAt(TEXT("dial_light"),Radio,Stack);
    PartAt(TEXT("warning"),Warning,Stack);
    PartAt(TEXT("fan"),Cooling,Stack+FVector(0,0,-8.3));
    // Switch stalks sit either side of the wheel, clear of the grip arc.
    const double Inward=D.Hub.Y>0.?-1.:1.;
    for(double Side:{-1.,1.}){
        FBatch Stalk;
        Stalk.Rod(Rust,{0,0,0},{Side*.205,.017,.024},.011,.014,7,Trim);
        Stalk.Rod(Rust,{Side*.183,.017,.024},{Side*.239,.021,.031},.021,.021,8,Tyre);
        for(int J=0;J<3;J++)Stalk.Rod(Paper,{Side*(.202+.008*J),.017,.026},{Side*(.204+.008*J),.017,.026},.022,.022,8,Ivory);
        PartAt(Side==Inward?TEXT("blade_stalk"):TEXT("lamp_stalk"),Stalk,D.Hub+FVector(3,0,1));
    }
    FBatch Barrel;
    Barrel.Rod(Zinc,{0,-.02,0},{0,.009,0},.025,.025,11,Steel);
    Barrel.Rod(Rust,{0,.009,0},{0,.011,0},.017,.017,10,Back);
    Switch.Box(Zinc,{0,.021,0},{.013,.027,.005},Steel);
    Switch.Box(Rust,{0,.043,0},{.034,.028,.011},Trim);
    Switch.Rod(Zinc,{0,.057,0},{0,.056,-.037},.003,.003,6,Steel);
    Switch.Box(Canvas,{0,.055,-.045},{.016,.005,.031},Ink(0xA64A27));
    const FVector Ignition=D.Hub+FVector(5.,Inward*14.,-13.);
    PartAt(TEXT("barrel"),Barrel,Ignition);
    PartAt(TEXT("key"),Switch,Ignition);
    // Air freshener and a roof-mounted light. Use a short warm light range
    // because this world does not pay for per-interior shadow maps.
    const FVector Ceiling(D.Eye.X+29.,0.,D.Roof-6.);
    LampPanel.Box(Rust,{0,0,0},{.21,.097,.022},Trim);
    LampPanel.Box(Glass,{0,0,-.013},{.175,.081,.013},Ivory);
    PartAt(TEXT("dome"),LampPanel,Ceiling);
    auto* Bulb=Make<UPointLightComponent>(Rig.Root);
    Bulb->SetRelativeLocation(Ceiling-Lift(5.));Bulb->SetLightColor(Ink(0xFFCB85));
    Bulb->SetAttenuationRadius(154.f);Bulb->SetIntensityUnits(ELightUnits::Candelas);
    Bulb->SetIntensity(3.5f);Bulb->SetCastShadows(false);Bulb->SetVisibility(false);
    Rig.Parts.Add(TEXT("bulb"),Bulb);Rig.Pivots.Add(TEXT("bulb"),Ceiling-Lift(5.));
    const FVector Mount(D.WindBase-D.WindRake-8.,0.,D.Roof-12.);
    FBatch Mirror;
    Mirror.Box(Rust,{0,0,0},{.225,.032,.069},Tyre);
    Mirror.Box(Glass,{0,.019,0},{.211,.011,.055},Ink(0x779194));
    Mirror.Rod(Rust,{0,0,0},{0,-.075,.076},.014,.016,7,Trim);
    PartAt(TEXT("mirror"),Mirror,Mount);
    Hooks.Rod(Paper,{0,0,0},{0,0,-.069},.0015,.0015,4,Ivory);
    Hooks.Box(Board,{0,0,-.153},{.014,.007,.047},Ink(0x997055));
    for(int J=0;J<3;J++){
        const double Tier=-.108-.025*J,Wing=.027+.01*J;
        Hooks.Face(Canvas,{-Wing,.006,Tier},{Wing,.006,Tier},{0,.006,Tier+.049},{0,1,0},Ink(0x367052));
        Hooks.Face(Canvas,{-Wing,.006,Tier},{Wing,.006,Tier},{0,.006,Tier+.049},{0,-1,0},Ink(0x367052));
    }
    Hooks.Box(Paper,{0,.008,-.132},{.053,.004,.012},Ivory);
    PartAt(TEXT("fir"),Hooks,Mount);
    FBatch Blink,Fracture,Accent,Bar;
    for(double Side:{-1.,1.}){
        for(double End:{-1.,1.})Blink.Box(Glass,{Side*W*.884,End*(L+.052),Belt-.262},{.119,.043,.073},Amber);
        const double SideL=Side*(W+.008);
        // Accents stop at panel seams so an open door doesn't drag a painted
        // stripe through an empty opening. Fit colour to the roof panel instead.
        Accent.Box(Rust,{SideL,.04,.297},{.021,L*.72,.033},Trim);
    }
    PartAt(TEXT("flashers"),Blink,FVector::ZeroVector);
    PartAt(TEXT("sills"),Accent,FVector::ZeroVector);
    // Three crack branches run from a single impact on the passenger side.
    for(int Branch=0;Branch<5;Branch++){
        FVector A(.17*Inward,.018,.104);
        const double Direction=PI*(Branch*.34-.14);
        for(int J=1;J<=4;J++){
            const double Up=FMath::Max(.013,.104+.039*J*FMath::Sin(Direction));
            const FVector C(.17*Inward+.051*J*FMath::Cos(Direction)+.009*FMath::Sin(J*1.83),.016+Up*D.WindRake/(D.Roof-D.WindHeight),Up);
            Fracture.Rod(Glass,A,C,.0013,.0009,4,Ink(0xC6D9DF));
            A=C;
        }
    }
    PartAt(TEXT("cracks"),Fracture,{D.WindBase-4,0,D.WindHeight});
    Bar.Box(Rust,{0,0,0},{W*1.86,.075,.097},Trim);
    Bar.Box(Zinc,{0,-.039,.014},{W*1.63,.011,.023},Steel);
    PartAt(TEXT("bumper"),Bar,{D.HalfLength+3.,0.,37.});
    for(int J=1;J<=3;J++){
        FBatch Colour;
        const auto Tone=Ink(J==1?0xF5EFE1:J==2?0xBA321D:0x171C21);
        const double Start=-Front+D.WindRake*.01+.095,End=bSky?.795:bVan?L-.24:1.;
        for(double Side:{-1.,1.})
            Colour.Box(Zinc,{Side*.099,(Start+End)*.5,H+.009},{.152,End-Start,.011},Tone);
        PartAt(FString::Printf(TEXT("stripe_%d"),J),Colour,FVector::ZeroVector);
    }
    if(auto* Mist=VapourMaterial()){
        FBatch DarkGlass;
        for(double Side:{-1.,1.})DarkGlass.Box(Glass,{Side*(W-.077),-.05,(Belt+H)*.5},{.004,1.42,H-Belt-.117},Ink(0x09161E));
        PartAt(TEXT("tint"),DarkGlass,FVector::ZeroVector)->SetMaterial(Glass,Mist);
        // Three contiguous bands creep up the lower windscreen. The centre
        // remains readable and ventilating the cab removes each band in turn.
        for(int J=0;J<3;J++){
            FBatch Dew;
            const double Start=.018+.126*J,Top=Start+.128;
            auto Pane=[&](double X,double K){
                return FVector(X*W*.806,.054+K*D.WindRake*.01,K*(H-Belt));
            };
            Dew.Quad(Glass,Pane(-1,Start),Pane(1,Start),Pane(1,Top),Pane(-1,Top),{0,1,0},Ink(0xBCDBE3));
            PartAt(FString::Printf(TEXT("mist_%d"),J),Dew,{D.WindBase,0,D.WindHeight})->SetMaterial(Glass,Mist);
        }
    }
    for(int J=0;J<3;J++){
        FBatch Splash;
        for(int I=0;I<42;I++){
            const double A=FMath::Frac(.61803*(I+J*37)),U=FMath::Frac(.13562*(I+J*27));
            const double Side=I%2?1.:-1.;
            const double Y=(A-.5)*L*.80,Z=.29+.062*J+.104*U;
            const double Size=.011+.043*FMath::Frac(I*.275+J*.704);
            Splash.Blob(Soil,{Side*(W-.015),Y,Z},{.036,Size*1.74,Size},Ink(I%3?0x6B523D:0x80674C),5,4,.09);
        }
        PartAt(FString::Printf(TEXT("mud_%d"),J),Splash,FVector::ZeroVector);
    }
    for(const TCHAR* Axle:{TEXT("fl"),TEXT("fr"),TEXT("rl"),TEXT("rr")}){
        const FString Key=FString(TEXT("wheel_"))+Axle;
        if(!Rig.Pivots.Contains(Key))continue;
        const FVector Centre=Rig.Pivots.FindChecked(Key);
        const double Side=Centre.Y<0.?-1.:1.;
        FBatch Alloy;
        const double Outer=(W-FMath::Abs(Centre.Y)*.01+.063)*Side;
        for(int I=0;I<6;I++){
            const double T=PI*I/3.;
            Alloy.Rod(Zinc,{Outer,0,0},{Outer,.148*FMath::Sin(T),.148*FMath::Cos(T)},.032,.021,6,Steel);
        }
        Alloy.Rod(Zinc,{Outer,0,0},{Outer+Side*.019,0,0},.057,.059,10,Trim);
        PartAt(FString(TEXT("alloy_"))+Axle,Alloy,Centre);
    }
    FBatch Rope;
    Rope.Rod(Canvas,{0,0,0},{0,-1.,0},.014,.014,6,Amber);
    for(int I=0;I<10;I++)Rope.Rod(Canvas,{0,-.1*I,0},{0,-.1*I-.035,0},.015,.015,6,Trim);
    PartAt(TEXT("rope"),Rope,FVector::ZeroVector);
}
