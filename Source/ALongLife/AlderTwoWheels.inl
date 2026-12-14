#include "AlderSnowTractor.inl"
#include "AlderQuad.inl"
// Inside ImportVehicle. All moving parts have independent origins in UE cm.
if(Site.Sub==TEXT("bike")||Site.Sub==TEXT("moped")){
    const bool Pedals=Site.Sub==TEXT("bike");
    const double R=Pedals?.345:.304,FrontWheel=Pedals?.55:.645;
    const auto Paint=Ink(Pedals?0x365C72:0xA34129),Ivory=Ink(0xD6CEAC);
    FBatch Frame,Handle;
    const FVector Saddle(0,.14,.77),Fork(0,-.42,.85),Crank(0,-.08,.32);
    Frame.Rod(Zinc,Saddle,Crank,.022,.021,9,Paint);
    Frame.Rod(Zinc,Crank,Fork,.023,.024,9,Paint);
    Frame.Rod(Zinc,Saddle,Fork,.018,.019,9,Paint);
    Frame.Rod(Zinc,Fork,{0,-.42,1.08},.022,.018,8,Steel);
    Frame.Blob(Canvas,Saddle+FVector(0,Pedals?.015:.09,.035),{.129,Pedals?.135:.31,.062},Tyre,14,7,.01);
    Frame.Blob(Canvas,Saddle+FVector(0,-.103,.026),{.06,.144,.045},Trim,12,6,.01);
    for(double Side:{-1.,1.}){
        const double X=Side*(Pedals?.053:.083);
        const FVector Rear(X,FrontWheel,R);
        Frame.Rod(Zinc,Rear,Saddle,.013,.013,6,Paint);
        Frame.Rod(Zinc,Rear,Crank,.015,.015,6,Paint);
        Frame.Rod(Zinc,Rear,{X,FrontWheel,.766},.008,.009,6,Steel);
        Frame.Rod(Zinc,{X,-FrontWheel,R},{X,-.42,.873},.021,.018,7,Steel);
        Frame.Rod(Rust,{X,-FrontWheel,R},{X,-FrontWheel+.063,R+.154},.025,.025,7,Trim);
        Frame.Rod(Zinc,{X,.32,.766},{X,.739,.766},.012,.011,7,Steel);
        Handle.Rod(Zinc,{0,0,0},{.231*Side,-.06,-.018},.017,.014,7,Steel);
        Handle.Rod(Rust,{.21*Side,-.06,-.018},{.358*Side,.017,0},.023,.022,10,Trim);
        Handle.Rod(Zinc,{.21*Side,-.06,-.018},{.315*Side,-.071,.009},.005,.004,6,Steel);
        if(!Pedals){
            Handle.Rod(Zinc,{.21*Side,-.048,-.018},{.321*Side,-.04,.175},.005,.005,7,Steel);
            Handle.Rod(Rust,{.321*Side,-.04,.175},{.321*Side,-.01,.175},.059,.063,10,Trim);
            Handle.Rod(Glass,{.321*Side,-.01,.175},{.321*Side,-.005,.175},.054,.054,10,Ink(0x92ACB8));
        }
    }
    for(int I=0;I<5;I++)Frame.Rod(Zinc,{-.079,.42+.074*I,.766},{.079,.42+.074*I,.766},.008,.008,6,Steel);
    Frame.Box(Glass,{0,.752,.736},{.122,.04,.054},Ink(0xB02213));
    for(double Side:{-1.,1.}){
        FBatch Wheel;
        const double Width=Pedals?.024:.053;
        auto Rim=[&](int I,double Scale){const double A=PI*I/16.;return FVector(0,R*Scale*FMath::Cos(A),R*Scale*FMath::Sin(A));};
        // A genuine open, spoked wheel. Avoid drawing an opaque tyre disc.
        for(int I=0;I<32;I++){
            const double Band=1.-Width/R;
            Wheel.Rod(Rust,Rim(I,Band),Rim(I+1,Band),Width,Width,7,Tyre);
            Wheel.Rod(Zinc,Rim(I,Band*Band),Rim(I+1,Band*Band),.012,.012,5,Steel);
            if(I%2==0){
                const double X=(I%4==0?1.:-1.)*.026;
                Wheel.Rod(Zinc,{X,0,0},Rim(I,Band*Band),.0035,.0035,4,Steel);
            }
            if(I>2&&I<=13){
                const auto Offset=FVector(0,Side*FrontWheel,R);
                Frame.Rod(Zinc,Offset+Rim(I,1.135),Offset+Rim(I+1,1.135),Width*.89,Width*.89,6,Pedals?Ivory:Paint);
            }
        }
        Wheel.Rod(Zinc,{-.073,0,0},{.073,0,0},.041,.041,10,Steel);
        PartAt(Side<0.?TEXT("wheel_fb"):TEXT("wheel_rb"),Wheel,{-Side*FrontWheel*100.,0.,R*100.});
    }
    Frame.Rod(Zinc,{.064,.52,.345},{.064,-.09,.421},.006,.006,5,Trim);
    Frame.Rod(Zinc,{.064,.53,.311},{.064,-.09,.225},.006,.006,5,Trim);
    Frame.Rod(Rust,{0,-.45,.956},{0,-.553,.956},.069,.091,14,Trim);
    Frame.Rod(Glass,{0,-.55,.956},{0,-.564,.956},.086,.081,14,Ink(0xF5DFB6));
    if(Pedals){
        Frame.Rod(Zinc,{.061,-.08,.32},{.073,-.08,.32},.096,.096,14,Steel);
        for(double Side:{-1.,1.}){
            FBatch Pedal;
            Pedal.Box(Rust,{0,0,0},{.102,.062,.025},Tyre);
            Pedal.Box(Glass,{0,.033,0},{.07,.007,.015},Ink(0xC78126));
            PartAt(Side<0.?TEXT("left_crank"):TEXT("right_crank"),Pedal,{8,Side*14.,32});
            FBatch Arm;
            Arm.Rod(Zinc,{0,0,0},{0,-Side*.15,0},.014,.011,7,Steel);
            PartAt(Side<0.?TEXT("left_arm"):TEXT("right_arm"),Arm,{8,Side*9.,32});
        }
    }else{
        Frame.Blob(Zinc,{0,-.186,.735},{.166,.218,.14},Paint,16,8,.01);
        Frame.Rod(Zinc,{0,-.19,.87},{0,-.19,.887},.04,.04,10,Steel);
        Frame.Blob(Zinc,{0,-.073,.416},{.123,.173,.11},Steel,11,6,.01);
        for(int I=0;I<6;I++)Frame.Box(Rust,{0,-.13,.495+I*.023},{.186,.142,.014},Trim);
        Frame.Rod(Zinc,{-.2,-.08,.32},{.2,-.08,.32},.018,.018,8,Steel);
        Frame.Rod(Zinc,{.11,-.129,.415},{.162,.71,.297},.021,.042,10,Steel);
        Frame.Rod(Rust,{.162,.70,.297},{.162,.82,.29},.034,.035,10,Trim);
        Frame.Box(Glass,{0,-.465,1.121},{.131,.061,.084},Ink(0x323834));
    }
    PartAt(TEXT("body"),Frame,FVector::ZeroVector);
    PartAt(TEXT("handlebar"),Handle,D.Hub);
    auto* Light=Make<USpotLightComponent>(Rig.Root);
    Light->SetRelativeLocation({58.,0.,95.});Light->SetRelativeRotation(FRotator(-6.,0.,0.));
    Light->SetAttenuationRadius(Pedals?1450:3600);Light->SetIntensityUnits(ELightUnits::Candelas);
    Light->SetIntensity(Pedals?230.f:1800.f);Light->SetInnerConeAngle(12);Light->SetOuterConeAngle(31);
    Light->SetCastShadows(false);Light->SetVisibility(false);Rig.Lamps.Add(Light);
    Rigs.Add(Site.Id,MoveTemp(Rig));return true;
}
if(Site.Sub==TEXT("camper")){
    FBatch Shell,Wheel,Lid;
    const auto Ivory=Ink(0xE2DDC4),Sea=Ink(0x417F87),Light=Ink(0xA6BCBF);
    // Rounded caravan over a single live axle with an A-frame drawbar.
    const FVector2D Edge[]={{-1.42,.51},{-1.42,1.82},{-1.29,2.21},{-1.09,2.40},{-.8,2.46},{1.59,2.46},
        {1.86,2.38},{2.04,2.19},{2.09,1.97},{2.09,.51}};
    for(int I=0;I<10;I++){
        const auto A=Edge[I],B=Edge[(I+1)%10];
        Shell.Quad(Zinc,{-1.,A.X,A.Y},{1.,A.X,A.Y},{1.,B.X,B.Y},{-1.,B.X,B.Y},
            {0.,A.Y-B.Y,B.X-A.X},Ivory);
        for(double Side:{-1.,1.}){
            const FVector Here(Side,A.X,A.Y),There(Side,B.X,B.Y);
            Shell.Face(Zinc,Here,There,{Side,.3,1.42},{Side,0,0},Ivory);
            Shell.Rod(Zinc,Here,There,.021,.021,7,Steel);
        }
    }
    for(double Side:{-1.,1.}){
        Shell.Rod(Zinc,{Side*.82,-1.34,.5},{0,-2.083,.42},.053,.052,6,Steel);
        Shell.Box(Zinc,{Side*1.012,.33,1.06},{.022,3.44,.175},Sea);
        Shell.Box(Zinc,{Side*1.013,.33,.911},{.023,3.44,.054},Sea);
        Shell.Box(Rust,{Side*1.024,-.42,1.65},{.042,1.32,.56},Trim);
        Shell.Box(Glass,{Side*1.05,-.42,1.65},{.025,1.24,.49},Ink(0x405962));
        for(int J=0;J<6;J++)Shell.Box(Canvas,{Side*1.065,-.95+J*.061,1.65},{.017,.037,.47},Light);
        Shell.Box(Zinc,{Side*1.062,-.415,1.65},{.019,.044,.49},Steel);
        Shell.Box(Rust,{Side*1.017,1.34,1.37},{.022,.796,1.57},Trim);
        Shell.Box(Zinc,{Side*1.033,1.34,1.37},{.022,.748,1.52},Ivory);
        Shell.Box(Glass,{Side*1.047,1.34,1.822},{.019,.51,.37},Ink(0x405962));
        Shell.Box(Zinc,{Side*1.056,1.075,1.277},{.025,.032,.15},Steel);
        Shell.Box(Glass,{Side*.836,2.11,.74},{.23,.047,.124},Ink(0xAC3028));
        Wheel.Rod(Rust,{Side*.823,0,0},{Side*1.055,0,0},.301,.301,18,Tyre);
        Wheel.Rod(Zinc,{Side*1.055,0,0},{Side*1.069,0,0},.194,.194,16,Steel);
        Wheel.Rod(Rust,{Side*1.069,0,0},{Side*1.077,0,0},.085,.085,12,Trim);
    }
    Shell.Box(Zinc,{0,.12,2.49},{.69,.55,.084},Sea);
    Shell.Box(Rust,{0,2.111,1.68},{1.64,.041,.59},Trim);
    Shell.Box(Glass,{0,2.141,1.68},{1.58,.025,.52},Ink(0x405962));
    Shell.Box(Rust,{0,2.114,.919},{1.30,.034,.762},Tyre);
    Lid.Box(Zinc,{0,0,-.377},{1.321,.042,.753},Ivory);
    Lid.Box(Zinc,{0,.032,-.655},{.218,.039,.037},Steel);
    PartAt(TEXT("body"),Shell,FVector::ZeroVector);
    PartAt(TEXT("trunk"),Lid,{-214.,0.,130.});
    PartAt(TEXT("wheel_rear"),Wheel,{-34.,0.,30.1});
    Rigs.Add(Site.Id,MoveTemp(Rig));return true;
}
