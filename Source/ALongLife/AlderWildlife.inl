// The same articulated rig supports several proportions. Body rings run
// from tail to chest. The jaw and ears follow the neck independently of gait.
FBeast FAlderScenery::MakeBeast(const FString& Kind){
    const bool Bear=Kind==TEXT("bear"),Boar=Kind==TEXT("boar"),Deer=Kind==TEXT("deer");
    const bool Dog=Kind==TEXT("dog"),Cat=Kind==TEXT("cat"),Wolf=Kind==TEXT("wolf");
    const bool Hare=Kind==TEXT("hare"),Rabbit=Hare||Kind==TEXT("rabbit");
    const bool Hoof=Deer||Boar;
    // Shoulder pivot, trunk half length, half width, depth radius.
    const double H=Bear?.81:Boar?.56:Deer?.94:Cat?.232:Rabbit?(Hare?.216:.143):Dog?.494:.652;
    const double L=Bear?.786:Boar?.595:Deer?.635:Cat?.225:Rabbit?(Hare?.201:.172):Dog?.414:.512;
    const double W=Bear?.412:Boar?.282:Deer?.239:Cat?.087:Rabbit?(Hare?.101:.089):Dog?.157:.194;
    const double D=Bear?.398:Boar?.304:Deer?.283:Cat?.090:Rabbit?(Hare?.117:.106):Dog?.181:.219;
    const auto Hide=Ink(Bear?0x594033:Boar?0x624E40:Deer?0xAB7041:Cat?0xBE7335:
        Wolf?0x888C8A:Dog?0xB67A47:Hare?0x947A5D:0xAAA9A0);
    const auto Saddle=Ink(Bear?0x362D26:Boar?0x352A27:Deer?0x7F4D34:Cat?0x8B4629:
        Wolf?0x485052:Dog?0x503B30:Hare?0x6C5B43:0x858580);
    const auto Cream=Ink(Bear?0x987861:Boar?0x786357:Deer?0xE5C79A:Wolf?0xD6CEBC:0xEADFC9);
    const auto Dark=Ink(0x282222),Black=Ink(0x161715),White=Ink(0xF5F0E2);
    FBeast A;
    A.Root=Make<USceneComponent>();
    FFaunaParts& Parts=FaunaParts.FindOrAdd(A.Root);
    Parts.Length=L;Parts.Width=W;Parts.Height=H;Parts.Depth=D;
    Parts.Rabbit=Rabbit;Parts.Hoof=Hoof;Parts.Dog=Dog;Parts.Cat=Cat;
    const double HipLift=Rabbit?D*(Hare?.55:.41):Boar?-D*.13:Bear?-D*.23:D*.035;
    const double Rump=H+HipLift,Tall=Bear?1.27:Boar?1.19:1.;
    const FHideRing Ribs[]={
        {L*.99,Rump,.08*W,.13*D},{L*.93,Rump,.55*W,.59*D},
        {L*.71,Rump,.94*W,.89*D},{L*.46,Rump,W,D},
        {L*.16,H,.88*W,.87*D},{-L*.17,H-.05*D,W*.95,D*.93},
        {-L*.44,H,W,D*1.04},{-L*.65,H+.09*D,W*.97,D*Tall},
        {-L*.85,H+.14*D,W*.78,D*.94},{-L*.98,H+.23*D,W*.31,D*.53}
    };
    FBatch B;
    ShapeHide(B,Ribs,10,Hide,Saddle,Cream,Dog||Wolf);
    if(Boar||Wolf){
        for(int I=0;I<11;I++){
            const double R=double(I)/10.;
            const double Bank=Boar?.295:.171;
            const FVector BasePoint(0,L*(-.84+.77*R),H+D*(1.02-.40*R));
            const FVector End=BasePoint+FVector(0,L*.26,D*(Bank+.065*(I%3)));
            B.Rod(Canvas,BasePoint,End,D*.18,.002,5,Saddle);
            for(double Side:{-1.,1.}){
                const FVector Outer=FVector(.34*Side,0,-.041)*D;
                B.Rod(Canvas,BasePoint+Outer,End+Outer+FVector(.054*Side,.03,-.013),D*.138,.002,5,Hide*.86f);
            }
        }
    }
    if(Cat||Deer){
        for(double Side:{-1.,1.})for(int I=0;I<6;I++){
            const double Step=I/5.,Y=L*(.65-Step*1.17);
            if(Cat){
                B.Rod(Canvas,{Side*.4*W,Y,H+D*.76},{Side*.954*W,Y+.011,H+D*.17},.009,.003,6,Saddle);
            }else{
                B.Blob(Canvas,{Side*W*(I==0?.86:.91),Y,H+D*(.24+.15*(I%2))},
                       {.017,.028,.021},Cream*.82f,7,3,.04);
            }
        }
    }
    if(Deer||Rabbit)B.Blob(Canvas,{0,.903*L,Rump},{.58*W,.14*L,.58*D},Cream,10,5,.02);
    A.Torso=Emit(B,A.Root);

    const double HeadSize=Bear?.222:Boar?.188:Deer?.156:Cat?.088:Rabbit?(Hare?.083:.076):Dog?.132:.15;
    const double U=HeadSize;
    Parts.Pivot=FVector(0,-L*.716,H+D*.51);
    // Head centre and snout are local to the root of the neck.
    const FVector Skull(0,-L*(Deer?.62:Bear?.60:Boar?.57:Rabbit?.45:.61),
        U*(Deer?3.11:Bear?.59:Boar?-.39:Wolf?1.06:Rabbit?(Hare?.74:.535):1.31));
    FBatch Head;
    Head.Rod(Canvas,FVector::ZeroVector,Skull,W*.89,U*.82,12,Hide);
    if(!Boar){
        const FVector ChinEnd=Skull+FVector(0,-U*.36,-U*.41);
        const FVector Neck(0,-U*(Cat||Rabbit?.34:.53),-U*(Cat||Rabbit?.38:.66));
        Head.Rod(Canvas,Neck,ChinEnd,U*.72,U*.47,10,Cream*.89f);
        Head.Blob(Canvas,Neck,{U*.76,U*.72,U*(Cat||Rabbit?.73:.97)},Cream*.89f,10,5,.014);
        if(Cat||Wolf||Dog){
            for(double Side:{-1.,1.})for(int I=0;I<5;I++){
                const FVector P=Skull+FVector(Side*U*(.86-.12*I),.11*U,-.16*I*U);
                Head.Rod(Canvas,P,P+FVector(Side*U*.25,U*.41,-U*.37),U*.23,.001,5,I>2?Cream:Hide);
            }
        }
    }
    if(Dog){
        const FVector Band=Skull*.46;
        const FVector Ratio=Skull.GetSafeNormal()*(U*.145);
        Head.Rod(Canvas,Band-Ratio,Band+Ratio,U*1.17,U*1.15,14,Ink(0x3B7381));
        Head.Blob(Canvas,Band+FVector(0,-U*.72,-U*.87),{.026,.017,.031},Ink(0xEDBD4B),9,4,.015);
    }
    Head.Blob(Canvas,Skull,{U,U*1.19,U*1.02},Hide,14,8,.014);
    const double Snout=U*(Boar?2.15:Deer?2.24:Wolf?2.04:Dog?1.91:Bear?1.75:1.22);
    const double Drop=U*(Boar?.73:Deer?.65:Cat?.29:.378);
    const FVector Nose=Skull+FVector(0,-Snout,-Drop);
    if(Cat||Rabbit){
        for(double Side:{-1.,1.}){
            const FVector Pad=Nose+FVector(Side*U*.23,.16*U,-.082*U);
            Head.Blob(Canvas,Pad,{.385*U,.35*U,.34*U},Cream,10,5,.005);
            for(int I=0;I<3;I++){
                const FVector Start=Pad+FVector(.18*U*Side,-.25*U,.03*U*I);
                Head.Rod(Canvas,Start,Start+FVector(Side*U*.93,-U*.22,(I-1)*U*.21),.0014,.0002,3,White);
            }
        }
    }else{
        const FVector Jaw=Skull+FVector(0,-U*.58,-.38*U);
        Head.Rod(Canvas,Jaw,Nose,U*.68,U*(Boar?.47:.401),12,Deer?Hide:Boar?Saddle:Cream);
        Head.Rod(Canvas,Jaw-Lift(.23*U),Nose+FVector(0,.19*U,-.37*U),U*.45,U*.225,10,Boar?Hide:Cream);
        for(double Side:{-1.,1.}){
            const FVector Line=Nose+FVector(Side*.34*U,.09*U,-.225*U);
            Head.Rod(Canvas,Line,Line+FVector(.221*U*Side,.788*U,-.062*U),.023*U,.037*U,5,Dark);
        }
    }
    if(Boar)Head.Blob(Canvas,Skull+FVector(0,-U*.89,-U*.36),{U*.818,U*.892,U*.765},Hide*.9f,12,6,.026);
    const double N=U*(Rabbit?.14:Cat?.16:Boar?.49:Deer?.283:.357);
    Head.Blob(Canvas,Nose,{N,N*.56,N*.78},Cat||Rabbit?Ink(0xD18276):Boar?Ink(0x794D44):Black,10,6,.01);
    for(double Side:{-1.,1.}){
        if(!Cat&&!Rabbit){
            Head.Blob(Canvas,Nose+FVector(Side*N*.42,-.49*N,.17*N),{N*.18,N*.083,N*.196},Dark*.45f,7,4,.0);
        }
        if(Boar){
            const FVector Fang=Nose+FVector(.51*U*Side,.51*U,-.38*U);
            const FVector Turn=Fang+FVector(Side*U*.26,-U*.26,U*.19);
            Head.Rod(Canvas,Fang,Turn,U*.111,U*.075,7,Cream);
            Head.Rod(Canvas,Turn,Turn+FVector(.07*U*Side,-.11*U,.35*U),U*.075,.002,7,White);
        }
        const FVector Eye=Skull+FVector(Side*U*(Hoof?.71:.594),-(Hoof?.745:.89)*U,.13*U);
        const FVector Brow=Eye+FVector(-Side*.065*U,.063*U,.156*U);
        Head.Blob(Canvas,Brow,{.203*U,.197*U,.131*U},FurBlend(Hide,Saddle,.38),9,4,.013);
        Head.Blob(Canvas,Eye,{U*.189,U*.183,U*.17},Dark,10,5,.002);
        const FVector Iris=Eye+FVector(.048*U*Side,-.10*U,.004*U);
        Head.Blob(Canvas,Iris,{U*.146,U*.10,U*.142},Ink(Cat?0xAEC46A:Wolf?0xDEA850:0x744522),9,5,.0);
        Head.Blob(Canvas,Iris+FVector(.027*U*Side,-.065*U,0),{U*(Cat?.045:.092),U*.057,U*.114},Black,8,5,.0);
        Head.Blob(Canvas,Iris+FVector(.05*U*Side,-.122*U,.061*U),{.028*U,.024*U,.03*U},White,6,3,.0);

        const FVector Ear=Skull+FVector(Side*.64*U,.32*U,.59*U);
        if(Bear){
            Head.Blob(Canvas,Ear+Lift(.32*U),{.4*U,.27*U,.43*U},Saddle,10,5,.02);
            Head.Blob(Canvas,Ear+FVector(0,-.17*U,.32*U),{.26*U,.141*U,.29*U},Hide,9,4,.01);
        }else{
            const double EarLength=U*(Hare?2.42:Rabbit?1.85:Dog?.67:Wolf?1.22:Deer?.78:.97);
            const double Spread=U*(Deer?.96:Rabbit?.38:Dog?.51:.32);
            const FVector Tip=Ear+FVector(Spread*Side,(Hare?.62:.18)*U,EarLength);
            const FVector Joint=FMath::Lerp(Ear,Tip,.56);
            Head.Rod(Canvas,Ear,Joint,.398*U,.30*U,7,Hide);
            Head.Rod(Canvas,Joint,Tip,.3*U,(Rabbit?.175:.015)*U,7,Saddle);
            const FVector Inner=Joint+FVector(0,-U*.174,0);
            Head.Rod(Canvas,Ear+FVector(0,-.21*U,.03*U),Inner,.22*U,.204*U,6,Ink(Rabbit?0xD59A96:0xA56C58));
            Head.Rod(Canvas,Inner,Tip+FVector(0,-U*.045,-.075*U),U*.203,.014*U,6,Ink(0xB87B68));
            if(Rabbit)Head.Blob(Canvas,Tip,{.18*U,.17*U,.17*U},Hare?Dark:Saddle,8,4,.02);
        }
        if(Deer){
            const FVector Start=Skull+FVector(Side*.48*U,.019*U,.847*U);
            FVector Prior=Start;
            for(int I=1;I<=6;I++){
                const double P=I/6.;
                const FVector End=Start+FVector(Side*(.276*FMath::Sin(2.4*P)+P*.10),.28*P,.53*P+.15*P*P);
                const auto Tint=FurBlend(Ink(0x866951),Ink(0xDCC4A8),P);
                Head.Rod(Canvas,Prior,End,.033-.004*I,.029-.004*I,7,Tint);
                if(I>=2&&I<=5){
                    const FVector Split=Prior+FVector(Side*.029,-.10,.066+.010*I);
                    Head.Rod(Canvas,Prior,Split,.019,.012,6,Tint);
                    Head.Rod(Canvas,Split,Split+FVector(Side*.01,-.048,.118),.012,.002,6,Ink(0xDCC4A8));
                }
                Prior=End;
            }
        }
    }
    Parts.Head=Emit(Head,A.Root,Parts.Pivot);

    FBatch Tail;
    Parts.Rear=FVector(0,.88*L,Rump+.19*D);
    if(Rabbit||Bear)Tail.Blob(Canvas,FVector(0,.048,0),{W*.41,W*.53,W*.45},Rabbit?Cream:Hide,8,5,.019);
    else if(Deer)Tail.Rod(Canvas,FVector::ZeroVector,{0,.151,-.11},.085,.024,8,Cream);
    else{
        const double Width=Boar?.016:Cat?.025:Dog?.048:.083;
        const double Reach=Boar?.238:Cat?.349:Dog?.435:.562;
        FVector Last=FVector::ZeroVector;
        for(int J=1;J<=8;J++){
            const double R=J/8.;
            const double Y=Cat?.14*FMath::Sin(2.4*R):Reach*(Dog?FMath::Sin(R*1.51):R);
            const double Z=Cat?Reach*R:Boar?-.04*FMath::Sin(5.*R):Dog?Reach*(.49*R-.21*FMath::Sin(R*PI)):-.406*R;
            const FVector End(0,Y,Z);
            Tail.Rod(Canvas,Last,End,Width*(1.15-.44*R),Width*(1.12-.44*R),8,
                     Cat&&J%2?Saddle:J>6?Wolf?Dark:Cream:Hide);
            Last=End;
        }
    }
    Parts.Tail=Emit(Tail,A.Root,Parts.Rear);

    // Independent hip, knee and toe origins allow a planted foot during the
    // support half of the gait. The fore- and hind-knees flex in opposite ways.
    for(int I=0;I<4;I++){
        const bool Hind=I>=2;
        const double Side=I%2?1.:-1.;
        const double Height=Hind?Rump:H;
        Parts.Hip[I]=FVector(Side*W*.614,(Hind?.61:-.61)*L,Height);
        const double Width=W*(Bear?.397:Deer?.272:Boar?.393:Rabbit?.328:.369);
        const double Upper=Height*(Rabbit?.559:.509),Lower=Height*(Rabbit?.478:.444);
        FBatch Thigh;
        Thigh.Blob(Canvas,{0,0,-Upper*.237},{Width*1.48,Width*(Hind?2.08:1.55),Upper*.624},Hide,10,5,.016);
        Thigh.Rod(Canvas,{0,0,-.21*Upper},{0,0,-Upper},Width*1.25,Width*.72,9,Hide);
        Thigh.Blob(Canvas,{0,0,-Upper},{Width*.83,Width*.86,Width*.78},Hide,7,4,.017);
        A.Legs[I]=Emit(Thigh,A.Root,Parts.Hip[I]);
        FBatch Knee;
        Knee.Rod(Canvas,FVector::ZeroVector,Lift(-Lower),Width*.71,Width*(Hoof?.454:.53),8,Hide*.91f);
        if(Dog||Cat)Knee.Rod(Canvas,Lift(-.61*Lower),Lift(-Lower),Width*.68,Width*.56,8,Cream);
        Parts.Shin[I]=Emit(Knee,A.Root);
        FBatch FootMesh;
        if(Hoof){
            for(double Split:{-1.,1.})FootMesh.Blob(Canvas,{Width*.32*Split,-.43*Width,0},
                    {Width*.36,Width*.99,Width*.52},Dark,8,4,.01);
        }else{
            const auto Shade=Dog||Cat||Rabbit?Cream:Saddle;
            FootMesh.Blob(Canvas,{0,0,0},{.82*Width,1.21*Width,.55*Width},Shade,8,5,.014);
            for(int J=-1;J<=1;J++)FootMesh.Blob(Canvas,{J*.49*Width,-(Rabbit?1.48:1.)*Width,-.07*Width},
                    {Width*.33,Width*(Rabbit?.95:.57),Width*.42},Shade*.87f,7,4,.01);
        }
        Parts.Paw[I]=Emit(FootMesh,A.Root);
    }
    return A;
}

void FAlderScenery::Wildlife(const JPtr& State,float Dt){
    UpdateFishing(State);Forage(State);
    TSet<FString> Live;
    const double Time=Num(State,TEXT("elapsed"));
    const auto Player=Obj(State,TEXT("player"));
    const double PX=Num(Player,TEXT("x")),PZ=Num(Player,TEXT("z"));
    // Build nearest rigs first. Avoid a synchronous burst on joining a room.
    int Budget=2;
    for(const auto& V:Array(State,TEXT("animals"))){
        const auto J=V->AsObject();
        if(!J||!Flag(J,TEXT("active")))continue;
        const FString Key=Str(J,TEXT("id"));
        const double X=Num(J,TEXT("x")),Y=Num(J,TEXT("z"));
        const double Distance2=FMath::Square(X-PX)+FMath::Square(Y-PZ);
        const FString Kind=Str(J,TEXT("kind"));
        const bool Small=Kind==TEXT("cat")||Kind==TEXT("rabbit")||Kind==TEXT("hare");
        if(Distance2>(Small?54.*54.:122.*122.))continue;
        Live.Add(Key);
        FBeast* A=Beasts.Find(Key);
        if(!A){
            if(Budget<=0)continue;
            --Budget;
            Beasts.Add(Key,MakeBeast(Kind));A=Beasts.Find(Key);
        }
        if(!A||!A->Root)continue;
        auto& Parts=FaunaParts.FindChecked(A->Root);
        const double TerrainZ=Ground(X,Y,Winter);
        FVector Target=Unreal(FVector(X,Y,TerrainZ))*100.;
        const FVector Old=A->Root->GetRelativeLocation();
        FRotator Facing(0,FMath::RadiansToDegrees(Num(J,TEXT("heading"))),0);
        const FString Ride=Str(J,TEXT("ride"));
        const bool InCar=!Ride.IsEmpty();
        if(InCar){
            // Match the interpolated car body rather than the previous frame's rig.
            for(const auto& Vehicle:Array(State,TEXT("vehicles"))){
                const auto Car=Vehicle->AsObject();
                if(Str(Car,TEXT("id"))!=Ride)continue;
                const double CX=-100.*Num(Car,TEXT("z")),CY=100.*Num(Car,TEXT("x"));
                const FString Model=Str(Car,TEXT("model"));
                const bool Van=Model==TEXT("uaz");
                const double Height=Van?102.5:Model==TEXT("niva")?69.5:52.;
                const double Side=Num(J,TEXT("seat"))>.5?-1.:1.;
                const double Forward=Van?12.:-68.;
                Facing=FRotator(Num(Car,TEXT("pitch")),FMath::RadiansToDegrees(Num(Car,TEXT("heading"))),Num(Car,TEXT("roll")));
                const FVector BaseSpot(CX,CY,Owner->GroundAt(CX,CY)+100.*Num(Car,TEXT("bounce")));
                Target=BaseSpot+Facing.Quaternion().RotateVector(FVector(Forward,Side*32.,Height));
                Facing.Yaw+=Side*30.;
                break;
            }
        }
        if(Parts.Dog)A->Root->SetRelativeScale3D(FVector(InCar?.70:1.));
        const double Alpha=1.-FMath::Exp(-16.*FMath::Max(.0f,Dt));
        const bool Warp=InCar||!A->Ready||FVector::DistSquared(Old,Target)>FMath::Square(750.);
        const FVector Position=Warp?Target:FMath::Lerp(Old,Target,Alpha);
        const FRotator NewFacing=Warp?Facing:FMath::RInterpTo(A->Root->GetRelativeRotation(),Facing,Dt,13.0f);
        if(!A->Ready)A->Root->SetHiddenInGame(false,true);
        A->Root->SetRelativeLocationAndRotation(Position,NewFacing);
        const double Speed=Num(J,TEXT("speed")),Rate=FMath::Clamp(Speed/(Parts.Length*3.1),0.,1.);
        const double Bias=(GetTypeHash(Key)%157)*.04;
        A->Phase=float(FMath::Fmod(A->Phase+Dt*FMath::Clamp(Speed*PI/Parts.Length,0.,20.),2.*PI));
        const double Phase=A->Phase;
        if(A->Ready&&Distance2>55.*55.)continue;
        A->Ready=true;
        const double Breathe=FMath::Sin(Time*2.83+Bias)*(1.-Rate);
        const double LiftBody=Parts.Rabbit?Rate*Parts.Height*.57*FMath::Max(0.,FMath::Sin(Phase)):
            .037*Rate*Parts.Height*FMath::Sin(Phase*2.);
        const FVector Heave=Lift(LiftBody+Parts.Height*.009*Breathe);
        A->Torso->SetRelativeLocation(Unreal(Heave)*100.);
        const double Graze=Parts.Hoof?(1.-Rate)*Ease(.2,.82,FMath::Sin(Time*.63+Bias)):0.;
        Parts.Head->SetRelativeLocationAndRotation(Unreal(Parts.Pivot+Heave)*100.,
            FRotator(Breathe*2.-Graze*(Kind==TEXT("deer")?68.:31.),(1.-Rate)*9.*FMath::Sin(Time*1.07+Bias),0));
        const double Swing=Parts.Dog?(Flag(J,TEXT("pet"))?39.:17.):Parts.Cat?15.:6.;
        Parts.Tail->SetRelativeLocationAndRotation(Unreal(Parts.Rear+Heave)*100.,
            FRotator(2.1*Breathe,Swing*FMath::Sin(Time*(Parts.Dog?8.7:3.9)+Bias),0));
        for(int I=0;I<4;I++){
            const FVector Origin=Parts.Hip[I]+Heave;
            const double Height=Parts.Hip[I].Z;
            const double Upper=Height*(Parts.Rabbit?.559:.509),Lower=Height*(Parts.Rabbit?.478:.444);
            const double T=Phase+(Parts.Rabbit?(I>=2?PI*.77:.0):(I==1||I==2?PI:0.));
            const double Forward=Height*(Rate*.319*FMath::Cos(T)+(I<2?.039:-.052));
            const double StepUp=Height*.247*Rate*FMath::Max(0.,-FMath::Sin(T));
            const double Pad=Parts.Width*(Parts.Hoof?.152:.202);
            double Support=0;
            if(!InCar&&Distance2<19.*19.){
                const FVector FootWorld=Position+NewFacing.Quaternion().RotateVector(Unreal({Origin.X,Origin.Y-Forward,0})*100.);
                Support=FMath::Clamp(Ground(FootWorld.Y*.01,-FootWorld.X*.01,Winter)-Position.Z*.01,-Height*.16,Height*.16);
            }
            const double Down=Origin.Z-Pad-StepUp-Support-(Parts.Rabbit?LiftBody:.0);
            const double Reach=FMath::Clamp(FMath::Sqrt(Down*Down+Forward*Forward),Height*.28,Upper+Lower-.001);
            const double Direction=FMath::Atan2(Forward,Down),Sign=I<2?-1.:1.;
            const double KneeA=Direction+Sign*FMath::Acos(FMath::Clamp((Upper*Upper+Reach*Reach-Lower*Lower)/(2.*Upper*Reach),-1.,1.));
            const double KneeB=Direction-Sign*FMath::Acos(FMath::Clamp((Lower*Lower+Reach*Reach-Upper*Upper)/(2.*Lower*Reach),-1.,1.));
            const FVector Knee=Origin+FVector(0,-Upper*FMath::Sin(KneeA),-Upper*FMath::Cos(KneeA));
            const FVector Paw=Knee+FVector(0,-Lower*FMath::Sin(KneeB),-Lower*FMath::Cos(KneeB));
            A->Legs[I]->SetRelativeLocationAndRotation(Unreal(Origin)*100.,FRotator(FMath::RadiansToDegrees(KneeA),0.,0.));
            // Extend a little on a downhill step so the foot remains planted.
            const double Extra=FMath::Clamp(Down-(Origin.Z-Paw.Z),0.,Height*.16);
            Parts.Shin[I]->SetRelativeLocationAndRotation(Unreal(Knee)*100.,FRotator(FMath::RadiansToDegrees(KneeB),0.,0.));
            Parts.Shin[I]->SetRelativeScale3D(FVector(1.,1.,1.+Extra/Lower));
            Parts.Paw[I]->SetRelativeLocation(Unreal(Paw-Lift(Extra))*100.);
        }
    }
    for(auto& Pair:Beasts){
        auto& A=Pair.Value;
        if(!Live.Contains(Pair.Key)&&A.Ready){A.Root->SetHiddenInGame(true,true);A.Ready=false;}
    }
}
