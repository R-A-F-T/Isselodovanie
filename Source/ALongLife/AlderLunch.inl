    }else if(Item==TEXT("shawarma")){
        B.Rod(Canvas,{0,0,.005},{0,0,.196},.038,.047,12,Ink(0xDBAD72));
        B.Rod(Paper,{0,0,.002},{0,0,.118},.041,.046,12,Ivory);
        B.Rod(Paper,{0,0,.087},{0,0,.104},.046,.047,12,Ink(0xBA3628));
        for(int I=0;I<8;I++){
            const double T=I*PI/4.;
            B.Blob(Canvas,{.027*FMath::Cos(T),.027*FMath::Sin(T),.196},{.013,.014,.013},
                Ink(I%3==0?0x9E3D24:I%3==1?0x84A43C:0xA4723C),7,4,.09);
        }
        B.Blob(Canvas,{0,0,.198},{.022,.021,.015},Ivory,7,5,.05);
    }else if(Item==TEXT("pelmeni")||Item==TEXT("cutlet")){
        B.Rod(Canvas,{0,0,.001},{0,0,.023},.09,.12,24,Ivory);
        B.Rod(Canvas,{0,0,.023},{0,0,.026},.119,.12,24,Ink(0x397A75));
        B.Rod(Canvas,{0,0,.026},{0,0,.027},.115,.115,24,Ivory);
        if(Item==TEXT("pelmeni")){
            for(int I=0;I<10;I++){
                const double T=I*2.39,R=.027*FMath::Sqrt(double(I));
                const FVector Centre(R*FMath::Cos(T),R*FMath::Sin(T),.04);
                B.Blob(Canvas,Centre,{.023,.019,.016},Ink(0xEBCD99),8,5,.1);
                B.Blob(Canvas,Centre+Lift(.014),{.013,.006,.003},Ivory,6,3,.1);
            }
            B.Blob(Canvas,{0,0,.065},{.03,.024,.014},Ivory,8,5,.07);
        }else{
            B.Blob(Canvas,{.036,0,.046},{.053,.076,.031},Ink(0xEFCC79),11,7,.13);
            B.Blob(Board,{-.047,0,.046},{.038,.061,.021},Ink(0x894627),12,7,.09);
        }
        for(int I=0;I<21;I++){
            const double T=I*2.2;
            B.Box(Canvas,{.035*FMath::Cos(T),.043*FMath::Sin(T),.058+.001*(I%4)},{.003,.009,.002},Ink(0x527C39),T);
        }
