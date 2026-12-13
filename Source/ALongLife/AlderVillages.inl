// Street furniture and local silhouettes. All dimensions in metres.
// Called in TractBuilding so the same window and material batches are shared.
    }else if(H.Type==TEXT("glasshouse")){
        // Curved polycarbonate on galvanised ribs. The green lower panes and
        // milky crown approximate the inside rows without stacking transparencies.
        auto Arch=[&](int Point,double Y){
            const double Phi=Point*PI/10.;
            return P+FVector(W*.5*FMath::Cos(Phi),Y,.44+(Z-.44)*FMath::Sin(Phi));
        };
        Block(Board,0,0,.08,W,D,.72,0x726454);
        for(int I=0;I<10;I++){
            const double Y=D*.5;
            const FVector A=Arch(I,-Y),Q=Arch(I+1,-Y),C=Arch(I+1,Y),E=Arch(I,Y);
            B.Quad(Glass,A,Q,C,E,A+Q-P*2.,Ink(I<2||I>7?0x75988F:0xA6BEB8));
            for(double S:{-1.,1.})B.Face(Glass,Arch(I,S*Y),Arch(I+1,S*Y),P+FVector(0,S*Y,.44),FVector(0,S,0),Ink(0x84A399));
            for(int K=-3;K<=3;K++)B.Rod(Zinc,Arch(I,K*D/6.),Arch(I+1,K*D/6.),.022,.022,3,Ink(0xD4DDD3));
        }
        for(double Side:{-1.,1.}){
            Block(Zinc,.42*Side,D*.5+.03,1.,.04,.05,1.98,0xD4DDD3);
            Block(Zinc,W*.5*Side,0,.46,.033,D,.05,0xD4DDD3);
        }
        Block(Zinc,0,D*.5+.03,1.99,.91,.05,.04,0xD4DDD3);
    }else if(H.Type==TEXT("well")||H.Type==TEXT("gazebo")){
        const bool Well=H.Type==TEXT("well");
        const double Radius=W*.5;
        if(Well){
            B.Rod(Concrete,P-Lift(.14),P+Lift(.68),.76,.76,12,Ink(0xC2B49D));
            B.Rod(Board,P+Lift(.69),P+Lift(.74),.77,.77,12,Ink(0x7B5D42));
            B.Rod(Wood,P+FVector(-.83,0,1.23),P+FVector(.83,0,1.23),.103,.103,9,Ink(0x996B50));
            B.Rod(Zinc,P+FVector(.83,0,1.23),P+FVector(.83,.19,1.05),.036,.036,6,Ink(0x55372F));
            B.Rod(Zinc,P+Lift(.7),P+Lift(1.23),.019,.019,4,Ink(0x423930));
            for(double S:{-1.,1.})Block(Wood,S*.66,0,.77,.13,.14,1.95,0x6B4839);
        }else{
            Block(Board,0,0,.08,W,D,.47,0x916F4D);
            for(double S:{-1.,1.}){
                for(double J:{-1.,1.})Block(Board,S*(Radius-.23),J*(Radius-.23),1.2,.17,.17,2.4,0x6B4933);
                Block(Wood,S*(Radius-.5),0,.76,.62,D-.39,.12,0x977649);
                for(double Ht:{.55,1.36})Block(Wood,S*(Radius-.24),0,Ht,.09,D-.27,.13,0x98633F);
                for(int I=-6;I<=6;I++)Block(Board,S*(Radius-.24),I*.30,.92,.07,.092,.80,0x715743);
            }
            Block(Wood,0,0,1.,1.53,2.5,.18,0xA78257);
            Block(Wood,0,0,.57,.45,1.4,.78,0x795E3D);
        }
        for(double Sign:{-1.,1.}){
            auto V=[&](double X,double Y,double DZ){return P+FVector(X*Radius*1.1,Y*Radius*1.1,Z+DZ);};
            B.Quad(Oxide,V(Sign,1,-.63),V(Sign,-1,-.63),V(0,-1,.12),V(0,1,.12),FVector(Sign,0,1),Ink(Well?0x7F4339:0x2F6561));
            B.Face(Wood,V(-1,Sign,-.64),V(1,Sign,-.64),V(0,Sign,.10),FVector(0,Sign,0),Ink(0x9B7C58));
        }
    }else if(H.Type==TEXT("washWall")){
        const double S=H.X<15.?1.:-1.;
        Block(Concrete,0,0,.16,.3,D,.7,0x887D71);
        Block(Glass,0,0,Z*.5,W,D,Z,0x66989C);
        for(int I=-2;I<=2;I++)Block(Zinc,0,I*2.45,Z*.5,.34,.15,Z+.35,0xDDDFDD);
        for(double L:{.94,1.42,3.8})Block(Oxide,0,0,L,.32,D,.21,0x326277);
        if(S>0.){
            Block(Zinc,3.1,0,3.99,6.6,10.5,.22,0x899495);
            for(double Side:{-1.,1.}){
                Block(Oxide,3.1,Side*5.19,3.72,6.6,.18,.81,0x1B6179);
                Inscription(TEXT("МОЙКА   24"),P+FVector(3.1,Side*5.3,3.72),FRotator(0,Side>0?180:0,0),31);
                Block(Glass,3.1,Side*2.66,3.82,3.4,.19,.085,0xF5FFF9);
            }
            for(int I=0;I<20;I++)Block(Zinc,3.1,-3.95+I*.4,.116,.83,.31,.06,0x465257);
            Block(Oxide,.32,1.,1.4,.31,1.,1.31,0x367E92);
            Block(Glass,.49,1.,1.54,.05,.53,.42,0x263336);
        }
    }else if(H.Type==TEXT("motel")||H.Type==TEXT("school")||H.Type==TEXT("station")){
        const bool Motel=H.Type==TEXT("motel"),Station=H.Type==TEXT("station");
        const uint32 Body=Station?0x84ABA1:Motel?0xC18E66:0xB78265;
        Wall(Body);
        const int Count=FMath::FloorToInt(W/2.63);
        const double Span=W/Count;
        const int Floors=Station?1:2;
        for(double S:{-1.,1.}){
            const double Y=S*D*.5;
            for(int I=0;I<Count;I++){
                const double X=(I+.5)*Span-W*.5;
                const bool Door=I==Count/2;
                for(int J=0;J<Floors;J++){
                    const double Level=Z*(J+.55)/Floors;
                    const double Top=Station?2.54:Motel?1.67:2.33;
                    if(J==0&&Door){
                        Block(Zinc,X,Y,1.43,2.11,.25,2.84,0x40585B);
                        for(double End:{-1.,1.})Block(Glass,X+.51*End,Y+.15*S,1.64,.89,.06,1.78,0x627675);
                        Block(Concrete,X,Y+S*.44,2.95,3.4,1.58,.18,0xEBD6B2);
                        Block(Concrete,X,Y+S*.44,.083,2.85,1.23,.25,0x88847C);
                    }else{
                        Block(Concrete,X,Y,Level,Span*.85,.15,Top+.22,0xECDEC1);
                        Block(Glass,X,Y+.1*S,Level,Span*.78,.046,Top,0x46535A);
                        if((I+J*2)%4==0)WarmPane(X,Y+.132*S,Level,Span*.77,Top-.02,S);
                        for(double Rib:{-.15,.15})Block(Concrete,X+Rib*Span,Y+S*.145,Level,.054,.04,Top,0xE4DFC7);
                        Block(Concrete,X,Y+S*.145,Level+Top*.25,Span*.78,.038,.045,0xD6D8C6);
                    }
                }
                if(Station)Block(Concrete,X-.5*Span,Y,2.6,.18,.31,5.2,0xE7DDC6);
            }
            Block(Concrete,0,Y,Z-.09,W+.32,.42,.29,0xE8DCCB);
            const double Size=Motel?7.4:5.7;
            Block(Oxide,0,Y+S*.13,Station?4.63:Z+.45,Size,.29,1.0,Station?0x344D65:Motel?0x913823:0x486878);
            Inscription(Station?TEXT("ЛЕСНАЯ"):Motel?TEXT("МОТЕЛЬ  ЮЖНЫЙ"):TEXT("ШКОЛА № 4"),
                P+FVector(0,Y+S*.285,Station?4.63:Z+.45),FRotator(0,S>0?180:0,0),34);
            if(Station){
                const double X=W*.51;
                B.Quad(Zinc,P+FVector(-X,Y*1.1,Z),P+FVector(X,Y*1.1,Z),P+FVector(X,0,Z+1.66),P+FVector(-X,0,Z+1.66),FVector(0,S,1),Ink(0x576958));
            }else{
                for(double X=-W*.43;X<W*.4;X+=5.5)Block(Concrete,X,0,Z+.5,1.29,.94,1.12,0x7D7D78);
            }
        }
    }else if(H.Type==TEXT("chapel")){
        // Plaster, curved cornice and a ribbed lantern, modelled in section.
        Wall(0xE5C299);
        for(double S:{-1.,1.}){
            for(int I=-2;I<=2;I++){
                const double Y=I*2.54;
                Block(Concrete,S*W*.5,Y,5.04,.19,1.21,4.27,0xFFF0D0);
                Block(Glass,S*(W*.5+.10),Y,5.15,.082,.86,3.93,0x465C62);
                Block(Concrete,S*(W*.5+.15),Y,5.2,.045,.086,3.96,0xE9DAC0);
            }
            Block(Wood,0,S*D*.5,2.03,2.3,.25,4.02,0x5C4336);
            for(double X:{-3.88,3.88})Block(Concrete,X,S*D*.5,4.81,.61,.39,9.78,0xEFE0C4);
        }
        for(double Ht:{.86,8.48,9.64})Block(Concrete,0,0,Ht,W+.48,D+.48,.24,0xF6EDD1);
        B.Rod(Concrete,P+Lift(9.71),P+Lift(14.06),2.95,2.92,12,Ink(0xF2DCC0));
        for(int I=0;I<12;I++){
            const double T=I*PI/6.;
            const FVector N(FMath::Cos(T),FMath::Sin(T),0);
            B.Box(Glass,P+N*2.85+Lift(12.1),FVector(.13,.74,2.13),Ink(0x45535A),T);
        }
        constexpr double Radius[]={2.71,3.18,3.36,3.22,2.86,2.14,1.39,.72,.24};
        for(int I=0;I<8;I++)B.Rod(Zinc,P+Lift(13.9+I*.54),P+Lift(14.44+I*.54),Radius[I],Radius[I+1],16,Ink(0x427B71));
        Block(Zinc,0,0,18.86,.13,.13,2.03,0xF1C06D);
        Block(Zinc,0,0,19.27,1.07,.13,.14,0xF1C06D);
    }else if(H.Type==TEXT("ruin")){
        Block(Concrete,0,0,.25,W,D,1.3,0x7E736B);
        for(double S:{-1.,1.}){
            for(int I=0;I<8;I++){
                const double X=(I+.5)*W/8.-.5*W;
                const double Bend=Z-(I*7%5)*.51;
                Block(Concrete,X-W/16.,S*D*.5,Bend*.5,.67,.67,Bend,0x998776);
                for(int K=0;K<2;K++){
                    Block(Concrete,X,S*D*.5,1.12+K*3.4,W/8.,.45,.82,0x9F6352);
                    if((I+K)%3==0)continue;
                    Block(Zinc,X,S*D*.5,2.9+K*3.4,.08,.14,2.91,0x453A37);
                    Block(Rust,X,S*D*.5,2.9+K*3.4,W/8.,.12,.11,0x6B4337);
                }
                if(I%3)B.Rod(Rust,P+FVector(X,-D*.5,Bend),P+FVector(X,D*.5,Bend-1.6),.15,.15,5,Ink(0x75463B));
            }
        }
        B.Rod(Concrete,P+FVector(2,0,0),P+FVector(2,0,22),1.72,.92,12,Ink(0x964D36));
        for(int I=0;I<3;I++)B.Rod(Concrete,P+FVector(2,0,15.+I*2.8),P+FVector(2,0,16.+I*2.8),1.20-I*.09,1.17-I*.09,12,Ink(0xE4DCCE));
    }else if(H.Type==TEXT("roadworks")){
        for(int I=0;I<8;I++){
            const FVector BasePoint=P+FVector(-1.85+FMath::Sin(I*1.1)*.52,I*1.92-6.73,.02);
            B.Box(Rust,BasePoint,FVector(.48,.48,.07),Ink(0x373736));
            B.Rod(Oxide,BasePoint,BasePoint+Lift(.72),.21,.048,8,Ink(0xD75F31));
            B.Rod(Paper,BasePoint+Lift(.38),BasePoint+Lift(.52),.132,.101,8,Ink(0xEBDDB9));
        }
        Block(Zinc,.62,0,.34,2.14,4.3,.43,0x5C5346);
        Block(Oxide,.62,.68,1.28,1.95,2.22,1.83,0xC98C36);
        Block(Glass,.62,.68,2.1,1.72,1.97,1.39,0x454F57);
        Block(Zinc,.62,.68,2.87,2.08,2.28,.19,0xDCA34A);
        for(double Y:{-1.5,1.52})B.Rod(Zinc,P+FVector(-.51,Y,.67),P+FVector(1.75,Y,.67),.68,.68,12,Ink(0x666762));
        for(double Y:{-6.,6.}){
            Block(Zinc,.14,Y,.85,.11,.11,1.89,0x787D7F);
            Block(Paper,.14,Y,1.65,2.83,.11,.54,0xEBCBA0);
            for(int I=-2;I<=2;I++)Block(Oxide,.14+I*.56,Y,1.65,.26,.13,.5,0xB64231);
        }
    }else if(H.Type==TEXT("broken")){
        Block(Oxide,0,0,.71,1.86,4.35,.67,0x9E5544);
        Block(Glass,0,.27,1.24,1.68,2.45,.57,0x39464E);
        Block(Oxide,0,.32,1.56,1.69,2.4,.08,0x924939);
        for(double S:{-1.,1.}){
            Block(Zinc,0,2.18*S,.49,1.91,.16,.17,0x444443);
            Block(Glass,.63*S,-2.19,.8,.42,.11,.19,0xE1CEA4);
            Block(Oxide,.84*S,.19,1.24,.07,.095,.64,0x9C5143);
            for(double Y:{-1.39,1.41}){
                B.Rod(Rust,P+FVector(S*.78,Y,.32),P+FVector(S*.96,Y,.32),.326,.326,12,Ink(0x27282B));
                B.Rod(Zinc,P+FVector(S*.96,Y,.32),P+FVector(S*.98,Y,.32),.205,.205,8,Ink(0x868681));
            }
        }
        B.Quad(Oxide,P+FVector(-.92,-.94,1.04),P+FVector(.92,-.94,1.04),P+FVector(.92,-1.34,2.19),P+FVector(-.92,-1.34,2.19),FVector(0,1,1),Ink(0x914936));
    }else if(H.Type==TEXT("flats")){
        Apartment(B,Windows,P);
    }else if(H.Type==TEXT("bins")){
        Block(Concrete,0,0,.075,W,D,.18,0x938C7F);
        Block(Oxide,0,-D*.47,.88,W,.11,1.65,0x567D72);
        for(double S:{-1.,1.})Block(Oxide,S*W*.48,0,.88,.12,D,1.65,0x567D72);
        for(int I=-1;I<=1;I++){
            const double X=1.21*I;
            Block(Zinc,X,0,.84,1.06,1.09,1.19,I?0x3E6259:0x876B50);
            Block(Zinc,X,0,1.41,1.15,1.16,.11,0x314840);
            for(double S:{-.39,.39})Block(Rust,X+S,.51,.25,.12,.21,.23,0x373636);
            for(int K=0;K<3;K++)B.Blob(Canvas,P+FVector(X-.26+.25*K,.10*K,1.42),{.26,.24,.21},Ink(K?0x3D4341:0x756951),6,4,.13);
        }
    }else if(H.Type==TEXT("playset")){
        // Blue A-frame swings and a timber-roofed slide in a low sandpit.
        constexpr uint32 Blue=0x356A8E,Red=0xAA4734,Ochre=0xE3A23B;
        Block(Soil,0,0,.034,W,D,.115,0xDAB979);
        for(double Side:{-1.,1.}){
            Block(Board,0,Side*(D*.5-.1),.115,W,.17,.23,Side>0?Red:Blue);
            Block(Board,Side*(W*.5-.1),0,.115,.17,D,.23,Ochre);
            for(double X:{-4.9,-.67})B.Rod(Oxide,P+FVector(X,Side*1.2,.11),P+FVector(X,0,2.61),.077,.065,7,Ink(Blue));
            for(double X:{1.23,2.8})Block(Oxide,X,Side*.69,1.4,.12,.12,2.88,Red);
            B.Rod(Zinc,P+FVector(2.8,Side*.58,1.91),P+FVector(5.1,Side*.58,.56),.06,.06,7,Ink(Blue));
            B.Quad(Oxide,P+FVector(1.,Side,2.7),P+FVector(3.1,Side,2.7),P+FVector(3.1,0,3.34),P+FVector(1.,0,3.34),{0,Side,1},Ink(Red));
        }
        Block(Oxide,-2.8,0,2.63,4.6,.15,.15,Red);
        for(double X:{-3.85,-1.79}){
            Block(Board,X,0,.64,.76,.44,.087,Ochre);
            for(double K:{-.34,.34})Block(Zinc,X+K,0,1.6,.03,.044,1.96,0x464B49);
        }
        Block(Board,2,0,1.49,1.74,1.51,.18,Ochre);
        for(int I=0;I<6;I++)Block(Oxide,.18+.18*I,0,.26+.21*I,.24,1.03,.095,Blue);
        B.Quad(Zinc,P+FVector(2.8,-.56,1.54),P+FVector(5.1,-.56,.23),P+FVector(5.1,.56,.23),P+FVector(2.8,.56,1.54),FVector::UpVector,Ink(0x9DAAA6));
    }else if(H.Type==TEXT("canteen")){
        Wall(0xE0B57A);
        for(double S:{-1.,1.}){
            Block(Glass,S*2.85,D*.5+.074,1.68,3.26,.16,2.14,0x3F585A);
            WarmPane(S*2.85,D*.5+.16,1.7,3.18,2.,1.);
            Block(Zinc,S*2.85,D*.5+.175,1.68,.084,.085,2.21,0xEADABA);
        }
        Block(Oxide,0,D*.5+.22,3.66,W+.2,.55,.91,0x923C2A);
        Block(Board,0,D*.5+.13,1.22,1.64,.31,2.5,0x704739);
        Block(Zinc,0,D*.5+.48,2.56,2.35,1.15,.095,0x6C7A74);
        Inscription(TEXT("ПЕЛЬМЕННАЯ  •  УРАЛЬСКАЯ"),P+FVector(0,D*.5+.525,3.65),FRotator(0,180,0),33);
    }else if(H.Type==TEXT("works")){
        Wall(0x9D7964);
        for(double S:{-1.,1.}){
            Block(Oxide,0,S*(D*.5+.074),3.22,7.3,.19,6.53,0x43696B);
            for(int I=-6;I<=6;I++)Block(Zinc,I*.55,S*(D*.5+.18),3.2,.047,.07,6.4,0x294D4C);
            for(double X=-W*.45;X<W*.48;X+=3.8){
                Block(Concrete,X,S*D*.5,Z*.5,.31,.52,Z,0xB6AC95);
                Block(Glass,X,S*(D*.5+.1),Z-1.92,3.28,.17,2.33,0x586564);
                for(double K:{-.76,.76})Block(Zinc,X+K,S*(D*.5+.21),Z-1.92,.055,.07,2.33,0x808781);
            }
            Block(Oxide,0,S*(D*.5+.21),6.86,7.4,.23,.7,0x824130);
            Inscription(H.X< -440?TEXT("РЕМОНТНЫЙ ЦЕХ"):TEXT("КОТЕЛЬНАЯ"),P+FVector(0,S*(D*.5+.35),6.86),FRotator(0,S>0?180:0,0),32);
        }
        for(double X:{-9.,9.}){
            B.Rod(Concrete,P+FVector(X,-4,Z),P+FVector(X,-4,31),1.81,1.16,12,Ink(0x9B4A35));
            for(int K=0;K<3;K++)B.Rod(Concrete,P+FVector(X,-4,22.+3*K),P+FVector(X,-4,23.5+3*K),
                1.53-.11*K,1.47-.11*K,12,Ink(0xDCCEB5));
        }
    }else if(H.Type==TEXT("unfinished")){
        Block(Concrete,0,0,-.16,W,D,1.52,0x807E76);
        for(int I=0;I<4;I++){
            const double Level=.62+I*3.15;
            Block(Concrete,0,0,Level,W,D,.32,0x9B978E);
            for(int K=-2;K<=2;K++)for(int J=-1;J<=1;J++){
                const double X=K*W*.225,Y=J*D*.45;
                Block(Concrete,X,Y,Level+1.6,.49,.49,3.24,0xAAA493);
                if(I==3)for(double E:{-.13,.13})Block(Rust,X+E,Y,Level+3.45,.047,.047,1.1,0x6F412E);
            }
            for(double S:{-1.,1.})for(int K=-3;K<=3;K++){
                if((K+I*3+9)%4==0)continue;
                const double Ht=I==0?2.55:1.21+.33*((K+4)%3);
                Block(Concrete,K*3.14,S*(D*.5-.24),Level+Ht*.5,3.12,.34,Ht,0xA46249);
            }
        }
    }else if(H.Type==TEXT("sanatorium")){
        Wall(0xBDAD90);
        for(double S:{-1.,1.}){
            const double Y=D*.5*S;
            for(int I=-5;I<=5;I++){
                const double X=I*3.14;
                for(int J=0;J<3;J++){
                    const double Level=1.92+J*3.61;
                    Block(Glass,X,Y+S*.05,Level,2.36,.18,2.12,0x333C39);
                    Block(Concrete,X-.91,Y+S*.21,Level,.14,.12,2.28,0xB1A38B);
                    if((I+6+J*2)%3==0)for(int K=-1;K<=1;K++)
                        B.Rod(Board,P+FVector(X-1.25,Y+S*.32,Level+K*.46-.44),P+FVector(X+1.25,Y+S*.32,Level+K*.46+.37),.102,.102,4,Ink(0x756044));
                    if(J==0||I%3==0)continue;
                    Block(Concrete,X,Y+S*.66,Level-.91,3.09,1.42,.15,0x918E7F);
                    Block(Rust,X,Y+S*1.31,Level+.075,3.14,.074,.064,0x6B4E3D);
                    for(int K=-4;K<=4;K++)Block(Rust,X+.34*K,Y+S*1.31,Level-.41,.038,.044,1.05,0x644338);
                }
            }
            Block(Concrete,0,Y+S*.92,3.21,8.52,2.93,.36,0x8B8575);
            for(double X:{-3.74,3.74})Block(Concrete,X,Y+S*1.94,1.38,.29,.29,3.28,0xCEC4AC);
            Block(Oxide,0,Y+S*.21,Z+.28,14.,.52,1.25,0x6F594A);
            Inscription(TEXT("САНАТОРИЙ   СОСНЫ"),P+FVector(0,Y+S*.52,Z+.28),FRotator(0,S>0?180:0,0),54);
        }
