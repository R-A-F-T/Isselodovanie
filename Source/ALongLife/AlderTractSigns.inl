// Road furniture is tied to actual survey stations, not to the random
// roadside planting rhythm. The same turn and lane taper drive the AI.
void SurveyMarker(FBatch& B,const FVector2D& Centre,const FVector2D& Right,
                  double Shoulder,int Kilometre,double Bend,int Split){
    const bool Peg=Kilometre>0,Chevron=!Peg&&!Split;
    const double Sign=Chevron&&Bend>0.?-1.:1.;
    const auto Position=Centre+Right*(Shoulder*Sign);
    if(!CanGrow(Position.X,Position.Y,.21)&&!Split)return;
    const FVector P=Foot(Position.X,Position.Y);
    const FVector Axis(Right.Y,-Right.X,0.),Across(Right.X,Right.Y,0.);
    const double Height=Peg?1.56:Chevron?1.32:2.51;
    const double W=Peg?.29:Chevron?.61:.82,H=Peg?.25:Chevron?.34:.88;
    B.Rod(Concrete,P-Lift(.14),P+Lift(Height),.057,.042,6,Ink(0x838579));
    SolidTrees.Add(FVector(P.X,P.Y,.072));
    for(double Approach:{-1.,1.}){
        const auto N=Axis*(-Approach),U=Across*Approach;
        const auto C=P+Lift(Height)+N*.044;
        auto Mark=[&](double X,double Y,double DZ=.008){return C+U*X+Lift(Y)+N*DZ;};
        auto Panel=[&](double Scale,double Z,uint32 Tint){
            B.Quad(Oxide,Mark(-W*Scale,-H*Scale,Z),Mark(W*Scale,-H*Scale,Z),
                Mark(W*Scale,H*Scale,Z),Mark(-W*Scale,H*Scale,Z),N,Ink(Tint));
        };
        Panel(1.,0.,0xE2DFD7);Panel(.93,.007,Chevron?0xB43022:0x264F83);
        if(Peg){
            const auto Angle=FMath::RadiansToDegrees(FMath::Atan2(N.X,-N.Y));
            Inscription(FString::FromInt(Kilometre),C+N*.025,FRotator(0.,Angle,0.),20.);
            continue;
        }
        if(Chevron){
            const double Turn=Approach*(Bend>0.?1.:-1.);
            for(double X:{-.263,.263})for(double Y:{-.313,.313})
                B.Quad(Paper,Mark(X-.199*Turn,Y,.018),Mark(X-.021*Turn,Y,.018),
                    Mark(X+.201*Turn,0.,.018),Mark(X+.026*Turn,0.,.018),N,Ink(0xFFF0DC));
            continue;
        }
        const bool Adding=Approach*Split>0.;
        auto Stroke=[&](double A,double From,double D,double To){
            B.Quad(Paper,Mark(A-.048,From,.016),Mark(A+.048,From,.016),
                Mark(D+.048,To,.016),Mark(D-.048,To,.016),N,Ink(0xFFF3DE));
        };
        Stroke(-.246,-.667,-.246,.476);
        Stroke(Adding?-.246:.355,-.316,Adding?.355:-.246,.261);
        Stroke(.355,Adding?.261:-.667,.355,Adding?.476:-.316);
        for(double X:{-.246,.355}){
            if(X>0.&&!Adding)continue;
            B.Face(Paper,Mark(X,.691,.017),Mark(X-.151,.402,.017),Mark(X+.151,.402,.017),N,Ink(0xFFF3DE));
        }
    }
}
