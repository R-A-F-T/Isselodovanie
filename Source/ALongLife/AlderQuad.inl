if(Site.Sub==TEXT("quad")){
    FBatch Frame,Handle;
    const auto Paint=Ink(0xC9562B),Rubber=Ink(0x121619);
    Frame.Box(Rust,{0,.02,.395},{.521,1.58,.22},Trim);
    Frame.Blob(Canvas,{0,.151,.788},{.222,.537,.109},Tyre,16,8,.012);
    Frame.Blob(Zinc,{0,-.261,.699},{.31,.476,.21},Paint,16,8,.015);
    Frame.Rod(Zinc,{0,-.27,.883},{0,-.27,.917},.066,.062,12,Steel);
    Frame.Rod(Zinc,{0,-.273,.611},{0,-.42,1.08},.045,.032,8,Steel);
    Frame.Box(Rust,{0,-.755,.539},{.568,.21,.312},Rubber);
    for(int Fin=0;Fin<7;Fin++)Frame.Box(Zinc,{0,-.869,.44+.034*Fin},{.49,.018,.012},Trim);
    for(double Side:{-1.,1.}){
        Frame.Box(Rust,{Side*.324,0,.32},{.29,.49,.063},Rubber);
        for(int K=-3;K<=3;K++)Frame.Box(Zinc,{Side*.348,.062*K,.36},{.226,.009,.017},Steel);
        Handle.Rod(Zinc,{0,0,0},{Side*.345,-.035,.037},.017,.014,7,Steel);
        Handle.Rod(Rust,{Side*.259,-.034,.036},{Side*.421,.041,.038},.026,.028,8,Rubber);
        Handle.Rod(Zinc,{Side*.289,-.034,.042},{Side*.382,-.092,.047},.006,.006,6,Steel);
        for(double Axle:{-1.,1.}){
            const double X=Side*.48,Y=.67*Axle;
            FBatch Wheel;
            Wheel.Rod(Rust,{-.119,0,0},{.119,0,0},.301,.301,22,Tyre);
            for(int N=0;N<21;N++){
                const double Angle=PI*2.*N/21.;
                auto Lug=[&](double Offset,double K){
                    return FVector(Offset,.303*FMath::Cos(Angle+K),.303*FMath::Sin(Angle+K));
                };
                for(double Sign:{-1.,1.})Wheel.Rod(Rust,Lug(0,.11),Lug(.119*Sign,-.06),.019,.025,4,Rubber);
            }
            Wheel.Rod(Zinc,{Side*.119,0,0},{Side*.124,0,0},.184,.176,14,Steel);
            Wheel.Rod(Rust,{Side*.124,0,0},{Side*.135,0,0},.094,.087,9,Trim);
            for(int I=0;I<5;I++){
                const double Phi=I*PI*.4;
                const FVector Bolt(Side*.136,.067*FMath::Cos(Phi),.067*FMath::Sin(Phi));
                Wheel.Rod(Zinc,Bolt,Bolt+FVector(.018*Side,0,0),.014,.016,6,Steel);
            }
            FString Id=Axle<0.?TEXT("wheel_f"):TEXT("wheel_r");Id+=(Side<0.?TEXT("l"):TEXT("r"));
            PartAt(Id,Wheel,{-100.*Y,100.*X,32.2});
            Frame.Rod(Zinc,{0,Y,.41},{X,Y,.322},.05,.034,7,Steel);
            Frame.Rod(Rust,{Side*.303,Y,.346},{Side*.218,Y,.671},.042,.059,8,Trim);
            for(int Segment=0;Segment<8;Segment++){
                auto Arch=[&](int K,double Width){
                    const double A=.37+K*.301;
                    return FVector(Side*Width,Y+.391*FMath::Cos(A),.322+.428*FMath::Sin(A));
                };
                Frame.Quad(Zinc,Arch(Segment,.194),Arch(Segment,.615),Arch(Segment+1,.615),Arch(Segment+1,.194),
                    {0.,0.,1.},Paint);
                Frame.Rod(Rust,Arch(Segment,.615),Arch(Segment+1,.615),.023,.024,6,Trim);
            }
            Frame.Rod(Rust,{Side*.43,Y-.21,.817},{Side*.43,Y+.21,.817},.019,.019,7,Trim);
            for(int I=-2;I<=2;I++)Frame.Rod(Rust,{0,Y+I*.09,.817},{Side*.43,Y+I*.09,.817},.015,.015,6,Trim);
        }
        Frame.Box(Glass,{Side*.31,.995,.633},{.156,.027,.064},Ink(0xC74224));
        Frame.Rod(Rust,{Side*.339,-.757,.637},{Side*.339,-.965,.637},.09,.098,12,Tyre);
        Frame.Rod(Glass,{Side*.339,-.966,.637},{Side*.339,-.979,.637},.083,.076,12,Ink(0xFFF1CB));
        auto* Light=Make<USpotLightComponent>(Rig.Root);
        Light->SetRelativeLocation({99.,Side*33.9,63.7});Light->SetRelativeRotation(FRotator(-4.,Side*3.,0.));
        Light->SetIntensityUnits(ELightUnits::Candelas);Light->SetIntensity(3800.f);
        Light->SetInnerConeAngle(12);Light->SetOuterConeAngle(29);Light->SetAttenuationRadius(4900.f);
        Light->SetCastShadows(false);Light->SetVisibility(false);Rig.Lamps.Add(Light);
    }
    PartAt(TEXT("body"),Frame,FVector::ZeroVector);
    PartAt(TEXT("handlebar"),Handle,D.Hub);
    Rigs.Add(Site.Id,MoveTemp(Rig));return true;
}
