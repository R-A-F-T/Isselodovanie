// Regional delivery and maintenance fleet. Three axles sit under a common
// cab-over frame, with separate bodies for the different road services.
void FreightCoachwork(FBatch& B,FBatch& Heads,FBatch& Red,FBatch Signals[2],
                      FBatch& Snow,FBatch& Beacon,const FString& Model,
                      double W,double L,FLinearColor Livery){
    const bool Blade=Model==TEXT("plough"),Tank=Model==TEXT("tanker");
    const auto Paint=Blade?Ink(0xD6782A):Tank?Ink(0x9EAE98):Livery;
    const auto Iron=Ink(0x3A3D3C),Steel=Ink(0x9B9A90),Rubber=Ink(0x222527);
    const double Cab=-L+1.12,Mid=1.27,Length=L*2.-2.69;
    B.Box(Rust,{0.,0.,.71},{1.58,L*2.-.31,.375},Iron);
    B.Box(Zinc,{0.,Cab,1.43},{W*1.76,2.13,.91},Paint);
    B.Box(Rust,{0.,Cab+.21,2.2},{W*1.73,1.77,.98},Rubber);
    B.Box(Zinc,{0.,Cab+.11,2.74},{W*1.88,2.08,.16},Paint);
    B.Box(Zinc,{0.,Cab+.11,2.81},{W*1.76,1.96,.14},Paint);
    Snow.Box(Canvas,{0.,Cab+.16,2.881},{W*1.58,1.81,.062},Ink(0xD3DFDF));
    B.Box(Rust,{0.,-L+.013,1.278},{1.64,.173,.66},Iron);
    for(int I=0;I<6;++I)
        B.Box(Zinc,{0.,-L-.086,1.031+I*.095},{1.56,.025,.025},I%2?Steel:Rubber);
    B.Box(Zinc,{0.,-L-.105,1.466},{.264,.036,.087},Steel);
    B.Box(Zinc,{0.,-L-.038,.693},{W*1.96,.174,.391},Iron);
    B.Box(Zinc,{0.,L-.031,.703},{W*1.992,.125,.301},Iron);
    for(double Side:{-1.,1.}){
        const auto GlassTint=Ink(0x43575D);
        const double X=Side*W;
        B.Quad(Glass,{0.,-L+.021,1.82},{X*.913,-L+.021,1.82},{X*.887,-L+.231,2.66},
            {0.,-L+.231,2.66},{0.,-1.,.22},GlassTint);
        B.Rod(Rust,{0.,-L+.008,1.79},{0.,-L+.212,2.683},.029,.026,6,Iron);
        B.Rod(Rust,{X*.289,-L+.004,1.804},{X*.786,-L+.051,2.057},.019,.011,5,Rubber);
        B.Quad(Glass,{X*.914,-L+.021,1.82},{X*.887,-L+.231,2.66},
            {X*.887,Cab+.561,2.66},{X*.914,Cab+.57,1.82},{Side,0.,0.},GlassTint);
        B.Rod(Zinc,{X*.93,-L+.018,1.79},{X*.893,-L+.221,2.68},.069,.048,6,Paint);
        B.Box(Zinc,{X*.882,Cab+.801,2.19},{.11,.48,.972},Paint);
        B.Box(Zinc,{X*.897,Cab,1.469},{.151,2.081,.699},Paint);
        B.Box(Rust,{X*.967,Cab+.308,1.661},{.029,.174,.054},Rubber);
        B.Rod(Rust,{X*.93,-L+.297,2.376},{X*1.094,-L+.284,2.317},.028,.028,5,Rubber);
        B.Box(Rust,{X*1.11,-L+.285,2.156},{.231,.123,.414},Rubber);
        B.Box(Glass,{X*1.11,-L+.354,2.155},{.216,.026,.389},Ink(0x9DACAD));
        B.Box(Rust,{X*.864,Cab+.126,1.038},{.365,1.17,.126},Rubber);
        for(double Z:{.54,.795})B.Box(Zinc,{X*.84,Cab-.722,Z},{.321,.412,.071},Steel);
        for(double Y:{L-1.08,L-2.22}){
            B.Box(Rust,{X*.84,Y,1.039},{.405,1.11,.081},Rubber);
            B.Box(Rust,{X*.84,Y+.538,.647},{.399,.057,.707},Rubber);
        }
        B.Box(Zinc,{X*.816,-L+2.874,.745},{.415,.832,.426},Steel);
        B.Box(Rust,{X*.816,-L+2.868,.736},{.437,.093,.463},Rubber);
        B.Box(Glass,{X*.715,-L-.121,.821},{.412,.041,.19},Ink(0xDADACE));
        B.Box(Glass,{X*.744,L+.05,.71},{.454,.034,.193},Ink(0x9C2926));
        Heads.Box(Glass,{X*.715,-L-.145,.821},{.39,.021,.163},Ink(0xFFF6D6));
        Red.Box(Glass,{X*.744,L+.071,.704},{.37,.024,.128},Ink(0xEB4831));
        auto& Flash=Signals[Side>0.?1:0];
        Flash.Box(Glass,{X*.921,-L-.145,.821},{.094,.019,.182},Ink(0xFFAE2A));
        Flash.Box(Glass,{X*.914,L+.075,.71},{.13,.021,.182},Ink(0xFFAE2A));
        for(double Y:{-L+2.78,1.24,L-.21})
            B.Box(Glass,{X,Y,1.21},{.045,.141,.064},Ink(0xD98F29));
    }
    for(double Side:{-1.,1.})
        B.Box(Paper,{0.,Side*(L+.136),.58},{.49,.025,.119},Ink(0xD9D8C0));
    B.Box(Zinc,{0.,Mid,1.17},{W*1.981,Length+.168,.168},Iron);
    if(Tank){
        // Insulated milk tank, bands, access walk and rear ladder.
        const auto Milk=Ink(0xD4D3BC);
        B.Rod(Zinc,{0.,Mid-Length*.5,2.254},{0.,Mid+Length*.5,2.254},1.066,1.066,20,Milk);
        for(double Side:{-1.,1.}){
            const auto Wall=FVector(0,Mid+Side*Length*.5,2.254);
            B.Rod(Zinc,Wall,Wall+FVector(0.,Side*.175,0.),1.073,.793,20,Milk);
            B.Box(Oxide,{Side*1.075,Mid,2.201},{.039,Length-.18,.186},Ink(0x47848D));
            B.Box(Zinc,{Side*.306,L+.116,2.128},{.048,.086,2.501},Steel);
        }
        for(int I=-2;I<=2;++I){
            const double Y=Mid+I*Length*.217;
            B.Rod(Zinc,{0.,Y-.045,2.254},{0.,Y+.045,2.254},1.096,1.096,20,Iron);
            if(I%2)B.Rod(Zinc,{0.,Y,3.291},{0.,Y,3.492},.266,.321,12,Steel);
        }
        for(int I=0;I<9;++I)B.Box(Zinc,{0.,L+.113,1.14+I*.259},{.636,.09,.062},Steel);
        B.Box(Zinc,{.531,Mid,3.286},{.434,Length,.074},Steel);
        Snow.Box(Canvas,{.548,Mid,3.345},{.384,Length-.204,.079},Ink(0xD7E0E2));
    }else if(Blade){
        // Sand hopper and dual beacon. The blade is parked in the depot in
        // summer. Its curved profile, abrasion strip and edge flags are one
        // seasonal batch attached to the cab, not part of the track.
        B.Box(Rust,{0.,Mid,1.626},{1.97,Length,.822},Ink(0xAF5D24));
        B.Box(Zinc,{0.,Mid,2.038},{2.193,Length+.061,.105},Iron);
        B.Blob(Trail,{0.,Mid,2.044},{1.06,Length*.49,.576},Ink(0xAB895E),13,5,.099);
        for(double Side:{-1.,1.}){
            for(int I=0;I<5;++I)
                B.Box(Zinc,{Side*.989,Mid+(I-2)*.212*Length,1.688},{.091,.084,.813},Paint);
            B.Box(Rust,{Side*.823,Cab-.265,2.926},{.284,.284,.091},Iron);
            Beacon.Rod(Glass,{Side*.823,Cab-.265,2.96},{Side*.823,Cab-.265,3.15},.129,.105,9,Ink(0xFFB32E));
            Snow.Rod(Rust,{Side*.66,-L+.421,.36},{Side*.911,-L-.322,.401},.063,.059,7,Iron);
            Snow.Rod(Zinc,{Side*1.265,-L-.472+Side*.16,.589},
                {Side*1.265,-L-.472+Side*.16,1.136},.021,.021,5,Ink(0xE76028));
        }
        auto Edge=[&](int Row,double Side){
            const double U=Row*.25;
            return FVector(Side*1.295,-L-.488+Side*.16+.156*FMath::Sin(U*PI),.076+U*.639);
        };
        for(int J=0;J<4;++J)
            Snow.Quad(J?Oxide:Rust,Edge(J,-1.),Edge(J,1.),Edge(J+1,1.),Edge(J+1,-1.),
                {0.,-1.,0.},J?Ink(0xCE6626):Rubber);
    }else{
        const auto Canopy=Ink(0x3C5E70);
        B.Box(Canvas,{0.,Mid,2.474},{2.385,Length,2.419},Canopy);
        B.Box(Zinc,{0.,Mid,3.701},{2.424,Length+.02,.076},Steel);
        Snow.Box(Canvas,{0.,Mid,3.771},{2.34,Length-.071,.09},Ink(0xD1DCDE));
        for(double Side:{-1.,1.}){
            B.Box(Oxide,{Side*1.194,Mid,1.539},{.058,Length,.542},Paint);
            for(int I=0;I<15;++I){
                const double Y=Mid+(I-7)*Length/15.;
                B.Rod(Zinc,{Side*1.226,Y,1.482},{Side*1.225,Y+.14,1.832},.013,.018,5,Steel);
                B.Rod(Zinc,{Side*1.225,Y+.14,1.832},{Side*1.226,Y+.31,1.482},.018,.013,5,Steel);
                if(I%3==0)B.Box(Canvas,{Side*1.202,Y,2.721},{.036,.068,1.802},Ink(0x385566));
            }
            B.Box(Zinc,{Side*.584,L-.015,2.483},{1.147,.049,2.35},Ink(0xA6A99D));
            B.Box(Rust,{Side*.29,L+.016,2.483},{.041,.039,2.348},Iron);
            for(int I=0;I<4;++I)
                B.Box(Zinc,{Side*1.052,L+.027,1.54+I*.62},{.266,.042,.085},Steel);
        }
    }
}
