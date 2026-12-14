// Garage 17. Work in metres. Only the floor geometry is clipped. The odometer,
// tyre contact plane and nav grid span the inspection pit's two wheel tracks.
static bool GarageVoid(FBatch& Surface,double X,double Y,double Step){
    constexpr double West=-109.54,East=-108.46,North=61.53,South=66.52;
    if(X>=East||Y>=South||X+Step<=West||Y+Step<=North)return false;
    auto Patch=[&](double A,double B,double C,double D){
        if(C-A>.0001&&D-B>.0001)
            Surface.Quad(Concrete,Foot(A,B),Foot(C,B),Foot(C,D),Foot(A,D),FVector::UpVector,Ink(0x736D63));
    };
    const double L=FMath::Max(West,X),R=FMath::Min(East,X+Step);
    Patch(X,Y,L,Y+Step);Patch(R,Y,X+Step,Y+Step);
    Patch(L,Y,R,North);Patch(L,South,R,Y+Step);
    return true;
}

static void MotorPit(FBatch& B,FBatch& Detail,FVector P){
    const auto Grey=Ink(0x646263),Frame=Ink(0x48433E),Plate=Ink(0x9E9B8C),Yellow=Ink(0xB99248);
    auto Slab=[&](double A,double D,double C,double E){
        B.Box(Concrete,P+FVector((A+C)*.5,(D+E)*.5,-.206),{C-A,E-D,.532},Ink(0x777571));
    };
    Slab(-3.09,-9.15,-.54,.15);Slab(.54,-9.15,6.09,.15);
    Slab(-.54,-9.15,.54,-6.47);Slab(-.54,-1.48,.54,.15);
    const auto Basin=P+FVector(0,-3.975,0.);
    B.Box(Concrete,Basin-Lift(1.812),{1.191,5.19,.151},Grey);
    for(double K:{-1.,1.}){
        B.Box(Concrete,Basin+FVector(.59*K,0,-.839),{.105,5.04,1.79},Ink(0x705D50));
        B.Box(Concrete,Basin+FVector(0,2.553*K,-.839),{1.145,.128,1.79},Ink(0x6E5548));
        B.Box(Zinc,Basin+FVector(.555*K,0,.068),{.083,5.08,.015},Frame);
        B.Box(Zinc,Basin+FVector(0,2.51*K,.068),{1.167,.067,.015},Frame);
        for(int I=0;I<19;++I)
            Detail.Box(Oxide,Basin+FVector(.561*K,I*.268-2.416,.079),{.084,.111,.009},Yellow);
        for(int I=0;I<12;++I)
            Detail.Box(Seam,Basin+FVector(.535*K,0.,-.098-.131*I),{.014,4.98,.014},Frame);
        for(double Side:{-1.,1.}){
            const auto Guard=Basin+FVector(K*.509,Side*1.253,-.592);
            Detail.Box(Zinc,Guard,{.073,.821,.192},Grey);
            Detail.Box(Paper,Guard+FVector(-K*.04,0,0),{.028,.718,.146},Ink(0xF4D59C));
            for(int I=-3;I<=3;++I)
                Detail.Box(Rust,Guard+FVector(-K*.057,.091*I,0),{.015,.009,.152},Frame);
        }
        const auto Ladder=Basin+FVector(.264*K,2.189,-1.738);
        B.Rod(Zinc,Ladder,Ladder+Lift(1.772),.029,.026,8,Yellow);
    }
    for(int I=0;I<6;++I){
        const auto Rung=Basin+FVector(-.272,2.19,-1.478+I*.268);
        Detail.Rod(Zinc,Rung,Rung+FVector(.544,0,0),.018,.018,8,Plate);
    }
    for(int I=0;I<26;++I)Detail.Box(Board,Basin+FVector(0,I*.176-2.275,-1.712),
        {.916,.151,.039},Ink(I%2?0x695343:0x564738));
    // A flush service handle on the east edge marks where E reaches the ladder.
    const auto Pull=P+FVector(1.15,-2.253,.074);
    Detail.Box(Oxide,Pull,{.844,.302,.018},Yellow);
    for(int I=-2;I<=2;++I)Detail.Box(Rust,Pull+FVector(.155*I,0,.014),{.069,.287,.009},Frame,.22);
}

static void WorkshopTools(FBatch& B,int I){
    const auto Alloy=Ink(0xB8BDBA),Dark=Ink(0x585B5B),Handle=Ink(0x973D29);
    if(I==0){
        for(int K=0;K<2;++K){
            const FVector U=K?FVector(0,0,1):FVector(1,0,0);
            B.Rod(Zinc,U*(-.202),U*.202,.011,.011,7,Alloy);
            for(double S:{-1.,1.})B.Rod(Zinc,U*(.166*S),U*(.211*S),.017,.02,6,Dark);
        }
        B.Rod(Zinc,{0,-.017,0},{0,.017,0},.023,.022,6,Dark);
    }else if(I==1){
        B.Box(Zinc,{0,0,0},{.033,.017,.23},Alloy);
        B.Box(Oxide,{0,.008,0},{.021,.004,.161},Dark);
        B.Rod(Zinc,{0,-.011,-.107},{0,.013,-.107},.034,.034,8,Alloy);
        B.Rod(Oxide,{0,-.014,-.107},{0,.014,-.107},.021,.021,6,Dark);
        for(double S:{-1.,1.})B.Rod(Zinc,{0,0,.091},{S*.032,0,.144},.021,.011,6,Alloy);
    }else{
        B.Rod(Board,{0,0,-.18},{0,0,.151},.018,.013,8,Ink(0xB58452));
        B.Rod(Rust,{-.075,0,.136},{.075,0,.136},.042,.042,10,Dark);
        B.Rod(Canvas,{0,0,-.183},{0,0,-.057},.021,.019,9,Handle);
    }
}

void WorkshopBench(FBatch& B,FVector P){
    const auto Tint=Ink(0x36544B),Frame=Ink(0x473F3D),Metal=Ink(0xA7A595),PaperTint=Ink(0xE2DABB);
    const auto Hub=P+FVector(2.6,-8.14,0);
    B.Box(Board,Hub+Lift(.893),{2.52,.829,.127},Ink(0x8B6540));
    for(double I:{-1.,1.})for(double K:{-1.,1.})
        B.Box(Oxide,Hub+FVector(1.157*I,.315*K,.465),{.083,.081,.832},Tint);
    B.Box(Board,Hub+Lift(.238),{2.429,.681,.083},Ink(0x78523D));
    B.Box(Oxide,Hub+FVector(0,-.418,1.494),{2.519,.094,.971},Tint);
    for(int I=-14;I<15;++I)for(int J=-2;J<3;++J)
        B.Box(Rust,Hub+FVector(.081*I,-.362,1.5+.137*J),{.013,.018,.012},Frame);
    for(int I=0;I<3;++I){
        FBatch Tool;
        WorkshopTools(Tool,I);
        const auto Hook=Hub+FVector((I-1)*.52,-.291,1.523);
        B.Rod(Zinc,Hook+FVector(0,-.09,.041),Hook+FVector(0,.026,.041),.009,.008,5,Metal);
        QuarterProps.Tools[I]=Emit(Tool,nullptr,Hook);
        QuarterProps.Tools[I]->SetCullDistance(1400.f);
    }
    B.Box(Zinc,Hub+FVector(0,-.248,1.98),{2.51,.384,.069},Metal);
    B.Box(Paper,Hub+FVector(0,-.179,1.932),{1.728,.073,.046},PaperTint);
    for(int I=0;I<6;++I){
        const auto Tote=Hub+FVector((I-2.52)*.368,0,.392);
        B.Box(Rust,Tote,{.333,.559,.21},Ink(I%3?0x3B4C55:0x9C6033));
        B.Box(Paper,Tote+FVector(0,.286,0),{.198,.013,.072},PaperTint);
        B.Box(Rust,Tote+FVector(0,.294,.009),{.132,.006,.018},Frame);
    }
    const auto Vise=Hub+FVector(.956,.174,1.038);
    B.Rod(Zinc,Vise-Lift(.079),Vise,.079,.065,8,Frame);
    for(double K:{-1.,1.})B.Box(Oxide,Vise+FVector(K*.083,0,.065),{.099,.185,.127},Ink(0x304656));
    B.Rod(Zinc,Vise+FVector(-.157,0,.023),Vise+FVector(.212,0,.023),.013,.013,8,Metal);
    B.Rod(Zinc,Vise+FVector(.21,0,-.079),Vise+FVector(.21,0,.136),.011,.011,6,Metal);
    // Calendar page. A stylised two-door car above seven columns of dates.
    const auto Page=P+FVector(-1.655,-8.799,1.755);
    B.Box(Paper,Page,{.673,.044,.904},PaperTint);
    B.Box(Canvas,Page+FVector(0,.025,.267),{.637,.01,.309},Ink(0x466278));
    B.Box(Oxide,Page+FVector(0,.039,.249),{.468,.012,.09},Ink(0xBD4734));
    B.Box(Canvas,Page+FVector(.047,.039,.316),{.262,.013,.063},Ink(0xB1CED0));
    for(double K:{-1.,1.})B.Rod(Rust,Page+FVector(K*.149,.035,.206),Page+FVector(K*.149,.057,.206),.047,.047,8,Frame);
    StreetType(B,TEXT("ЯНВАРЬ"),Page+FVector(0,.031,.044),.39,.081,1.,0x94332A);
    for(int I=0;I<31;++I)B.Box(Paper,Page+FVector((I%7-3)*.082,.031,-.052-.08*(I/7)),
        {.043,.014,.042},Ink((I%7>=5||I<8)?0x9B392D:0x4C4D49));
    const auto Rack=P+FVector(-2.569,-4.64,.073);
    for(int J=0;J<3;++J){
        B.Box(Board,Rack+Lift(.089+J*.427),{.387,1.558,.049},Frame);
        for(int I=0;I<8;++I){
            const auto Spray=Rack+FVector(.038,(I-3.5)*.178,.12+J*.427);
            const uint32 C[]={0x385779,0x84292F,0xD6BF8B,0x24533D,0x623747,0x494D57,0xE4CDB0,0xAA7639};
            B.Rod(Zinc,Spray,Spray+Lift(.183),.045,.045,8,Metal);
            B.Rod(Paper,Spray+Lift(.043),Spray+Lift(.151),.047,.047,8,Ink(C[(I+J*2)%8]));
            B.Rod(Oxide,Spray+Lift(.181),Spray+Lift(.228),.042,.04,8,Ink(C[(I+J*2)%8]));
        }
    }
    for(double K:{-1.,1.})B.Box(Zinc,Rack+FVector(-.096,.734*K,.691),{.044,.074,1.36},Metal);
    StreetType(B,TEXT("ЭМАЛЬ"),Rack+FVector(.047,0,1.424),.676,.13,-1.,0xE5CDA4,Paper,true);
    B.Box(Board,Rack+FVector(.023,0,1.416),{.038,.97,.221},Tint);
}

void GarageEvening(FBatch& B,FVector P){
    const auto Ivory=Ink(0xD4D4BA),Black=Ink(0x282728),Dark=Ink(0x403738),Woodwork=Ink(0x76492F);
    const auto Cool=P+FVector(-2.39,-7.645,.065);
    B.Box(Oxide,Cool+Lift(.097),{.698,.643,.172},Dark);
    B.Box(Canvas,Cool+FVector(0,-.309,.905),{.696,.066,1.58},Ivory);
    for(double K:{-1.,1.})B.Box(Oxide,Cool+FVector(.345*K,0,.919),{.054,.656,1.68},Ivory);
    B.Box(Oxide,Cool+Lift(1.742),{.741,.706,.082},Ivory);
    for(int I=0;I<5;++I){
        const auto Shelf=Cool+Lift(.188+.306*I);
        B.Box(Paper,Shelf,{.663,.614,.039},Ivory);
        for(int J=0;J<4;++J){
            const auto Bottle=Shelf+FVector(.136*(J-1.5),.091,.018);
            if(I==0||I==3){
                B.Box(Canvas,Bottle+Lift(.086),{.122,.221,.173},Ink(J%2?0x9E4D47:0x729459));
                B.Box(Paper,Bottle+FVector(0,.112,.096),{.104,.012,.057},Ivory);
            }else{
                const auto Tint=Ink((I+J)%2?0x3D5A36:0x755137);
                B.Rod(Glass,Bottle,Bottle+Lift(.164),.045,.044,8,Tint);
                B.Rod(Paper,Bottle+Lift(.029),Bottle+Lift(.118),.046,.046,8,Ink(I==2?0x84944A:0xC5AC6F));
                B.Rod(Glass,Bottle+Lift(.162),Bottle+Lift(.205),.044,.021,8,Tint);
                B.Rod(Glass,Bottle+Lift(.201),Bottle+Lift(.254),.021,.021,8,Tint);
                B.Rod(Zinc,Bottle+Lift(.25),Bottle+Lift(.264),.023,.023,7,Ivory);
            }
        }
    }
    FBatch Door;
    Door.Box(Rust,{.35,0,.914},{.726,.058,1.667},Black);
    Door.Box(Oxide,{.35,.034,.913},{.724,.086,1.67},Ivory);
    Door.Box(Zinc,{.632,.116,.904},{.031,.076,.412},Ink(0x9E9588));
    Door.Box(Zinc,{.202,.086,1.552},{.361,.02,.081},Ink(0xABA898));
    StreetType(Door,TEXT("БИРЮСА"),{.201,.103,1.55},.293,.049,1.,0x3F4A4E);
    for(int I=0;I<5;++I){
        const auto Magnet=FVector(.136+(I%3)*.131,.093,1.33-I*.117);
        Door.Box(Paper,Magnet,{.116,.016,.096},Ink(I%2?0x725F7B:0x56797E),.02);
        Door.Box(Canvas,Magnet+FVector(.016,.01,-.007),{.069,.012,.017},Ivory);
    }
    QuarterProps.Biryusa=Emit(Door,nullptr,Cool+FVector(-.35,.343,0));
    QuarterProps.Biryusa->SetCullDistance(2000.f);
    // A woven wall hanging behind the sofa. Joined strips avoid a large
    // texture, and the weave is only present in the short-range batch.
    const auto Carpet=P+FVector(5.828,-3.501,1.846);
    B.Box(Canvas,Carpet,{.052,3.407,1.593},Ink(0x6E2523));
    for(double K:{-1.,1.}){
        B.Box(Canvas,Carpet+FVector(-.031,0,K*.724),{.013,3.24,.033},Ink(0xD99B5E));
        B.Box(Canvas,Carpet+FVector(-.031,K*1.592,0),{.013,.044,1.485},Ivory);
        for(int I=0;I<32;++I)
            B.Box(Canvas,Carpet+FVector(-.033,(I-15.5)*.094,K*.63),{.018,.046,.078},Ink(I%2?0xC7B171:0xB26438));
    }
    for(int M=-1;M<=1;++M)for(int J=-7;J<=7;++J){
        const double Span=(8-FMath::Abs(J))*.107;
        const auto Row=Carpet+FVector(-.034,M*.934,J*.069);
        B.Box(Canvas,Row,{.014,Span,.072},Ink(0xD49649));
        if(Span>.26)B.Box(Canvas,Row+FVector(-.012,0,0),{.014,Span-.225,.073},Ink(0x373E4B));
        if(Span>.53)B.Box(Canvas,Row+FVector(-.026,0,0),{.016,Span-.498,.074},Ivory);
    }
    // A curved CRT frame and VCR. Each preset has a modelled still, then a
    // separate scan line wobbles over it at reduced update frequency.
    const auto CRT=P+FVector(4.34,-.616,1.056);
    B.Box(Board,CRT-Lift(.647),{1.379,.637,.681},Woodwork);
    for(double K:{-1.,1.}){
        B.Box(Board,CRT+FVector(K*.335,-.332,-.642),{.651,.032,.577},Ink(0x946142));
        B.Box(Zinc,CRT+FVector(K*.079,-.364,-.531),{.037,.044,.126},Ivory);
    }
    B.Box(Oxide,CRT,{1.027,.541,.626},Black);
    B.Box(Board,CRT+FVector(0,-.195,0),{1.038,.179,.619},Woodwork);
    const auto Tube=CRT+FVector(.088,-.292,.009);
    B.Box(Rust,Tube,{.783,.044,.539},Black);
    B.Box(Glass,Tube+FVector(0,-.031,0),{.727,.031,.491},Ink(0x343637));
    for(int I=0;I<14;++I)
        B.Box(Oxide,CRT+FVector(-.401,-.291,-.246+I*.021),{.141,.017,.011},Dark);
    for(double K:{.107,.194})B.Rod(Zinc,CRT+FVector(-.411,-.287,K),CRT+FVector(-.411,-.331,K),.032,.034,9,Ivory);
    B.Box(Oxide,CRT+Lift(.361),{.702,.437,.093},Ink(0x2A3337));
    B.Box(Rust,CRT+FVector(.067,-.218,.366),{.33,.012,.044},Black);
    for(int I=0;I<4;++I)B.Box(Paper,CRT+FVector(-.147-I*.047,-.229,.362),{.034,.009,.021},Ivory);
    const uint32 Bars[]={0xE0DDB7,0xCCAE3C,0x5FBCB7,0x539E63,0x995888,0xAB3D2B,0x335889};
    for(int I=0;I<3;++I){
        FBatch Picture;
        auto Pixel=[&](double X,double Z,double W,double H,uint32 Tint,double Depth){
            Picture.Box(Glass,Tube+FVector(-X,-.051-Depth,Z),{W,.004,H},Ink(Tint));
        };
        if(I==2){
            for(int J=-3;J<=3;++J)Pixel(J*.1,.017,.101,.398,Bars[J+3],.001);
            for(int J=-3;J<=3;++J)Pixel(J*.1,-.201,.101,.037,0x131313*(J+4),.002);
        }else{
            Pixel(0,0,.704,.457,I?0x556F7F:0xC67F66,.001);
            Pixel(.214,.121,.073,.069,I?0xE1E9EB:0xEFBC75,.005);
            for(int J=-8;J<=8;++J){
                const double Tall=.087+.105*FMath::Square(FMath::Sin(J*13.8+I));
                Pixel(.041*J,-.143+.5*Tall,.042,Tall,I?0x39464B:0x59464D,.007);
                for(int N=0;N<3;++N)Pixel(J*.041+.005,-.107+.025*N,.013,.008,0xF5C265,.012);
            }
            Pixel(0,-.162,.694,.124,0x41444A,.016);
            for(int J=-4;J<=4;++J)Pixel(.071*J,-.178,.047,.006,0xB9B0A1,.019);
            StreetType(Picture,I?TEXT("ВЕСТИ"):TEXT("УРАЛ"),Tube+FVector(.191,-.071,.153),.254,.064,-1.,0xF4EEE0);
        }
        auto* Mesh=Emit(Picture);Mesh->SetCullDistance(1300.f);Mesh->SetVisibility(false);Mesh->SetCastShadow(false);
        QuarterProps.Program[I]=Mesh;
    }
    // A passing sedan for the regional road reports. All pixels belong to
    // one component. The horizontal motion uses the shared program clock.
    FBatch Broadcast;
    const auto Studio=Tube+FVector(0.,-.073,-.126);
    Broadcast.Box(Glass,Studio,{.137,.003,.031},Ink(0xDB623C));
    Broadcast.Box(Glass,Studio+Lift(.023),{.078,.003,.019},Ink(0xD4DDD6));
    Broadcast.Box(Glass,Studio+Lift(.034),{.081,.003,.005},Ink(0xDB623C));
    Broadcast.Box(Glass,Studio+FVector(.005,-.002,.021),{.006,.002,.023},Black);
    for(double K:{-1.,1.}){
        Broadcast.Box(Glass,Studio+FVector(.045*K,-.003,-.015),{.025,.003,.021},Black);
        Broadcast.Box(Glass,Studio+FVector(.045*K,-.005,-.015),{.011,.002,.01},Ivory);
        Broadcast.Box(Glass,Studio+FVector(.064*K,-.003,.003),{.009,.003,.009},K<0.?Ivory:Ink(0x982D27));
    }
    QuarterProps.TVCar=Emit(Broadcast);QuarterProps.TVCar->SetVisibility(false);
    QuarterProps.TVCar->SetCullDistance(1200.f);QuarterProps.TVCar->SetCastShadow(false);
    FBatch Tracking;
    Tracking.Box(Glass,Tube+FVector(0.,-.081,0.),{.69,.004,.007},Ink(0xB4C9CA));
    QuarterProps.Scan=Emit(Tracking);QuarterProps.Scan->SetCastShadow(false);
    const auto Tape=P+FVector(5,-7,1.446);
    for(int I=0;I<3;++I){
        FBatch Spool;
        const auto At=Tape+FVector((I-1)*.172,0,.005);
        Spool.Box(Rust,At,{.141,.087,.021},Black);
        Spool.Box(Canvas,At+Lift(.011),{.117,.067,.006},Ink(I==0?0xCC604A:I==1?0xE8D891:0x6290A1));
        for(double K:{-.032,.032})Spool.Rod(Paper,At+FVector(K,0,.014),At+FVector(K,0,.02),.013,.013,8,Ivory);
        QuarterProps.Tapes[I]=Emit(Spool);QuarterProps.Tapes[I]->SetCullDistance(930.f);
    }
    // The local exchange shares a pin with the workshop in the breakers yard.
    FBatch Notices;
    const auto Sign=Foot(-417.93,1015.92);
    for(double K:{-.568,.568})Notices.Box(Rust,Sign+FVector(K,0,.921),{.081,.089,2.033},Black);
    Notices.Box(Board,Sign+Lift(1.292),{1.337,.103,1.102},Woodwork);
    Notices.Box(Oxide,Sign+Lift(1.86),{1.431,.376,.071},Dark);
    StreetType(Notices,TEXT("АВТОРЫНОК"),Sign+FVector(0,-.067,1.675),1.2,.186,-1.,0xF2CB8B);
    for(int I=0;I<4;++I){
        const auto Sheet=Sign+FVector((I-1.5)*.303,-.066,1.249+.033*FMath::Sin(I*3.35));
        Notices.Box(Paper,Sheet,{.26,.014,.402},Ivory);
        for(int J=0;J<5;++J)Notices.Box(Canvas,Sheet+FVector(0,-.013,.117-.037*J),{.147+.014*J,.012,.01},Dark);
        for(int J=0;J<6;++J)Notices.Box(Paper,Sheet+FVector((J-2.5)*.043,0.,-.233),{.036,.013,.114},Ivory);
    }
    Emit(Notices)->SetCullDistance(7100.f);
}

void GarageProps(FVector P){
    const auto Black=Ink(0x262625),Iron=Ink(0x585B5B),Woodwork=Ink(0x977257),Red=Ink(0x8D3533);
    const FVector Stations[]={{3.32,-1.76,0},{2.39,-5.88,0},{3.33,-4.28,0}};
    for(int I=0;I<3;++I){
        FBatch Prop;
        const double Height=I==0?.475:I==1?.823:.755,W=I==0?.4:I==1?.63:.871;
        Prop.Box(Board,{0,0,Height-.041},{W,W,.082},I==1?Iron:Woodwork);
        for(double K:{-1.,1.})for(double M:{-1.,1.}){
            const auto Axis=FVector(K*W*.377,M*W*.377,.076);
            if(I==1)Prop.Rod(Rust,Axis-FVector(.021,0,-.041),Axis+FVector(.021,0,.041),.045,.045,8,Black);
            else Prop.Rod(Board,Axis,Axis+Lift(Height-.126),.033,.026,5,Ink(0x704D35));
        }
        if(I==1){
            Prop.Box(Oxide,{0,0,.435},{.611,.59,.548},Red);
            for(int J=0;J<5;++J){
                Prop.Box(Oxide,{0,.303,.238+J*.101},{.55,.037,.089},Ink(0xAF4F3D));
                Prop.Box(Zinc,{0,.327,.259+J*.101},{.422,.038,.022},Iron);
            }
        }else{
            Prop.Box(Board,{0,0,Height-.113},{W*.87,W*.87,.069},Ink(0x604938));
            Prop.Box(Canvas,{.076,.054,Height+.003},{W*.49,W*.46,.004},I?Ink(0xDDD49F):Red,.24);
        }
        QuarterProps.Furniture[I]=Emit(Prop,nullptr,P+Stations[I]);QuarterProps.Furniture[I]->SetCullDistance(2600.f);
    }
    FBatch Cover,Jack,Arm,Wheel;
    const auto Basin=P+FVector(0,-3.975,0.);
    for(int I=0;I<25;++I){
        Cover.Box(Board,Basin+FVector(0,(I-12)*.1996,.025),{1.077,.193,.079},Ink(I%2?0x765741:0x907051));
        if(I%4==0)for(double K:{-.45,.45})Cover.Rod(Zinc,Basin+FVector(K,(I-12)*.1996,.063),
            Basin+FVector(K,(I-12)*.1996,.069),.011,.011,5,Iron);
    }
    QuarterProps.Cover=Emit(Cover);QuarterProps.Cover->SetCullDistance(11700.f);
    const auto Base=Basin+FVector(1.104,.882,.092);
    Jack.Box(Oxide,Base,{.607,.247,.067},Red);
    for(double K:{-.191,.191}){
        const auto Axle=Base+FVector(K,0,.037);
        Jack.Rod(Rust,Axle-FVector(0,.154,0),Axle+FVector(0,.154,0),.059,.059,10,Black);
    }
    Jack.Rod(Zinc,Base+FVector(.28,0,.016),Base+FVector(.51,0,.64),.018,.018,8,Iron);
    Jack.Rod(Rust,Base+FVector(.51,0,.64),Base+FVector(.551,0,.751),.021,.02,8,Black);
    Arm.Rod(Oxide,Base-FVector(.136,0,-.031),Base-FVector(.136,0,-.167),.066,.061,10,Red);
    Arm.Rod(Rust,Base-FVector(.136,0,-.151),Base-FVector(.136,0,-.185),.083,.083,10,Black);
    QuarterProps.Jack=Emit(Jack);QuarterProps.Jack->SetCullDistance(2100.f);
    QuarterProps.Piston=Emit(Arm);QuarterProps.Piston->SetCullDistance(2100.f);
    WorkshopWheel(Wheel,{0,0,.081},true);
    for(int I=0;I<2;++I){
        QuarterProps.Spare[I]=Emit(Wheel,nullptr,P+FVector(I?1.683:14.344,-5.473,0));
        QuarterProps.Spare[I]->SetVisibility(false);QuarterProps.Spare[I]->SetCullDistance(2300.f);
    }
    QuarterProps.BasinLight=TownInteriorLight(Basin-Lift(.714),36.f,297.f);
    QuarterProps.BasinLight->SetLightColor(Ink(0xFFD58D),false);
    QuarterProps.BasinLight->SetVisibility(false);
    // Name and two independent numeral meshes. Changing a number neither
    // creates components nor relies on a font with Cyrillic glyphs.
    const TCHAR* Clubs[]={TEXT("ВОСХОД"),TEXT("ЮЖНЫЙ УРАЛ"),TEXT("БРИГАДА"),TEXT("МОТОР"),TEXT("ТИХИЙ ДВОР"),TEXT("СЕВЕР")};
    const TCHAR* Digits[]={TEXT("0"),TEXT("1"),TEXT("2"),TEXT("3"),TEXT("4"),TEXT("5"),TEXT("6"),TEXT("7"),TEXT("8"),TEXT("9")};
    for(int I=0;I<6;++I){
        FBatch Nameplate;
        StreetType(Nameplate,Clubs[I],P+FVector(1.5,.232,3.337),4.21,.416,1.,0xF5E9CE);
        auto* Mesh=Emit(Nameplate);Mesh->SetVisibility(I==0);Mesh->SetCullDistance(8800.f);Mesh->SetCastShadow(false);
        QuarterProps.Plates[I]=Mesh;
    }
    for(int I=0;I<2;++I)for(int J=0;J<10;++J){
        FBatch Numeral;
        StreetType(Numeral,Digits[J],P+FVector(3.887+.656*I,.151,1.71),.56,.871,1.,0xE5DAC4);
        auto* Mesh=Emit(Numeral);Mesh->SetVisibility(I?J==7:J==1);Mesh->SetCullDistance(6600.f);Mesh->SetCastShadow(false);
        QuarterProps.Digits[I][J]=Mesh;
    }
}

void UpdateWorkshop(const JPtr& TownState,double Now,bool Supply){
    auto& Q=QuarterProps;
    const auto State=Obj(TownState,TEXT("shop"));
    if(!Q.Cover||!State)return;
    const int Sign=int(Num(State,TEXT("sign"))),Number=int(Num(State,TEXT("number"),17.));
    if(Sign!=Q.Current||Number!=Q.Number){
        for(int I=0;I<6;++I)Q.Plates[I]->SetVisibility(I==Sign);
        for(int J=0;J<10;++J){
            Q.Digits[0][J]->SetVisibility(J==Number/10);
            Q.Digits[1][J]->SetVisibility(J==Number%10);
        }
        Q.Current=Sign;Q.Number=Number;
    }
    const double Pump=Num(State,TEXT("jack"));
    Q.LiftArms->SetRelativeLocation(FVector(0.,0.,100.*Num(State,TEXT("rise"))));
    Q.Piston->SetRelativeLocation(FVector(0.,0.,Pump*60.));
    const bool Open=Flag(State,TEXT("deck"));
    Q.Cover->SetVisibility(!Open);Q.BasinLight->SetVisibility(Supply&&Open);
    if(Now<Q.NextDecor&&Q.NextDecor-Now<.1)return;
    Q.NextDecor=Now+.04;
    const auto Props=Array(State,TEXT("props"));
    for(int I=0;I<3&&I<Props.Num();++I){
        const auto F=Props[I]->AsObject();
        Q.Furniture[I]->SetRelativeLocationAndRotation(Unreal(Foot(Num(F,TEXT("x")),Num(F,TEXT("z"))))*100.,
            FRotator(0.,90.*Num(F,TEXT("angle")),0.));
    }
    const double Reach=Ease(0.,.37,Now-Num(State,TEXT("changed"),-2.));
    Q.Biryusa->SetRelativeRotation(FRotator(0.,99.*(Flag(State,TEXT("cold"))?Reach:1.-Reach),0.));
    const auto Pegs=Array(State,TEXT("loose"));
    const auto Bench=Foot(-106.4,59.86);
    for(int I=0;I<3;++I){
        Q.Tapes[I]->SetVisibility(I!=int(Num(State,TEXT("cassette")))||!Flag(TownState,TEXT("garageRadio")));
        const int Pick=I<Pegs.Num()?int(Pegs[I]->AsNumber()):0;
        Q.Tools[I]->SetVisibility(Pick!=4);
        if(Pick==4)continue;
        const auto At=Pick?Bench+FVector((Pick-2)*.556,.07,1.005):Bench+FVector((I-1)*.52,-.291,1.523);
        Q.Tools[I]->SetRelativeLocationAndRotation(Unreal(At)*100.,FRotator(Pick?90.:0.,0.,0.));
    }
    Q.Jack->SetVisibility(Pump>.001);Q.Piston->SetVisibility(Pump>.001);
    for(int I=0;I<2;++I)Q.Spare[I]->SetVisibility((int(Num(State,TEXT("looseWheel")))&(1<<I))!=0);
    const int Channel=Supply?int(Num(State,TEXT("channel"))):0;
    for(int I=0;I<3;++I)Q.Program[I]->SetVisibility(Channel==I+1);
    const double CarTime=FMath::Fmod(Now*(Channel==1?.37:.25),1.);
    Q.TVCar->SetVisibility((Channel==1||Channel==2)&&CarTime<.87);
    if(Channel==1||Channel==2)Q.TVCar->SetRelativeLocation(FVector(0.,27.5-63.*CarTime,0.));
    Q.Scan->SetVisibility(Channel>0);
    if(Channel>0){
        const double Interference=FMath::Sin(Now*47.);
        Q.Scan->SetRelativeLocation(FVector(0.,.61*Interference,40.*FMath::Fmod(.73*Now,1.)-20.));
    }
}
