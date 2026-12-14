struct FTorsoFit {
    double Scale,Chest,Head;
};
static FTorsoFit TorsoFit(double Spine)
{
    return {(Spine-11.)/62.,Spine*.44,Spine-1.8};
}
// Centimetres for close-up fittings. Finish only the newly added vertices.
// Working at this scale keeps small eye, stitching and knuckle faces above
// GetSafeNormal's tolerance when AlderGeometry computes a cross product.
static void TailorFinish(FBatch& B,int32 Start=0)
{
    auto& Part=B.Sections[Canvas];
    for(int32 I=Start;I<Part.P.Num();++I){
        Part.P[I]=Part.P[I]*.01;
        Part.UV[I]=Part.UV[I]*.01;
    }
}
struct FClothRing {
    double Z,HalfWidth,Front,Back;
};
// A slightly square cross section softens to an oval at the back. The
// independently cut front and back profiles let the jaw, nape and shoulder
// slope change without stretching the whole silhouette.
static void TailorBand(FBatch& B,const FClothRing& Bottom,const FClothRing& Top,
                       FLinearColor Dye,bool bHem=false,bool bLid=false)
{
    auto Edge=[](const FClothRing& R,int J){
        const double A=(J%16)*(PI/8.),X=FMath::Sin(A),Y=-FMath::Cos(A);
        const double K=Y<0.?1.+.21*X*X:1.;
        return FVector(R.HalfWidth*X,(Y<0.?R.Front:R.Back)*Y*K,R.Z);
    };
    for(int J=0;J<16;J++){
        const FVector A=Edge(Bottom,J),B1=Edge(Bottom,J+1),C=Edge(Top,J+1),D=Edge(Top,J);
        const FVector Out(A.X+B1.X,A.Y+B1.Y,0.);
        B.Quad(Canvas,A,B1,C,D,Out,Dye);
        if(bHem)B.Face(Canvas,{0,0,Bottom.Z},A,B1,-FVector::UpVector,Dye*.62f);
        if(bLid)B.Face(Canvas,{0,0,Top.Z},D,C,FVector::UpVector,Dye);
    }
}
static FLinearColor AvatarSkin(uint32 Style)
{
    constexpr uint32 Shades[]={0xD5A27F,0xCE9976,0xBF8364,0xDDA789};
    return Ink(Shades[Style%4]);
}
static FLinearColor AvatarTrim(uint32 Style)
{
    constexpr uint32 Shades[]={0xC5D1D1,0xECC7A4,0xC9BC8C,0xD18A52};
    return Ink(Shades[Style%4]);
}
static void TailorWinterCap(FBatch& B,uint32 Style,FLinearColor Dye)
{
    const FLinearColor Trim=AvatarTrim(Style),Deep=Ink(0x252731);
    if(Style==1){
        const auto Felt=Ink(0x5C4E47),Fur=Ink(0x89796A);
        B.Blob(Canvas,{0.,.97,10.03},{10.4,12.58,6.89},Felt,13,6,.026);
        // The brow follows the temple rather than a flat board.
        for(int I=-5;I<=5;++I){
            const double A=I*.196,X=FMath::Sin(A),Y=-FMath::Cos(A);
            B.Blob(Canvas,{X*10.36,Y*10.82,7.76-.68*X*X},{2.44,2.23,4.14-.56*X*X},
                Fur*(I%2?.91f:1.f),7,4,.063);
        }
        for(double Side:{-1.,1.}){
            B.Blob(Canvas,{Side*9.39,.31,1.04},{2.76,8.48,8.75},Fur,10,6,.025);
            B.Blob(Canvas,{Side*10.08,.64,1.21},{2.42,7.79,7.99},Felt,10,6,.018);
            B.Rod(Canvas,{Side*9.46,.11,-5.43},{Side*8.79,-.67,-12.26},.39,.23,5,Felt);
        }
        B.Rod(Canvas,{0.,-12.61,7.33},{0.,-13.19,7.33},2.12,1.94,9,Felt);
        B.Rod(Canvas,{0.,-13.19,7.33},{0.,-13.38,7.33},1.49,1.31,9,Trim);
        B.Box(Canvas,{0.,-13.43,7.22},{.68,.22,1.79},Felt);
        return;
    }
    const auto Wool=Style==2?Dye:Deep;
    TailorBand(B,{4.38,9.05,10.86,11.83},{8.7,9.43,11.28,12.25},Wool,true);
    TailorBand(B,{8.7,9.43,11.28,12.25},{12.49,8.14,9.02,10.74},Wool*1.19f);
    TailorBand(B,{12.49,8.14,9.02,10.74},{15.32,4.51,4.17,6.83},Wool*.99f);
    TailorBand(B,{15.32,4.51,4.17,6.83},{15.87,1.84,1.36,2.51},Wool*.89f,false,true);
    TailorBand(B,{4.16,9.61,11.67,12.81},{8.45,9.75,11.81,12.91},Wool*1.35f,true,true);
    TailorBand(B,{4.76,9.71,11.75,12.89},{5.17,9.81,11.95,12.98},Style==3?Trim:Dye);
    for(int I=-6;I<=6;I++){
        const double A=I*PI/16.,X=FMath::Sin(A),Y=-FMath::Cos(A)*(1.+.21*X*X);
        B.Rod(Canvas,{X*9.67,Y*11.75,5.4},{X*9.81,Y*11.91,8.38},.12,.13,4,Wool*1.76f);
    }
    B.Box(Canvas,{2.22,-11.62,6.6},{2.36,.34,2.13},Trim,.15);
    B.Box(Canvas,{2.27,-11.85,6.64},{1.49,.14,.87},Dye,.15);

}

static void TailorFace(FBatch& B,uint32 Style,bool Cold,FLinearColor Dye)
{
    Style%=4;
    const FLinearColor Skin=AvatarSkin(Style),Deep=Ink(0x252731);
    constexpr uint32 HairDyes[]={0x523B32,0x77523C,0x312C2B,0x46362F};
    const auto Hair=Ink(HairDyes[Style%4]);
    const bool Beard=Style==2||Style==3;
    FClothRing Profile[]={{-10.6,2.7,7.9,1.8},{-9.6,4.3,9.3,2.3},
        {-7.6,6.1,9.7,4.7},{-4.9,7.,9.85,7.4},{-1.6,7.85,9.96,9.2},
        {.1,8.05,9.75,9.95},{2.5,7.9,9.42,10.5},{3.55,7.86,9.98,10.65},
        {6.1,7.72,9.5,10.35},{8.9,6.7,8.1,9.25},{10.9,4.8,5.7,6.85},{12.25,1.9,2.6,2.95}};
    constexpr double Jaw[]={.94,1.03,1.11,.90},Length[]={.97,.94,1.,1.06};
    for(int I=0;I<4;++I){
        Profile[I].HalfWidth*=Jaw[Style];
        if(I<3)Profile[I].Z*=Length[Style];
    }
    for(int I=0;I<11;I++){
        FLinearColor Tone=Skin;
        if(I<3)Tone=Beard?Hair*(.83f+.08f*I):Skin*(.68f+.08f*I);
        if(I==5)Tone=Skin*.83f;
        TailorBand(B,Profile[I],Profile[I+1],Tone,I==0,I==10);
    }
    const auto Lips=Ink(0x975C50);
    const double Brow=Style==0?-.18:Style==2?.29:.06;
    const double Smile=Style==1?.24:Style==3?-.17:.0;
    for(double S:{-1.,1.}){
        // Narrow bridge with sloping sides and a separate nostril plane.
        B.Quad(Canvas,{0,-10.,3.2},{S*.76,-9.6,3.15},{S*1.68,-9.8,-1.92},
            {0,-12.05,-1.36},{S,-1.,0.},Skin*(S<0.?.89f:.98f));
        B.Face(Canvas,{0,-12.05,-1.36},{S*1.68,-9.8,-1.92},{0,-10.3,-2.62},{0,-1.,-1.},Skin*.67f);
        B.Rod(Canvas,{S*.71,-10.78,-2.15},{S*1.16,-10.39,-2.02},.14,.11,5,Hair);
        B.Rod(Canvas,{0,-10.07,-4.64},{S*2.08,-9.69,-4.46+Smile},.235,.11,6,Lips);
        B.Rod(Canvas,{0,-10.06,-4.97},{S*1.48,-9.75,-4.77+Smile},.19,.08,6,Lips*1.17f);
        if(Beard){
            B.Rod(Canvas,{0,-10.04,-3.84},{S*2.43,-9.56,-4.12},.38,.35,6,Hair);
            B.Rod(Canvas,{S*2.43,-9.56,-4.12},{S*3.1,-9.13,-6.14},.35,.72,6,Hair);
        }
        // Eyes sit under the brow. Narrow upper lash and a small catchlight.
        B.Blob(Canvas,{S*3.04,-8.98,1.49},{1.4,.53,.58},Ink(0xCCBEB0),10,4,0.);
        B.Blob(Canvas,{S*2.94,-9.47,1.51},{.53,.14,.56},Ink(Style%2?0x5C4532:0x394F4D),7,4,0.);
        B.Blob(Canvas,{S*2.94,-9.58,1.51},{.29,.12,.33},Deep,6,3,0.);
        B.Box(Canvas,{S*2.94+.14,-9.72,1.65},{.14,.06,.12},Ink(0xF5EFE1));
        B.Rod(Canvas,{S*1.71,-9.49,1.69},{S*3.24,-9.44,2.03},.085,.17,5,Hair);
        B.Rod(Canvas,{S*3.24,-9.44,2.03},{S*4.77,-8.41,1.63},.16,.09,5,Hair);
        B.Rod(Canvas,{S*1.27,-9.99,3.07+Brow},{S*4.05,-9.16,3.54},.35,.53,5,Hair);
        B.Rod(Canvas,{S*4.05,-9.16,3.54},{S*5.63,-7.77,3.1-Brow},.53,.17,5,Hair);
        B.Blob(Canvas,{S*7.95,-.27,-.28},{1.25,1.77,2.85},Skin,8,5,0.);
        B.Blob(Canvas,{S*8.95,-.7,-.11},{.37,.91,1.63},Skin*.60f,8,4,0.);
        B.Rod(Canvas,{S*7.59,-3.11,.36},{S*7.19,-3.41,6.06},.46,1.51,7,Hair);
        if(Style==3){
            // Thin frames, bridge and temple arms. The lenses are clear.
            B.Rod(Canvas,{0,-11.08,1.76},{S*1.27,-10.93,1.79},.19,.16,5,Deep);
            B.Rod(Canvas,{S*6.41,-9.41,1.87},{S*8.1,-.38,1.54},.21,.17,5,Deep);
            for(int K=0;K<12;K++){
                auto Rim=[S](int J){
                    const double A=J*PI/6.,T=FMath::Cos(A);
                    return FVector(S*(3.74+2.68*T),-10.27+.79*T,1.36+1.67*FMath::Sin(A));
                };
                B.Rod(Canvas,Rim(K),Rim(K+1),.16,.16,5,Deep);
            }
        }
    }
    B.Blob(Canvas,{0,3.47,4.64},{8.27,8.08,8.49},Hair,12,6,.035);
    if(Cold){
        TailorWinterCap(B,Style,Dye);
    }else{
        B.Blob(Canvas,{0,-1.78,8.63},{8.25,9.31,4.84},Hair,12,6,.05);
        for(int J=0;J<7;J++){
            const double X=J*1.86-5.8;
            const double Wave=Style==0?1.38:Style==1?-.91:Style==2?.36:2.26;
            const double Fall=Style==0?5.4:Style==1?4.7:Style==2?7.4:6.42;
            B.Rod(Canvas,{X,-8.4+.055*X*X,9.68},{X+Wave,-10.27+.051*X*X,Fall+.46*(J%3)},
                1.73,.47,6,Hair*(.90f+.07f*(J%3)));
            if(Style==1)B.Blob(Canvas,{X*.96,-6.84+.078*X*X,9.76},{2.53,3.94,3.62},
                Hair*(.91f+.08f*(J%3)),8,5,.063);
        }
    }
    TailorFinish(B);
}
static void TailorCoat(FBatch& B,FBatch& Frost,uint32 Style,bool Cold,bool bFirst,FLinearColor Dye)
{
    const auto Dark=Ink(0x202431),Trim=AvatarTrim(Style);
    const auto Cuff=Dye*.52f;
    const double P=Cold?1.:.88;
    // The hem overlaps the leg pair. Quilting follows the cut of each panel.
    auto Ring=[P](double H,double W,double D){return FClothRing{H,W*P,D*P,D*P*.97};};
    TailorBand(B,Ring(-36.,17.8,12.4),Ring(-32.,18.7,13.2),Cuff,true);
    for(int J=0;J<6;J++){
        const double Z=-32.+8.*J;
        constexpr double Widths[]={18.7,18.3,17.4,17.5,18.3,19.5,20.2};
        constexpr double Depths[]={13.2,13.3,12.8,13.1,13.7,14.4,14.3};
        const auto A=Ring(Z,Widths[J],Depths[J]),C=Ring(Z+8.,Widths[J+1],Depths[J+1]);
        const auto Mid=Ring(Z+3.8,Widths[J]+(Cold?.91:.21),Depths[J]+(Cold?.67:.15));
        const auto Panels=Style==3&&J>3?Dye*1.48f:Dye;
        TailorBand(B,A,Mid,Panels*(Cold?.87f:.97f));
        TailorBand(B,Mid,C,Panels);
        B.Rod(Canvas,{0,-A.Front-.81,Z},{0,-C.Front-.81,Z+8.},.79,.79,6,Dark);
        B.Rod(Canvas,{0,-A.Front-1.49,Z},{0,-C.Front-1.49,Z+8.},.19,.19,4,Trim);
    }
    TailorBand(B,Ring(16.,20.2,14.3),Ring(21.,20.4,13.1),Dye*1.08f);
    TailorBand(B,Ring(21.,20.4,13.1),Ring(25.3,15.,10.5),Dye*1.16f);
    TailorBand(B,Ring(25.3,15.,10.5),Ring(26.4,10.2,8.4),Dye,true,true);
    // Compact collar fixed to shoulders, not the head. Crop the local player's
    // rear hood to avoid entering the near plane while looking behind the seat.
    if(!bFirst){
        B.Rod(Canvas,{0,0,22.},{0,-.7,36.3},6.21,6.15,12,AvatarSkin(Style));
        if(Cold){
            B.Blob(Canvas,{0,11.3,18.3},{16.6,9.35,12.8},Cuff,12,7,.035);
            B.Blob(Canvas,{0,10.3,24.3},{14.1,8.71,7.26},Dye,12,6,.014);
        }
        TailorBand(B,{22.,12.61,11.3,10.8},{Cold?31.36:27.5,10.82,10.7,10.6},Cuff,false,true);
        if(Cold)TailorBand(B,{28.,11.9,11.8,11.7},{30.8,11.42,11.21,11.2},Dye,false,true);
    }
    B.Rod(Canvas,{0,-14.3*P-.87,16.},{0,-11.9,Cold&&!bFirst?29.:24.},.85,.85,6,Dark);
    const double ZipY=Cold?-14.67:-13.49;
    B.Box(Canvas,{0,ZipY,21.6},{1.36,1.12,3.51},Trim);
    B.Box(Canvas,{0,ZipY-.57,21.8},{.65,.32,1.93},Dark);
    for(double S:{-1.,1.}){
        B.Rod(Canvas,{S*6.8,-13.46*P,-11.7},{S*13.8,-10.26*P,-23.9},1.26,1.26,6,Cuff);
        B.Rod(Canvas,{S*6.8,-14.21*P,-11.7},{S*13.8,-11.08*P,-23.9},.46,.46,5,Dark);
        B.Rod(Canvas,{S*6.82,-14.86*P,-11.4},{S*7.07,-14.94*P,-14.4},.36,.28,5,Trim);
        if(Style==0||Style==3){
            auto Stripe=[&](int K,double H){
                const double A=.046+.198*K,X=FMath::Sin(A);
                const double Front=(Cold?15.42:14.81)*P;
                return FVector(S*X*20.8*P,-Front*FMath::Cos(A)*(1.+.21*X*X),H+2.7*X*X);
            };
            for(int K=0;K<6;++K)B.Quad(Canvas,Stripe(K,10.96),Stripe(K+1,10.96),
                Stripe(K+1,12.4),Stripe(K,12.4),{S,-1.,0.},Trim);
        }else{
            B.Box(Canvas,{S*10.15,-13.41*P,8.53},{10.63,2.21,10.14},Dye*.89f,S*.32);
            B.Box(Canvas,{S*10.15,-14.52*P,11.88},{11.03,1.12,2.74},Cuff,S*.32);
            B.Box(Canvas,{S*10.,-15.12*P,11.63},{.93,.77,.94},Trim,S*.32);
        }
        if(Cold){
            for(int J=0;J<10;J++){
                const double A=2.41*J+S,Width=J%3==0?1.18:.56;
                const double X=13.4+4.41*FMath::Cos(A),Y=4.47*FMath::Sin(A);
                Frost.Blob(Canvas,{X*S,Y,25.72-FMath::Max(0.,X-14.5)*.81},
                    {Width,Width*.82,.42},Ink(0xC8D6DE),5,3,.18);
            }
        }
    }
    TailorFinish(B);TailorFinish(Frost);
}
static void TailorHand(FBatch& B,double S,bool Cold,uint32 Style)
{
    const auto Main=Cold?Ink(0x2A2D35):AvatarSkin(Style);
    const auto Pad=Cold?Ink(0x494A4C):Main*.9f;
    B.Blob(Canvas,{1.71*S,.62,0.},{2.05,4.52,4.16},Main,11,6,.008);
    B.Blob(Canvas,{1.62*S,3.78,0.},{2.57,2.33,3.58},Main,9,5,.008);
    for(int I=0;I<4;I++){
        const double Z=2.73-I*1.82,X=2.18-.17*I,Reach=4.71-.25*FMath::Abs(I-1.)-.67*(I==3);
        const double R=.97-.065*I;
        const FVector Root(S*X,-1.12,Z),Joint(1.09*S,-Reach,Z),Bend(-1.59*S,-Reach+.27,Z-.17),Tip(-2.39*S,-Reach+1.84,Z-.28);
        B.Rod(Canvas,Root,Joint,R+.17,R,7,Main);
        B.Blob(Canvas,Joint,{R,R,R},Pad,7,4,0.);
        B.Rod(Canvas,Joint,Bend,R*.96,R*.92,7,Main);
        B.Rod(Canvas,Bend,Tip,R*.92,R*.81,7,Pad);
        B.Blob(Canvas,Tip,{R*.84,R*.84,R*.84},Pad,7,4,0.);
        if(Cold)B.Rod(Canvas,Root+FVector(S*.77,.14,0.),Joint+FVector(S*.7,.19,0.),.13,.14,4,Pad);
    }
    B.Rod(Canvas,{1.49*S,3.16,1.19},{-.89*S,1.31,3.79},1.83,1.24,8,Main);
    B.Rod(Canvas,{-.89*S,1.31,3.79},{-2.28*S,-1.45,3.32},1.24,.98,8,Pad);
    B.Blob(Canvas,{-2.28*S,-1.45,3.32},{.92,1.06,1.04},Pad,7,4,0.);
    if(Cold){
        B.Rod(Canvas,{1.14*S,2.42,0.},{1.14*S,4.33,0.},3.41,3.53,9,Pad);
        B.Box(Canvas,{4.33*S,3.37,.34},{.41,1.88,2.25},AvatarTrim(Style));
    }
    TailorFinish(B);
}
