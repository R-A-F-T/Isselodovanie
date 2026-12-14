// Planeta with a steel sidecar. The chair is to the rider's right and its
// axle leads the rear axle. The front wheel, handlebars and lid are animated.
if(Site.Sub==TEXT("izh")){
    const auto Cherry=Ink(0x75392D),Ivory=Ink(0xD6C9A6),Bright=Ink(0xB8BDB9),Cover=Ink(0x3E3430);
    FBatch Frame,Lid,Bars,Beam,Brake;
    const double CX=DY,ChairX=-DY,R=.336;
    const FVector Saddle(CX,.144,.729),Neck(CX,-.475,.871),Base(CX,-.049,.264);
    Frame.Rod(Zinc,Saddle,Neck,.036,.035,8,Cherry);
    Frame.Rod(Zinc,Neck,Base,.033,.039,8,Cherry);
    Frame.Rod(Zinc,Base,Saddle,.033,.036,8,Cherry);
    Frame.Rod(Zinc,Neck,{CX,-.37,1.095},.036,.025,8,Steel);
    Frame.Rod(Zinc,{CX,-.08,.41},{CX+.629,-.086,.352},.035,.035,8,Trim);
    Frame.Rod(Zinc,{CX,.425,.343},{CX+.679,.484,.359},.034,.034,8,Trim);
    Frame.Rod(Zinc,{CX,-.335,.732},{CX+.606,-.431,.369},.02,.024,7,Steel);
    Frame.Rod(Zinc,{CX,.406,.673},{CX+.544,.32,.346},.02,.024,7,Steel);
    // Stamped fuel tank, knee grips, pinstriping and screw cap.
    Frame.Blob(Zinc,{CX,-.245,.807},{.17,.23,.124},Cherry,16,10,.006);
    Frame.Rod(Zinc,{CX,-.245,.927},{CX,-.245,.955},.043,.042,12,Bright);
    Frame.Box(Canvas,{CX,.328,.752},{.286,.625,.102},Tyre);
    Frame.Blob(Canvas,{CX,.132,.784},{.157,.208,.056},Cover,14,7,.01);
    Frame.Blob(Canvas,{CX,.509,.793},{.169,.234,.067},Cover,14,7,.01);
    for(int Stitch=0;Stitch<9;Stitch++)
        Frame.Box(Canvas,{CX,.029+.069*Stitch,.826},{.261,.009,.009},Trim);
    Frame.Blob(Zinc,{CX,-.09,.407},{.169,.175,.108},Steel,12,8,.008);
    Frame.Box(Rust,{CX,-.142,.562},{.14,.135,.18},Trim);
    for(int I=0;I<8;I++)Frame.Box(Zinc,{CX,-.14,.49+I*.021},{.178,.167,.012},I%2?Steel:Bright);
    Frame.Rod(Rust,{CX,-.14,.657},{CX,-.309,.738},.011,.011,5,Tyre);
    Frame.Rod(Zinc,{CX-.226,-.08,.383},{CX+.226,-.08,.383},.022,.022,6,Steel);
    for(double K:{-1.,1.}){
        const double X=CX+K*.085;
        Frame.Blob(Rust,{CX+K*.144,-.194,.8},{.023,.128,.071},Tyre,10,5,.008);
        Frame.Rod(Paper,{CX+K*.156,-.177,.837},{CX+K*.142,-.327,.847},.005,.005,5,Ivory);
        Frame.Rod(Zinc,{X,.735,R},{X,.105,.48},.024,.021,7,Cherry);
        Frame.Rod(Zinc,{X,.735,R},{X,.51,.737},.021,.021,7,Bright);
        Frame.Rod(Rust,{X,.71,R+.047},{X,.609,.55},.032,.032,9,Trim);
        for(int I=0;I<7;I++){
            const double T=I*.021;
            Frame.Rod(Zinc,{X-.036,.695-.56*T,.394+T},{X+.036,.695-.56*T,.405+T},.007,.007,6,Steel);
        }
        Bars.Rod(Zinc,{0,0,0},{.231*K,-.053,-.024},.018,.016,8,Steel);
        Bars.Rod(Rust,{.213*K,-.048,-.021},{.349*K,.038,.011},.025,.023,8,Tyre);
        Bars.Rod(Zinc,{.203*K,-.053,-.021},{.367*K,-.052,.008},.008,.007,6,Bright);
        Bars.Rod(Zinc,{.201*K,-.047,-.019},{.333*K,-.103,.199},.007,.008,6,Bright);
        Bars.Rod(Rust,{.334*K,-.115,.199},{.334*K,-.096,.199},.069,.072,16,Trim);
        Bars.Rod(Glass,{.334*K,-.096,.199},{.334*K,-.095,.199},.064,.064,16,Ink(0x879697));
        Bars.Rod(Zinc,{.086*K,-.355,-.764},{.086*K,-.025,-.13},.022,.021,10,Bright);
        Bars.Rod(Rust,{.086*K,-.308,-.668},{.086*K,-.201,-.461},.032,.029,9,Trim);
    }
    Frame.Rod(Zinc,{CX-.073,-.16,.52},{CX-.135,-.288,.314},.029,.025,8,Bright);
    Frame.Rod(Zinc,{CX-.135,-.288,.314},{CX-.166,.92,.306},.031,.057,12,Steel);
    Frame.Rod(Rust,{CX-.166,.919,.306},{CX-.166,.924,.306},.046,.044,12,Tyre);
    // Curved body of the sidecar. Leave a low sill next to the passenger.
    constexpr double Long[]={-.986,-.911,-.726,-.471,-.234,.065,.37,.693,.874};
    constexpr double Span[]={.046,.171,.249,.277,.281,.284,.28,.261,.219};
    constexpr double High[]={.445,.558,.652,.724,.678,.619,.73,.752,.647};
    for(int I=0;I<8;I++)for(double K:{-1.,1.}){
        auto Hull=[&](int J,double Fraction){
            return FVector(ChairX+K*Span[J]*(.795+.205*Fraction),Long[J],.314+Fraction*(High[J]-.314));
        };
        const auto A=Hull(I,1.),B=Hull(I+1,1.),LowerA=Hull(I,0.),Q=Hull(I+1,0.);
        Frame.Quad(Zinc,A,B,Q,LowerA,{K,0,0},Cherry);
        Frame.Quad(Canvas,A,B,Q,LowerA,{-K,0,0},Cover);
        Frame.Rod(Zinc,A,B,.015,.015,7,Steel);
        Frame.Rod(Paper,Hull(I,.685),Hull(I+1,.685),.007,.007,5,Ivory);
        if(I<3)Frame.Quad(Zinc,A,B,{ChairX,B.Y,B.Z+.029},{ChairX,A.Y,A.Z+.029},FVector::UpVector,Cherry);
    }
    Frame.Box(Rust,{ChairX,0,.313},{.434,1.638,.066},Trim);
    Frame.Box(Zinc,{ChairX,.861,.491},{.425,.028,.328},Cherry);
    Frame.Box(Zinc,{ChairX,-.962,.393},{.118,.059,.127},Cherry);
    Frame.Box(Canvas,{ChairX,.067,.507},{.471,.456,.146},Tyre);
    Frame.Box(Canvas,{ChairX,.301,.71},{.465,.09,.515},Cover);
    Frame.Box(Canvas,{ChairX,.28,.726},{.498,.021,.362},Trim);
    Frame.Rod(Zinc,{ChairX-.242,-.327,.785},{ChairX+.242,-.327,.785},.02,.02,8,Bright);
    for(double K:{-1.,1.})
        Frame.Rod(Zinc,{ChairX+K*.242,-.327,.785},{ChairX+K*.263,-.386,.704},.018,.018,8,Bright);
    Lid.Box(Zinc,{0,.26,.001},{.49,.524,.043},Cherry);
    for(double K:{-1.,1.})Lid.Rod(Zinc,{.166*K,.047,.028},{.166*K,.456,.028},.013,.013,6,Bright);
    for(int I=0;I<4;I++)Lid.Rod(Zinc,{-.166,.054+.127*I,.028},{.166,.054+.127*I,.028},.012,.012,6,Bright);
    Frame.Rod(Rust,{ChairX,.463,R},{.766,.463,R},.029,.029,8,Trim);
    for(int WheelIndex=0;WheelIndex<3;WheelIndex++){
        const double X=WheelIndex<2?CX:.753,Y=WheelIndex==0?-.725:WheelIndex==1?.725:.463;
        FBatch Wheel;
        auto Rim=[&](int J,double Radius){
            return FVector(0.,Radius*FMath::Cos(PI*J/16.),Radius*FMath::Sin(PI*J/16.));
        };
        for(int I=0;I<32;I++){
            Wheel.Rod(Rust,Rim(I,R-.058),Rim(I+1,R-.058),.058,.058,7,Tyre);
            Wheel.Rod(Zinc,Rim(I,.221),Rim(I+1,.221),.014,.014,5,Bright);
            Wheel.Rod(Zinc,{I%2==0?.035:-.035,0,0},Rim(I,.219),.003,.0025,4,Steel);
        }
        Wheel.Rod(Zinc,{-.052,0,0},{.052,0,0},.081,.081,14,Steel);
        Wheel.Rod(Rust,{-.064,0,0},{.064,0,0},.034,.034,12,Trim);
        auto Mudguard=[&](int J,double Side){
            const double Angle=(.12+.834*J/18.)*PI;
            return FVector(X+.079*Side,Y+.392*FMath::Cos(Angle),R+.392*FMath::Sin(Angle));
        };
        for(int I=0;I<18;I++){
            Frame.Quad(Zinc,Mudguard(I,-1),Mudguard(I,1),Mudguard(I+1,1),Mudguard(I+1,-1),FVector::UpVector,Cherry);
            Frame.Rod(Zinc,Mudguard(I,-1),Mudguard(I+1,-1),.01,.01,5,Steel);
        }
        PartAt(WheelIndex==0?TEXT("wheel_fl"):WheelIndex==1?TEXT("wheel_rl"):TEXT("wheel_rr"),Wheel,{-Y*100,X*100,R*100});
    }
    Bars.Rod(Rust,{0,-.075,-.115},{0,-.191,-.115},.101,.113,16,Trim);
    Bars.Rod(Glass,{0,-.19,-.115},{0,-.207,-.115},.103,.103,16,Ivory);
    Bars.Rod(Zinc,{0.,-.083,-.017},{0.,-.092,.038},.064,.063,14,Steel);
    Bars.Rod(Rust,{0.,-.092,.038},{0.,-.092,.04},.056,.056,14,Tyre);
    Beam.Rod(Glass,{0,-.208,-.115},{0,-.21,-.115},.098,.097,18,Ivory);
    for(double X:{CX,ChairX}){
        Frame.Box(Glass,{X,.922,.629},{.142,.05,.083},Ink(0x8B2F26));
        Brake.Box(Glass,{X,.95,.629},{.139,.009,.078},Ink(0xDB3826));
    }
    PartAt(TEXT("body"),Frame,FVector::ZeroVector);
    PartAt(TEXT("trunk"),Lid,{-34.,ChairX*100,74.});
    auto* Fork=PartAt(TEXT("handlebar"),Bars,D.Hub);
    auto* Bulb=Emit(Beam,Fork);
    Bulb->SetCastShadow(false);
    Rig.Parts.Add(TEXT("beam_l"),Bulb);
    Rig.Pivots.Add(TEXT("beam_l"),FVector::ZeroVector);
    if(auto* Lit=LampGlass(HeadGlow,FLinearColor(10.f,8.5f,6.45f,1.f)))Bulb->SetMaterial(Glass,Lit);
    PartAt(TEXT("brake_lamps"),Brake,FVector::ZeroVector);
    auto* Light=Make<USpotLightComponent>(Fork);
    Light->SetRelativeLocation({22.,0.,-11.5});Light->SetRelativeRotation(FRotator(-6.,0.,0.));
    Light->SetAttenuationRadius(4600);Light->SetIntensityUnits(ELightUnits::Candelas);
    Light->SetIntensity(2600.f);Light->SetInnerConeAngle(12);Light->SetOuterConeAngle(31);
    Light->SetCastShadows(false);Light->SetVisibility(false);Rig.Lamps.Add(Light);
    Rigs.Add(Site.Id,MoveTemp(Rig));return true;
}
